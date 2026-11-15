// Original synthetic texture/address coverage; no game data.
#ifndef PS2_FORMAT_GPU_SOURCE
#define PS2_FORMAT_GPU_SOURCE "gs/gpu/gpu.cpp"
#endif
#include PS2_FORMAT_GPU_SOURCE
#include "gs/raster.cpp"

#include <array>
#include <stdexcept>

namespace {
namespace gs = ps2::gs;
namespace gpu = gs::gpu;
constexpr std::array<unsigned, 13> formats{0, 1, 2, 10, 19, 20, 27, 36, 44, 48, 49, 50, 58};
constexpr std::array<unsigned, 4> widths{0, 1, 3, 63};
constexpr std::array<unsigned, 3> bases{0, 0x501, 0x3F80};
constexpr std::array<unsigned, 14> xs{0, 1, 7, 8, 15, 16, 31, 32, 63, 64, 127, 128, 255, 511};
constexpr std::array<unsigned, 6> ys{0, 1, 31, 32, 63, 127};
constexpr std::array<unsigned, 4> color_formats{0, 1, 2, 10};
constexpr std::array<unsigned, 4> depth_formats{48, 49, 50, 58};
constexpr unsigned samples = xs.size() * ys.size();
struct Case {
    gs::State state{};
    std::array<gs::Vertex, samples> vertices{};
};

std::vector<Case> cases() {
    std::vector<Case> result;
    unsigned index = 0;
    for (auto psm : formats) for (auto bp : bases) for (auto bw : widths) {
        for (unsigned stq = 0; stq < 2; ++stq) {
            Case c;
            const auto n = result.size();
            auto &s = c.state;
            s.prmodecont = s.colclamp = 1;
            s.prim = (1u << 4) | (stq ? 0 : 1u << 8);
            s.texa = 0x7Fu | (0xE0ull << 32);
            for (unsigned i = 0; i < 512; ++i)
                s.clut[i] = ((3 * i + 1) & 255u) << 24 | ((71 * i) & 255u) << 16 |
                            ((17 * i + 3) & 255u) << 8 | ((37 * i + 9) & 255u);
            auto &ctx = s.ctx[0];
            // Separate physical regions keep writes in different formats from
            // erasing earlier observations. Each region has 256 KiB; the
            // native 64x410 atlas needs at most 105 KiB at 32 bits per pixel.
            const auto color_index = n % 4, depth_index = (n / 4) % 4;
            const auto fbp = 0x2000 + color_index * 0x400;
            const auto zbp = 0x3000 + depth_index * 0x400;
            ctx.frame = (fbp / 32) | (1ull << 16) | (std::uint64_t(color_formats[color_index]) << 24);
            ctx.zbuf = (zbp / 32) | (std::uint64_t(depth_formats[depth_index] & 15u) << 24);
            ctx.scissor = (63ull << 16) | (1023ull << 48);
            ctx.test = (1u << 16) | (1u << 17);
            ctx.tex0 = bp | (std::uint64_t(bw) << 14) | (std::uint64_t(psm) << 20) |
                       (9ull << 26) | (7ull << 30) | (1ull << 34) | (1ull << 35) |
                       (std::uint64_t(n % 16) << 56);
            unsigned at = 0;
            for (auto y : ys) for (auto x : xs) {
                auto &v = c.vertices[at++];
                v.x = (index % 64) * 16; v.y = (index / 64) * 16;
                v.z = ++index;
                v.r = v.g = v.b = v.a = 128;
                v.q = 1;
                v.u = x * 16; v.v = y * 16;
                v.s = (float(x) + 0.25f) / 512; v.t = (float(y) + 0.25f) / 128;
            }
            result.push_back(c);
        }
    }
    return result;
}
} // namespace

int main() {
    try {
        gs::init();
        std::vector<std::uint32_t> initial(gs::kMemorySize / 4);
        for (unsigned i = 0; i < initial.size(); ++i) initial[i] = (i + 1) * 0x9E3779B9u ^ 0x27D4EB2Fu;
        std::memcpy(gs::memory(), initial.data(), gs::kMemorySize);
        for (auto psm : formats) for (auto bp : bases) for (auto bw : widths)
            for (auto y : ys) for (auto x : xs)
                gs::write_pixel(psm, bp, bw, x, y, 0xA57B0123u ^ (psm * 0x1020304u) ^ (x * 0x7953u + y * 0x123B9u));
        std::memcpy(initial.data(), gs::memory(), gs::kMemorySize);
        const auto draws = cases();
        std::vector<std::uint32_t> colors;
        for (const auto &c : draws) {
            ++gs::g_setup_generation;
            const auto frame = c.state.ctx[0].frame;
            const auto psm = unsigned(frame >> 24) & 63u, bp = (unsigned(frame) & 511u) * 32;
            for (const auto &v : c.vertices) {
                gs::raster::draw(c.state, &v, 1);
                colors.push_back(gs::read_pixel(psm, bp, 1, v.x / 16, v.y / 16));
            }
        }
        unsigned observed = 0;
        for (const auto &c : draws) {
            const auto frame = c.state.ctx[0].frame, zbuf = c.state.ctx[0].zbuf;
            const auto psm = unsigned(frame >> 24) & 63u, bp = (unsigned(frame) & 511u) * 32;
            const auto zpsm = 48u | (unsigned(zbuf >> 24) & 15u), zbp = (unsigned(zbuf) & 511u) * 32;
            for (const auto &v : c.vertices) {
                if (gs::read_pixel(psm, bp, 1, v.x / 16, v.y / 16) != colors[observed++] ||
                    gs::read_pixel(zpsm, zbp, 1, v.x / 16, v.y / 16) != v.z)
                    throw std::runtime_error("test atlas overwrote an earlier color/depth observation");
            }
        }
        std::vector<std::uint32_t> expected(initial.size());
        std::memcpy(expected.data(), gs::memory(), gs::kMemorySize);
        std::memcpy(gs::memory(), initial.data(), gs::kMemorySize);
        if (!gpu::init(gpu::Mode::primary)) throw std::runtime_error("GPU initialization failed");
        const unsigned scale = gpu::g_scale;
        std::vector<std::uint32_t> palette(draws[0].state.clut, draws[0].state.clut + 512);
        gpu::write_state(initial, 1, palette);
        unsigned cases_since_sync = 0, decode_formats = 0;
        auto previous_decode = gpu::g_dispatches[gpu::kDecode];
        for (const auto &c : draws) {
            ++gs::g_setup_generation;
            for (const auto &v : c.vertices) gpu::draw(c.state, &v, 1);
            if (++cases_since_sync == bases.size() * widths.size() * 2) {
                gpu::wait_idle();
                const auto now = gpu::g_dispatches[gpu::kDecode];
                if (now > previous_decode) ++decode_formats;
                previous_decode = now;
                cases_since_sync = 0;
            }
        }
        std::vector<std::uint32_t> actual, clut;
        unsigned effective = 0;
        gpu::read_state(actual, effective, clut);
        const unsigned phases = scale * scale;
        if (effective != scale || actual.size() != expected.size() * phases)
            throw std::runtime_error("scale/VRAM size differs");
        for (std::size_t i = 0; i < expected.size(); ++i) for (unsigned k = 0; k < phases; ++k) {
            const auto got = actual[i * phases + k];
            if (got != expected[i]) {
                std::fprintf(stderr, "word=%zu phase=%u got=%08X expected=%08X\n", i, k, got, expected[i]);
                throw std::runtime_error("texture formats or preserved VRAM differ from CPU draws");
            }
        }
        if (decode_formats != (gpu::g_decode ? formats.size() : 0))
            throw std::runtime_error("decode dispatch coverage differs");
        std::printf("[gs-formats] passed: %zu formats, %zu setups, %zu points, %u decode formats, %u phases, scale %u\n",
                    formats.size(), draws.size(), draws.size() * samples, decode_formats, phases, scale);
        return 0;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "[gs-formats] FAIL: %s\n", e.what());
        return 1;
    }
}
