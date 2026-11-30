// Original synthetic controls for the GS raster bin layout and its storage limit.
#include <webgpu/webgpu.h>
#include <string_view>

namespace test_driver {
bool reject_buffer = false;
WGPUBuffer create_buffer(WGPUDevice device, const WGPUBufferDescriptor *descriptor) {
    if (!reject_buffer) return wgpuDeviceCreateBuffer(device, descriptor);
    auto invalid = *descriptor;
    invalid.usage = 0;
    return wgpuDeviceCreateBuffer(device, &invalid);
}
} // namespace test_driver

#ifndef PS2_BIN_GPU_SOURCE
#define PS2_BIN_GPU_SOURCE "gs/gpu/gpu.cpp"
#endif
#define wgpuDeviceCreateBuffer test_driver::create_buffer
#include PS2_BIN_GPU_SOURCE
#undef wgpuDeviceCreateBuffer

namespace gs = ps2::gs;
namespace gpu = gs::gpu;

void check(bool value, const char *message) {
    if (!value) throw std::runtime_error(message);
}

template <class Function>
void expect_error(Function run, std::string_view message) {
    try {
        run();
    } catch (const std::runtime_error &e) {
        if (message == e.what()) return;
        throw;
    }
    throw std::runtime_error("operation accepted beyond its limit");
}

gs::State blend_state() {
    gs::State state{};
    state.prmodecont = state.colclamp = 1;
    state.prim = 6 | (1u << 6); // SPRITE, ABE.
    auto &ctx = state.ctx[0];
    ctx.frame = 1ull << 16;
    ctx.zbuf = 1ull << 32;
    ctx.scissor = (2047ull << 16) | (2047ull << 48);
    ctx.test = (1ull << 16) | (1ull << 17);
    ctx.alpha = (1ull << 2) | (2ull << 4) | (1ull << 6) | (64ull << 32);
    return state;
}

void sprite(const gs::State &state, unsigned left, unsigned right, unsigned bottom,
            unsigned color) {
    std::array<gs::Vertex, 2> vertices{};
    vertices[0].x = 16 * left;
    vertices[1].x = 16 * right;
    vertices[1].y = 16 * bottom;
    vertices[1].r = vertices[1].g = vertices[1].b = color;
    vertices[1].a = 128;
    gpu::draw(state, vertices.data(), 2);
}

void blend_sequence() {
    const auto state = blend_state();
    ++gs::g_setup_generation;
    sprite(state, 0, 32, 16, 64);
    sprite(state, 16, 32, 16, 160);
    sprite(state, 0, 16, 16, 224);
    sprite(state, 16, 32, 16, 32);
}

void begin_upload(unsigned bp, unsigned width, unsigned height) {
    gs::State state{};
    state.bitbltbuf = (std::uint64_t(bp) << 32) | (1ull << 48);
    state.trxreg = width | (std::uint64_t(height) << 32);
    gpu::image_begin(state);
}

void clear_cpu_commands() {
    gpu::g_arena.clear();
    gpu::g_commands.clear();
    gpu::g_param_records.clear();
}

void exact_cpu_layout() {
    constexpr std::size_t prior_words = 7;
    constexpr std::size_t words = prior_words + 4 * 28 + 40 + 2 + 6 + 3;
    gpu::g_storage_buffer_limit = 4 * (words - 1);
    std::fill_n(gpu::g_arena.grow(prior_words), prior_words, 0x12345678u);
    blend_sequence();
    const auto before_prims = gpu::g_batch.prims;
    const auto before_setups = gpu::g_batch.setups;
    expect_error(gpu::flush_batch, "GS raster bins exceed storage buffer limit");
    check(gpu::g_arena.size() == prior_words && gpu::g_commands.empty() &&
          gpu::g_param_records.empty() && gpu::g_batch.prims == before_prims &&
          gpu::g_batch.setups == before_setups && gpu::g_touched.empty(), "rejected bin changed pending state");
    check(std::all_of(gpu::g_tile_count.begin(), gpu::g_tile_count.end(), [](auto n) { return n == 0; }),
          "rejected bin left counters dirty");

    gpu::g_storage_buffer_limit = 4 * words;
    gpu::flush_batch();
    check(gpu::g_arena.size() == words && gpu::g_arena.capacity == words &&
          gpu::g_commands.size() == 1 && gpu::g_commands[0].pipeline == gpu::kRaster,
          "exact-size raster did not fit");
    check(std::all_of(gpu::g_arena.data(), gpu::g_arena.data() + prior_words,
                      [](auto word) { return word == 0x12345678u; }), "earlier arena data was modified");
    const auto &params = gpu::g_param_records[gpu::g_commands[0].param];
    check(params[1] == prior_words && params[2] == prior_words + 4 * 28 + 1 &&
          params[3] == 2 && params[0] + 6 == params[4] && params[4] + 3 == words,
          "raster metadata or packed-list offsets differ");
    // Tile 0 has primitives [0, 2], tile 1 has [0, 1, 3].
    const std::array<std::uint32_t, 9> wanted{0, 0, 1, 2, 0, 5, 0x00020000, 0x00010000, 3};
    check(std::equal(wanted.begin(), wanted.end(), gpu::g_arena.data() + params[0]),
          "packed indices, order, end sentinel or odd padding differ");
    expect_error([] { gpu::g_arena.grow(1); }, "GS data arena exceeds storage buffer limit");
    check(gpu::g_arena.size() == words, "rejected arena growth changed size");
    std::printf("[gs-bins] exact CPU layout: %zu words, 2 bins, 5 references, one-word refusal and retry\n", words);
    clear_cpu_commands();
}

void pre_command_retry() {
    constexpr unsigned palette = 0x1800;
    constexpr std::uint64_t tex0 = 0x1000 | (1ull << 14) | (19ull << 20) |
                                   (2ull << 26) | (2ull << 30) | (std::uint64_t(palette) << 37);
    const std::array<std::uint8_t,64> colors{};
    gpu::g_storage_buffer_limit = 4u << 20;
    gpu::load_clut(tex0, 0);
    const auto first_slot = gpu::g_clut_slot;
    auto state = blend_state();
    state.prim |= (1u << 4) | (1u << 8);
    state.ctx[0].tex0 = tex0;
    ++gs::g_setup_generation;
    sprite(state, 0, 2, 2, 128);
    begin_upload(palette, 4, 4);
    gpu::image_data(colors.data(), colors.size());
    gpu::load_clut(tex0, 0);
    const auto last_slot = gpu::g_clut_slot;
    check(gpu::g_pre.size() == 3 && gpu::g_pre[0].clut && !gpu::g_pre[1].clut &&
          gpu::g_pre[2].clut && !gpu::g_batch.prims.empty(), "palette fixture did not retain the pre-ops");

    const auto prefix = gpu::g_arena.size();
    gpu::g_storage_buffer_limit = 4 * (prefix + 24);
    expect_error(gpu::emit_pre, "GS data arena exceeds storage buffer limit");
    check(gpu::g_commands.empty() && gpu::g_param_records.empty() &&
          gpu::g_pre.size() == 3 && gpu::g_arena.size() == prefix,
          "rejected pre-ops partially emitted");
    gpu::g_storage_buffer_limit = 4 * (prefix + 36);
    gpu::emit_pre();
    check(gpu::g_pre.empty() && gpu::g_arena.size() == prefix + 36 &&
          gpu::g_commands.size() == 3 && gpu::g_param_records.size() == 3 &&
          gpu::g_commands[0].pipeline == gpu::kLoadClut &&
          gpu::g_commands[1].pipeline == gpu::kUpload &&
          gpu::g_commands[2].pipeline == gpu::kLoadClut &&
          gpu::g_arena[prefix + 1] == first_slot && gpu::g_arena[prefix + 25] == last_slot,
          "retry duplicated or reordered palette loads");
    gpu::g_storage_buffer_limit = 4u << 20;
    gpu::flush_batch();
    check(gpu::g_commands.size() == 4 && gpu::g_commands.back().pipeline == gpu::kRaster,
          "palette-dependent draw was not left pending");
    std::puts("[gs-bins] pre-ops retry: CLUT/upload/CLUT emitted once in order");
    clear_cpu_commands();
}

void conflicting_upload_retry() {
    const std::array<std::uint8_t,4> color{0x41, 0x23, 0x50, 0x80};
    blend_sequence();
    begin_upload(0, 1, 1);
    gpu::g_storage_buffer_limit = 4 * (4 * 28 + 40 + 2 + 6 + 3 - 1);
    expect_error([&] { gpu::image_data(color.data(), color.size()); }, "GS raster bins exceed storage buffer limit");
    check(gpu::g_arena.empty() && gpu::g_pre.empty() && gpu::g_commands.empty() &&
          gpu::g_image.active && gpu::g_image.done == 0 && !gpu::g_batch.prims.empty(),
          "rejected draw left upload data in the arena");
    gpu::g_storage_buffer_limit = 4u << 20;
    gpu::image_data(color.data(), color.size());
    gpu::flush_all();
    check(gpu::g_commands.size() == 2 && gpu::g_commands[0].pipeline == gpu::kRaster &&
          gpu::g_commands[1].pipeline == gpu::kUpload &&
          !gpu::g_image.active && gpu::g_image.done == 1,
          "retry did not preserve draw then upload order");
    std::puts("[gs-bins] conflicting upload retry: draw/upload emitted once in order");
    clear_cpu_commands();
}

void primitive_index_boundary() {
    constexpr unsigned count = 65536;
    gpu::g_storage_buffer_limit = 16u << 20;
    const auto state = blend_state();
    ++gs::g_setup_generation;
    for (unsigned i = 0; i < count; ++i) sprite(state, 0, 1, 1, 64);
    check(gpu::g_commands.size() == 1 && gpu::g_batch.prims.empty(),
          "full 16-bit index batch did not close");
    const auto first_list = gpu::g_param_records[gpu::g_commands[0].param][4];
    check(gpu::g_arena[first_list + count / 2 - 1] == 0xfffffffeu,
          "last 16-bit indices were truncated");
    sprite(state, 0, 1, 1, 64);
    gpu::flush_batch();
    check(gpu::g_commands.size() == 2, "continued primitive was not packed");
    const auto second_list = gpu::g_param_records[gpu::g_commands[1].param][4];
    check(second_list > first_list && gpu::g_arena[second_list] == 0 &&
          gpu::g_arena[first_list + count / 2 - 1] == 0xfffffffeu,
          "continued batch changed earlier indices or reused their range");
    std::printf("[gs-bins] primitive boundary: 65536 indices, then a separate batch at index 0\n");
    clear_cpu_commands();
}

void extreme_cpu_geometry() {
    gpu::g_scale = 8;
    gpu::g_tiles_per_row = 1024;
    const auto tiles = std::size_t(gpu::g_tiles_per_row) * gpu::g_tiles_per_row;
    gpu::g_tile_count.assign(tiles, 0);
    gpu::g_tile_fill.assign(tiles, 0);
    const auto state = blend_state();
    ++gs::g_setup_generation;
    for (unsigned i = 0; i < 4096; ++i) sprite(state, 0, 2048, 2048, 128);
    check(gpu::g_batch.prims.size() == 4096ull * 28 && gpu::g_batch.boxes[1] == 0x07ff07ffu,
          "full scissor sprite fixture differs");

    gpu::g_storage_buffer_limit = 64u << 20;
    expect_error(gpu::flush_batch, "GS raster bins exceed storage buffer limit");
    check(gpu::g_spans.size() == 32u * 1024, "storage preflight walked more spans than necessary");
    gpu::g_storage_buffer_limit = std::uint64_t{1} << 34;
    if (sizeof(std::size_t) >= 8) {
        expect_error(gpu::flush_batch, "GS raster bin references exceed 32-bit limit");
        check(gpu::g_spans.size() == 4096u * 1024, "32-bit reference boundary differs");
    }
    check(gpu::g_touched.empty() && gpu::g_arena.empty() && gpu::g_commands.empty() &&
          gpu::g_param_records.empty(), "oversized bins reached packing or command emission");
    std::printf("[gs-bins] extreme CPU geometry: 4096 sprites in 8x, 4294967296 references; preflight stopped before packing\n");
}

void gpu_data_growth() {
    const auto old = gpu::g_data;
    const auto old_group = gpu::g_group;
    const auto old_size = gpu::g_data_size;
    const auto device_limit = gpu::g_storage_buffer_limit;
    const auto exact_bytes = old_size + (1u << 19);
    check(device_limit >= exact_bytes && exact_bytes < 2 * old_size, "insufficient adapter headroom for growth control");
    gpu::g_storage_buffer_limit = exact_bytes + 3; // WGPU storage uses whole words.
    const auto count = static_cast<std::size_t>(old_size / 4 + 1);
    std::fill_n(gpu::g_arena.grow(count), count, 0u);
    test_driver::reject_buffer = true;
    expect_error(gpu::ensure_capacity, "GS data buffer creation failed");
    test_driver::reject_buffer = false;
    check(gpu::g_data == old && gpu::g_data_size == old_size && gpu::g_group == old_group &&
          !gpu::g_groups_dirty, "failed growth replaced the live storage or binding");
    gpu::ensure_capacity();
    check(gpu::g_data_size == exact_bytes && wgpuBufferGetSize(gpu::g_data) == exact_bytes &&
          gpu::g_group != old_group && !gpu::g_groups_dirty, "data allocation exceeded its aligned ceiling or binding is stale");
    std::printf("[gs-bins] GPU allocation: %llu -> %llu bytes, rejected create preserved the old binding\n",
                static_cast<unsigned long long>(old_size), static_cast<unsigned long long>(exact_bytes));
    gpu::g_arena.clear();
    gpu::g_storage_buffer_limit = device_limit;
}

void gpu_pixel_order() {
    unsigned scale = gpu::g_scale;
    unsigned phases = scale * scale;
    std::vector<std::uint32_t> pixels(2048 * phases);
    const auto bytes = pixels.size() * sizeof(pixels[0]);
    wgpuQueueWriteBuffer(gpu::g_queue, gpu::g_vram, 0, pixels.data(), bytes);
    blend_sequence();
    gpu::flush();
    gpu::read_back(gpu::g_vram, bytes, pixels.data());
    unsigned comparisons = 0;
    for (unsigned y = 0; y <= 16; ++y) for (unsigned x = 0; x <= 32; ++x) {
        const std::uint32_t expected = y == 16 || x == 32 ? 0 : x < 16 ? 0x80808080u : 0x80404040u;
        const auto offset = std::size_t(gs::address32(0, 1, x, y) / 4) * phases;
        for (unsigned phase = 0; phase < phases; ++phase) {
            check(pixels[offset + phase] == expected, "order-sensitive blend or guard pixel differs");
            ++comparisons;
        }
    }
    std::printf("[gs-bins] ordered GPU readback: %u pixels at %ux\n", comparisons, scale);
}

int main(int argc, char **argv) {
    try {
        if (argc < 2 || argc > 3 || (argc == 3 && std::string_view(argv[2]) != "--allocation")) return 2;
        setenv("PS2_GS", "off", 1);
        gs::init();
        const std::string_view mode = argv[1];
        if (mode == "--proof" && argc == 2) {
            exact_cpu_layout();
            pre_command_retry();
            conflicting_upload_retry();
            primitive_index_boundary();
            extreme_cpu_geometry();
        } else if (mode == "--gpu") {
            check(gpu::init(gpu::Mode::primary), "real wgpu adapter required");
#if defined(__APPLE__)
            WGPUAdapterInfo info = WGPU_ADAPTER_INFO_INIT;
            check(wgpuAdapterGetInfo(gpu::g_adapter, &info) == WGPUStatus_Success, "adapter query failed");
            const bool metal = info.backendType == WGPUBackendType_Metal;
            wgpuAdapterInfoFreeMembers(info);
            check(metal, "Metal backend required");
#endif
            if (argc == 3) gpu_data_growth();
            gpu_pixel_order();
        } else {
            return 2;
        }
        std::printf("[gs-bins] passed\n");
    } catch (const std::exception &e) {
        std::fprintf(stderr, "[gs-bins] %s\n", e.what());
        return 1;
    }
    return 0;
}
