// Original synthetic copy-order controls; no game data.
#include <webgpu/webgpu.h>
namespace copy_driver {
bool reject_buffer = false;
unsigned reject_group_call = 0;
WGPUBuffer create_buffer(WGPUDevice device, const WGPUBufferDescriptor *descriptor) {
    if (!reject_buffer) return wgpuDeviceCreateBuffer(device, descriptor);
    auto invalid = *descriptor;
    invalid.usage = 0;
    return wgpuDeviceCreateBuffer(device, &invalid);
}
WGPUBindGroup create_group(WGPUDevice device, const WGPUBindGroupDescriptor *descriptor) {
    if (!reject_group_call || --reject_group_call != 0) return wgpuDeviceCreateBindGroup(device, descriptor);
    auto invalid = *descriptor;
    invalid.entryCount = 0;
    return wgpuDeviceCreateBindGroup(device, &invalid);
}
}
#ifndef PS2_COPY_GPU_SOURCE
#define PS2_COPY_GPU_SOURCE "gs/gpu/gpu.cpp"
#endif
#define wgpuDeviceCreateBuffer copy_driver::create_buffer
#define wgpuDeviceCreateBindGroup copy_driver::create_group
#include PS2_COPY_GPU_SOURCE
#undef wgpuDeviceCreateBuffer
#undef wgpuDeviceCreateBindGroup
#include <stdexcept>

namespace gs = ps2::gs;
namespace gpu = gs::gpu;
constexpr unsigned words = gs::kMemorySize / 4;
constexpr std::array<unsigned, 13> formats{0, 1, 2, 10, 19, 20, 27, 36, 44, 48, 49, 50, 58};
unsigned copies = 0;
struct Field { unsigned lanes, bits, shift, pw, ph; };
Field field(unsigned psm) {
    switch (psm) {
    case 1: case 49: return {1, 24, 0, 64, 32};
    case 2: case 10: case 50: case 58: return {2, 16, 0, 64, 64};
    case 19: return {4, 8, 0, 128, 64};
    case 20: return {8, 4, 0, 128, 128};
    case 27: return {1, 8, 24, 64, 32};
    case 36: return {1, 4, 24, 64, 32};
    case 44: return {1, 4, 28, 64, 32};
    default: return {1, 32, 0, 64, 32};
    }
}
struct Copy {
    unsigned psm, dir, w, h, sbw, dbw;
    unsigned sbp = 0, dbp = 0x1000, sx = 0, sy = 0, dx = 0, dy = 0;
    bool constant = false, grow_bindings = false;
};
Copy standard(unsigned psm, unsigned dir) {
    auto f = field(psm);
    return {psm, dir, f.pw * 2, f.ph * 3, f.pw / 32, f.pw / 64};
}
gs::State state(const Copy &c) {
    gs::State s{};
    s.bitbltbuf = c.sbp | (std::uint64_t(c.sbw) << 16) | (std::uint64_t(c.dbp) << 32) |
                  (std::uint64_t(c.dbw) << 48) | (std::uint64_t(c.psm) << 56);
    s.trxreg = c.w | (std::uint64_t(c.h) << 32);
    s.trxpos = c.sx | (std::uint64_t(c.sy) << 16) | (std::uint64_t(c.dx) << 32) |
               (std::uint64_t(c.dy) << 48) | (std::uint64_t(c.dir) << 59);
    return s;
}
std::uint32_t pattern(std::uint32_t v) {
    v = (v ^ (v >> 16)) * 0x7FEB352Du;
    v = (v ^ (v >> 15)) * 0x846CA68Bu;
    return v ^ (v >> 16);
}
std::vector<std::uint32_t> initial(unsigned scale, bool constant = false) {
    std::vector<std::uint32_t> data(std::size_t(words) * scale * scale);
    for (std::size_t i = 0; i < data.size(); ++i) data[i] = constant ? 0x77777777u : pattern(static_cast<std::uint32_t>(i + 1));
    return data;
}
std::vector<std::uint32_t> cpu_copy(const std::vector<std::uint32_t> &before, const Copy &c, unsigned scale) {
    const unsigned n = scale * scale;
    auto expected = before;
    for (unsigned k = 0; k < n; ++k) {
        for (unsigned i = 0; i < words; ++i)
            std::memcpy(gs::memory() + i * 4, &before[std::size_t(i) * n + k], 4);
        for (unsigned y = 0; y < c.h; ++y) for (unsigned x = 0; x < c.w; ++x) {
            const auto sx = (c.sx + ((c.dir & 1) ? c.w - 1 - x : x)) & 2047;
            const auto sy = (c.sy + ((c.dir & 2) ? c.h - 1 - y : y)) & 2047;
            const auto value = before[std::size_t(gs::address32(c.sbp, c.sbw, sx, sy) / 4) * n + k];
            gs::write_pixel(c.psm, c.dbp, c.dbw, (c.dx + x) & 2047, (c.dy + y) & 2047, value);
        }
        for (unsigned i = 0; i < words; ++i)
            std::memcpy(&expected[std::size_t(i) * n + k], gs::memory() + i * 4, 4);
    }
    return expected;
}
std::vector<std::uint32_t> cpu_winners(const Copy &c) {
    const auto f = field(c.psm);
    const auto mask = static_cast<std::uint32_t>((1ull << f.bits) - 1);
    std::vector<std::uint32_t> expected(std::size_t(words) * f.lanes);
    // Encode destination indices using CPU pixel writes in chunks that fit
    // even four-bit fields. No GPU swizzle or key function is reused.
    for (unsigned shift = 0; shift < 24; shift += f.bits) {
        std::memset(gs::memory(), 0, gs::kMemorySize);
        for (unsigned y = 0; y < c.h; ++y) for (unsigned x = 0; x < c.w; ++x)
            gs::write_pixel(c.psm, c.dbp, c.dbw, (c.dx + x) & 2047, (c.dy + y) & 2047, (y * c.w + x + 1) >> shift);
        for (unsigned word = 0; word < words; ++word) {
            std::uint32_t value;
            std::memcpy(&value, gs::memory() + word * 4, 4);
            for (unsigned lane = 0; lane < f.lanes; ++lane)
                expected[std::size_t(word) * f.lanes + lane] |= ((value >> (f.shift + lane * f.bits)) & mask) << shift;
        }
    }
    return expected;
}
std::vector<std::uint32_t> read_winners(std::size_t cells) {
    std::vector<std::uint32_t> actual(cells);
    for (std::size_t offset = 0; offset < actual.size();) {
        const auto count = std::min<std::size_t>(actual.size() - offset, gpu::g_copy_words);
        gpu::read_back(gpu::g_copy_winners, count * 4, actual.data() + offset, offset * 4);
        offset += count;
    }
    return actual;
}
void check_winners(const Copy &c) {
    if (gpu::copy_injective(c.dbw, c.psm, c.dx, c.dy, c.w, c.h)) return;
    auto expected = cpu_winners(c);
    auto actual = read_winners(expected.size());
    if (actual != expected) {
        const auto i = static_cast<std::size_t>(std::mismatch(actual.begin(), actual.end(), expected.begin()).first - actual.begin());
        std::fprintf(stderr, "winner cell=%zu got=%u expected=%u\n", i, actual[i], expected[i]);
        throw std::runtime_error("destination winner differs from CPU row-major index");
    }
}
std::vector<std::uint32_t> history(unsigned scale) {
    gpu::DisplaySource display{};
    display.width = display.height = 64;
    display.pmode = 1;
    display.circuits[0].fbw = 1;
    display.circuits[0].width = display.circuits[0].height = 64;
    const auto params = gpu::display_params(display, gpu::g_copy_words);
    gpu::g_commands.push_back({gpu::kDisplay, 8 * scale, 8 * scale, params});
    gpu::wait_idle();
    std::vector<std::uint32_t> guard(4096);
    gpu::read_back(gpu::g_scratch, guard.size() * 4, guard.data(), std::uint64_t(gpu::g_copy_words) * 4);
    if (std::any_of(guard.begin(), guard.end(), [](auto v) { return v == 0; })) throw std::runtime_error("history guard incomplete");
    return guard;
}
void check(const std::vector<std::uint32_t> &expected, const std::vector<std::uint32_t> &guard, unsigned scale) {
    std::vector<std::uint32_t> actual, clut;
    unsigned effective = 0;
    gpu::read_state(actual, effective, clut);
    if (effective != scale || actual.size() != expected.size()) throw std::runtime_error("scale or size differs");
    if (actual != expected) throw std::runtime_error("whole VRAM differs from CPU row-major copy");
    std::vector<std::uint32_t> after(guard.size());
    gpu::read_back(gpu::g_scratch, after.size() * 4, after.data(), std::uint64_t(gpu::g_copy_words) * 4);
    if (after != guard) throw std::runtime_error("copy changed display history guard");
}
void grow_bindings() {
    const auto records = gpu::g_params_size / gpu::kParamStride + 3;
    for (std::uint64_t i = 0; i < records; ++i) gpu::push_params({0});
    const auto count = static_cast<std::size_t>(gpu::g_data_size / 4 + 4);
    std::fill_n(gpu::g_arena.grow(count), count, 0u);
}
void exercise(const Copy &c, unsigned scale) {
    const auto before = initial(scale, c.constant);
    const auto expected = cpu_copy(before, c, scale);
    gpu::write_state(before, scale, {});
    const auto guard = history(scale);
    if (c.grow_bindings) grow_bindings();
    gpu::local_copy(state(c));
    gpu::wait_idle();
    check(expected, guard, scale);
    if (c.constant) std::puts("[copy-order] equal-data VRAM matches before winner check");
    check_winners(c);
    ++copies;
    std::printf("[copy-order] psm=%u dir=%u size=%ux%u equal_data=%u passed\n", c.psm, c.dir, c.w, c.h, c.constant);
}
void allocation_controls(unsigned scale) {
    const auto buffer = gpu::g_copy_winners;
    const auto group = gpu::g_copy_group;
    const auto bytes = gpu::g_copy_winners_bytes;
    const auto limit = gpu::g_storage_buffer_limit;
    if (bytes != 4ull * words) throw std::runtime_error("allocation control requires one-lane buffer");
    std::vector<std::uint32_t> before(words), after(words), data, clut, next, next_clut;
    unsigned effective = 0, next_scale = 0;
    gpu::read_back(buffer, bytes, before.data());
    gpu::read_state(data, effective, clut);
    bool rejected = false;
    gpu::g_storage_buffer_limit = bytes;
    try { gpu::reserve_copy_winners(words * 2); }
    catch (const std::runtime_error &e) { rejected = std::string(e.what()).find("adapter limits") != std::string::npos; }
    gpu::g_storage_buffer_limit = limit;
    if (!rejected) throw std::runtime_error("over-limit copy allocation was not refused");
    rejected = false;
    copy_driver::reject_buffer = true;
    try { gpu::reserve_copy_winners(words * 2); }
    catch (const std::runtime_error &e) { rejected = std::string(e.what()).find("creation failed") != std::string::npos; }
    copy_driver::reject_buffer = false;
    if (!rejected) throw std::runtime_error("invalid buffer creation was not refused");
    if (gpu::g_copy_winners != buffer || gpu::g_copy_group != group || gpu::g_copy_winners_bytes != bytes)
        throw std::runtime_error("failed allocation replaced live winner storage");
    gpu::read_back(buffer, bytes, after.data());
    gpu::read_state(next, next_scale, next_clut);
    if (before != after || data != next || clut != next_clut || effective != scale || next_scale != scale)
        throw std::runtime_error("failed allocation changed live data");
    for (unsigned fail_call : {1u, 2u}) {
        const auto old = gpu::g_group, old_copy = gpu::g_copy_group;
        copy_driver::reject_group_call = fail_call;
        rejected = false;
        try { gpu::rebuild_group(); }
        catch (const std::runtime_error &e) { rejected = std::string(e.what()).find("bind group creation failed") != std::string::npos; }
        if (!rejected || !gpu::g_groups_dirty || gpu::g_group != old || gpu::g_copy_group != old_copy)
            throw std::runtime_error("failed group replacement was not transactional");
        rejected = false;
        try { gpu::command_group(gpu::kCopyWrite); }
        catch (const std::runtime_error &) { rejected = true; }
        if (!rejected) throw std::runtime_error("copy accepted stale bind groups");
        gpu::rebuild_group();
        if (gpu::g_groups_dirty || !gpu::g_copy_group) throw std::runtime_error("bind group retry failed");
    }
    const auto valid_copy = gpu::g_copy_group;
    gpu::g_copy_group = nullptr;
    rejected = false;
    try { gpu::command_group(gpu::kCopyWrite); }
    catch (const std::runtime_error &) { rejected = true; }
    gpu::g_copy_group = valid_copy;
    if (!rejected) throw std::runtime_error("ordered copy fell back to decoded binding");
    gpu::read_back(buffer, bytes, after.data());
    gpu::read_state(next, next_scale, next_clut);
    if (before != after || data != next || clut != next_clut || next_scale != scale)
        throw std::runtime_error("group failure/retry changed live data");
    std::puts("[copy-order] resource controls passed: limit, buffer, groups, retry, live data preserved");
}
void queued(unsigned scale) {
    auto a = standard(0, 3);
    Copy b{20, 1, 1024, 1025, 24, 2}; b.dbp = 0x2000;
    auto c = standard(20, 2); c.sbp = 0x1000; c.dbp = 0x2000; c.sbw = 8;
    auto before = initial(scale);
    auto expected = cpu_copy(before, a, scale);
    expected = cpu_copy(expected, b, scale);
    expected = cpu_copy(expected, c, scale);
    gpu::write_state(before, scale, {});
    const auto guard = history(scale);
    grow_bindings();
    for (const auto &op : {a, b, c}) gpu::local_copy(state(op));
    gpu::wait_idle();
    check(expected, guard, scale);
    check_winners(c);
    copies += 3;
    std::puts("[copy-order] queued chain passed: frozen sources, winner growth/reset, params/data growth");
}
void decode_after_copy(unsigned scale) {
    const auto winners = read_winners(gpu::g_copy_winners_bytes / 4);
    std::vector<std::uint32_t> expected, clut;
    unsigned effective = 0;
    gpu::read_state(expected, effective, clut);
    const auto guard = history(scale);
    grow_bindings();
    std::vector<std::uint32_t> pixels(64 * 32);
    for (unsigned i = 0; i < pixels.size(); ++i) pixels[i] = pattern(i + 5);
    gs::State upload{};
    upload.bitbltbuf = 1ull << 48;
    upload.trxreg = 64ull | (32ull << 32);
    gpu::image_begin(upload);
    gpu::image_data(reinterpret_cast<const std::uint8_t *>(pixels.data()), pixels.size() * 4);
    gpu::wait_idle(); // Commit forced growth before collecting the 96-point decode batch.
    const auto decode_before = gpu::g_dispatches[gpu::kDecode];
    for (unsigned y = 0; y < 32; ++y) for (unsigned x = 0; x < 64; ++x) {
        const auto at = gs::address32(0, 1, x, y) / 4;
        for (unsigned k = 0; k < scale * scale; ++k) expected[std::size_t(at) * scale * scale + k] = pixels[y * 64 + x];
    }
    constexpr unsigned frame_bp = 0x3000;
    gs::State draw{};
    draw.prmodecont = draw.colclamp = 1;
    draw.prim = (1u << 4) | (1u << 8);
    auto &ctx = draw.ctx[0];
    ctx.frame = (frame_bp / 32) | (1ull << 16);
    ctx.zbuf = 32ull | (1ull << 32);
    ctx.scissor = (63ull << 16) | (63ull << 48);
    ctx.test = (1u << 16) | (1u << 17);
    ctx.tex0 = (1ull << 14) | (6ull << 26) | (5ull << 30) | (1ull << 34) | (1ull << 35);
    ++gs::g_setup_generation;
    for (unsigned i = 0; i < 96; ++i) {
        const unsigned x = i % 64, y = i / 64;
        gs::Vertex v{};
        v.x = x * 16; v.y = y * 16; v.z = 100;
        v.r = v.g = v.b = v.a = 128; v.q = 1; v.u = x * 16; v.v = y * 16;
        gpu::draw(draw, &v, 1);
        const auto at = gs::address32(frame_bp, 1, x, y) / 4;
        for (unsigned k = 0; k < scale * scale; ++k) expected[std::size_t(at) * scale * scale + k] = pixels[y * 64 + x];
    }
    gpu::wait_idle();
    check(expected, guard, scale);
    if (!gpu::g_profile_out && gpu::g_dispatches[gpu::kDecode] != decode_before + 1)
        throw std::runtime_error("positive native decode did not run");
    // Observe decoded colors through real textured draws; the private decode
    // buffer intentionally has no COPY_SRC usage in the runtime.
    if (winners != read_winners(winners.size())) throw std::runtime_error("copy/decode slot7 separation failed");
    std::puts("[copy-order] slot7 passed: ordered copy then upload/decode/textured raster after buffer growth");
}

void proof() {
    unsigned accepted = 0, conservative = 0;
    for (unsigned psm : formats) {
        const auto f = field(psm);
        for (unsigned i = 0; i < 96; ++i) {
            const unsigned bw = std::array{0u, 1u, 2u, 3u, 8u, 16u, 32u, 63u}[i % 8];
            const unsigned x = std::array{0u, 1u, f.pw - 1, 2040u}[(i / 8) % 4];
            const unsigned y = std::array{0u, f.ph - 1, 2040u}[(i / 32) % 3];
            const unsigned w = std::array{1u, f.pw, f.pw + 1, f.pw * 2 + 1, 2048u}[(i * 7 + 1) % 5];
            const unsigned h = std::array{1u, f.ph, f.ph + 1, f.ph * 3 + 1, 2048u}[(i * 11 + 2) % 5];
            const unsigned bp = std::array{0u, 1u, 31u, 0x3FFFu}[(i / 3) % 4];
            if (!gpu::copy_injective(bw, psm, x, y, w, h)) { ++conservative; continue; }
            std::memset(gs::memory(), 0, gs::kMemorySize);
            for (unsigned yy = 0; yy < h; ++yy) for (unsigned xx = 0; xx < w; ++xx) {
                if (gs::read_pixel(psm, bp, bw, x + xx, y + yy) != 0)
                    throw std::runtime_error("injectivity proof accepted a CPU-observed collision");
                gs::write_pixel(psm, bp, bw, x + xx, y + yy, 0xFFFFFFFFu);
            }
            ++accepted;
        }
    }
    if (!accepted || !conservative) throw std::runtime_error("proof controls did not cover both paths");
    std::printf("[copy-order-proof] passed: %u accepted CPU-observed injective rectangles, %u conservative refusals\n", accepted, conservative);
}
int main(int argc, char **argv) {
    try {
        gs::init();
        if (argc == 2 && !std::strcmp(argv[1], "--proof")) { proof(); return 0; }
        const bool equal_only = argc == 2 && !std::strcmp(argv[1], "--equal");
        if (argc != 1 && !equal_only) return 2;
        if (!gpu::init(gpu::Mode::primary)) throw std::runtime_error("GPU required");
        WGPUAdapterInfo info = WGPU_ADAPTER_INFO_INIT;
        if (wgpuAdapterGetInfo(gpu::g_adapter, &info) != WGPUStatus_Success) throw std::runtime_error("adapter info unavailable");
        std::printf("[copy-order] backend=%s\n", info.backendType == WGPUBackendType_Metal ? "Metal" : "other");
        wgpuAdapterInfoFreeMembers(info);
        const unsigned scale = gpu::g_scale;
        if (equal_only) {
            auto equal = standard(20, 0); equal.constant = true;
            exercise(equal, scale);
            std::puts("[copy-order-equal] passed: identical values, CPU winner indices checked");
            return 0;
        }
        auto fast = standard(0, 0); fast.w = 64; fast.h = 32; fast.dbw = 1;
        exercise(fast, scale);
        if (gpu::g_copy_winners) throw std::runtime_error("injective copy allocated winner storage");
        exercise(standard(0, 0), scale);
        allocation_controls(scale);
        queued(scale);
        for (unsigned i = 1; i < formats.size(); ++i) exercise(standard(formats[i], i % 4), scale);
        auto wrap = standard(0, 3); wrap.sx = wrap.sy = wrap.dx = wrap.dy = 2040; wrap.dbp = 0x3FFF;
        exercise(wrap, scale);
        auto unaligned = standard(10, 1); ++unaligned.w; ++unaligned.h; unaligned.sbw = 3; unaligned.dbp = 1; unaligned.dx = 31; unaligned.dy = 63;
        exercise(unaligned, scale);
        auto odd = standard(20, 2); ++odd.w; ++odd.h; odd.dbw = 1; odd.sbw = 8;
        exercise(odd, scale);
        auto high = standard(44, 3); ++high.w; ++high.h; high.dbw = 0; high.dbp = 0x3FFF; high.dx = 2047;
        exercise(high, scale);
        Copy large{0, 1, 1024, 1025, 24, 16}; large.dbp = 0x201;
        exercise(large, scale);
        auto equal = standard(20, 0); equal.constant = true; equal.grow_bindings = true;
        exercise(equal, scale);
        decode_after_copy(scale);
        std::printf("[copy-order] cases=%u failed=0 scale=%u phases=%u; CPU winner indices and history checked\n", copies, scale, scale * scale);
        return 0;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "[copy-order] error: %s\n", e.what());
        return 2;
    }
}
