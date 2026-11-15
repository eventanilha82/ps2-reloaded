// Own synthetic source snapshots and display history; no game data.
#ifndef PS2_COPY_GPU_SOURCE
#define PS2_COPY_GPU_SOURCE "gs/gpu/gpu.cpp"
#endif
#include PS2_COPY_GPU_SOURCE
#include <array>
#include <stdexcept>

namespace {
namespace gs = ps2::gs;
namespace gpu = gs::gpu;
constexpr unsigned words = gs::kMemorySize / 4;
constexpr std::array<unsigned, 13> formats{0, 1, 2, 10, 19, 20, 27, 36, 44, 48, 49, 50, 58};

std::uint32_t pattern(std::uint32_t value) {
    value = (value ^ (value >> 16)) * 0x7FEB352Du;
    value = (value ^ (value >> 15)) * 0x846CA68Bu;
    return value ^ (value >> 16);
}

unsigned source_mask(unsigned psm) {
    switch (psm) {
    case 1: case 49: return 0xFFFFFFu;
    case 2: case 10: case 50: case 58: return 0xFFFFu;
    case 19: case 27: return 0xFFu;
    case 20: case 36: case 44: return 0xFu;
    default: return 0xFFFFFFFFu;
    }
}

std::vector<std::uint32_t> history(unsigned bw) {
    gpu::DisplaySource display{};
    display.width = display.height = 64;
    display.pmode = 1;
    display.circuits[0].fbw = bw;
    display.circuits[0].width = display.circuits[0].height = 64;
    gpu::dispatch_linear(gpu::kDisplay, 4096, gpu::display_params(display, gpu::g_copy_words));
    gpu::wait_idle();
    std::vector<std::uint32_t> guard(4096);
    gpu::read_back(gpu::g_scratch, guard.size() * 4, guard.data(), std::uint64_t(gpu::g_copy_words) * 4);
    if (std::all_of(guard.begin(), guard.end(), [](auto value) { return value == 0; }))
        throw std::runtime_error("display history guard was not initialized");
    return guard;
}

void unchanged_history(const std::vector<std::uint32_t> &expected) {
    std::vector<std::uint32_t> actual(expected.size());
    gpu::read_back(gpu::g_scratch, actual.size() * 4, actual.data(), std::uint64_t(gpu::g_copy_words) * 4);
    for (unsigned i = 0; i < actual.size(); ++i) if (actual[i] != expected[i]) {
        std::fprintf(stderr, "history word=%u got=%08X expected=%08X\n", i, actual[i], expected[i]);
        throw std::runtime_error("local copy overwrote display history");
    }
}

void capacity(unsigned w, unsigned h, unsigned scale, unsigned sbw = 0,
              unsigned ssax = 0, unsigned ssay = 0, unsigned sbp = 0, unsigned dir = 0) {
    const unsigned phases = scale * scale, bw = w / 64;
    if (!sbw) sbw = bw;
    std::vector<std::uint32_t> initial(std::size_t(words) * phases);
    for (std::size_t i = 0; i < initial.size(); ++i) initial[i] = std::uint32_t(i + 1) * 0x9E3779B9u ^ 0x71A529B3u;
    auto expected = initial;
    gpu::write_state(initial, scale, {});
    const auto guard = history(bw);
    gs::State state{};
    state.bitbltbuf = sbp | (std::uint64_t(sbw) << 16) | (32ull << 32) | (std::uint64_t(bw) << 48);
    state.trxpos = ssax | (std::uint64_t(ssay) << 16) | (std::uint64_t(dir) << 59);
    state.trxreg = w | (std::uint64_t(h) << 32);
    gpu::local_copy(state);
    gpu::wait_idle();
    for (unsigned y = 0; y < h; ++y) for (unsigned x = 0; x < w; ++x) {
        const auto sx = (ssax + ((dir & 1) ? w - 1 - x : x)) & 2047;
        const auto sy = (ssay + ((dir & 2) ? h - 1 - y : y)) & 2047;
        const auto from = gs::address32(sbp, sbw, sx, sy) / 4;
        const auto to = gs::address32(32, bw, x & 2047, y & 2047) / 4;
        for (unsigned k = 0; k < phases; ++k)
            expected[std::size_t(to) * phases + k] = initial[std::size_t(from) * phases + k];
    }
    unchanged_history(guard);
    std::vector<std::uint32_t> actual, clut;
    unsigned effective = 0;
    gpu::read_state(actual, effective, clut);
    if (effective != scale || actual.size() != expected.size()) throw std::runtime_error("copy scale/size differs");
    for (std::size_t i = 0; i < actual.size(); ++i) if (actual[i] != expected[i]) {
        std::fprintf(stderr, "capacity=%ux%u word=%zu phase=%zu got=%08X expected=%08X\n", w, h, i / phases, i % phases, actual[i], expected[i]);
        throw std::runtime_error("local copy differs from frozen source");
    }
}

void raw_format(unsigned psm, unsigned dir, unsigned scale) {
    constexpr unsigned w = 1024, h = 1025, bw = 16, sbp = 0x501, dbp = 0x201;
    constexpr unsigned ssax = 2040, ssay = 2040;
    const unsigned phases = scale * scale, mask = source_mask(psm);
    for (unsigned i = 0; i < words; ++i) {
        const auto value = pattern(i + 1);
        std::memcpy(gs::memory() + i * 4, &value, 4);
    }
    // Label source texels by their physical destination word. Repeated
    // destination addresses receive identical values, removing writer-order
    // ambiguity while retaining nonconstant spatial data and packed fields.
    for (unsigned y = 0; y < h; ++y) for (unsigned x = 0; x < w; ++x) {
        const auto sx = (ssax + ((dir & 1) ? w - 1 - x : x)) & 2047;
        const auto sy = (ssay + ((dir & 2) ? h - 1 - y : y)) & 2047;
        const auto to = gs::address32(dbp, bw, x, y) / 4;
        gs::write_pixel(psm, sbp, bw, sx, sy, pattern(to + 1));
    }
    for (unsigned y = 0; y < h; ++y) for (unsigned x = 0; x < w; ++x) {
        const auto sx = (ssax + ((dir & 1) ? w - 1 - x : x)) & 2047;
        const auto sy = (ssay + ((dir & 2) ? h - 1 - y : y)) & 2047;
        const auto to = gs::address32(dbp, bw, x, y) / 4;
        if (gs::read_pixel(psm, sbp, bw, sx, sy) != (pattern(to + 1) & mask))
            throw std::runtime_error("source fixture overwrote an earlier observation");
    }
    std::vector<std::uint32_t> initial(std::size_t(words) * phases);
    for (unsigned i = 0; i < words; ++i) {
        std::uint32_t value;
        std::memcpy(&value, gs::memory() + i * 4, 4);
        for (unsigned k = 0; k < phases; ++k)
            initial[std::size_t(i) * phases + k] = value ^ (((k * 7 + 3) & 15u) * 0x11111111u);
    }
    gpu::write_state(initial, scale, {});
    const auto guard = history(bw);
    gs::State state{};
    state.bitbltbuf = sbp | (std::uint64_t(bw) << 16) | (std::uint64_t(psm) << 24) |
                      (std::uint64_t(dbp) << 32) | (std::uint64_t(bw) << 48);
    state.trxpos = ssax | (std::uint64_t(ssay) << 16) | (std::uint64_t(dir) << 59);
    state.trxreg = w | (std::uint64_t(h) << 32);
    gpu::local_copy(state);
    gpu::wait_idle();
    unchanged_history(guard);
    std::vector<std::uint32_t> actual, clut;
    unsigned effective = 0;
    gpu::read_state(actual, effective, clut);
    if (effective != scale || actual.size() != initial.size()) throw std::runtime_error("raw copy scale/size differs");
    for (unsigned i = 0; i < words; ++i) for (unsigned k = 0; k < phases; ++k) {
        const auto expected = (pattern(i + 1) ^ (((k * 7 + 3) & 15u) * 0x11111111u)) & mask;
        if (actual[std::size_t(i) * phases + k] != expected) {
            std::fprintf(stderr, "psm=%u dir=%u word=%u phase=%u got=%08X expected=%08X\n", psm, dir, i, k, actual[std::size_t(i) * phases + k], expected);
            throw std::runtime_error("raw source normalization differs from CPU fields");
        }
    }
}
} // namespace

int main(int argc, char **argv) {
    if (argc > 2 || (argc == 2 && std::strcmp(argv[1], "--capacity") && std::strcmp(argv[1], "--formats"))) return 2;
    try {
        gs::init();
        if (!gpu::init(gpu::Mode::primary)) throw std::runtime_error("GPU initialization failed");
        const unsigned scale = gpu::g_scale;
        unsigned capacity_cases = 0, format_cases = 0;
        if (argc == 1 || !std::strcmp(argv[1], "--capacity")) {
            for (const auto size : {std::array{1024u, 1024u}, std::array{1024u, 1025u}, std::array{2048u, 1025u}, std::array{4095u, 4095u}}) {
                capacity(size[0], size[1], scale); ++capacity_cases;
            }
            capacity(1024, 1025, scale, 32, 2040, 2040, 0x3F80, 3);
            ++capacity_cases;
        }
        if (argc == 1 || !std::strcmp(argv[1], "--formats")) {
            for (unsigned i = 0; i < formats.size(); ++i) {
                raw_format(formats[i], i % 4, scale); ++format_cases;
            }
        }
        std::printf("[gs-local-copy] passed: %u capacity cases, %u raw formats, layout/direction checks, display history and whole VRAM, all %u phases, scale %u\n", capacity_cases, format_cases, scale * scale, scale);
        return 0;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "[gs-local-copy] FAIL: %s\n", e.what());
        return 1;
    }
}
