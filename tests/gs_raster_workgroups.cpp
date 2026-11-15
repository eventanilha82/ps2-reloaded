// Synthetic full-subpixel regression for raster scheduling. No game data.
#include "gs/gs.hpp"
#include "gs/gpu/gpu.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace {
using namespace ps2::gs;
struct Rect {
    unsigned x0, y0, x1, y1;
};
struct Draw {
    State state;
    std::array<Vertex, 2> vertices;
    Rect rect;
    unsigned psm, zpsm, bp, zbp, bw;
    unsigned color, mask, depth = 0x4321;
    bool write_color = true, write_depth = true;
    bool require_background = false;
};

Vertex vertex(unsigned x, unsigned y, unsigned rgba) {
    Vertex v{};
    v.x = x * 16; v.y = y * 16; v.z = 0x4321;
    v.r = rgba & 255; v.g = (rgba >> 8) & 255;
    v.b = (rgba >> 16) & 255; v.a = rgba >> 24;
    v.q = 1;
    return v;
}

Draw rectangle(unsigned psm, unsigned zpsm, Rect r,
               unsigned bp = 0, unsigned zbp = 8192, unsigned bw = 17) {
    Draw d{};
    d.rect = r; d.psm = psm; d.zpsm = zpsm;
    d.bp = bp; d.zbp = zbp; d.bw = bw;
    d.color = (psm == PSMCT16 || psm == PSMCT16S) ? 0xA082u : 0x80402010u;
    d.mask = psm == PSMCT24 ? 0xFF000000u : 0;
    State &s = d.state;
    s.prmodecont = s.colclamp = 1; s.prim = 6;
    s.ctx[0].frame = (bp / 32) | (std::uint64_t(bw) << 16) | (std::uint64_t(psm) << 24);
    s.ctx[0].zbuf = (zbp / 32) | (std::uint64_t(zpsm & 15) << 24);
    s.ctx[0].scissor = (1087ull << 16) | (511ull << 48);
    s.ctx[0].test = (1u << 16) | (1u << 17); // Z test always; Z writes enabled.
    s.ctx[0].alpha = 0x44;
    d.vertices = {vertex(r.x0, r.y0, 0x80402010), vertex(r.x1, r.y1, 0x80402010)};
    return d;
}

void input(Draw &d, unsigned rgba, unsigned z) {
    d.vertices = {vertex(d.rect.x0, d.rect.y0, rgba), vertex(d.rect.x1, d.rect.y1, rgba)};
    for (auto &v : d.vertices) v.z = z;
    d.color = rgba;
    d.depth = z;
}

void apply(const Draw &d) {
    for (unsigned y = d.rect.y0; y < d.rect.y1; ++y) {
        for (unsigned x = d.rect.x0; x < d.rect.x1; ++x) {
            if (d.require_background &&
                (read_pixel(PSMCT32, d.bp, d.bw, x, y) != 0x80402010u ||
                 read_pixel(PSMZ32, d.zbp, d.bw, x, y) != 0x4321u))
                throw std::runtime_error("test background precondition differs");
            if (d.write_color) {
                const auto old = read_pixel(d.psm, d.bp, d.bw, x, y);
                write_pixel(d.psm, d.bp, d.bw, x, y, (old & d.mask) | (d.color & ~d.mask));
            }
            if (d.write_depth) write_pixel(d.zpsm, d.zbp, d.bw, x, y, d.depth);
        }
    }
}
} // namespace

int main() {
    try {
        init();
        if (!gpu::init(gpu::Mode::primary)) throw std::runtime_error("GPU initialization failed");
        const unsigned scale = std::getenv("PS2_SCALE") ? std::atoi(std::getenv("PS2_SCALE")) : 1;
        if (scale < 1 || scale > 8) throw std::runtime_error("invalid test scale");
        const unsigned phases = scale * scale, words = kMemorySize / 4;
        std::vector<Draw> draws;
        // 65*17 tiles at 1x crosses the 1024-workgroup row, with a partial last row.
        draws.push_back(rectangle(PSMCT32, PSMZ32, {0, 0, 1040, 272}));
        auto d = rectangle(PSMCT24, PSMZ24, {13, 5, 44, 34});
        input(d, 0x20D07030, 0x6543);
        draws.push_back(d);
        draws.push_back(rectangle(PSMCT16, PSMZ16, {7, 9, 58, 61}, 4096, 12288, 1));
        draws.push_back(rectangle(PSMCT16S, PSMZ16S, {8, 8, 55, 59}, 4352, 12544, 1));
        d = rectangle(PSMCT32, PSMZ32, {1017, 255, 1040, 272});
        input(d, 0xE0B08050, 0x9977);
        d.state.ctx[0].frame |= 0x00FF00FFull << 32; d.mask = 0x00FF00FF;
        draws.push_back(d);
        d = rectangle(PSMCT16, PSMZ16, {15, 15, 34, 34}, 4096, 12288, 1);
        input(d, 0xF8E0C8B0, 0x8765); d.color = 0xF336;
        d.state.ctx[0].frame |= 0x00FF00FFull << 32; d.mask = 0x7C1F;
        draws.push_back(d);
        d = rectangle(PSMCT32, PSMZ32, {800, 30, 850, 63});
        input(d, 0xE0B08050, 0x9988); d.require_background = true;
        d.state.ctx[0].zbuf |= 1ull << 32; d.write_depth = false;
        draws.push_back(d);
        d = rectangle(PSMCT32, PSMZ32, {500, 50, 531, 83});
        input(d, 0x20A06030, 0x9977); d.require_background = true;
        d.state.ctx[0].test |= 1u << 14; // DATE=1, DATM=0 fails against the earlier alpha=128.
        d.write_color = d.write_depth = false;
        draws.push_back(d);
        d = rectangle(PSMCT32, PSMZ32, {550, 50, 581, 83});
        input(d, 0x20B06030, 0x9988); d.require_background = true;
        d.state.ctx[0].test |= (1u << 14) | (1u << 15); // DATM=1 passes.
        draws.push_back(d);
        d = rectangle(PSMCT32, PSMZ32, {600, 50, 631, 83});
        input(d, 0xA0E09050, 0xAA55); d.require_background = true;
        d.state.ctx[0].test |= 1u | (2u << 12); // Failed alpha test, Z-only.
        d.write_color = false;
        draws.push_back(d);
        d = rectangle(PSMCT32, PSMZ32, {650, 50, 681, 83});
        input(d, 0x20A06030, 0xBBD1); d.require_background = true;
        d.state.ctx[0].test |= 1u | (3u << 12); // Failed alpha test, RGB-only.
        d.mask = 0xFF000000; d.write_depth = false;
        draws.push_back(d);
        d = rectangle(PSMCT32, PSMZ32, {200, 20, 230, 50});
        input(d, 0x40604020, 0xCCC3); d.require_background = true;
        d.state.prim |= 1u << 6;
        d.color = 0x40503018; // Halfway between the two constant RGB colors; source alpha retained.
        draws.push_back(d);
        // Outside the initial clear: preserve distinct seeded alpha bits in every phase.
        d = rectangle(PSMCT24, PSMZ24, {1041, 12, 1080, 47});
        input(d, 0x10C08040, 0xABCD);
        draws.push_back(d);

        std::vector<std::uint32_t> input(std::size_t(words) * phases), expected(input.size());
        for (unsigned i = 0; i < words; ++i)
            for (unsigned k = 0; k < phases; ++k)
                input[std::size_t(i) * phases + k] = (i + 1) * 0x9E3779B9u ^ (k + 1) * 0x85EBCA6Bu;
        std::vector<std::uint32_t> plane(words);
        for (unsigned k = 0; k < phases; ++k) {
            for (unsigned i = 0; i < words; ++i)
                plane[i] = input[std::size_t(i) * phases + k];
            std::memcpy(memory(), plane.data(), kMemorySize);
            for (const auto &draw : draws) apply(draw);
            std::memcpy(plane.data(), memory(), kMemorySize);
            for (unsigned i = 0; i < words; ++i)
                expected[std::size_t(i) * phases + k] = plane[i];
        }
        gpu::write_state(input, scale, {});
        for (const auto &draw : draws) {
            ++g_setup_generation;
            gpu::draw(draw.state, draw.vertices.data(), 2);
        }
        std::vector<std::uint32_t> actual, clut;
        unsigned effective = 0;
        gpu::read_state(actual, effective, clut);
        if (effective != scale || actual.size() != expected.size()) throw std::runtime_error("scale/VRAM size differs");
        for (std::size_t i = 0; i < actual.size(); ++i) {
            if (actual[i] != expected[i]) {
                std::fprintf(stderr, "word=%zu phase=%u got=%08X expected=%08X\n", i / phases, unsigned(i % phases), actual[i], expected[i]);
                throw std::runtime_error("raster color/depth or untouched memory differs");
            }
        }
        // An affine slope of eight changes RGB in every phase at scales 1..8.
        // Interior samples avoid edge-coverage conventions. This catches a
        // bijective phase permutation that constant rectangle colors cannot.
        auto gradient = rectangle(PSMCT32, PSMZ32, {32, 32, 48, 48});
        gradient.state.prim = 3 | (1u << 3);
        std::array<Vertex, 3> triangle{
            vertex(32, 32, 0x80402020), vertex(48, 32, 0x804020A0),
            vertex(32, 48, 0x8040A020)};
        for (auto &v : triangle) v.z = 0x4567;
        ++g_setup_generation;
        gpu::draw(gradient.state, triangle.data(), 3);
        gpu::read_state(actual, effective, clut);
        unsigned gradient_samples = 0;
        for (unsigned k = 0; k < phases; ++k) {
            for (unsigned i = 0; i < words; ++i) plane[i] = actual[std::size_t(i) * phases + k];
            std::memcpy(memory(), plane.data(), kMemorySize);
            const auto kx = k % scale, ky = k / scale;
            for (unsigned y = 34; y < 38; ++y) {
                for (unsigned x = 34; x < 38; ++x) {
                    const auto color = 0x80400000u | ((8 * y - 224 + 8 * ky / scale) << 8) |
                                       (8 * x - 224 + 8 * kx / scale);
                    if (read_pixel(PSMCT32, 0, 17, x, y) != color ||
                        read_pixel(PSMZ32, 8192, 17, x, y) != 0x4567)
                        throw std::runtime_error("Gouraud subpixel position or depth differs");
                    ++gradient_samples;
                }
            }
        }
        std::printf("[gs-raster-workgroups] %zu rectangles, %zu VRAM words and %u Gouraud samples passed, all %u subpixel phases, scale %u\n",
                    draws.size(), actual.size(), gradient_samples, phases, scale);
        return 0;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "[gs-raster-workgroups] FAIL: %s\n", e.what());
        return 1;
    }
}
