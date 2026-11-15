// Original synthetic host-to-local ordering controls; no game data.
#ifndef PS2_COPY_GPU_SOURCE
#define PS2_COPY_GPU_SOURCE "gs/gpu/gpu.cpp"
#endif
#include PS2_COPY_GPU_SOURCE
#include <stdexcept>
#include <variant>

namespace gs = ps2::gs;
namespace gpu = gs::gpu;
constexpr unsigned words = gs::kMemorySize / 4;
constexpr std::array<unsigned, 13> formats{0, 1, 2, 10, 19, 20, 27, 36, 44, 48, 49, 50, 58};
struct Upload {
    unsigned psm = 0, bp = 0x1000, bw = 1, x = 0, y = 0, w = 64, h = 32;
    unsigned chunk = 0, salt = 0x12345;
};
struct Draw {
    unsigned bp = 0, bw = 1, w = 64, h = 32, color = 0x80402010;
    bool texture = false, depth = false;
    unsigned tbp = 0x3FFF, zbp = 0x3FE0;
};
using Step = std::variant<Upload, Draw>;
unsigned cases = 0, failed = 0;
unsigned cached_records = 0;

std::uint32_t pattern(std::uint32_t v) {
    v = (v ^ (v >> 16)) * 0x7FEB352Du;
    v = (v ^ (v >> 15)) * 0x846CA68Bu;
    return v ^ (v >> 16);
}
std::uint32_t value(const Upload &u, unsigned i) {
    return pattern(i + u.salt) & static_cast<unsigned>((1ull << gpu::bits_per_pixel(u.psm)) - 1);
}
std::vector<std::uint8_t> pack(const Upload &u) {
    const auto bpp = gpu::bits_per_pixel(u.psm);
    std::vector<std::uint8_t> bytes((std::size_t(u.w) * u.h * bpp + 7) / 8);
    for (unsigned i = 0; i < u.w * u.h; ++i) for (unsigned bit = 0; bit < bpp; ++bit) {
        if (((value(u, i) >> bit) & 1u) == 0) continue;
        const auto p = std::size_t(i) * bpp + bit;
        bytes[p / 8] |= std::uint8_t(1u << (p % 8));
    }
    return bytes;
}
void cpu_upload(const Upload &u) {
    for (unsigned i = 0; i < u.w * u.h; ++i)
        gs::write_pixel(u.psm, u.bp, u.bw, (u.x + i % u.w) & 2047, (u.y + i / u.w) & 2047, value(u, i));
}
void cpu_draw(const Draw &d) {
    for (unsigned y = 0; y < d.h; ++y) for (unsigned x = 0; x < d.w; ++x) {
        if (d.depth) gs::write_pixel(0x30, d.zbp, d.bw, x, y, 100);
        else gs::write_pixel(0, d.bp, d.bw, x, y, d.texture ? gs::read_pixel(0, d.tbp, 1, x & 63, y & 31) : d.color);
    }
}
void send(const Upload &u) {
    const auto bytes = pack(u);
    gs::State s{};
    s.bitbltbuf = (std::uint64_t(u.bp) << 32) | (std::uint64_t(u.bw) << 48) | (std::uint64_t(u.psm) << 56);
    s.trxreg = u.w | (std::uint64_t(u.h) << 32);
    s.trxpos = (std::uint64_t(u.x) << 32) | (std::uint64_t(u.y) << 48);
    gpu::image_begin(s);
    const auto chunk = u.chunk ? std::size_t(u.chunk) : bytes.size();
    for (std::size_t off = 0; off < bytes.size(); off += chunk)
        gpu::image_data(bytes.data() + off, std::min(chunk, bytes.size() - off));
}
void send(const Draw &d) {
    gs::State s{};
    s.prmodecont = s.colclamp = 1;
    s.prim = 6 | (d.texture ? (1u << 4) | (1u << 8) : 0);
    s.ctx[0].frame = d.bp / 32 | (std::uint64_t(d.bw) << 16) | (d.depth ? 0xFFFFFFFFull << 32 : 0);
    s.ctx[0].zbuf = d.zbp / 32 | (d.depth ? 0 : 1ull << 32);
    s.ctx[0].scissor = (2047ull << 16) | (2047ull << 48);
    s.ctx[0].test = (1u << 16) | (1u << 17);
    s.ctx[0].tex0 = d.tbp | (1ull << 14) | (6ull << 26) | (5ull << 30) | (1ull << 34) | (1ull << 35);
    s.ctx[0].clamp = 0;
    auto vertex = [&](unsigned x, unsigned y) {
        gs::Vertex v{};
        v.x = x * 16; v.y = y * 16; v.z = 100; v.q = 1;
        v.r = d.color & 255; v.g = (d.color >> 8) & 255; v.b = (d.color >> 16) & 255; v.a = d.color >> 24;
        v.u = x * 16; v.v = y * 16;
        return v;
    };
    const std::array vertices{vertex(0, 0), vertex(d.w, d.h)};
    ++gs::g_setup_generation;
    gpu::draw(s, vertices.data(), 2);
}
void exercise(const char *name, const std::vector<Step> &steps, unsigned scale, bool grow = false) {
    const unsigned n = scale * scale;
    std::vector<std::uint32_t> before(std::size_t(words) * n);
    for (std::size_t i = 0; i < before.size(); ++i) before[i] = pattern(static_cast<unsigned>(i + 1));
    auto expected = before;
    for (unsigned k = 0; k < n; ++k) {
        for (unsigned i = 0; i < words; ++i) std::memcpy(gs::memory() + i * 4, &before[std::size_t(i) * n + k], 4);
        for (const auto &step : steps) {
            if (const auto *u = std::get_if<Upload>(&step)) cpu_upload(*u);
            else cpu_draw(std::get<Draw>(step));
        }
        for (unsigned i = 0; i < words; ++i) std::memcpy(&expected[std::size_t(i) * n + k], gs::memory() + i * 4, 4);
    }
    gpu::write_state(before, scale, {});
    for (const auto &step : steps) std::visit([](const auto &s) { send(s); }, step);
    for (const auto &op : gpu::g_pre) if (!op.clut && (op.rec[10] & 0x80000000u)) ++cached_records;
    if (grow) {
        gpu::emit_pre();
        const auto records = gpu::g_params_size / gpu::kParamStride + 3;
        for (std::uint64_t i = 0; i < records; ++i) gpu::push_params({0});
        const auto count = static_cast<std::size_t>(gpu::g_data_size / 4 + 4);
        std::fill_n(gpu::g_arena.grow(count), count, 0u);
    }
    std::vector<std::uint32_t> actual, clut;
    unsigned effective = 0;
    gpu::read_state(actual, effective, clut);
    if (effective != scale || actual.size() != expected.size()) throw std::runtime_error("scale/size differs");
    std::size_t bad = 0, first = 0;
    for (std::size_t i = 0; i < actual.size(); ++i) if (actual[i] != expected[i]) { if (!bad) first = i; ++bad; }
    std::printf("[upload-order] case=%s bad_words=%zu", name, bad);
    if (bad) std::printf(" first_word=%zu phase=%zu got=%08X expected=%08X", first / n, first % n, actual[first], expected[first]);
    std::puts("");
    ++cases; failed += bad != 0;
}

gpu::PreOp pre(const Upload &u, unsigned done, unsigned count, unsigned image) {
    gpu::PreOp p;
    const unsigned first = done / u.w, last = (done + count - 1) / u.w;
    const unsigned record[]{u.bp, u.bw, u.psm, u.x, u.y, u.w, done, count, 0, 0, gpu::bits_per_pixel(u.psm)};
    std::memcpy(p.rec, record, sizeof record);
    p.x0 = u.x; p.x1 = u.x + u.w - 1; p.y0 = u.y + first; p.y1 = u.y + last; p.image = image;
    p.range = gpu::region(u.bp, u.bw, u.psm, p.x0, p.y0, p.x1, p.y1);
    return p;
}
std::vector<std::uint32_t> physical_mask(const gpu::PreOp &p) {
    std::memset(gs::memory(), 0, gs::kMemorySize);
    for (unsigned i = 0; i < p.rec[7]; ++i) {
        const auto at = p.rec[6] + i;
        gs::write_pixel(p.rec[2], p.rec[0], p.rec[1], (p.rec[3] + at % p.rec[5]) & 2047,
                       (p.rec[4] + at / p.rec[5]) & 2047, 0xFFFFFFFFu);
    }
    std::vector<std::uint32_t> mask(words);
    std::memcpy(mask.data(), gs::memory(), gs::kMemorySize);
    return mask;
}
void proof() {
    unsigned checked = 0, coalesced = 0, refused = 0, shared = 0;
    auto pair = [&](const gpu::PreOp &a, const gpu::PreOp &b) {
        const bool separate = gpu::uploads_overlap(a, b);
        const auto am = physical_mask(a), bm = physical_mask(b);
        bool alias = false;
        for (unsigned i = 0; i < words; ++i) alias = alias || (am[i] & bm[i]) != 0;
        ++checked; coalesced += !separate; refused += separate; shared += alias;
        if (!separate && alias) throw std::runtime_error("planner coalesces uploads with physically shared fields");
    };
    for (auto psm : formats) {
        unsigned pw, ph; gpu::page_size(psm, pw, ph);
        Upload a{psm, 0, pw / 64, 0, 0, pw, ph};
        auto b = a; b.y = ph;
        pair(pre(a, 0, pw * ph, 1), pre(b, 0, pw * ph, 2));
        a.h = 1; pair(pre(a, 0, 11, 3), pre(a, 11, 13, 3));
        b = a; b.bp = 0x1000; pair(pre(a, 0, pw, 4), pre(b, 0, pw, 5));
        a = {psm, 0, pw / 64, pw, 0, pw, ph}; b = a; b.x = 0; b.y = ph;
        pair(pre(a, 0, pw * ph, 6), pre(b, 0, pw * ph, 7));
        a = {psm, 0x3FFF, pw / 64, 0, 0, pw, ph}; b = a; b.bp = 0;
        pair(pre(a, 0, pw * ph, 8), pre(b, 0, pw * ph, 9));
        a = {psm, 0, pw / 64, 2040, 0, 32, ph}; b = a; b.x = 0;
        pair(pre(a, 0, 32 * ph, 10), pre(b, 0, 32 * ph, 11));
        a = {psm, 0, pw / 64, 0, 2040, pw, 32}; b = a; b.y = 0;
        pair(pre(a, 0, pw * 32, 12), pre(b, 0, pw * 32, 13));
    }
    Upload a{0, 0, 16, 0, 0, 64, 1056};
    pair(pre(a, 0, 2048, 17), pre(a, 65536, 2048, 17));
    if (coalesced < 26 || refused < 26 || shared < 26) throw std::runtime_error("proof lacks positive/negative controls");
    std::printf("[upload-order-proof] passed: pairs=%u coalesced=%u refused=%u physically_shared=%u\n", checked, coalesced, refused, shared);
}
int main(int argc, char **argv) {
    try {
        gs::init();
        if (argc == 2 && std::string(argv[1]) == "--proof") { proof(); return 0; }
        if (!gpu::init(gpu::Mode::primary)) throw std::runtime_error("GPU required");
        WGPUAdapterInfo info = WGPU_ADAPTER_INFO_INIT;
        if (wgpuAdapterGetInfo(gpu::g_adapter, &info) != WGPUStatus_Success) throw std::runtime_error("adapter info unavailable");
        std::printf("[upload-order] backend=%s\n", info.backendType == WGPUBackendType_Metal ? "Metal" : "other");
        wgpuAdapterInfoFreeMembers(info);
        const auto scale = gpu::g_scale;
        exercise("fast-no-election", {Upload{0, 0x1000, 1, 0, 0, 16, 8}}, scale);
        if (gpu::g_copy_winners) throw std::runtime_error("injective upload allocated election storage");
        for (auto psm : formats) {
            unsigned pw, ph; gpu::page_size(psm, pw, ph);
            for (auto chunk : {0u, 1024u}) {
                char name[80]; std::snprintf(name, sizeof name, "psm%u-chunk%u", psm, chunk);
                exercise(name, {Upload{psm, 0x1000, pw / 64, 0, 0, pw * 2, ph * 3, chunk}}, scale);
            }
            char name[80]; std::snprintf(name, sizeof name, "psm%u-partial17", psm);
            exercise(name, {Upload{psm, 0x123, pw / 64, 3, 5, 7, 3, 17}}, scale);
        }
        exercise("x-wrap", {Upload{0, 0x321, 2, 2040, 1, 32, 4, 17}}, scale);
        exercise("y-wrap", {Upload{10, 0x321, 2, 3, 2040, 17, 32, 127}}, scale);
        exercise("xy-wrap", {Upload{20, 0x321, 3, 2045, 2045, 17, 17, 19}}, scale);
        exercise("same-image-physical-period", {Upload{0, 0, 16, 0, 0, 64, 1056, 1024}}, scale);
        exercise("images-wrap-bp", {Upload{0, 0x3FFF, 1, 0, 0, 64, 32, 0, 10}, Upload{0, 0, 1, 0, 0, 64, 32, 0, 20}}, scale);
        exercise("images-alias-pitch", {Upload{0, 0, 1, 64, 0, 64, 32, 0, 10}, Upload{0, 0, 1, 0, 32, 64, 32, 0, 20}}, scale);
        exercise("draw-low-upload-wrap", {Draw{}, Upload{0, 0x3FFF, 1, 0, 0, 64, 32}}, scale);
        exercise("draw-wrap-upload-low", {Draw{0x3FE0, 1, 128, 32}, Upload{0, 0, 1, 0, 0, 64, 32}}, scale);
        exercise("depth-wrap-upload-low", {Draw{0x2000, 1, 128, 32, 0x80402010, false, true}, Upload{0, 0, 1, 0, 0, 64, 32}}, scale);
        exercise("texture-wrap-upload-low", {Draw{0x2000, 1, 64, 32, 0x80808080, true}, Upload{0, 0, 1, 0, 0, 64, 32}}, scale);
        exercise("upload-low-texture-wrap", {Upload{0, 0, 1, 0, 0, 64, 32}, Draw{0x2000, 1, 64, 32, 0x80808080, true}}, scale);
        exercise("ordered-growth", {Upload{20, 0x1000, 2, 0, 0, 256, 384, 1024}}, scale, true);
        // Two identical large payloads activate the existing content cache.
        const Upload cached{0, 0x1000, 1, 0, 0, 128, 96, 0, 0x9A000};
        exercise("cache-first", {cached}, scale);
        const auto prior_cached = cached_records;
        exercise("cache-repeat", {cached}, scale);
        if (cached_records <= prior_cached) throw std::runtime_error("cache control did not use cached upload bytes");
        std::puts("[upload-order] cached-source control passed");
        std::printf("[upload-order] cases=%u failed=%u scale=%u phases=%u\n", cases, failed, scale, scale * scale);
        return failed ? 1 : 0;
    } catch (const std::exception &e) { std::fprintf(stderr, "[upload-order] error: %s\n", e.what()); return 2; }
}
