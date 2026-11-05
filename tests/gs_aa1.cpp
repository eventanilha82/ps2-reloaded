// Original synthetic GS geometry; no game code, textures, or snapshots.
#include "gs/gs.hpp"
#include "gs/raster.hpp"
#include "gs/gpu/gpu.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace {
using namespace ps2::gs;
using Pixels = std::array<std::uint32_t, 64 * 64 * 2>;
constexpr unsigned kZbp = 16 * 32;

Vertex vertex(float x, float y) {
    Vertex v{};
    v.x = static_cast<unsigned>(x * 16);
    v.y = static_cast<unsigned>(y * 16);
    v.z = 100;
    v.r = v.g = v.b = 200;
    v.a = 128;
    v.q = 1;
    return v;
}

State setup() {
    State s{};
    s.prim = 0xC3; // Flat, untextured triangle: ABE + AA1.
    s.prmodecont = 1;
    s.colclamp = 1;
    s.ctx[0].frame = 1u << 16;
    s.ctx[0].zbuf = 16;
    s.ctx[0].scissor = (63ull << 16) | (63ull << 48);
    s.ctx[0].test = (1u << 16) | (2u << 17); // Z >= old Z.
    s.ctx[0].alpha = 0x44; // (Cs - Cd) * As / 128 + Cd.
    return s;
}

Pixels render(const State &s, const std::array<Vertex, 3> &v, bool gpu, unsigned old_z = 0) {
    std::memset(memory(), 0, kMemorySize);
    for (unsigned y = 0; y < 64; ++y)
        for (unsigned x = 0; x < 64; ++x)
            write_pixel(PSMZ32, kZbp, 1, x, y, old_z);
    if (gpu) {
        std::vector<std::uint32_t> vram(kMemorySize / 4);
        std::memcpy(vram.data(), memory(), kMemorySize);
        gpu::write_state(vram, 1, {});
        ++g_setup_generation;
        gpu::draw(s, v.data(), 3);
        gpu::download(memory());
    } else {
        raster::draw(s, v.data(), 3);
    }
    Pixels result{};
    for (unsigned y = 0; y < 64; ++y) {
        for (unsigned x = 0; x < 64; ++x) {
            result[y * 64 + x] = read_pixel(PSMCT32, 0, 1, x, y);
            result[4096 + y * 64 + x] = read_pixel(PSMZ32, kZbp, 1, x, y);
        }
    }
    return result;
}

void require(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}

void compare(const Pixels &cpu, const Pixels &gpu) {
    for (unsigned i = 0; i < cpu.size(); ++i) {
        if (i >= 4096) {
            if (cpu[i] != gpu[i]) std::fprintf(stderr, "[gs-aa1] depth at (%u,%u): CPU=%08X GPU=%08X\n", i % 64, (i - 4096) / 64, cpu[i], gpu[i]);
            require(cpu[i] == gpu[i], "CPU/GPU depth differs");
        } else {
            for (unsigned shift = 0; shift < 32; shift += 8) {
                const int a = (cpu[i] >> shift) & 255;
                const int b = (gpu[i] >> shift) & 255;
                if (std::abs(a - b) > 1) std::fprintf(stderr, "[gs-aa1] color at (%u,%u): CPU=%08X GPU=%08X\n", i % 64, i / 64, cpu[i], gpu[i]);
                require(std::abs(a - b) <= 1, "CPU/GPU color differs by more than one level");
            }
            require((cpu[i] != 0) == (gpu[i] != 0), "CPU/GPU pixel coverage differs");
        }
    }
}
} // namespace

int main(int argc, char **) {
    try {
        ps2::gs::init();
        const bool check_gpu = argc > 1;
        if (check_gpu) require(ps2::gs::gpu::init(ps2::gs::gpu::Mode::primary), "GPU initialization failed");
        State s = setup();
        std::array<Vertex, 3> thin{vertex(10.25f, 4.25f), vertex(10.75f, 4.25f), vertex(10.25f, 27.75f)};
        unsigned cases = 0;
        const auto draw = [&](const State &st, const std::array<Vertex, 3> &v, unsigned old_z = 0) {
            const Pixels cpu = render(st, v, false, old_z);
            if (check_gpu) {
                try { compare(cpu, render(st, v, true, old_z)); }
                catch (...) { std::fprintf(stderr, "[gs-aa1] case=%u prim=%llX old_z=%u\n", cases, st.prim, old_z); throw; }
            }
            ++cases;
            return cpu;
        };
        const Pixels edge = draw(s, thin);
        require(edge[10 * 64 + 10] == 0x5F949494u, "AA1 fringe must use the GS seven-bit coverage alpha");
        require(edge[4096 + 10 * 64 + 10] == 0, "AA1 fringe must not write depth");
        std::array<unsigned, 3> order{0, 1, 2};
        do {
            const std::array<Vertex, 3> permuted{thin[order[0]], thin[order[1]], thin[order[2]]};
            require(draw(s, permuted) == edge, "Winding/order changes AA1 coverage");
        } while (std::next_permutation(order.begin(), order.end()));

        s.prim &= ~0x80u;
        const Pixels no_aa = draw(s, thin);
        require(std::all_of(no_aa.begin(), no_aa.end(), [](auto p) { return p == 0; }), "AA1-off thin triangle changed");
        s = setup();
        const auto solid = std::array{vertex(3.25f, 3.25f), vertex(22.25f, 3.25f), vertex(3.25f, 22.25f)};
        const Pixels interior = draw(s, solid);
        require(interior[6 * 64 + 6] == 0x80C8C8C8u && interior[4096 + 6 * 64 + 6] == 100,
                "Opaque interior must keep color and write depth");
        const Pixels occluded = draw(s, solid, 200);
        require(std::all_of(occluded.begin(), occluded.begin() + 4096, [](auto p) { return p == 0; }), "AA1 fringe bypasses depth test");
        s.ctx[0].scissor |= 11;
        require(draw(s, thin)[10 * 64 + 10] == 0, "AA1 fringe escapes scissor");

        // These combinations all use AA1 geometry; blending follows GS state.
        for (unsigned mode = 0; mode < 4; ++mode) {
            s = setup();
            auto v = thin;
            if (mode == 0) s.prim |= 8; // Gouraud.
            if (mode == 1) s.pabe = 1;
            if (mode == 2) s.colclamp = 0;
            if (mode == 3) v[2].a = 64;
            const std::uint32_t expected = mode == 1 ? 0x5FC8C8C8u : mode == 3 ? 0x40646464u : 0x5F949494u;
            require(draw(s, v)[10 * 64 + 10] == expected, "General AA1 state handling differs");
        }
        std::printf("[gs-aa1] %u cases passed; GPU comparison: %s\n", cases, check_gpu ? "passed (color tolerance 1, exact depth/coverage)" : "not requested");
        return 0;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "[gs-aa1] FAIL: %s\n", e.what());
        return 1;
    }
}
