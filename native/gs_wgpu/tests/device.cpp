// SPDX-License-Identifier: GPL-3.0-or-later
// Own synthetic inputs. Exercises the actual GSDevice interface, without a guest CPU.
#include "gs_wgpu/GSDeviceWGPU.h"
#include "ProbeContext.h"
#include "common/ScopedGuard.h"
#include "GS/Renderers/HW/GSRendererHW.h"
#include "GS/Renderers/HW/GSTextureReplacements.h"
#include "GS/Renderers/SW/GSVertexSW.h"
#include "GS/GSRegs.h"
#include "GS/Renderers/Metal/GSMetalCPPAccessible.h"
#include "macos_autorelease.hpp"
#include "cpuinfo.h"
#include "imgui.h"
#include <array>
#include <fstream>
#include <iterator>
#include <filesystem>
#ifdef PS2_RELOADED_GS_WGPU_EMBEDDED_SHADERS
#include "gs_wgpu_resources.h"
#endif

void release_gs_host_memory();

namespace {
unsigned checks = 0, failures = 0;
void require(bool condition, const char* name)
{
    checks++;
    if (!condition) { failures++; std::printf("FAIL %s\n", name); }
}
std::vector<u32> read(GSDevice& device, GSTexture* texture)
{
    auto download = device.CreateDownloadTexture(texture->GetWidth(), texture->GetHeight(), texture->GetFormat());
    download->CopyFromTexture(texture->GetRect(), texture, texture->GetRect(), 0, true);
    download->Flush();
    std::vector<u32> pixels(size_t(texture->GetWidth()) * texture->GetHeight());
    require(download->ReadTexels(texture->GetRect(), pixels.data(), texture->GetWidth() * 4), "download GS texture");
    return pixels;
}
void compare(const char* name, const std::vector<u32>& actual, const std::vector<u32>& expected)
{
    if (actual.size() != expected.size()) throw std::runtime_error("fixture size mismatch");
    unsigned bad = 0;
    for (unsigned i = 0; i < actual.size(); i++) if (actual[i] != expected[i]) {
        if (bad < 4) std::printf("PIXEL %s %u got=%08X expected=%08X\n", name, i, actual[i], expected[i]);
        bad++;
    }
    checks += actual.size(); failures += bad;
    std::printf("CASE %s pixels=%zu mismatches=%u\n", name, actual.size(), bad);
}
std::vector<u32> pattern(unsigned width, unsigned height)
{
    std::vector<u32> data(width * height);
    for (unsigned y = 0; y < height; y++) for (unsigned x = 0; x < width; x++)
        data[y * width + x] = 0x80000000u | ((x * 73 + y * 71) << 16) | ((x * 11 + y * 13) << 8) | (x * 7 + y * 3);
    return data;
}
GSHWDrawConfig configuration(GSTexture* target, const GSVertex* vertices, const u16* indices,
                           unsigned nvertices, unsigned nindices)
{
    GSHWDrawConfig config{};
    config.rt = target; config.verts = vertices; config.indices = indices;
    config.nverts = nvertices; config.nindices = nindices; config.indices_per_prim = 3;
    config.topology = GSHWDrawConfig::Topology::Triangle;
    config.scissor = target->GetRect(); config.drawarea = target->GetRect();
    config.vs.iip = 1; config.ps.iip = 1; config.ps.tfx = 4; config.ps.no_color1 = 1;
    config.colormask = {}; config.depth = GSHWDrawConfig::DepthStencilSelector::NoDepth();
    config.colclip_mode = GSHWDrawConfig::ColClipMode::NoModify;
    config.cb_vs.vertex_scale = GSVector2(2.0f / 256, 2.0f / 256);
    config.cb_vs.vertex_offset = GSVector2(1.0f);
    config.cb_vs.max_depth = 0xffffffffu;
    config.cb_ps.FogColor_AREF.w = 255;
    config.cb_ps.STScale = GSVector2(1.0f);
    return config;
}
std::array<GSVertex, 3> triangle(u32 color)
{
    std::array<GSVertex, 3> vertices{};
    for (auto& vertex : vertices) {
        vertex.RGBAQ.R = color; vertex.RGBAQ.G = color >> 8;
        vertex.RGBAQ.B = color >> 16; vertex.RGBAQ.A = color >> 24;
        vertex.RGBAQ.Q = 1.0f;
    }
    vertices[1].XYZ.X = 512; vertices[2].XYZ.Y = 512;
    return vertices;
}

void feature_contract_checks(ProbeContext& gpu, const std::string& tfx, const std::string& convert,
                             const std::string& merge, const std::string& interlace)
{
    const std::pair<WGPUFeatureName, const char*> features[] = {
        {WGPUFeatureName_Depth32FloatStencil8, "Depth32FloatStencil8"},
        {WGPUFeatureName_DualSourceBlending, "DualSourceBlending"},
        {WGPUFeatureName(WGPUNativeFeature_TextureFormat16bitNorm), "TextureFormat16bitNorm"},
        {WGPUFeatureName(WGPUNativeFeature_TextureAdapterSpecificFormatFeatures), "TextureAdapterSpecificFormatFeatures"}};
    for (unsigned omitted = 0; omitted < std::size(features); omitted++) {
        auto descriptor = WGPU_DEVICE_DESCRIPTOR_INIT;
        std::vector<WGPUFeatureName> enabled;
        for (unsigned i = 0; i < std::size(features); i++) if (i != omitted) enabled.push_back(features[i].first);
        descriptor.requiredFeatureCount = enabled.size(); descriptor.requiredFeatures = enabled.data();
        AsyncResult<WGPUDevice> result;
        auto callback = WGPU_REQUEST_DEVICE_CALLBACK_INFO_INIT;
        callback.mode = WGPUCallbackMode_AllowSpontaneous; callback.userdata1 = &result;
        callback.callback = [](WGPURequestDeviceStatus status, WGPUDevice device, WGPUStringView, void* output, void*) {
            auto& result = *static_cast<AsyncResult<WGPUDevice>*>(output);
            if (status == WGPURequestDeviceStatus_Success) result.value = device;
            result.done.store(true, std::memory_order_release);
        };
        wgpuAdapterRequestDevice(gpu.adapter, &descriptor, callback);
        await_result(gpu.instance, result);
        if (!result.value) throw std::runtime_error("feature-contract control device creation failed");
        const ScopedGuard release([&] { wgpuDeviceRelease(result.value); });
        require(!wgpuDeviceHasFeature(result.value, features[omitted].first), "omitted feature is disabled on control device");
        gswgpu::Context context(gpu.instance, gpu.adapter, result.value);
        if (g_gs_device) throw std::runtime_error("feature control requires an idle GS device owner");
        g_gs_device = std::make_unique<GSDeviceWGPU>(context, RenderAPI::Metal, tfx, convert, merge, interlace);
        const ScopedGuard release_device([] { g_gs_device.reset(); });
        bool rejected = false;
        try { g_gs_device->Create(GSVSyncMode::Disabled, false); }
        catch (const std::runtime_error& error) {
            rejected = std::string(error.what()) == "GSDeviceWGPU requires " + std::string(features[omitted].second);
        }
        require(rejected, "GS rejects missing required device feature before GPU setup");
        std::printf("CAPABILITY missing=%s rejected=%u\n", features[omitted].second, unsigned(rejected));
    }
}

void draw_checks(GSDeviceWGPU& device, unsigned scale)
{
    const unsigned side = 16 * scale;
    std::unique_ptr<GSTexture> target(device.CreateRenderTarget(side, side, GSTexture::Format::Color));
    const u16 indices[] = {0, 1, 2};
    auto vertices = triangle(0x801020e0);
    auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
    device.RenderHW(config);
    compare("RenderHW_constant", read(device, target.get()), std::vector<u32>(side * side, 0x801020e0));
    const u64 previous = device.pipeline_creations;
    device.RenderHW(config);
    require(device.pipeline_creations == previous, "same selectors reuse pipeline");
    compare("RenderHW_pipeline_reuse", read(device, target.get()), std::vector<u32>(side * side, 0x801020e0));

    device.ClearRenderTarget(target.get(), 0x80604020);
    constexpr unsigned boxes[2][4] = {{2, 2, 11, 11}, {6, 5, 14, 14}};
    constexpr unsigned colors[2][4] = {{192, 32, 64, 64}, {64, 192, 32, 64}};
    constexpr unsigned corners[6][2] = {{0, 1}, {2, 1}, {0, 3}, {2, 1}, {2, 3}, {0, 3}};
    std::array<GSVertex, 12> rectangles{};
    std::array<u16, 12> rectangle_indices{};
    for (unsigned n = 0; n < 2; n++) for (unsigned i = 0; i < 6; i++) {
        auto& vertex = rectangles[n * 6 + i];
        vertex.XYZ.X = boxes[n][corners[i][0]] * 16;
        vertex.XYZ.Y = boxes[n][corners[i][1]] * 16;
        vertex.RGBAQ.R = colors[n][0]; vertex.RGBAQ.G = colors[n][1];
        vertex.RGBAQ.B = colors[n][2]; vertex.RGBAQ.A = 64; vertex.RGBAQ.Q = 1.0f;
        rectangle_indices[n * 6 + i] = n * 6 + i;
    }
    config = configuration(target.get(), rectangles.data(), rectangle_indices.data(), 12, 12);
    config.ps.blend_b = config.ps.blend_d = 1;
    config.require_full_barrier = true;
    std::vector<size_t> groups{2, 2};
    std::vector<GSVector4i> bounds;
    for (auto& box : boxes) bounds.emplace_back(box[0] * scale, box[1] * scale, box[2] * scale, box[3] * scale);
    config.drawlist = &groups; config.drawlist_bbox = &bounds;
    device.RenderHW(config);
    std::vector<u32> expected(side * side, 0x80604020);
    for (unsigned n = 0; n < 2; n++)
        for (unsigned y = boxes[n][1] * scale; y < boxes[n][3] * scale; y++)
            for (unsigned x = boxes[n][0] * scale; x < boxes[n][2] * scale; x++) {
                auto& pixel = expected[y * side + x]; u32 result = 0x40000000;
                for (unsigned c = 0; c < 3; c++) result |= ((colors[n][c] + ((pixel >> (8 * c)) & 255)) / 2) << (8 * c);
                pixel = result;
            }
    compare("RenderHW_actual_drawlist_feedback", read(device, target.get()), expected);
    std::printf("SCALE %u passed so far mismatches=%u\n", scale, failures);
}
void texture_checks(GSDeviceWGPU& device)
{
    constexpr unsigned width = 63, height = 17;
    auto data = pattern(width, height);
    std::vector<u32> padded(64 * height, 0xdeadbeef);
    for (unsigned y = 0; y < height; y++) std::copy_n(data.data() + y * width, width, padded.data() + y * 64);
    std::unique_ptr<GSTexture> source(device.CreateTexture(width, height, 1, GSTexture::Format::Color));
    require(source->Update(source->GetRect(), padded.data(), 256), "padded row texture upload");
    compare("upload_download_padded_rows", read(device, source.get()), data);

    auto download = device.CreateDownloadTexture(width, height, GSTexture::Format::Color);
    require(!download->Map(source->GetRect()), "uninitialized download cannot map");
    download->CopyFromTexture(source->GetRect(), source.get(), source->GetRect(), 0, true);
    std::vector<u32> remapped(width * height);
    require(download->ReadTexels(source->GetRect(), remapped.data(), width * 4), "first read of download");
    compare("download_first_map", remapped, data);
    download->Unmap();
    require(download->ReadTexels(source->GetRect(), remapped.data(), width * 4), "remap completed download without new copy");
    compare("download_remap_preserves_data", remapped, data);

    std::unique_ptr<GSTexture> target(device.CreateRenderTarget(width, height, GSTexture::Format::Color));
    device.ClearRenderTarget(target.get(), 0x80503010);
    compare("deferred_clear", read(device, target.get()), std::vector<u32>(width * height, 0x80503010));
    device.ClearRenderTarget(target.get(), 0x80503010);
    GSTexture::GSMap map{};
    const GSVector4i rectangle(3, 2, 8, 7);
    require(target->Map(map, &rectangle), "map partial upload");
    for (int y = 0; y < rectangle.height(); y++) for (int x = 0; x < rectangle.width(); x++)
        std::memcpy(map.bits + y * map.pitch + x * 4, &data[y * width + x], 4);
    target->Unmap();
    auto expected = std::vector<u32>(width * height, 0x80503010);
    for (int y = 0; y < rectangle.height(); y++) for (int x = 0; x < rectangle.width(); x++) expected[(y + 2) * width + x + 3] = data[y * width + x];
    compare("partial_upload_preserves_lazy_clear", read(device, target.get()), expected);
    require(target->Update(target->GetRect(), padded.data(), 256), "target patterned upload");
    device.CopyRect(target.get(), target.get(), GSVector4i(0, 0, 40, 12), 5, 3);
    expected = data;
    for (unsigned y = 0; y < 12; y++) for (unsigned x = 0; x < 40; x++) expected[(y + 3) * width + x + 5] = data[y * width + x];
    compare("overlapping_copy_freezes_source", read(device, target.get()), expected);

    std::unique_ptr<GSTexture> sampled(device.CreateTexture(width, height, 1, GSTexture::Format::Color));
    device.CopyRect(target.get(), sampled.get(), target->GetRect(), 0, 0);
    compare("dirty_full_copy_to_sampled", read(device, sampled.get()), expected);
    std::unique_ptr<GSTexture> renderable(device.CreateRenderTarget(width, height, GSTexture::Format::Color));
    device.CopyRect(target.get(), renderable.get(), target->GetRect(), 0, 0);
    compare("dirty_full_copy_to_renderable", read(device, renderable.get()), expected);
    device.ClearRenderTarget(target.get(), 0x80705030);
    device.CopyRect(target.get(), sampled.get(), target->GetRect(), 0, 0);
    compare("pending_clear_copy_to_sampled", read(device, sampled.get()), std::vector<u32>(width * height, 0x80705030));
}
void sampler_checks(GSDeviceWGPU& device)
{
    std::unique_ptr<GSTexture> source(device.CreateTexture(4, 4, 2, GSTexture::Format::Color));
    std::array<u32, 16> base; base.fill(0x800000e0);
    std::array<u32, 4> mip; mip.fill(0x8000d000);
    require(source->Update(GSVector4i(0, 0, 4, 4), base.data(), 16, 0), "upload mip0");
    require(source->Update(GSVector4i(0, 0, 2, 2), mip.data(), 8, 1), "upload mip1");
    std::unique_ptr<GSTexture> target(device.CreateRenderTarget(16, 16, GSTexture::Format::Color));
    auto vertices = triangle(0x80808080);
    for (auto& vertex : vertices) vertex.ST.S = vertex.ST.T = 0.5f;
    const u16 indices[] = {0, 1, 2};
    auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
    config.tex = source.get(); config.vs.tme = 1;
    config.ps.tfx = 1; config.ps.tcc = 1; config.ps.manual_lod = 1;
    config.cb_vs.texture_scale = GSVector2(1.0f / 64);
    config.cb_ps.WH = GSVector4(4.0f);
    config.cb_ps.LODParams = GSVector4(1.0f, 0.0f, 0.0f, 1.0f);
    config.sampler.triln = u8(GS_MIN_FILTER::Nearest_Mipmap_Nearest);
    device.RenderHW(config);
    compare("sampler_manual_LOD1", read(device, target.get()), std::vector<u32>(256, 0x8000d000));
    config.sampler.lodclamp = 1;
    device.RenderHW(config);
    compare("sampler_lodclamp_preserves_mip0", read(device, target.get()), std::vector<u32>(256, 0x800000e0));
}
void sampler_reuse_checks(GSDeviceWGPU& device)
{
    // Own mip colors distinguish nearest from linear even at the 0.25 clamp.
    std::unique_ptr<GSTexture> source(device.CreateTexture(4, 4, 2, GSTexture::Format::Color));
    std::array<u32, 16> base; base.fill(0x800000c0);
    std::array<u32, 4> mip; mip.fill(0x8000c000);
    require(source->Update(GSVector4i(0, 0, 4, 4), base.data(), 16, 0), "cache fixture upload mip0");
    require(source->Update(GSVector4i(0, 0, 2, 2), mip.data(), 8, 1), "cache fixture upload mip1");
    const u16 indices[] = {0, 1, 2};
    auto vertices = triangle(0x80808080);
    for (auto& vertex : vertices) vertex.ST.S = vertex.ST.T = 0.5f;
    for (bool hardware_first : {false, true}) {
        device.ClearSamplerCache();
        std::unique_ptr<GSTexture> linear(device.CreateRenderTarget(16, 16, GSTexture::Format::Color));
        std::unique_ptr<GSTexture> nearest(device.CreateRenderTarget(16, 16, GSTexture::Format::Color));
        std::unique_ptr<GSTexture> utility(device.CreateRenderTarget(2, 2, GSTexture::Format::Color));
        std::unique_ptr<GSTexture> after_clear(device.CreateRenderTarget(2, 2, GSTexture::Format::Color));
        const auto before = device.sampler_creations;
        auto draw = [&](GSTexture* target, GS_MIN_FILTER filter) {
            auto config = configuration(target, vertices.data(), indices, 3, 3);
            config.tex = source.get(); config.vs.tme = 1;
            config.ps.tfx = 1; config.ps.tcc = 1; config.ps.manual_lod = 1;
            config.cb_vs.texture_scale = GSVector2(1.0f / 64);
            config.cb_ps.WH = GSVector4(4.0f);
            config.cb_ps.LODParams = GSVector4(1.0f, 0.0f, 0.0f, 1.0f);
            config.sampler.triln = u8(filter); config.sampler.lodclamp = 1;
            device.RenderHW(config);
        };
        const auto utility_draw = [&](GSTexture* target) {
            // Utility leaves mip/address sentinels Undefined. Minifying 4→2
            // makes an incorrect linear mip sampler visibly mix the mip colors.
            device.StretchRect(source.get(), target, ShaderConvert::COPY, Filter::Nearest);
        };
        if (hardware_first) draw(linear.get(), GS_MIN_FILTER::Nearest_Mipmap_Linear);
        utility_draw(utility.get());
        if (!hardware_first) draw(linear.get(), GS_MIN_FILTER::Nearest_Mipmap_Linear);
        draw(nearest.get(), GS_MIN_FILTER::Nearest_Mipmap_Nearest);
        require(device.sampler_creations == before + 2, "utility nearest sentinel reuses HW nearest, separates linear mip");
        // Drop cache ownership while the encoded draws still reference samplers.
        device.ClearSamplerCache();
        utility_draw(after_clear.get());
        require(device.sampler_creations == before + 3, "sampler cache clear recreates one descriptor");
        compare(hardware_first ? "linear_mip_before_utility" : "linear_mip_after_utility",
                read(device, linear.get()), std::vector<u32>(256, 0x80003090));
        compare("nearest_mip_after_utility", read(device, nearest.get()), std::vector<u32>(256, 0x800000c0));
        compare(hardware_first ? "utility_after_linear_mip" : "utility_before_linear_mip",
                read(device, utility.get()), std::vector<u32>(4, 0x800000c0));
        compare("utility_after_pending_sampler_cache_clear", read(device, after_clear.get()), std::vector<u32>(4, 0x800000c0));
    }
    device.ClearSamplerCache();
}

void feedback_reuse_checks(GSDeviceWGPU& device)
{
    constexpr unsigned side = 16;
    const u16 indices[] = {0, 1, 2};
    auto vertices = triangle(0x40603010);
    std::unique_ptr<GSTexture> colors[2];
    std::vector<u32> expected[2];
    for (unsigned i = 0; i < 2; i++) {
        colors[i].reset(device.CreateRenderTarget(side, side, GSTexture::Format::Color));
        std::vector<u32> data(side * side);
        expected[i].resize(data.size());
        for (unsigned y = 0; y < side; y++) for (unsigned x = 0; x < side; x++) {
            const u32 value = (i ? 0x80806040u : 0x80402060u) ^ ((x & 1) * 0x00002000u) ^ ((y & 1) * 0x00200000u);
            data[y * side + x] = value;
            u32 result = 0x40000000;
            for (unsigned c = 0; c < 3; c++)
                result |= ((((value >> (8 * c)) & 255) + ((0x00603010u >> (8 * c)) & 255)) / 2) << (8 * c);
            expected[i][y * side + x] = result;
        }
        require(colors[i]->Update(colors[i]->GetRect(), data.data(), side * 4, 0), "upload distinct feedback source");
    }
    const auto color_draw = [&](GSTexture* target) {
        auto config = configuration(target, vertices.data(), indices, 3, 3);
        config.ps.blend_b = config.ps.blend_d = 1; config.require_one_barrier = true;
        device.RenderHW(config);
    };
    color_draw(colors[0].get());
    const auto after_color = device.texture_creations;
    color_draw(colors[1].get());
    require(device.texture_creations == after_color, "second color feedback reuses original GS pool");
    // Read only after both draws: the temporary is overwritten while prior
    // reads are encoded, exercising queue ordering and dirty pool contents.
    for (unsigned i = 0; i < 2; i++) compare("queued_dirty_color_feedback", read(device, colors[i].get()), expected[i]);

    std::unique_ptr<GSTexture> targets[2], depth[2];
    for (unsigned i = 0; i < 2; i++) {
        targets[i].reset(device.CreateRenderTarget(side, side, GSTexture::Format::Color));
        depth[i].reset(device.CreateDepthStencil(side, side));
        device.ClearRenderTarget(targets[i].get(), 0x80402010);
        device.ClearDepth(depth[i].get(), i ? 0.75f : 0.25f);
        static_cast<GSTextureWGPU*>(targets[i].get())->CommitClear();
        static_cast<GSTextureWGPU*>(depth[i].get())->CommitClear();
    }
    vertices = triangle(0x80c060e0);
    for (auto& vertex : vertices) vertex.XYZ.Z = 0x80000000;
    const auto depth_draw = [&](unsigned i) {
        auto config = configuration(targets[i].get(), vertices.data(), indices, 3, 3);
        config.ds = depth[i].get(); config.ps.ztst = 2; config.require_one_barrier = true;
        device.RenderHW(config);
    };
    depth_draw(0);
    const auto after_depth = device.texture_creations;
    depth_draw(1);
    require(device.texture_creations == after_depth, "second depth feedback reuses original GS pool");
    compare("queued_dirty_depth_pass", read(device, targets[0].get()), std::vector<u32>(side * side, 0x80c060e0));
    compare("queued_dirty_depth_reject", read(device, targets[1].get()), std::vector<u32>(side * side, 0x80402010));
    for (unsigned i = 0; i < 2; i++) {
        std::unique_ptr<GSTexture> copied(device.CreateRenderTarget(side, side, GSTexture::Format::DepthColor));
        device.CopyRect(depth[i].get(), copied.get(), depth[i]->GetRect(), 0, 0);
        compare("feedback_keeps_depth_bits", read(device, copied.get()),
                std::vector<u32>(side * side, i ? 0x3f400000 : 0x3e800000));
    }
}

void aem_checks(GSDeviceWGPU& device)
{
    // Own colors exercise black detection, the RGB16 low-bit mask, and the
    // source alpha high bit. TA0/TA1 deliberately differ from both 0 and 128.
    const u32 colors[] = {0, 0x00070707, 0x00000008, 0x007f4020,
                          0x7f000000, 0x80000000, 0xff070707, 0xff4080e0};
    const auto render = [&](GSDevice& backend) {
        std::vector<std::vector<u32>> outputs;
        std::unique_ptr<GSTexture> source(backend.CreateTexture(4, 4, 1, GSTexture::Format::Color));
        std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(16, 16, GSTexture::Format::Color));
        auto vertices = triangle(0x80808080);
        for (auto& vertex : vertices) {
            vertex.ST.S = vertex.ST.T = 0.5f;
            vertex.UV = 32 | (32 << 16);
        }
        const u16 indices[] = {0, 1, 2};
        auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
        config.tex = source.get(); config.vs.tme = 1;
        config.ps.tfx = 1; config.ps.tcc = 1;
        config.cb_vs.texture_scale = GSVector2(1.0f / 64);
        config.cb_ps.WH = GSVector4(4.0f);
        config.cb_ps.HalfTexel = GSVector4(-0.125f, -0.125f, 0.125f, 0.125f);
        config.cb_ps.TA_MaxDepth_Af = GSVector4(37.0f / 255, 219.0f / 255, 0.0f, 0.0f);
        for (unsigned format : {1u, 2u}) for (unsigned aem : {0u, 1u})
            for (unsigned fixed : {0u, 1u}) for (unsigned linear : {0u, 1u})
            for (unsigned sample = 0; sample <= std::size(colors); sample++) {
                config.ps.aem_fmt = format; config.ps.aem = aem; config.ps.ltf = linear;
                config.vs.fst = fixed; config.ps.fst = fixed;
                const u32 mixed[] = {0, 0x00070707, 0x80080808, 0xff4080e0};
                const bool interpolate = sample == std::size(colors);
                std::array<u32, 16> data;
                for (unsigned y = 0; y < 4; y++) for (unsigned x = 0; x < 4; x++)
                    data[y * 4 + x] = interpolate ? mixed[(y / 2) * 2 + x / 2] : colors[sample];
                require(source->Update(source->GetRect(), data.data(), 16), "upload AEM color");
                backend.RenderHW(config);
                outputs.push_back(read(backend, target.get()));
                const auto expanded = [&](u32 color) {
                    const unsigned alpha = format == 2 && color >= 0x80000000u ? 219 :
                        aem && !(color & (format == 1 ? 0x00ffffffu : 0x00f8f8f8u)) ? 0 : 37;
                    return (color & 0xffffff) | (alpha << 24);
                };
                u32 expected = expanded(data[10]);
                if (interpolate && linear) {
                    expected = 0;
                    for (unsigned shift : {0u, 8u, 16u, 24u}) {
                        unsigned sum = 0;
                        for (u32 color : mixed) sum += (expanded(color) >> shift) & 255;
                        expected |= (sum / 4) << shift;
                    }
                }
                const std::string name = "AEM_integer_oracle_fmt" + std::to_string(format) +
                    "_aem" + std::to_string(aem) + "_fst" + std::to_string(fixed) +
                    "_ltf" + std::to_string(linear) + "_sample" + std::to_string(sample);
                compare(name.c_str(), outputs.back(), std::vector<u32>(256, expected));
            }
        return outputs;
    };
    const auto candidate = render(device);
    auto keep_candidate = std::move(g_gs_device);
    const ScopedGuard restore([&] {
        if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); }
        g_gs_device = std::move(keep_candidate);
    });
    g_gs_device.reset(MakeGSDeviceMTL());
    if (!g_gs_device || !g_gs_device->Create(GSVSyncMode::Disabled, false))
        throw std::runtime_error("AEM upstream Metal device failed");
    const auto reference = render(*g_gs_device);
    for (unsigned i = 0; i < candidate.size(); i++)
        compare(("AEM_wgpu_vs_Metal_" + std::to_string(i)).c_str(), candidate[i], reference[i]);
}
void fragment_depth_checks(GSDeviceWGPU& device)
{
    const auto render = [&](GSDevice& backend) {
        std::vector<std::vector<u32>> outputs;
        std::unique_ptr<GSTexture> depth(backend.CreateDepthStencil(16, 16));
        std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(16, 16, GSTexture::Format::Color));
        std::unique_ptr<GSTexture> copied(backend.CreateRenderTarget(16, 16, GSTexture::Format::DepthColor));
        auto vertices = triangle(0x801020e0);
        const u16 indices[] = {0, 1, 2};
        auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
        config.ds = depth.get(); config.depth.zwe = 1;
        config.cb_ps.TA_MaxDepth_Af.z = 0.25f;
        for (unsigned floor : {0u, 1u}) for (unsigned clamp : {0u, 1u})
            for (u32 z : {0x20000000u, 0x80000000u, 0xc0000000u}) {
                config.ps.zfloor = floor; config.ps.zclamp = clamp;
                for (auto& vertex : vertices) vertex.XYZ.Z = z;
                backend.RenderHW(config);
                compare("fragment_depth_preserves_color", read(backend, target.get()), std::vector<u32>(256, 0x801020e0));
                backend.CopyRect(depth.get(), copied.get(), depth->GetRect(), 0, 0);
                outputs.push_back(read(backend, copied.get()));
                const float expected = clamp && z > 0x40000000u ? 0.25f : float(z) * 0x1p-32f;
                u32 bits; std::memcpy(&bits, &expected, 4);
                compare("fragment_depth_integer_oracle", outputs.back(), std::vector<u32>(256, bits));
            }
        return outputs;
    };
    const auto candidate = render(device);
    auto keep_candidate = std::move(g_gs_device);
    const ScopedGuard restore([&] {
        if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); }
        g_gs_device = std::move(keep_candidate);
    });
    g_gs_device.reset(MakeGSDeviceMTL());
    if (!g_gs_device || !g_gs_device->Create(GSVSyncMode::Disabled, false))
        throw std::runtime_error("fragment-depth upstream Metal device failed");
    const auto reference = render(*g_gs_device);
    for (unsigned i = 0; i < candidate.size(); i++)
        compare(("fragment_depth_wgpu_vs_Metal_" + std::to_string(i)).c_str(), candidate[i], reference[i]);
}
void alpha_pass_checks(GSDeviceWGPU& device)
{
    const auto render = [&](GSDevice& backend) {
        std::vector<std::vector<u32>> outputs;
        for (unsigned scale : {1u, 2u, 4u}) {
            const unsigned side = 16 * scale;
            std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(side, side, GSTexture::Format::Color));
            std::unique_ptr<GSTexture> depth(backend.CreateDepthStencil(side, side));
            std::unique_ptr<GSTexture> copied(backend.CreateRenderTarget(side, side, GSTexture::Format::DepthColor));
            for (unsigned a : {32u, 96u, 160u, 224u}) for (unsigned aref : {64u, 192u})
                for (unsigned ztest : {1u, 2u, 3u}) for (unsigned main_write : {0u, 1u})
                for (bool depth_only : {false, true}) {
                    backend.ClearRenderTarget(target.get(), 0x80402010);
                    backend.ClearDepth(depth.get(), 0.25f);
                    const u32 color = (a << 24) | 0x00c060e0;
                    auto vertices = triangle(color);
                    for (auto& vertex : vertices) vertex.XYZ.Z = 0x80000000;
                    const u16 indices[] = {0, 1, 2};
                    auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
                    config.ds = depth.get(); config.depth.zwe = main_write;
                    config.ps.atst = GSShader::PS_ATST::LEQUAL; config.cb_ps.FogColor_AREF.a = 128;
                    config.colormask.key = 3;
                    auto& second = config.alpha_second_pass;
                    second.enable = true; second.ps = config.ps; second.ps.atst = GSShader::PS_ATST::GEQUAL;
                    second.ps.no_color = depth_only;
                    second.ps_aref = float(aref); second.colormask.key = 12;
                    second.depth = config.depth; second.depth.ztst = ztest; second.depth.zwe = !main_write;
                    backend.RenderHW(config);
                    u32 expected = 0x80402010, expected_depth = 0x3e800000;
                    if (a <= 128) {
                        expected = (expected & 0xffff0000) | (color & 0xffff);
                        if (main_write) expected_depth = 0x3f000000;
                    }
                    if (a >= aref && (ztest != 3 || expected_depth != 0x3f000000)) {
                        if (!depth_only) expected = (expected & 0xffff) | (color & 0xffff0000);
                        if (!main_write) expected_depth = 0x3f000000;
                    }
                    const std::string name = "alpha_pass_" + std::to_string(scale) + "x_a" + std::to_string(a) +
                        "_ref" + std::to_string(aref) + "_ztst" + std::to_string(ztest) + "_zw" + std::to_string(main_write) +
                        "_depth_only" + std::to_string(depth_only);
                    outputs.push_back(read(backend, target.get()));
                    compare((name + "_color_oracle").c_str(), outputs.back(), std::vector<u32>(side * side, expected));
                    backend.CopyRect(depth.get(), copied.get(), depth->GetRect(), 0, 0);
                    outputs.push_back(read(backend, copied.get()));
                    compare((name + "_depth_oracle").c_str(), outputs.back(), std::vector<u32>(side * side, expected_depth));
                }
        }
        for (unsigned scale : {1u, 2u, 4u}) for (bool full : {false, true}) for (bool main_feedback : {false, true}) {
            const unsigned side = 16 * scale;
            const unsigned boxes[2][4] = {{2, 2, 11, 11}, {full ? 6u : 12u, full ? 5u : 2u, full ? 14u : 15u, full ? 14u : 11u}};
            constexpr unsigned colors[2][3] = {{192, 32, 64}, {64, 192, 32}};
            constexpr unsigned corners[6][2] = {{0, 1}, {2, 1}, {0, 3}, {2, 1}, {2, 3}, {0, 3}};
            std::array<GSVertex, 12> vertices{}; std::array<u16, 12> indices{};
            for (unsigned n = 0; n < 2; n++) for (unsigned i = 0; i < 6; i++) {
                auto& vertex = vertices[n * 6 + i];
                vertex.XYZ.X = boxes[n][corners[i][0]] * 16;
                vertex.XYZ.Y = boxes[n][corners[i][1]] * 16;
                vertex.RGBAQ.R = colors[n][0]; vertex.RGBAQ.G = colors[n][1];
                vertex.RGBAQ.B = colors[n][2]; vertex.RGBAQ.A = 64; vertex.RGBAQ.Q = 1.0f;
                indices[n * 6 + i] = n * 6 + i;
            }
            std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(side, side, GSTexture::Format::Color));
            backend.ClearRenderTarget(target.get(), 0x80604020);
            auto config = configuration(target.get(), vertices.data(), indices.data(), vertices.size(), indices.size());
            config.ps.blend_b = config.ps.blend_d = main_feedback;
            config.ps.atst = GSShader::PS_ATST::LEQUAL; config.cb_ps.FogColor_AREF.a = 128;
            config.require_one_barrier = main_feedback && !full; config.require_full_barrier = main_feedback && full;
            std::vector<size_t> groups{2, 2}; std::vector<GSVector4i> bounds;
            for (const auto& box : boxes) bounds.emplace_back(box[0] * scale, box[1] * scale, box[2] * scale, box[3] * scale);
            config.drawlist = &groups; config.drawlist_bbox = &bounds;
            auto& second = config.alpha_second_pass;
            second.enable = true; second.ps = config.ps; second.ps.atst = GSShader::PS_ATST::GEQUAL;
            second.ps.blend_b = second.ps.blend_d = 1; second.ps_aref = 32;
            second.colormask = config.colormask; second.depth = config.depth;
            second.require_one_barrier = !full; second.require_full_barrier = full;
            backend.RenderHW(config);
            std::vector<u32> expected(side * side, 0x80604020);
            for (unsigned pass = 0; pass < 2; pass++) for (unsigned n = 0; n < 2; n++)
                for (unsigned y = boxes[n][1] * scale; y < boxes[n][3] * scale; y++)
                    for (unsigned x = boxes[n][0] * scale; x < boxes[n][2] * scale; x++) {
                        auto& pixel = expected[y * side + x]; u32 value = 0x40000000;
                        for (unsigned c = 0; c < 3; c++) {
                            const unsigned channel = pass || main_feedback ?
                                (colors[n][c] + ((pixel >> (8 * c)) & 255)) / 2 : colors[n][c];
                            value |= channel << (8 * c);
                        }
                        pixel = value;
                    }
            outputs.push_back(read(backend, target.get()));
            const std::string name = "alpha_feedback_" + std::to_string(scale) + "x_full" + std::to_string(full) +
                "_main" + std::to_string(main_feedback);
            compare(name.c_str(), outputs.back(), expected);
        }
        // Both passes sample depth. The second must see the first's Z write.
        for (unsigned scale : {1u, 2u, 4u}) {
            const unsigned side = 16 * scale;
            std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(side, side, GSTexture::Format::Color));
            std::unique_ptr<GSTexture> depth(backend.CreateDepthStencil(side, side));
            backend.ClearRenderTarget(target.get(), 0x80402010); backend.ClearDepth(depth.get(), 0.25f);
            auto vertices = triangle(0x80c060e0); const u16 indices[] = {0, 1, 2};
            for (auto& vertex : vertices) vertex.XYZ.Z = 0x80000000;
            auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
            config.ds = depth.get(); config.depth.zwe = 1; config.ps.ztst = 2;
            config.require_one_barrier = true; config.colormask.key = 3;
            auto& second = config.alpha_second_pass;
            second.enable = true; second.ps = config.ps; second.ps.ztst = 3; second.ps_aref = 0;
            second.colormask.key = 12; second.depth = config.depth; second.depth.zwe = 0;
            second.require_one_barrier = true;
            backend.RenderHW(config);
            outputs.push_back(read(backend, target.get()));
            compare("alpha_depth_feedback_order", outputs.back(), std::vector<u32>(side * side, 0x804060e0));
        }
        for (unsigned scale : {1u, 2u, 4u}) {
            const unsigned side = 16 * scale;
            for (bool color_target : {false, true}) for (bool alpha : {false, true}) for (unsigned a : {32u, 96u}) {
                std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(side, side, GSTexture::Format::Color));
                std::unique_ptr<GSTexture> depth(backend.CreateDepthStencil(side, side));
                std::unique_ptr<GSTexture> copied(backend.CreateRenderTarget(side, side, GSTexture::Format::DepthColor));
                backend.ClearRenderTarget(target.get(), 0x80402010); backend.ClearDepth(depth.get(), 0.25f);
                auto vertices = triangle((a << 24) | 0x00c060e0); const u16 indices[] = {0, 1, 2};
                for (auto& vertex : vertices) vertex.XYZ.Z = 0x80000000;
                auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
                if (!color_target) config.rt = nullptr;
                config.ds = depth.get(); config.depth.zwe = !alpha;
                config.ps.no_color = 1; config.ps.atst = GSShader::PS_ATST::LEQUAL;
                config.cb_ps.FogColor_AREF.a = 128;
                auto& second = config.alpha_second_pass;
                second.enable = alpha; second.ps = config.ps; second.ps.atst = GSShader::PS_ATST::GEQUAL;
                second.ps_aref = 64; second.colormask = config.colormask;
                second.depth = config.depth; second.depth.zwe = 1;
                backend.RenderHW(config);
                outputs.push_back(read(backend, target.get()));
                compare("depth_only_preserves_color", outputs.back(), std::vector<u32>(side * side, 0x80402010));
                backend.CopyRect(depth.get(), copied.get(), depth->GetRect(), 0, 0);
                outputs.push_back(read(backend, copied.get()));
                compare("depth_only_Z_oracle", outputs.back(), std::vector<u32>(side * side,
                    !alpha || a >= 64 ? 0x3f000000 : 0x3e800000));
            }
            std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(side, side, GSTexture::Format::Color));
            auto vertices = triangle(0x60c060e0); const u16 indices[] = {0, 1, 2};
            auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
            auto& second = config.alpha_second_pass;
            second.enable = true; second.ps = config.ps; second.ps.no_color = 1;
            second.colormask = config.colormask; second.depth = config.depth;
            backend.RenderHW(config);
            outputs.push_back(read(backend, target.get()));
            compare("alpha_without_writable_attachment_is_inert", outputs.back(), std::vector<u32>(side * side, 0x60c060e0));
        }
        return outputs;
    };
    const auto candidate = render(device);
    auto keep_candidate = std::move(g_gs_device);
    const ScopedGuard restore([&] {
        if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); }
        g_gs_device = std::move(keep_candidate);
    });
    g_gs_device.reset(MakeGSDeviceMTL());
    if (!g_gs_device || !g_gs_device->Create(GSVSyncMode::Disabled, false))
        throw std::runtime_error("alpha-pass upstream Metal device failed");
    const auto reference = render(*g_gs_device);
    for (unsigned i = 0; i < candidate.size(); i++)
        compare(("alpha_pass_wgpu_vs_Metal_" + std::to_string(i)).c_str(), candidate[i], reference[i]);
}
void depth_copy_checks(GSDeviceWGPU& device)
{
    std::unique_ptr<GSTexture> depth(device.CreateDepthStencil(16, 16));
    std::unique_ptr<GSTexture> color(device.CreateRenderTarget(16, 16, GSTexture::Format::DepthColor));
    for (const float value : {0.0f, 0.25f, 0.5f, 0.999f}) {
        device.ClearDepth(depth.get(), value);
        device.CopyRect(depth.get(), color.get(), depth->GetRect(), 0, 0);
        u32 bits; std::memcpy(&bits, &value, 4);
        compare("GPU_depth_to_R32F_exact_bytes", read(device, color.get()), std::vector<u32>(256, bits));
    }
    std::unique_ptr<GSTexture> clone(device.CreateDepthStencil(16, 16));
    std::unique_ptr<GSTexture> target(device.CreateRenderTarget(16, 16, GSTexture::Format::Color));
    auto vertices = triangle(0x801020e0);
    const u16 indices[] = {0, 1, 2};
    auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
    config.ds = depth.get(); config.depth.zwe = 1;
    for (auto& vertex : vertices) vertex.XYZ.Z = 0x80000000u;
    device.RenderHW(config);
    device.CopyRect(depth.get(), clone.get(), depth->GetRect(), 0, 0);
    for (auto& vertex : vertices) vertex.XYZ.Z = 0xC0000000u;
    device.RenderHW(config);
    device.CopyRect(clone.get(), color.get(), clone->GetRect(), 0, 0);
    compare("GPU_depth_snapshot_survives_later_write", read(device, color.get()), std::vector<u32>(256, 0x3f000000));
}
// Own finite GPU depth-region copies, with analytic raw-f32 expectations.
void depth_region_checks(GSDeviceWGPU& device)
{
    const auto render = [&](GSDevice& backend) {
        std::vector<std::vector<u32>> outputs;
        const auto bits = [](u32 z) {
            const float f = float(z) * 0x1p-32f; u32 value; std::memcpy(&value, &f, 4); return value;
        };
        for (unsigned scale : {1u, 2u, 4u}) for (const auto dimensions : {std::pair{13u, 11u}, std::pair{65u, 9u}}) {
            const auto [logical_width, logical_height] = dimensions;
            const unsigned width = logical_width * scale, height = logical_height * scale;
            const unsigned dw = width + 5 * scale, dh = height + 4 * scale;
            std::unique_ptr<GSTexture> depth(backend.CreateDepthStencil(width, height));
            std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(width, height, GSTexture::Format::Color));
            std::unique_ptr<GSTexture> destination(backend.CreateRenderTarget(dw, dh, GSTexture::Format::DepthColor));
            std::unique_ptr<GSTexture> source_copy(backend.CreateTexture(width, height, 1, GSTexture::Format::DepthColor));
            const GSVector4i rectangles[] = {depth->GetRect(), {0, 0, 1, 1},
                {int(width - 1), int(height - 1), int(width), int(height)},
                {1, 2, int(width - 1), int(height - 1)},
                {int(width / 2 - 1), int(height / 2 - 1), int(width / 2 + 2), int(height / 2 + 2)},
                {0, int(height / 2), int(width), int(height / 2 + 1)},
                {int(width / 2), 0, int(width / 2 + 1), int(height)}};
            for (bool spatial : {false, true}) {
                backend.ClearDepth(depth.get(), 0.375f);
                std::vector<u32> source(width * height, 0x3ec00000);
                if (spatial) {
                    const u32 values[] = {17, 0x00812345, 0x80000000, 0xffffff00};
                    auto vertices = triangle(0x80808080); const u16 indices[] = {0, 1, 2};
                    vertices[1].XYZ.X = width * 32; vertices[2].XYZ.Y = height * 32;
                    auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
                    config.ds = depth.get(); config.depth.zwe = 1;
                    config.cb_vs.vertex_scale = GSVector2(2.0f / (width * 16), 2.0f / (height * 16));
                    for (unsigned quadrant = 0; quadrant < 4; ++quadrant) {
                        for (auto& vertex : vertices) vertex.XYZ.Z = values[quadrant];
                        config.scissor = GSVector4i(quadrant & 1 ? width / 2 : 0,
                            quadrant & 2 ? height / 2 : 0, quadrant & 1 ? width : width / 2,
                            quadrant & 2 ? height : height / 2);
                        config.drawarea = config.scissor; backend.RenderHW(config);
                    }
                    for (unsigned y = 0; y < height; ++y) for (unsigned x = 0; x < width; ++x)
                        source[y * width + x] = bits(values[(y >= height / 2) * 2 + (x >= width / 2)]);
                }
                for (const auto& rectangle : rectangles) for (unsigned offset : {0u, 1u}) for (bool lazy : {false, true}) {
                    const unsigned dx = offset * 3 * scale, dy = offset * 2 * scale;
                    std::vector<u32> expected(dw * dh);
                    if (lazy) backend.ClearRenderTarget(destination.get(), 0);
                    else {
                        for (unsigned y = 0; y < dh; ++y) for (unsigned x = 0; x < dw; ++x) {
                            const float f = float(x + 1 + 31 * (y + 1)) * 0x1p-16f;
                            std::memcpy(&expected[y * dw + x], &f, 4);
                        }
                        require(destination->Update(destination->GetRect(), expected.data(), dw * 4), "upload own R32F destination guards");
                    }
                    backend.CopyRect(depth.get(), destination.get(), rectangle, dx, dy);
                    for (int y = 0; y < rectangle.height(); ++y) for (int x = 0; x < rectangle.width(); ++x)
                        expected[(y + dy) * dw + x + dx] = source[(y + rectangle.y) * width + x + rectangle.x];
                    outputs.push_back(read(backend, destination.get()));
                    compare("depth_region_raw_float_oracle", outputs.back(), expected);
                }
                backend.CopyRect(depth.get(), source_copy.get(), depth->GetRect(), 0, 0);
                outputs.push_back(read(backend, source_copy.get()));
                compare("depth_region_source_unchanged", outputs.back(), source);
            }
        }
        return outputs;
    };
    // Establish the independent Metal/analytic oracle before exercising the
    // candidate's copy contract, including the pre-fix validation rejection.
    auto keep = std::move(g_gs_device);
    std::vector<std::vector<u32>> reference;
    {
        const ScopedGuard restore([&] { if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); } g_gs_device = std::move(keep); });
        g_gs_device.reset(MakeGSDeviceMTL());
        require(g_gs_device && g_gs_device->Create(GSVSyncMode::Disabled, false), "create Metal depth-region oracle");
        reference = render(*g_gs_device);
    }
    const auto candidate = render(device);
    require(candidate.size() == reference.size(), "same depth-region case count");
    for (unsigned i = 0; i < candidate.size(); ++i)
        compare("depth_region_wgpu_vs_Metal", candidate[i], reference[i]);
}

#include "depth_source.inc"
#include "line_aa1.inc"
#include "color_clip.inc"
#include "depth_convert.inc"
#include "presentation.inc"
#include "upload_stream.inc"
#include "pipeline_cache.inc"
#include "render_pass.inc"
#include "depth_gradient.inc"
void frontend_checks(GSDeviceWGPU& device)
{
    require(cpuinfo_initialize(), "initialize GS ISA selection");
    GSConfig.Renderer = GSRendererType::Metal;
    GSConfig.UpscaleMultiplier = 1;
    GSConfig.UserHacks_DisableRenderFixes = true;
    GSConfig.EnableVideoCapture = false; GSConfig.EnableAudioCapture = false;
    ImGui::CreateContext(); ImGui::GetIO().IniFilename = nullptr;
    const ScopedGuard release_context([] { ImGui::DestroyContext(); });
    GSVertexSW::InitStatic();
    unsigned base_target_width = 0, base_target_height = 0;
    auto render = [&](bool software, unsigned scale = 1) {
    GSConfig.UpscaleMultiplier = float(scale);
    GSConfig.Renderer = software ? GSRendererType::SW : GSRendererType::Metal;
    GSPrivRegSet privileged{};
    if (software) g_gs_renderer.reset(MULTI_ISA_SELECT(makeGSRendererSW)(0));
    else g_gs_renderer = std::make_unique<GSRendererHW>();
    const ScopedGuard release_renderer([] {
        GSTextureReplacements::Shutdown();
        if (g_gs_renderer) { g_gs_renderer->Destroy(); g_gs_renderer.reset(); }
    });
    auto& renderer = *g_gs_renderer;
    renderer.SetRegsMem(reinterpret_cast<u8*>(&privileged));
    renderer.ResetPCRTC(); renderer.UpdateRenderFixes(); renderer.Reset(true);
    std::memset(renderer.m_mem.m_vm8, 0, GSLocalMemory::m_vmsize);
    struct alignas(16) Qword { u64 lo, hi; };
    auto ad = [&](std::initializer_list<std::pair<u8, u64>> values) {
        std::vector<Qword> packet{{u64(values.size()) | (1ULL << 15) | (1ULL << 60), GIF_REG_A_D}};
        for (auto [reg, value] : values) packet.push_back({value, reg});
        renderer.Transfer<3>(reinterpret_cast<const u8*>(packet.data()), packet.size());
    };
    const u64 before = device.draw_calls;
    ad({{GIF_A_D_REG_PRMODECONT, 1}, {GIF_A_D_REG_FRAME_1, 1ULL << 16},
        {GIF_A_D_REG_ZBUF_1, 16ULL | (1ULL << 32)}, {GIF_A_D_REG_XYOFFSET_1, 0},
        {GIF_A_D_REG_SCISSOR_1, (63ULL << 16) | (63ULL << 48)},
        {GIF_A_D_REG_TEST_1, 0x30000}, {GIF_A_D_REG_COLCLAMP, 1}, {GIF_A_D_REG_PRIM, 3},
        {GIF_A_D_REG_RGBAQ, 0x801020e0ULL | (0x3f800000ULL << 32)},
        {GIF_A_D_REG_XYZ2, 3 * 16ULL | ((4 * 16ULL) << 16)},
        {GIF_A_D_REG_XYZ2, 27 * 16ULL | ((4 * 16ULL) << 16)},
        {GIF_A_D_REG_XYZ2, 3 * 16ULL | ((28 * 16ULL) << 16)}});
    // VSYNC may retain offscreen work when PCRTC has no active display.
    renderer.Flush(GSState::SAVESTATE);
    if (!software && g_gs_device.get() == &device) {
        require(device.draw_calls > before, "GIF packet reached actual RenderHW");
        if (scale == 1) { base_target_width = device.last_target_width; base_target_height = device.last_target_height; }
        require(device.last_target_width == base_target_width * scale && device.last_target_height == base_target_height * scale,
                "GS target dimensions confirm effective scale");
        std::printf("FRONTEND wgpu scale=%u target=%ux%u FIFO=64x64\n", scale, device.last_target_width, device.last_target_height);
    }
    ad({{GIF_A_D_REG_BITBLTBUF, 1ULL << 16}, {GIF_A_D_REG_TRXPOS, 0},
        {GIF_A_D_REG_TRXREG, 64ULL | (64ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}});
    std::vector<u32> pixels(64 * 64, 0xdeadbeef);
    renderer.InitReadFIFO(reinterpret_cast<u8*>(pixels.data()), pixels.size() / 4);
    renderer.ReadFIFO(reinterpret_cast<u8*>(pixels.data()), pixels.size() / 4);
    return pixels;
    };
    const auto hardware = render(false);
    const u64 hardware_draws = device.draw_calls;
    const auto software = render(true);
    require(device.draw_calls == hardware_draws, "SW oracle is independent of GPU RenderHW");
    GSConfig.Renderer = GSRendererType::Metal;
    // The GS frontend offsets GPU vertices by half a pixel to model integer GS samples.
    // Verify this coverage independently with the untouched upstream SW rasterizer.
    std::vector<u32> expected(64 * 64, 0);
    for (unsigned y = 0; y < 64; y++) for (unsigned x = 0; x < 64; x++)
        if (x >= 3 && y >= 4 && x + y < 31) expected[y * 64 + x] = 0x801020e0;
    compare("pinned_SW_triangle_integer_sample_oracle", software, expected);
    compare("GIF_GSRendererHW_FIFO_matches_pinned_SW_1x", hardware, software);
    for (unsigned scale : {1u, 2u, 4u}) {
        const auto candidate = render(false, scale);
        auto keep_candidate = std::move(g_gs_device);
        const ScopedGuard restore([&] {
            if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); }
            g_gs_device = std::move(keep_candidate);
        });
        g_gs_device.reset(MakeGSDeviceMTL());
        if (!g_gs_device || !g_gs_device->Create(GSVSyncMode::Disabled, false))
            throw std::runtime_error("independent upstream Metal device failed");
        const auto reference = render(false, scale);
        const std::string name = "GSRendererHW_FIFO_wgpu_vs_Metal_" + std::to_string(scale) + "x";
        compare(name.c_str(), candidate, reference);
    }
}

void expanded_frontend_checks(GSDeviceWGPU& device, bool strict_sw_points)
{
    struct Scene { const char* name; unsigned prim, expansion, aa1; bool depth = false, overlap = false; unsigned alpha = 128, depth_profile = 0; };
    const Scene scenes[] = {
        {"point", 0, 1, 0}, {"line", 1, 2, 0}, {"sprite", 6, 3, 0},
        {"AA1_line", 1 | (1u << 7), 4, 1}, {"AA1_triangle", 3 | (1u << 7), 5, 2},
        {"AA1_triangle_Z", 3 | (1u << 7), 5, 3, true},
        {"AA1_triangle_Z_overlap", 3 | (1u << 7), 5, 3, true, true},
        {"AA1_triangle_Z_ABE", 3 | (1u << 7) | (1u << 6), 5, 3, true, true},
        {"AA1_triangle_Z_ABE64", 3 | (1u << 7) | (1u << 6), 5, 3, true, true, 64},
        {"AA1_triangle_Z_slope", 3 | (1u << 7), 5, 3, true, false, 128, 1},
        {"AA1_triangle_Z_slope_overlap", 3 | (1u << 7), 5, 3, true, true, 128, 1},
        {"AA1_triangle_Z_compact", 3 | (1u << 7), 5, 3, true, false, 128, 2},
        {"AA1_triangle_Z_compact_overlap", 3 | (1u << 7), 5, 3, true, true, 128, 2},
        {"AA1_triangle_Z_small", 3 | (1u << 7), 5, 3, true, false, 128, 3},
        {"AA1_triangle_Z_small_overlap", 3 | (1u << 7), 5, 3, true, true, 128, 3},
        {"AA1_line_ABE", 1 | (1u << 7) | (1u << 6), 4, 1},
        {"AA1_line_ABE64", 1 | (1u << 7) | (1u << 6), 4, 1, false, false, 64}};
    struct Output { std::vector<u32> native, physical, depth; };
    ImGui::CreateContext(); ImGui::GetIO().IniFilename = nullptr;
    const ScopedGuard release_context([] { ImGui::DestroyContext(); });
    auto render = [&](const Scene& scene, unsigned scale, bool software = false) {
        GSConfig.Renderer = software ? GSRendererType::SW : GSRendererType::Metal;
        GSConfig.UpscaleMultiplier = float(scale);
        GSConfig.UserHacks_DisableSafeFeatures = false;
        GSPrivRegSet regs{};
        regs.PMODE.EN1 = 1;
        regs.SMODE1.LC = 32; regs.SMODE1.SPML = 2;
        regs.DISP[0].DISPFB.FBW = 1;
        regs.DISP[0].DISPLAY.DW = 63; regs.DISP[0].DISPLAY.DH = 63;
        if (software) g_gs_renderer.reset(MULTI_ISA_SELECT(makeGSRendererSW)(0));
        else g_gs_renderer = std::make_unique<GSRendererHW>();
        const ScopedGuard release_renderer([] {
            GSTextureReplacements::Shutdown();
            if (g_gs_renderer) { g_gs_renderer->Destroy(); g_gs_renderer.reset(); }
        });
        auto& renderer = *g_gs_renderer;
        renderer.SetRegsMem(reinterpret_cast<u8*>(&regs));
        renderer.ResetPCRTC(); renderer.UpdateRenderFixes(); renderer.Reset(true);
        std::memset(renderer.m_mem.m_vm8, 0, GSLocalMemory::m_vmsize);
        struct alignas(16) Qword { u64 lo, hi; };
        auto ad = [&](std::initializer_list<std::pair<u8, u64>> values) {
            std::vector<Qword> packet{{u64(values.size()) | (1ULL << 15) | (1ULL << 60), GIF_REG_A_D}};
            for (auto [reg, value] : values) packet.push_back({value, reg});
            renderer.Transfer<3>(reinterpret_cast<const u8*>(packet.data()), packet.size());
        };
        const unsigned expected_expand = scale == 1 && scene.expansion <= 2 ? 0 : scene.expansion;
        const u64 before_expand = device.expansion_draws[expected_expand];
        const u64 before_aa1 = device.aa1_draws[scene.aa1];
        const u64 rgba = (u64(scene.alpha) << 24) | 0x001020e0ULL | (0x3f800000ULL << 32);
        // Own sloped Z planes exercise the Apple bias before AA1 extrapolates
        // vertex depth. Flat-Z coverage cannot detect that operation order.
        const bool compact = scene.depth_profile >= 2;
        const u64 xs[] = {compact ? 320ULL : 52ULL, compact ? 384ULL : 439ULL, compact ? 320ULL : 71ULL};
        const u64 ys[] = {compact ? 320ULL : 69ULL, compact ? 320ULL : 448ULL, compact ? 384ULL : 471ULL};
        const u64 zs[4][3] = {{0x80000000ULL, 0x80000000ULL, 0x80000000ULL},
            {17, 145, 81}, {0xfffff5, 0xfffff7, 0xfffff9}, {3, 7, 5}};
        const auto* z = zs[scene.depth_profile];
        ad({{GIF_A_D_REG_PRMODECONT, 1}, {GIF_A_D_REG_FRAME_1, 1ULL << 16},
            {GIF_A_D_REG_ZBUF_1, 16ULL | (scene.depth ? 0 : (1ULL << 32))}, {GIF_A_D_REG_XYOFFSET_1, 0},
            {GIF_A_D_REG_SCISSOR_1, (63ULL << 16) | (63ULL << 48)},
            {GIF_A_D_REG_TEST_1, scene.overlap ? 0x50000ULL : 0x30000ULL},
            {GIF_A_D_REG_ALPHA_1, 0x44}, {GIF_A_D_REG_COLCLAMP, 1},
            {GIF_A_D_REG_PRIM, scene.prim}, {GIF_A_D_REG_RGBAQ, rgba},
            {GIF_A_D_REG_XYZ2, xs[0] | (ys[0] << 16) | (z[0] << 32)}});
        if ((scene.prim & 7) != 0)
            ad({{GIF_A_D_REG_XYZ2, xs[1] | (ys[1] << 16) | (z[1] << 32)}});
        if ((scene.prim & 7) == 3)
            ad({{GIF_A_D_REG_XYZ2, xs[2] | (ys[2] << 16) | (z[2] << 32)}});
        if ((scene.prim & 7) == 0) for (unsigned i = 0; i < 16; i++) {
            const u64 x = (8 + (i % 4) * 8) * 16 + (i % 4) * 4;
            const u64 y = (8 + (i / 4) * 8) * 16 + (i / 4) * 4;
            ad({{GIF_A_D_REG_XYZ2, x | (y << 16)}});
        }
        if (scene.overlap) for (unsigned n = 0; n < 2; n++) {
            const unsigned dx = n == 0 ? 96 : 48;
            const unsigned dy = n == 0 ? 32 : 64;
            const u64 rgb = n == 0 ? 0x0060d020ULL : 0x00d04080ULL;
            ad({{GIF_A_D_REG_RGBAQ, (rgba & 0xffffffffff000000ULL) | rgb}});
            for (unsigned v = 0; v < 3; v++) {
                const u64 overlap_z = scene.depth_profile ? z[v] + (n == 0 ? 0 : 2) :
                    (n == 0 ? 0x40000000ULL : 0xc0000000ULL);
                ad({{GIF_A_D_REG_XYZ2, (xs[v] + dx) | ((ys[v] + dy) << 16) | (overlap_z << 32)}});
            }
        }
        renderer.Flush(GSState::SAVESTATE);
        if (!software && g_gs_device.get() == &device) {
            require(device.expansion_draws[expected_expand] > before_expand, "frontend selected expected VS expansion");
            require(device.aa1_draws[scene.aa1] > before_aa1, "frontend selected expected AA1 mode");
        }
        Output pixels;
        if (!software) {
        float actual_scale = 0; int offset = 0;
        auto* output = static_cast<GSRendererHW&>(renderer).GetOutput(0, actual_scale, offset);
        if (!output || actual_scale != scale || offset || output->GetWidth() < int(64 * scale) ||
            output->GetHeight() < int(64 * scale) || output->GetFormat() != GSTexture::Format::Color)
            throw std::runtime_error("expanded frontend physical output contract");
        const GSVector4i rect(0, 0, 64 * scale, 64 * scale);
        auto download = g_gs_device->CreateDownloadTexture(64 * scale, 64 * scale, output->GetFormat());
        download->CopyFromTexture(rect, output, rect, 0, true);
        download->Flush();
        pixels.physical.resize(size_t(64 * scale) * (64 * scale));
        require(download->ReadTexels(rect, pixels.physical.data(), 64 * scale * 4), "read physical expanded target");
        download.reset();
        }
        ad({{GIF_A_D_REG_BITBLTBUF, 1ULL << 16}, {GIF_A_D_REG_TRXPOS, 0},
            {GIF_A_D_REG_TRXREG, 64ULL | (64ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}});
        pixels.native.resize(64 * 64, 0xdeadbeef);
        renderer.InitReadFIFO(reinterpret_cast<u8*>(pixels.native.data()), pixels.native.size() / 4);
        renderer.ReadFIFO(reinterpret_cast<u8*>(pixels.native.data()), pixels.native.size() / 4);
        require(std::any_of(pixels.native.begin(), pixels.native.end(), [](u32 p) { return p != 0; }), "expanded scene produces nonempty FIFO");
        if (scene.depth) {
            ad({{GIF_A_D_REG_BITBLTBUF, (16ULL * 32) | (1ULL << 16) | (0x30ULL << 24)},
                {GIF_A_D_REG_TRXPOS, 0}, {GIF_A_D_REG_TRXREG, 64ULL | (64ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}});
            pixels.depth.resize(64 * 64, 0xdeadbeef);
            renderer.InitReadFIFO(reinterpret_cast<u8*>(pixels.depth.data()), pixels.depth.size() / 4);
            renderer.ReadFIFO(reinterpret_cast<u8*>(pixels.depth.data()), pixels.depth.size() / 4);
        }
        return pixels;
    };
    for (const auto& scene : scenes) for (unsigned scale : {1u, 2u, 4u}) {
        std::printf("EXPANDED_SCENE %s scale=%u\n", scene.name, scale);
        const auto candidate = render(scene, scale);
        if (strict_sw_points && scene.expansion == 1 && scale == 1) {
            const auto software = render(scene, 1, true);
            compare("point_1x_FIFO_wgpu_vs_pinned_SW", candidate.native, software.native);
        }
        auto keep_candidate = std::move(g_gs_device);
        const ScopedGuard restore([&] {
            if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); }
            g_gs_device = std::move(keep_candidate);
        });
        g_gs_device.reset(MakeGSDeviceMTL());
        if (!g_gs_device || !g_gs_device->Create(GSVSyncMode::Disabled, false))
            throw std::runtime_error("expanded reference Metal device failed");
        const auto reference = render(scene, scale);
        const std::string prefix = std::string(scene.name) + "_" + std::to_string(scale) + "x";
        compare((prefix + "_physical_wgpu_vs_Metal").c_str(), candidate.physical, reference.physical);
        compare((prefix + "_FIFO_wgpu_vs_Metal").c_str(), candidate.native, reference.native);
        if (scene.depth) compare((prefix + "_Z_FIFO_wgpu_vs_Metal").c_str(), candidate.depth, reference.depth);
    }
}


void display_checks(GSDeviceWGPU& device)
{
    using Cases = std::vector<std::pair<std::string, std::vector<u32>>>;
    auto render_all = [&]() {
        auto& gpu = *g_gs_device;
        Cases cases;
        for (unsigned scale : {1u, 2u, 4u}) {
            const unsigned width = 16 * scale, height = 12 * scale;
            auto first = pattern(8, 6), second = pattern(8, 6);
            for (unsigned i = 0; i < first.size(); i++) {
                first[i] = (first[i] & 0xffffff) | ((i % 4) * 32 << 24);
                second[i] = ((second[i] ^ 0x005080a0) & 0xffffff) | ((i % 4) * 64 << 24);
            }
            std::unique_ptr<GSTexture> a(gpu.CreateTexture(8, 6, 1, GSTexture::Format::Color));
            std::unique_ptr<GSTexture> b(gpu.CreateTexture(8, 6, 1, GSTexture::Format::Color));
            require(a->Update(a->GetRect(), first.data(), 32), "upload RC1 synthetic pixels");
            require(b->Update(b->GetRect(), second.data(), 32), "upload RC2 synthetic pixels");
            GSVector4 sr[3] = {GSVector4(0, 0, 1, 1), GSVector4(0, 0, 1, 1), GSVector4(0, 0, 1, 1)};
            GSVector4 dr[3] = {GSVector4(2.0f * scale, float(scale), 14.0f * scale, 11.0f * scale),
                GSVector4(0, 0, width, height), GSVector4(0, 0, width, height)};
            for (unsigned bilinear : {0u, 1u}) for (unsigned outputs = 0; outputs < 4; outputs++)
                for (unsigned mode = 0; mode < 8; mode++) for (unsigned alpha : {64u, 255u}) {
                GSConfig.PCRTCOffsets = bilinear;
                GSRegPMODE pmode{}; GSRegEXTBUF extbuf{};
                pmode.EN1 = outputs & 1; pmode.EN2 = (outputs >> 1) & 1;
                pmode.MMOD = mode & 1; pmode.AMOD = (mode >> 1) & 1; pmode.SLBG = (mode >> 2) & 1;
                pmode.ALP = alpha;
                const u32 background = 0x00503010 | (alpha << 24);
                GSTexture* inputs[3] = {pmode.EN1 ? a.get() : nullptr, pmode.EN2 ? b.get() : nullptr, nullptr};
                gpu.Merge(inputs, sr, dr, GSVector2i(width, height), pmode, extbuf, background);
                auto pixels = read(gpu, gpu.GetCurrent());
                if (!outputs || (outputs == 2 && pmode.SLBG))
                    compare("PCRTC_background_integer_oracle", pixels, std::vector<u32>(width * height, background));
                const std::string name = "PCRTC_" + std::to_string(scale) + "x_filter" + std::to_string(bilinear) +
                    "_outputs" + std::to_string(outputs) + "_mode" + std::to_string(mode) + "_alpha" + std::to_string(alpha);
                cases.emplace_back(name, std::move(pixels));
            }
        }
        GSConfig.PCRTCOffsets = false;
        for (unsigned scale : {1u, 2u, 4u}) for (unsigned mode = 0; mode < 4; mode++) {
            const unsigned width = 16 * scale, field_height = 6 * scale;
            std::unique_ptr<GSTexture> source(gpu.CreateTexture(width, field_height, 1, GSTexture::Format::Color));
            GSVector4 sr[3] = {GSVector4(0, 0, 1, 1), {}, {}};
            GSVector4 dr[3] = {GSVector4(0, 0, width, field_height), {}, {}};
            GSRegPMODE pmode{}; GSRegEXTBUF extbuf{};
            pmode.EN1 = 1; pmode.MMOD = 1; pmode.ALP = 255;
            for (unsigned frame = 0; frame < 8; frame++) {
                auto data = pattern(width, field_height);
                for (unsigned y = 0; y < field_height; y++) for (unsigned x = 0; x < width; x++) {
                    auto& p = data[y * width + x];
                    p = (p & 0xffffff) | 0xff000000;
                    if (x >= width / 2) p ^= ((frame / 2) & 1) ? 0x0050a020 : 0;
                }
                require(source->Update(source->GetRect(), data.data(), width * 4), "upload interlace field");
                GSTexture* inputs[3] = {source.get(), nullptr, nullptr};
                gpu.Merge(inputs, sr, dr, GSVector2i(width, field_height), pmode, extbuf, 0xff503010);
                gpu.Interlace(GSVector2i(width, field_height * 2), frame & 1, mode, float(scale));
                if (frame >= 4) {
                    require(gpu.GetCurrent()->GetSize() == GSVector2i(width, field_height * 2), "interlaced output dimensions");
                    const std::string name = "interlace_mode" + std::to_string(mode) + "_" + std::to_string(scale) +
                        "x_frame" + std::to_string(frame);
                    cases.emplace_back(name, read(gpu, gpu.GetCurrent()));
                }
            }
        }
        return cases;
    };
    const auto candidate = render_all();
    auto keep_candidate = std::move(g_gs_device);
    const ScopedGuard restore([&] {
        if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); }
        g_gs_device = std::move(keep_candidate);
    });
    g_gs_device.reset(MakeGSDeviceMTL());
    if (!g_gs_device || !g_gs_device->Create(GSVSyncMode::Disabled, false))
        throw std::runtime_error("display reference Metal device failed");
    const auto reference = render_all();
    require(candidate.size() == reference.size(), "same display cases reached both devices");
    for (unsigned i = 0; i < candidate.size(); i++) {
        require(candidate[i].first == reference[i].first, "same display case order");
        compare((candidate[i].first + "_wgpu_vs_Metal").c_str(), candidate[i].second, reference[i].second);
    }
}

}

int main(int argc, char** argv)
{
    bool strict_sw_points = false, strict_metal_clear = false;
#ifdef PS2_RELOADED_GS_WGPU_EMBEDDED_SHADERS
    constexpr int paths = 1;
#else
    constexpr int paths = 3;
#endif
    if (argc < paths + 1) return 2;
    for (int i = paths + 1; i < argc; i++) {
        const std::string option(argv[i]);
        if (option == "--strict-sw-points" && !strict_sw_points) strict_sw_points = true;
        else if (option == "--strict-metal-colclip-clear" && !strict_metal_clear) strict_metal_clear = true;
        else return 2;
    }
#ifdef PS2_RELOADED_GS_WGPU_EMBEDDED_SHADERS
    const std::string source = gswgpu::resources::tfx, convert = gswgpu::resources::convert;
    const std::string merge = gswgpu::resources::merge, interlace = gswgpu::resources::interlace;
    const char* metal_resources = argv[1];
#else
    std::ifstream stream(argv[1], std::ios::binary);
    if (!stream) return 2;
    const std::string source{std::istreambuf_iterator<char>(stream), {}};
    std::ifstream convert_stream(argv[2], std::ios::binary);
    if (!convert_stream) return 2;
    const std::string convert{std::istreambuf_iterator<char>(convert_stream), {}};
    const char* metal_resources = argv[3];
#endif
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
    ps2::host::AutoreleasePool pool;
    EmuFolders::Resources = metal_resources;
    ProbeContext gpu;
    gswgpu::Context context(gpu.instance, gpu.adapter, gpu.device);
    try {
#ifndef PS2_RELOADED_GS_WGPU_EMBEDDED_SHADERS
        const auto shader_directory = std::filesystem::path(argv[2]).parent_path();
        auto read_shader = [&](const char* name) {
            std::ifstream input(shader_directory / name, std::ios::binary);
            if (!input) throw std::runtime_error("display shader source missing");
            return std::string{std::istreambuf_iterator<char>(input), {}};
        };
        const auto merge = read_shader("merge-wgpu.glsl"), interlace = read_shader("interlace-wgpu.glsl");
#endif
        feature_contract_checks(gpu, source, convert, merge, interlace);
        GSConfig.HWAA1 = true;
#ifdef PS2_RELOADED_GS_WGPU_EMBEDDED_SHADERS
        g_gs_device = std::make_unique<GSDeviceWGPU>(context, RenderAPI::Metal);
#else
        g_gs_device = std::make_unique<GSDeviceWGPU>(context, RenderAPI::Metal, source, convert, merge, interlace);
#endif
        const ScopedGuard release([] { g_gs_device.reset(); release_gs_host_memory(); });
        auto& device = *static_cast<GSDeviceWGPU*>(g_gs_device.get());
        require(device.Create(GSVSyncMode::Disabled, false), "create actual GS device");
        pipeline_cache_checks(device);
        render_pass_checks(device);
        texture_checks(device);
        for (unsigned scale : {1u, 2u, 4u}) draw_checks(device, scale);
        sampler_checks(device);
        sampler_reuse_checks(device);
        feedback_reuse_checks(device);
        depth_copy_checks(device);
        depth_region_checks(device);
        aa1_coordinate_checks(device);
        frontend_checks(device);
        aem_checks(device);
        fragment_depth_checks(device);
        depth_gradient_checks(device, gpu.adapter);
        alpha_pass_checks(device);
        depth_source_checks(device);
        color_clip_checks(device, strict_metal_clear);
        depth_conversion_checks(device);
        expanded_frontend_checks(device, strict_sw_points);
        display_checks(device);
        presentation_checks(device);
        upload_stream_checks(device);
        device.Wait();
        for (unsigned i = 0; i < unsigned(ShaderConvert::Count); i++)
            if (device.conversion_draws[i]) std::printf("CONVERTER %s draws=%llu\n",
                ShaderConvertName(ShaderConvert(i)), device.conversion_draws[i]);
        std::printf("RESULT checks=%u failures=%u RenderHW_draws=%llu feedback_copies=%llu pipelines=%llu\n", checks, failures,
                    device.draw_calls, device.feedback_copies, device.pipeline_creations);
        std::puts("EXPLICIT_STOP: actual GSDeviceWGPU fixture completed");
        return failures ? 1 : 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAILED: %s\n", error.what());
        return 1;
    }
}
