// Original point grids; independent RGBA values captured from official PCSX2.
#include "gs/gs.hpp"
#include "gs/gpu/gpu.hpp"
#include "gs/raster.cpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <vector>

int main(int argc, char** argv) {
    if (argc < 2 || argc > 4) return 2;
    bool accelerated = false, aa1 = false;
    for (int i = 2; i < argc; ++i) {
        if (std::strcmp(argv[i], "--gpu") == 0) accelerated = true;
        else if (std::strcmp(argv[i], "--aa1") == 0) aa1 = true;
        else return 2;
    }
    setenv("PS2_GS", "off", 1);
    ps2::gs::init();
    namespace gs = ps2::gs;
    if (accelerated && !gs::gpu::init(gs::gpu::Mode::primary)) return 2;
    std::ifstream input(argv[1]);
    unsigned count;
    if (!(input >> count) || !count || count > 64) return 2;
    unsigned mismatches = 0, samples = 0;
    for (unsigned n = 0; n < count; ++n) {
        unsigned stq;
        std::array<std::uint32_t, 4> texels;
        std::array<std::uint32_t, 256> expected;
        if (!(input >> stq)) return 2;
        for (auto& color : texels) if (!(input >> color)) return 2;
        for (auto& color : expected) if (!(input >> color)) return 2;
        std::memset(gs::memory(), 0, gs::kMemorySize);
        for (unsigned i = 0; i < 4; ++i)
            gs::write_pixel(gs::PSMCT32, 4096, 1, i % 2, i / 2, texels[i]);
        gs::State state{};
        state.prmodecont = state.colclamp = 1;
        state.prim = (1u << 4) | (stq ? 0 : (1u << 8)) | (aa1 ? 0xC3u : 0u);
        // Full-coverage interiors retain filtered RGBA. Fixed alpha 128
        // makes blending an identity, including textures with alpha != 128.
        if (aa1) state.ctx[0].alpha = (2ull << 2) | (2ull << 4) |
                                     (2ull << 6) | (128ull << 32);
        state.ctx[0].frame = 1u << 16;
        state.ctx[0].zbuf = 16ull | (1ull << 32);
        state.ctx[0].scissor = (63ull << 16) | (63ull << 48);
        state.ctx[0].test = (1u << 16) | (1u << 17);
        state.ctx[0].tex0 = 4096ull | (1ull << 14) | (1ull << 26) |
                            (1ull << 30) | (1ull << 34) | (1ull << 35);
        state.ctx[0].tex1 = 1u | (1u << 5) | (1u << 6);
        state.ctx[0].clamp = 5;
        if (accelerated) {
            std::vector<std::uint32_t> vram(gs::kMemorySize / 4);
            std::memcpy(vram.data(), gs::memory(), gs::kMemorySize);
            gs::gpu::write_state(vram, 1, {});
            ++gs::g_setup_generation;
        }
        for (unsigned y = 0; y < 16; ++y) {
            for (unsigned x = 0; x < 16; ++x) {
                gs::Vertex vertex{};
                vertex.x = x * 16; vertex.y = y * 16; vertex.z = 100;
                vertex.r = vertex.g = vertex.b = vertex.a = 128;
                vertex.q = 1;
                vertex.u = 8 + x; vertex.v = 8 + y;
                vertex.s = stq ? (0.5f + (x + 0.5f) / 16) / 2 : float(8 + x);
                vertex.t = stq ? (0.5f + (y + 0.5f) / 16) / 2 : float(8 + y);
                std::array<gs::Vertex, 3> vertices{vertex, vertex, vertex};
                if (aa1) {
                    vertices[0].x = x * 64; vertices[0].y = y * 64;
                    vertices[1].x = x * 64 + 48; vertices[1].y = y * 64;
                    vertices[2].x = x * 64; vertices[2].y = y * 64 + 48;
                }
                if (accelerated) gs::gpu::draw(state, vertices.data(), aa1 ? 3 : 1);
                else gs::raster::draw(state, vertices.data(), aa1 ? 3 : 1);
            }
        }
        if (accelerated) gs::gpu::download(gs::memory());
        for (unsigned y = 0; y < 16; ++y) {
            for (unsigned x = 0; x < 16; ++x) {
                const auto got = gs::read_pixel(gs::PSMCT32, 0, 1,
                                                aa1 ? x * 4 + 1 : x, aa1 ? y * 4 + 1 : y);
                const auto want = expected[y * 16 + x];
                if (got != want && mismatches++ < 8)
                    std::fprintf(stderr, "[gs-texture] case=%u %s (%u,%u) got=%08X expected=%08X\n",
                                 n, stq ? "STQ" : "UV", x, y, got, want);
                ++samples;
            }
        }
    }
    std::uint32_t scale = 1;
    if (accelerated) {
        std::vector<std::uint32_t> vram, clut;
        gs::gpu::read_state(vram, scale, clut);
    }
    std::printf("[gs-texture] %s %s: %u RGBA samples, %u cases, %u mismatches (%s, scale %u)\n",
                aa1 ? "AA1" : "point", mismatches ? "FAIL" : "passed", samples, count, mismatches,
                accelerated ? "GPU" : "CPU", scale);
    return mismatches ? 1 : 0;
}
