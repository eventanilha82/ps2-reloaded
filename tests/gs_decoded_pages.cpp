// Own synthetic transfers and point draws; no game input or assets.
#ifndef PS2_DECODE_GPU_SOURCE
#define PS2_DECODE_GPU_SOURCE "gs/gpu/gpu.cpp"
#endif
#include PS2_DECODE_GPU_SOURCE
#include <array>
#include <stdexcept>

namespace {
namespace gs = ps2::gs;
namespace gpu = gs::gpu;
constexpr unsigned width = 64, height = 32, samples = 96;
constexpr unsigned frame_bp = 4096;

void upload(unsigned bp, unsigned scale, std::vector<std::uint32_t> &expected,
            unsigned w = width, unsigned h = height, unsigned bw = 1,
            unsigned dx = 0, unsigned dy = 0) {
    std::vector<std::uint32_t> pixels(w * h);
    for (unsigned i = 0; i < pixels.size(); ++i) pixels[i] = i * 0x9E3779B9u ^ 0xA5317BC9u;
    gs::State s{};
    s.bitbltbuf = (std::uint64_t(bp) << 32) | (std::uint64_t(bw) << 48);
    s.trxpos = (std::uint64_t(dx) << 32) | (std::uint64_t(dy) << 48);
    s.trxreg = w | (std::uint64_t(h) << 32);
    gpu::image_begin(s);
    gpu::image_data(reinterpret_cast<const std::uint8_t *>(pixels.data()), pixels.size() * sizeof(pixels[0]));
    for (unsigned y = 0; y < h; ++y) for (unsigned x = 0; x < w; ++x) {
        const auto at = gs::address32(bp, bw, (dx + x) & 2047, (dy + y) & 2047) / 4;
        for (unsigned k = 0; k < scale * scale; ++k) expected[std::size_t(at) * scale * scale + k] = pixels[y * w + x];
    }
}

void copy(unsigned scale, std::vector<std::uint32_t> &expected,
          unsigned sbp = 0, unsigned sbw = 1, unsigned dbp = 1, unsigned dbw = 1,
          unsigned dx = 0, unsigned dy = 0, unsigned w = width, unsigned h = height) {
    std::vector<std::uint32_t> saved(w * h * scale * scale);
    for (unsigned y = 0; y < h; ++y) for (unsigned x = 0; x < w; ++x)
        for (unsigned k = 0; k < scale * scale; ++k)
            saved[(y * w + x) * scale * scale + k] = expected[std::size_t(gs::address32(sbp, sbw, x, y) / 4) * scale * scale + k];
    gs::State s{};
    s.bitbltbuf = sbp | (std::uint64_t(sbw) << 16) | (std::uint64_t(dbp) << 32) | (std::uint64_t(dbw) << 48);
    s.trxpos = (std::uint64_t(dx) << 32) | (std::uint64_t(dy) << 48);
    s.trxreg = w | (std::uint64_t(h) << 32);
    gpu::local_copy(s);
    for (unsigned y = 0; y < h; ++y) for (unsigned x = 0; x < w; ++x)
        for (unsigned k = 0; k < scale * scale; ++k)
            expected[std::size_t(gs::address32(dbp, dbw, (dx + x) & 2047, (dy + y) & 2047) / 4) * scale * scale + k] = saved[(y * w + x) * scale * scale + k];
}
} // namespace

int main(int argc, char **argv) {
    if (argc > 2 || (argc == 2 && (std::strlen(argv[1]) != 1 || argv[1][0] < '0' || argv[1][0] > '9'))) return 2;
    const unsigned first = argc == 2 ? unsigned(argv[1][0] - '0') : 0;
    const unsigned end = argc == 2 ? first + 1 : 10;
    try {
        gs::init();
        if (!gpu::init(gpu::Mode::primary)) throw std::runtime_error("GPU initialization failed");
        const unsigned scale = gpu::g_scale, phases = scale * scale;
        unsigned observed = 0;
        for (unsigned scenario = first; scenario < end; ++scenario) {
            std::vector<std::uint32_t> initial(std::size_t(gs::kMemorySize / 4) * phases);
            for (std::size_t i = 0; i < initial.size(); ++i)
                initial[i] = std::uint32_t(i / phases + 1) * 0x9E3779B9u ^ std::uint32_t(i % phases + 1) * 0x85EBCA6Bu;
            auto expected = initial;
            gpu::write_state(initial, scale, {});
            switch (scenario) {
            case 0: upload(1, scale, expected); break; // Partial physical boundary page.
            case 1: upload(32, scale, expected); copy(scale, expected); break;
            case 2: upload(0, scale, expected); break; // Query reaches trailing page.
            case 3: upload(0, scale, expected, 128, 32, 63, 2040); break; // X wrap.
            case 4: upload(0, scale, expected); break; // Aligned native decode eligible.
            case 5: upload(1, scale, expected, 128, 32, 2); break; // Complete interior page.
            case 6: upload(0, scale, expected, 64, 64, 3); break; // Preserve row gaps.
            case 7:
                upload(0, scale, expected, 128, 32, 2);
                copy(scale, expected, 128, 2, 0, 63, 2040, 0, 128, 32);
                break;
            case 8: upload(0, scale, expected, 64, 128, 1, 0, 2040); break; // Y wrap.
            case 9:
                upload(0, scale, expected, 64, 128, 1);
                copy(scale, expected, 256, 1, 0, 1, 0, 2040, 64, 128);
                break;
            }
            constexpr std::array<unsigned, 10> source_bases{0, 32, 1, 1024, 0, 32, 32, 0, 2048, 0};
            const unsigned bp = source_bases[scenario];
            const unsigned physical_begin = scenario == 2 ? 8192 : bp * 256;
            std::vector<std::array<unsigned, 2>> coordinates;
            for (unsigned y = 0; y < height; ++y) for (unsigned x = 0; x < width; ++x) {
                const auto byte = gs::address32(bp, 1, x, y);
                if (byte >= physical_begin && byte < physical_begin + 256) coordinates.push_back({x, y});
            }
            if (coordinates.size() != 64) throw std::runtime_error("source observations do not cover 64 physical words");
            gs::State s{};
            s.prmodecont = s.colclamp = 1;
            s.prim = (1u << 4) | (1u << 8);
            auto &c = s.ctx[0];
            c.frame = (frame_bp / 32) | (1ull << 16);
            c.zbuf = 32ull | (1ull << 32);
            c.scissor = (63ull << 16) | (63ull << 48);
            c.test = (1u << 16) | (1u << 17);
            c.tex0 = bp | (1ull << 14) | (6ull << 26) | (5ull << 30) | (1ull << 34) | (1ull << 35);
            ++gs::g_setup_generation;
            const auto before = gpu::g_dispatches[gpu::kDecode];
            for (unsigned i = 0; i < samples; ++i) {
                const auto uv = coordinates[i % coordinates.size()];
                gs::Vertex v{};
                v.x = (i % 64) * 16; v.y = (i / 64) * 16;
                v.z = 100; v.r = v.g = v.b = v.a = 128; v.q = 1;
                v.u = uv[0] * 16; v.v = uv[1] * 16;
                gpu::draw(s, &v, 1);
                const auto from = gs::address32(bp, 1, uv[0], uv[1]) / 4;
                const auto to = gs::address32(frame_bp, 1, i % 64, i / 64) / 4;
                for (unsigned k = 0; k < phases; ++k) expected[std::size_t(to) * phases + k] = expected[std::size_t(from) * phases + k];
            }
            std::vector<std::uint32_t> actual, clut;
            unsigned effective = 0;
            gpu::read_state(actual, effective, clut);
            if (effective != scale || actual.size() != expected.size()) throw std::runtime_error("VRAM size/scale differs");
            for (std::size_t i = 0; i < actual.size(); ++i) if (actual[i] != expected[i]) {
                std::fprintf(stderr, "scenario=%u word=%zu phase=%zu got=%08X expected=%08X decode=%llu\n", scenario, i / phases, i % phases, actual[i], expected[i], static_cast<unsigned long long>(gpu::g_dispatches[gpu::kDecode] - before));
                throw std::runtime_error("native texture decode lost physical-page sample planes");
            }
            const auto decodes = gpu::g_dispatches[gpu::kDecode] - before;
            if (decodes != (gpu::g_decode && (scale == 1 || scenario == 4 || scenario == 5) ? 1u : 0u)) throw std::runtime_error("unexpected decode eligibility");
            observed += samples * phases;
        }
        std::printf("[gs-decoded-pages] passed: %u transfer scenarios, %u sample phases, whole VRAM, scale %u, decode %u\n", end - first, observed, scale, unsigned(gpu::g_decode));
        return 0;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "[gs-decoded-pages] FAIL: %s\n", e.what());
        return 1;
    }
}
