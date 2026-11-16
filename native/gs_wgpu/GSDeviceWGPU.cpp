// SPDX-FileCopyrightText: 2002-2026 PCSX2 Dev Team
// SPDX-License-Identifier: GPL-3.0+
// Utility quad/sampler mappings derive from pinned GSDeviceVK; wgpu interface is new.
#include "GSDeviceWGPU.h"
#include "common/ScopedGuard.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <optional>
#include <sstream>
#include "imgui.h"

#include "selector_macros.inc"

namespace {
WGPUTextureFormat texture_format(GSTexture::Format format)
{
    switch (format) {
    case GSTexture::Format::Color: return WGPUTextureFormat_RGBA8Unorm;
    case GSTexture::Format::ColorHQ: return WGPUTextureFormat_RGB10A2Unorm;
    case GSTexture::Format::ColorHDR: return WGPUTextureFormat_RGBA16Float;
    case GSTexture::Format::ColorClip: return WGPUTextureFormat_RGBA16Unorm;
    case GSTexture::Format::DepthStencil: return WGPUTextureFormat_Depth32FloatStencil8;
    case GSTexture::Format::DepthColor: return WGPUTextureFormat_R32Float;
    case GSTexture::Format::UNorm8: return WGPUTextureFormat_R8Unorm;
    case GSTexture::Format::UInt16: return WGPUTextureFormat_R16Uint;
    case GSTexture::Format::UInt32: return WGPUTextureFormat_R32Uint;
    case GSTexture::Format::PrimID: return WGPUTextureFormat_R32Float;
    default: GSDeviceWGPU::Unsupported("texture format");
    }
}
bool unfilterable_source(const GSHWDrawConfig& config)
{
    if (!config.tex) return false;
    const auto format = static_cast<const GSTextureWGPU*>(config.tex)->native_format;
    return format == WGPUTextureFormat_Depth32FloatStencil8 || format == WGPUTextureFormat_R32Float;
}
void check_rectangle(const GSVector4i& r, int width, int height)
{
    if (r.x < 0 || r.y < 0 || r.z <= r.x || r.w <= r.y || r.z > width || r.w > height)
        throw std::runtime_error("GSDeviceWGPU rectangle outside texture");
}
WGPUBuffer make_buffer(GSDeviceWGPU& owner, const void* data, size_t bytes, WGPUBufferUsage usage)
{
    auto descriptor = WGPU_BUFFER_DESCRIPTOR_INIT;
    descriptor.size = (bytes + 3) & ~size_t(3);
    descriptor.usage = usage | WGPUBufferUsage_CopyDst;
    auto result = wgpuDeviceCreateBuffer(owner.context.device, &descriptor);
    if (data && descriptor.size == bytes) wgpuQueueWriteBuffer(owner.queue, result, 0, data, bytes);
    else if (data) {
        std::vector<u8> padded(descriptor.size);
        std::memcpy(padded.data(), data, bytes);
        wgpuQueueWriteBuffer(owner.queue, result, 0, padded.data(), padded.size());
    }
    return result;
}
WGPUShaderModule shader(GSDeviceWGPU& owner, const std::string& text, WGPUShaderStage stage)
{
    WGPUShaderSourceGLSL glsl{};
    glsl.chain.sType = WGPUSType(WGPUSType_ShaderSourceGLSL);
    glsl.stage = stage;
    glsl.code = {text.data(), text.size()};
    auto descriptor = WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
    descriptor.nextInChain = &glsl.chain;
    return wgpuDeviceCreateShaderModule(owner.context.device, &descriptor);
}
void wait_map(GSDeviceWGPU& owner, gswgpu::AsyncResult<WGPUMapAsyncStatus>& result)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!result.done.load(std::memory_order_acquire)) {
        if (std::chrono::steady_clock::now() > deadline) {
            std::fputs("GSDeviceWGPU map deadline\n", stderr);
            std::_Exit(3);
        }
        wgpuDevicePoll(owner.context.device, false, nullptr);
        wgpuInstanceProcessEvents(owner.context.instance);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}
}

[[noreturn]] void GSDeviceWGPU::Unsupported(const char* operation)
{
    throw std::runtime_error(std::string("GSDeviceWGPU unimplemented: ") + operation);
}
void GSDeviceWGPU::Validate(const char* operation)
{
    const auto error = context.end_scope();
    if (error.status != WGPUPopErrorScopeStatus_Success || error.type != WGPUErrorType_NoError)
        throw std::runtime_error(std::string(operation) + ": " + error.message);
}

GSTextureWGPU::GSTextureWGPU(GSDeviceWGPU& device, Usage usage, int width, int height,
                           int levels, Format format) : owner(device)
{
    if (width < 1 || height < 1 || levels < 1 || !ValidateUsageAndFormat(usage, format))
        throw std::runtime_error("GSDeviceWGPU invalid texture dimensions or usage");
    m_size = GSVector2i(width, height);
    m_mipmap_levels = levels;
    m_usage = usage;
    m_format = format;
    native_format = texture_format(format);
    owner.context.begin_scope();
    auto descriptor = WGPU_TEXTURE_DESCRIPTOR_INIT;
    descriptor.size = {u32(width), u32(height), 1};
    descriptor.mipLevelCount = levels;
    descriptor.format = native_format;
    descriptor.usage = WGPUTextureUsage_CopySrc | WGPUTextureUsage_CopyDst | WGPUTextureUsage_TextureBinding;
    if (IsRenderTargetOrDepthStencil()) descriptor.usage |= WGPUTextureUsage_RenderAttachment;
    texture = wgpuDeviceCreateTexture(owner.context.device, &descriptor);
    view = wgpuTextureCreateView(texture, nullptr);
    if (IsDepthStencil()) {
        auto sampled = WGPU_TEXTURE_VIEW_DESCRIPTOR_INIT;
        sampled.aspect = WGPUTextureAspect_DepthOnly;
        sampled.format = WGPUTextureFormat_Depth32Float;
        sample_view = wgpuTextureCreateView(texture, &sampled);
    } else {
        sample_view = view;
        wgpuTextureViewAddRef(sample_view);
    }
    owner.Validate("create GS texture");
    owner.texture_creations++;
}
GSTextureWGPU::~GSTextureWGPU()
{
    if (sample_view) wgpuTextureViewRelease(sample_view);
    if (view) wgpuTextureViewRelease(view);
    if (texture) wgpuTextureRelease(texture);
}
void GSTextureWGPU::CommitClear()
{
    if (m_state != State::Cleared) return;
    if (!IsRenderTargetOrDepthStencil()) GSDeviceWGPU::Unsupported("clear sampled-only texture");
    owner.context.begin_scope();
    auto descriptor = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
    auto color = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
    auto depth = WGPU_RENDER_PASS_DEPTH_STENCIL_ATTACHMENT_INIT;
    if (IsDepthStencil()) {
        depth.view = view;
        depth.depthLoadOp = WGPULoadOp_Clear;
        depth.depthStoreOp = WGPUStoreOp_Store;
        depth.depthClearValue = GetClearDepth();
        depth.stencilLoadOp = WGPULoadOp_Clear;
        depth.stencilStoreOp = WGPUStoreOp_Store;
        depth.stencilClearValue = 0;
        descriptor.depthStencilAttachment = &depth;
    } else {
        const GSVector4 value = GetFormat() == Format::ColorClip ?
            GSVector4::rgba32(GetClearColor()) / GSVector4(65535.0f, 65535.0f, 65535.0f, 255.0f) : GetClearForFormat();
        color.view = view;
        color.loadOp = WGPULoadOp_Clear;
        color.storeOp = WGPUStoreOp_Store;
        color.clearValue = {value.x, value.y, value.z, value.w};
        descriptor.colorAttachmentCount = 1;
        descriptor.colorAttachments = &color;
    }
    auto pass = wgpuCommandEncoderBeginRenderPass(owner.Encoder(), &descriptor);
    wgpuRenderPassEncoderEnd(pass);
    wgpuRenderPassEncoderRelease(pass);
    owner.Validate("commit lazy GS clear");
    m_state = State::Dirty;
}
bool GSTextureWGPU::Update(const GSVector4i& rectangle, const void* data, int pitch, int level)
{
    if (level < 0 || level >= m_mipmap_levels || !data) return false;
    check_rectangle(rectangle, std::max(1, m_size.x >> level), std::max(1, m_size.y >> level));
    if (IsDepthStencil()) GSDeviceWGPU::Unsupported("depth texture upload");
    const unsigned row_bytes = CalcUploadPitch(rectangle.width());
    if (pitch < int(row_bytes)) return false;
    const bool complete = level == 0 && rectangle.eq(GetRect());
    if (!complete) CommitClear();
    // Queue writes must not overtake earlier draws which read or write this texture.
    owner.Flush();
    owner.context.begin_scope();
    auto destination = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
    destination.texture = texture;
    destination.mipLevel = level;
    destination.origin = {u32(rectangle.x), u32(rectangle.y), 0};
    auto layout = WGPU_TEXEL_COPY_BUFFER_LAYOUT_INIT;
    layout.bytesPerRow = pitch;
    layout.rowsPerImage = rectangle.height();
    const WGPUExtent3D size{u32(rectangle.width()), u32(rectangle.height()), 1};
    wgpuQueueWriteTexture(owner.queue, &destination, data,
                         size_t(pitch) * (rectangle.height() - 1) + row_bytes, &layout, &size);
    owner.Validate("upload GS texture");
    m_state = State::Dirty;
    return true;
}
bool GSTextureWGPU::Map(GSMap& result, const GSVector4i* rectangle, int level)
{
    if (mapped || level < 0 || level >= m_mipmap_levels) return false;
    mapped_rectangle = rectangle ? *rectangle : GSVector4i(0, 0, std::max(1, m_size.x >> level), std::max(1, m_size.y >> level));
    check_rectangle(mapped_rectangle, std::max(1, m_size.x >> level), std::max(1, m_size.y >> level));
    const unsigned pitch = CalcUploadPitch(mapped_rectangle.width());
    upload.resize(size_t(pitch) * mapped_rectangle.height());
    result = {upload.data(), int(pitch)};
    mapped_layer = level;
    mapped = true;
    return true;
}
void GSTextureWGPU::Unmap()
{
    if (!mapped) return;
    mapped = false;
    if (!Update(mapped_rectangle, upload.data(), CalcUploadPitch(mapped_rectangle.width()), mapped_layer))
        throw std::runtime_error("GSDeviceWGPU mapped upload failed");
}
void GSTextureWGPU::GenerateMipmap() { GSDeviceWGPU::Unsupported("mipmap generation"); }

GSDeviceWGPU::GSDeviceWGPU(gswgpu::Context& ctx, RenderAPI api, std::string source, std::string convert,
                         std::string merge, std::string interlace)
    : context(ctx), render_api(api), tfx_source(std::move(source)), convert_source(std::move(convert)),
      merge_source(std::move(merge)), interlace_source(std::move(interlace)) {}
GSDeviceWGPU::~GSDeviceWGPU()
{
    try { Destroy(); }
    catch (const std::exception& error) { std::fprintf(stderr, "GSDeviceWGPU destroy: %s\n", error.what()); std::abort(); }
}
bool GSDeviceWGPU::Create(GSVSyncMode mode, bool throttle)
{
    if (queue) throw std::runtime_error("GSDeviceWGPU already created");
    const std::pair<WGPUFeatureName, const char*> required[] = {
        {WGPUFeatureName_Depth32FloatStencil8, "Depth32FloatStencil8"},
        {WGPUFeatureName_DualSourceBlending, "DualSourceBlending"},
        {WGPUFeatureName(WGPUNativeFeature_TextureFormat16bitNorm), "TextureFormat16bitNorm"},
        {WGPUFeatureName(WGPUNativeFeature_TextureAdapterSpecificFormatFeatures), "TextureAdapterSpecificFormatFeatures"}};
    for (const auto& [feature, name] : required)
        if (!wgpuDeviceHasFeature(context.device, feature))
            throw std::runtime_error(std::string("GSDeviceWGPU requires ") + name);
    if (!GSDevice::Create(mode, throttle) || !AcquireWindow(false)) return false;
    m_name = "GSDeviceWGPU";
    WGPULimits limits = WGPU_LIMITS_INIT;
    if (wgpuDeviceGetLimits(context.device, &limits) != WGPUStatus_Success) return false;
    m_max_texture_size = limits.maxTextureDimension2D;
    m_features.multidraw_fb_copy = true;
    m_features.vs_expand = true;
    m_features.depth_feedback = true;
    m_features.aa1 = GSConfig.HWAA1;
    // Stencil/PrimID remain outside this implementation phase.
    expansion_indices.resize(EXPAND_BUFFER_SIZE / sizeof(u16));
    GenerateExpansionIndexBuffer(expansion_indices.data());
    queue = wgpuDeviceGetQueue(context.device);
    uploads = std::make_unique<gswgpu::UploadStream>(context.device, queue);
    context.begin_scope();
    WGPUBindGroupLayoutEntry uniforms[5] = {WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT, WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT,
        WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT, WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT, WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT};
    for (unsigned i = 0; i < 2; i++) {
        uniforms[i].binding = i;
        uniforms[i].visibility = i ? WGPUShaderStage_Fragment : WGPUShaderStage_Vertex;
        uniforms[i].buffer.type = WGPUBufferBindingType_Uniform;
        uniforms[i].buffer.minBindingSize = i ? sizeof(GSHWDrawConfig::PSConstantBuffer) : sizeof(GSHWDrawConfig::VSConstantBuffer);
    }
    auto descriptor = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
    for (unsigned i = 2; i < 5; i++) {
        uniforms[i].binding = i; uniforms[i].visibility = WGPUShaderStage_Vertex;
        uniforms[i].buffer.type = i == 4 ? WGPUBufferBindingType_Uniform : WGPUBufferBindingType_ReadOnlyStorage;
        uniforms[i].buffer.minBindingSize = i == 4 ? sizeof(GSHWDrawConfig::VSPushConstants) : (i == 2 ? sizeof(GSVertex) : sizeof(u32));
    }
    descriptor.entryCount = 5;
    descriptor.entries = uniforms;
    constants_layout = wgpuDeviceCreateBindGroupLayout(context.device, &descriptor);
    WGPUBindGroupLayoutEntry textures[5] = {WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT, WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT,
        WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT, WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT, WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT};
    for (unsigned i = 0; i < 2; i++) {
        textures[i].binding = i ? 2 : 0;
        textures[i].visibility = WGPUShaderStage_Fragment;
        textures[i].texture.sampleType = WGPUTextureSampleType_Float;
        textures[i].texture.viewDimension = WGPUTextureViewDimension_2D;
    }
    textures[2].binding = 8;
    textures[2].visibility = WGPUShaderStage_Fragment;
    textures[2].sampler.type = WGPUSamplerBindingType_Filtering;
    for (unsigned i = 3; i < 5; i++) {
        textures[i].binding = i == 3 ? 4 : 1; textures[i].visibility = WGPUShaderStage_Fragment;
        textures[i].texture.sampleType = i == 3 ? WGPUTextureSampleType_UnfilterableFloat : WGPUTextureSampleType_Float;
        textures[i].texture.viewDimension = WGPUTextureViewDimension_2D;
    }
    descriptor.entryCount = 5;
    descriptor.entries = textures;
    for (unsigned nonfiltering = 0; nonfiltering < 2; nonfiltering++) {
        textures[0].texture.sampleType = nonfiltering ? WGPUTextureSampleType_UnfilterableFloat : WGPUTextureSampleType_Float;
        textures[2].sampler.type = nonfiltering ? WGPUSamplerBindingType_NonFiltering : WGPUSamplerBindingType_Filtering;
        textures_layout[nonfiltering] = wgpuDeviceCreateBindGroupLayout(context.device, &descriptor);
        const WGPUBindGroupLayout layouts[] = {constants_layout, textures_layout[nonfiltering]};
        auto pipeline = WGPU_PIPELINE_LAYOUT_DESCRIPTOR_INIT;
        pipeline.bindGroupLayoutCount = 2;
        pipeline.bindGroupLayouts = layouts;
        pipeline_layout[nonfiltering] = wgpuDeviceCreatePipelineLayout(context.device, &pipeline);
    }
    Validate("create GS binding layouts");
    dummy = std::make_unique<GSTextureWGPU>(*this, GSTexture::Texture, 1, 1, 1, GSTexture::Format::Color);
    const u32 zero = 0;
    dummy->Update(GSVector4i(0, 0, 1, 1), &zero, 4, 0);
    dummy_depth = std::make_unique<GSTextureWGPU>(*this, GSTexture::Texture, 1, 1, 1, GSTexture::Format::DepthColor);
    dummy_depth->Update(GSVector4i(0, 0, 1, 1), &zero, 4, 0);
    return true;
}
void GSDeviceWGPU::Destroy()
{
    if (!queue) return;
    Flush();
    Wait();
    DestroySurface();
    if (auto* pending = GetColorClipTexture()) { SetColorClipTexture(nullptr); Recycle(pending); }
    GSDevice::Destroy();
    dummy.reset();
    dummy_depth.reset();
    expansion_indices.clear();
    uploads.reset();
    for (const auto& [key, pipeline] : pipelines) wgpuRenderPipelineRelease(pipeline);
    pipelines.clear();
    for (const auto& [key, module] : vertex_shaders) wgpuShaderModuleRelease(module);
    for (const auto& [key, module] : fragment_shaders) wgpuShaderModuleRelease(module);
    vertex_shaders.clear(); fragment_shaders.clear();
    ClearSamplerCache();
    for (auto& layout : pipeline_layout) { if (layout) wgpuPipelineLayoutRelease(layout); layout = nullptr; }
    for (auto& layout : textures_layout) { if (layout) wgpuBindGroupLayoutRelease(layout); layout = nullptr; }
    if (constants_layout) wgpuBindGroupLayoutRelease(constants_layout);
    constants_layout = nullptr;
    wgpuQueueRelease(queue);
    queue = nullptr;
}
void GSDeviceWGPU::ClearSamplerCache()
{
    for (auto& sampler : sampler_cache) {
        if (sampler) wgpuSamplerRelease(sampler);
        sampler = nullptr;
    }
}
WGPUSampler GSDeviceWGPU::Sampler(const WGPUSamplerDescriptor& sd)
{
    // Undefined filter/address sentinels have the documented nearest/clamp defaults.
    // Only this finite GS descriptor domain is cacheable.
    const bool eligible = !sd.nextInChain && (sd.addressModeW == WGPUAddressMode_Undefined || sd.addressModeW == WGPUAddressMode_ClampToEdge) &&
        (sd.addressModeU == WGPUAddressMode_Undefined || sd.addressModeU == WGPUAddressMode_ClampToEdge || sd.addressModeU == WGPUAddressMode_Repeat) &&
        (sd.addressModeV == WGPUAddressMode_Undefined || sd.addressModeV == WGPUAddressMode_ClampToEdge || sd.addressModeV == WGPUAddressMode_Repeat) &&
        (sd.magFilter == WGPUFilterMode_Undefined || sd.magFilter == WGPUFilterMode_Linear || sd.magFilter == WGPUFilterMode_Nearest) &&
        (sd.minFilter == WGPUFilterMode_Undefined || sd.minFilter == WGPUFilterMode_Linear || sd.minFilter == WGPUFilterMode_Nearest) &&
        (sd.mipmapFilter == WGPUMipmapFilterMode_Undefined || sd.mipmapFilter == WGPUMipmapFilterMode_Linear || sd.mipmapFilter == WGPUMipmapFilterMode_Nearest) &&
        sd.lodMinClamp == 0.f && (sd.lodMaxClamp == .25f || sd.lodMaxClamp == 32.f) &&
        sd.compare == WGPUCompareFunction_Undefined && sd.maxAnisotropy == 1;
    const unsigned key = unsigned(sd.magFilter == WGPUFilterMode_Linear) |
        (unsigned(sd.minFilter == WGPUFilterMode_Linear) << 1) |
        (unsigned(sd.mipmapFilter == WGPUMipmapFilterMode_Linear) << 2) |
        (unsigned(sd.addressModeU == WGPUAddressMode_Repeat) << 3) |
        (unsigned(sd.addressModeV == WGPUAddressMode_Repeat) << 4) |
        (unsigned(sd.lodMaxClamp == 32.f) << 5);
    if (eligible && sampler_cache[key]) {
        wgpuSamplerAddRef(sampler_cache[key]); return sampler_cache[key];
    }
    auto sampler = wgpuDeviceCreateSampler(context.device, &sd); sampler_creations++;
    if (eligible) {
        sampler_cache[key] = sampler; wgpuSamplerAddRef(sampler);
    }
    return sampler; // Caller owns one reference on both paths.
}
WGPUCommandEncoder GSDeviceWGPU::Encoder()
{
    // Non-HW commands (copies, clears, utilities and downloads) are barriers.
    EndHWPass();
    if (!encoder) encoder = wgpuDeviceCreateCommandEncoder(context.device, nullptr);
    return encoder;
}
void GSDeviceWGPU::EndHWPass()
{
    if (!hardware_pass) return;
    context.begin_scope();
    wgpuRenderPassEncoderEnd(hardware_pass);
    wgpuRenderPassEncoderRelease(hardware_pass);
    hardware_pass = nullptr;
    if (pass_color) wgpuTextureViewRelease(pass_color);
    if (pass_depth) wgpuTextureViewRelease(pass_depth);
    pass_color = nullptr; pass_depth = nullptr;
    Validate("end GS hardware pass");
}
WGPURenderPassEncoder GSDeviceWGPU::BeginHWPass(WGPUTextureView color, WGPUTextureView depth)
{
    if (hardware_pass && pass_color == color && pass_depth == depth) return hardware_pass;
    const auto commands = Encoder(); // Ends a pass with different attachments.
    auto descriptor = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
    auto color_attachment = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
    if (color) {
        color_attachment.view = color;
        color_attachment.loadOp = WGPULoadOp_Load; color_attachment.storeOp = WGPUStoreOp_Store;
        descriptor.colorAttachmentCount = 1; descriptor.colorAttachments = &color_attachment;
    }
    auto depth_attachment = WGPU_RENDER_PASS_DEPTH_STENCIL_ATTACHMENT_INIT;
    if (depth) {
        depth_attachment.view = depth;
        depth_attachment.depthLoadOp = WGPULoadOp_Load; depth_attachment.depthStoreOp = WGPUStoreOp_Store;
        depth_attachment.stencilLoadOp = WGPULoadOp_Load; depth_attachment.stencilStoreOp = WGPUStoreOp_Store;
        descriptor.depthStencilAttachment = &depth_attachment;
    }
    hardware_pass = wgpuCommandEncoderBeginRenderPass(commands, &descriptor);
    // Retained keys also prevent handle-address reuse if a texture is recycled
    // while its encoded pass still owns the attachment.
    pass_color = color; pass_depth = depth;
    if (color) wgpuTextureViewAddRef(color);
    if (depth) wgpuTextureViewAddRef(depth);
    hardware_passes++;
    return hardware_pass;
}
void GSDeviceWGPU::Flush()
{
    EndHWPass();
    if (!encoder) return;
    context.begin_scope();
    auto commands = wgpuCommandEncoderFinish(encoder, nullptr);
    wgpuCommandEncoderRelease(encoder);
    encoder = nullptr;
    uploads->submit(commands);
    wgpuCommandBufferRelease(commands);
    Validate("submit GS commands");
}
void GSDeviceWGPU::Wait()
{
    Flush();
    gswgpu::AsyncResult<WGPUQueueWorkDoneStatus> result;
    auto callback = WGPU_QUEUE_WORK_DONE_CALLBACK_INFO_INIT;
    callback.mode = WGPUCallbackMode_AllowSpontaneous;
    callback.userdata1 = &result;
    callback.callback = [](WGPUQueueWorkDoneStatus status, WGPUStringView, void* output, void*) {
        auto& result = *static_cast<gswgpu::AsyncResult<WGPUQueueWorkDoneStatus>*>(output);
        result.value = status;
        result.done.store(true, std::memory_order_release);
    };
    wgpuQueueOnSubmittedWorkDone(queue, callback);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!result.done.load(std::memory_order_acquire)) {
        if (std::chrono::steady_clock::now() > deadline) { std::fputs("GS queue deadline\n", stderr); std::_Exit(3); }
        wgpuDevicePoll(context.device, false, nullptr);
        wgpuInstanceProcessEvents(context.instance);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    if (result.value != WGPUQueueWorkDoneStatus_Success) throw std::runtime_error("GS queue completion failed");
}
void GSDeviceWGPU::SetVSyncMode(GSVSyncMode mode, bool throttle)
{
    m_vsync_mode = mode;
    m_allow_present_throttle = throttle;
}
void GSDeviceWGPU::ResizeWindow(u32 width, u32 height, float scale)
{
    m_window_info.surface_width = width;
    m_window_info.surface_height = height;
    m_window_info.surface_scale = scale;
}
void GSDeviceWGPU::DestroySurface()
{
    Flush();
    if (presenter) presenter->finish(false);
    present_target = {}; presenter = nullptr;
    context.presentation = nullptr;
}
GSDevice::PresentResult GSDeviceWGPU::BeginPresent(bool skip)
{
    if (presenter) throw std::runtime_error("GS presentation already active");
    // Match native GS/Metal: normal GS and present work share one submission.
    // A skipped frame must still submit GS work for the audio/window contract.
    if (skip || !HasSurface()) { Flush(); return PresentResult::FrameSkipped; }
    auto* output = context.presentation;
    const auto target = output->acquire();
    if (!target.view && !target.texture) { Flush(); return PresentResult::FrameSkipped; }
    presenter = output; present_target = target;
    try {
        if (!target.texture || !target.view || !target.width || !target.height ||
            (target.format != WGPUTextureFormat_RGBA8Unorm && target.format != WGPUTextureFormat_BGRA8Unorm))
            throw std::runtime_error("GS host presentation target is invalid");
        context.begin_scope();
        auto color = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
        color.view = target.view; color.loadOp = WGPULoadOp_Clear; color.storeOp = WGPUStoreOp_Store;
        color.clearValue = {0, 0, 0, 1};
        auto descriptor = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
        descriptor.colorAttachmentCount = 1; descriptor.colorAttachments = &color;
        auto pass = wgpuCommandEncoderBeginRenderPass(Encoder(), &descriptor);
        wgpuRenderPassEncoderEnd(pass); wgpuRenderPassEncoderRelease(pass);
        Validate("GS presentation clear");
    } catch (...) {
        presenter->finish(false); presenter = nullptr; present_target = {};
        Flush();
        throw;
    }
    return PresentResult::OK;
}
void GSDeviceWGPU::EndPresent()
{
    if (!presenter) throw std::runtime_error("GS presentation is not active");
    ImGui::Render(); // The host has no GS-owned UI; finish the upstream frame.
    Flush();
    presenter->finish(true); presenter = nullptr; present_target = {};
    presented_frames++;
}
GSTexture* GSDeviceWGPU::CreateSurface(GSTexture::Usage usage, int width, int height, int levels, GSTexture::Format format)
{
    return new GSTextureWGPU(*this, usage, width, height, levels, format);
}
void GSDeviceWGPU::CopyRect(GSTexture* source, GSTexture* destination,
                          const GSVector4i& r, u32 x, u32 y)
{
    auto& src = *static_cast<GSTextureWGPU*>(source);
    auto& dst = *static_cast<GSTextureWGPU*>(destination);
    check_rectangle(r, src.GetWidth(), src.GetHeight());
    const GSVector4i drc(x, y, x + r.width(), y + r.height());
    check_rectangle(drc, dst.GetWidth(), dst.GetHeight());
    const bool depth_transfer = src.IsDepthStencil() && dst.GetFormat() == GSTexture::Format::DepthColor;
    if (depth_transfer) {
        src.CommitClear();
        if (!drc.eq(dst.GetRect())) dst.CommitClear();
        // WebGPU depth copies require the complete source subresource. Select
        // the requested raw f32 region in the buffer-to-R32F leg instead.
        context.begin_scope();
        const u32 pitch = (u32(src.GetWidth()) * 4 + 255) & ~255u;
        auto scratch = make_buffer(*this, nullptr, size_t(pitch) * src.GetHeight(), WGPUBufferUsage_CopySrc);
        const ScopedGuard release([&] { wgpuBufferRelease(scratch); });
        auto from = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
        from.texture = src.texture; from.aspect = WGPUTextureAspect_DepthOnly;
        auto bytes = WGPU_TEXEL_COPY_BUFFER_INFO_INIT;
        bytes.buffer = scratch; bytes.layout.bytesPerRow = pitch; bytes.layout.rowsPerImage = src.GetHeight();
        auto to = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
        to.texture = dst.texture; to.origin = {x, y, 0};
        to.aspect = dst.IsDepthStencil() ? WGPUTextureAspect_DepthOnly : WGPUTextureAspect_All;
        const WGPUExtent3D source_size{u32(src.GetWidth()), u32(src.GetHeight()), 1};
        const WGPUExtent3D size{u32(r.width()), u32(r.height()), 1};
        wgpuCommandEncoderCopyTextureToBuffer(Encoder(), &from, &bytes, &source_size);
        bytes.layout.offset = size_t(r.y) * pitch + size_t(r.x) * 4;
        wgpuCommandEncoderCopyBufferToTexture(Encoder(), &bytes, &to, &size);
        Validate("GPU depth/R32F byte transfer");
        dst.MarkDirty();
        return;
    }
    if (src.GetFormat() != dst.GetFormat()) Unsupported("copy format conversion");
    if (src.IsDepthStencil() && (!r.eq(src.GetRect()) || !drc.eq(dst.GetRect())))
        Unsupported("partial native depth/stencil copy");
    const bool complete = r.eq(src.GetRect()) && drc.eq(dst.GetRect());
    // Upstream's helper only propagates a pending clear into renderable destinations.
    // A dirty source or sampled-only feedback copy must perform the physical copy.
    if (src.GetState() == GSTexture::State::Cleared && dst.IsRenderTargetOrDepthStencil() &&
        ProcessClearsBeforeCopy(source, destination, complete)) return;
    src.CommitClear();
    if (!drc.eq(dst.GetRect())) dst.CommitClear();
    if (&src == &dst) {
        GSTextureWGPU snapshot(*this, GSTexture::Texture, r.width(), r.height(), 1, src.GetFormat());
        CopyRect(&src, &snapshot, r, 0, 0);
        CopyRect(&snapshot, &dst, snapshot.GetRect(), x, y);
        return;
    }
    context.begin_scope();
    auto from = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
    from.texture = src.texture;
    from.origin = {u32(r.x), u32(r.y), 0};
    auto to = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
    to.texture = dst.texture;
    to.origin = {x, y, 0};
    const WGPUExtent3D size{u32(r.width()), u32(r.height()), 1};
    wgpuCommandEncoderCopyTextureToTexture(Encoder(), &from, &to, &size);
    Validate("copy GS rectangle");
    dst.MarkDirty();
}

GSDownloadTextureWGPU::GSDownloadTextureWGPU(GSDeviceWGPU& device, u32 width, u32 height, GSTexture::Format format)
    : GSDownloadTexture(width, height, format), owner(device)
{
    m_current_pitch = (GSTexture::CalcUploadPitch(format, width) + 255) & ~255u;
    bytes = size_t(m_current_pitch) * height;
    owner.context.begin_scope();
    buffer = make_buffer(owner, nullptr, bytes, WGPUBufferUsage_MapRead);
    owner.Validate("create GS download buffer");
}
GSDownloadTextureWGPU::~GSDownloadTextureWGPU()
{
    Unmap();
    if (buffer) wgpuBufferRelease(buffer);
}
void GSDownloadTextureWGPU::CopyFromTexture(const GSVector4i& destination, GSTexture* source,
                                          const GSVector4i& r, u32 level, bool)
{
    auto& texture = *static_cast<GSTextureWGPU*>(source);
    if (source->GetFormat() != m_format || source->IsDepthStencil()) GSDeviceWGPU::Unsupported("download format conversion or depth");
    if (level >= u32(source->GetMipmapLevels())) throw std::runtime_error("invalid GS download mip");
    check_rectangle(r, std::max(1, source->GetWidth() >> level), std::max(1, source->GetHeight() >> level));
    check_rectangle(destination, m_width, m_height);
    if (r.width() != destination.width() || r.height() != destination.height()) throw std::runtime_error("GS download size mismatch");
    Unmap();
    texture.CommitClear();
    owner.context.begin_scope();
    auto from = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
    from.texture = texture.texture;
    from.origin = {u32(r.x), u32(r.y), 0};
    from.mipLevel = level;
    auto to = WGPU_TEXEL_COPY_BUFFER_INFO_INIT;
    to.buffer = buffer;
    to.layout.offset = size_t(destination.y) * m_current_pitch + GSTexture::CalcUploadPitch(m_format, destination.x);
    to.layout.bytesPerRow = m_current_pitch;
    to.layout.rowsPerImage = r.height();
    const WGPUExtent3D size{u32(r.width()), u32(r.height()), 1};
    wgpuCommandEncoderCopyTextureToBuffer(owner.Encoder(), &from, &to, &size);
    owner.Validate("queue GS download");
    m_needs_flush = true;
    completed_content = false;
}
void GSDownloadTextureWGPU::Flush()
{
    if (!m_needs_flush) return;
    owner.Flush();
    MapCompletedBuffer();
    completed_content = true;
    m_needs_flush = false;
}
void GSDownloadTextureWGPU::MapCompletedBuffer()
{
    if (m_map_pointer) return;
    gswgpu::AsyncResult<WGPUMapAsyncStatus> result;
    auto callback = WGPU_BUFFER_MAP_CALLBACK_INFO_INIT;
    callback.mode = WGPUCallbackMode_AllowSpontaneous;
    callback.userdata1 = &result;
    callback.callback = [](WGPUMapAsyncStatus status, WGPUStringView, void* output, void*) {
        auto& result = *static_cast<gswgpu::AsyncResult<WGPUMapAsyncStatus>*>(output);
        result.value = status;
        result.done.store(true, std::memory_order_release);
    };
    wgpuBufferMapAsync(buffer, WGPUMapMode_Read, 0, bytes, callback);
    wait_map(owner, result);
    if (result.value != WGPUMapAsyncStatus_Success) throw std::runtime_error("GS download mapping failed");
    m_map_pointer = static_cast<const u8*>(wgpuBufferGetConstMappedRange(buffer, 0, bytes));
    if (!m_map_pointer) throw std::runtime_error("GS download pointer absent");
}
bool GSDownloadTextureWGPU::Map(const GSVector4i& rectangle)
{
    check_rectangle(rectangle, m_width, m_height);
    if (m_needs_flush) throw std::runtime_error("GS download Map requires Flush");
    if (!completed_content) return false;
    MapCompletedBuffer();
    return m_map_pointer != nullptr;
}
void GSDownloadTextureWGPU::Unmap()
{
    if (!m_map_pointer) return;
    wgpuBufferUnmap(buffer);
    m_map_pointer = nullptr;
}
std::unique_ptr<GSDownloadTexture> GSDeviceWGPU::CreateDownloadTexture(u32 width, u32 height, GSTexture::Format format)
{
    return std::make_unique<GSDownloadTextureWGPU>(*this, width, height, format);
}

WGPURenderPipeline GSDeviceWGPU::Pipeline(const GSHWDrawConfig& config)
{
    auto ps = config.ps;
    // Apple hardware and shader depth use different interpolation paths.
    // Match GSDeviceMTL: route depth reads/writes through the paired shader
    // adjustment, including flat-Z draws that do not otherwise need Z floor.
    if (context.needs_shader_depth_workaround() && (config.depth.ztst >= ZTST_GEQUAL || config.depth.zwe))
        ps.zfloor = true;
    auto blend = config.blend;
    if (!blend.IsEffective(config.colormask)) { blend = {}; ps.no_color1 = true; }
    // FIX is dynamic blend color, not part of a pipeline descriptor. The
    // native Metal selector likewise keeps it outside its pipeline identity.
    blend.constant = 0; blend.constant_enable = false;
    const auto* rt = static_cast<GSTextureWGPU*>(config.rt);
    const auto* ds_texture = static_cast<GSTextureWGPU*>(config.ds);
    const bool nonfiltering = unfilterable_source(config);
    std::ostringstream identity;
    identity << unsigned(config.vs.key) << ':' << ps.key_hi << ':' << ps.key_lo << ':'
             << blend.key << ':' << unsigned(config.colormask.key) << ':' << unsigned(config.depth.key)
             << ':' << unsigned(config.topology) << ':' << (rt ? rt->native_format : WGPUTextureFormat_Undefined) << ':'
             << (ds_texture ? ds_texture->native_format : WGPUTextureFormat_Undefined) << ':' << nonfiltering;
    const auto key = identity.str();
    if (const auto existing = pipelines.find(key); existing != pipelines.end()) return existing->second;

    context.begin_scope();
    auto shader_vs = config.vs;
    // WebGPU native points are one pixel. The caller rejects wider native points.
    shader_vs.point_size = false;
    const std::string point_center = config.vs.expand == GSHWDrawConfig::VSExpand::Point ?
        "gl_Position.xy-=PointSize*0.5;" : "";
    const std::pair<u64, u64> fragment_key{ps.key_lo, ps.key_hi};
    const auto cached_vertex = vertex_shaders.find(shader_vs.key);
    const auto cached_fragment = fragment_shaders.find(fragment_key);
    WGPUShaderModule vertex = cached_vertex == vertex_shaders.end() ? nullptr : cached_vertex->second;
    WGPUShaderModule fragment = cached_fragment == fragment_shaders.end() ? nullptr : cached_fragment->second;
    bool own_vertex = !vertex, own_fragment = !fragment;
    const ScopedGuard release_modules([&] {
        if (own_vertex && vertex) wgpuShaderModuleRelease(vertex);
        if (own_fragment && fragment) wgpuShaderModuleRelease(fragment);
    });
    const bool shader_depth = context.needs_shader_depth_workaround();
    const std::string depth_option = std::string("#define PS2_APPLE_SHADER_DEPTH ") + (shader_depth ? "1\n" : "0\n");
    if (own_vertex) vertex = shader(*this, vertex_prefix(shader_vs) + depth_option + "#define main gs_main\n" + tfx_source +
        "\n#undef main\nvoid main(){gs_main();" + point_center + "gl_Position.y=-gl_Position.y;}\n", WGPUShaderStage_Vertex);
    if (own_fragment) fragment = shader(*this, fragment_prefix(ps) + depth_option + tfx_source, WGPUShaderStage_Fragment);
    Validate("GS selector shader modules");
    if (own_vertex) { vertex_shaders.emplace(shader_vs.key, vertex); own_vertex = false; vertex_shader_creations++; }
    if (own_fragment) { fragment_shaders.emplace(fragment_key, fragment); own_fragment = false; fragment_shader_creations++; }

    auto attribute = [](unsigned location, WGPUVertexFormat format, unsigned offset) {
        auto result = WGPU_VERTEX_ATTRIBUTE_INIT;
        result.shaderLocation = location; result.format = format; result.offset = offset;
        return result;
    };
    const WGPUVertexAttribute attributes[] = {
        attribute(0, WGPUVertexFormat_Float32x2, 0), attribute(1, WGPUVertexFormat_Uint8x4, 8),
        attribute(2, WGPUVertexFormat_Float32, 12), attribute(3, WGPUVertexFormat_Uint16x2, 16),
        attribute(4, WGPUVertexFormat_Uint32, 20), attribute(5, WGPUVertexFormat_Uint16x2, 24),
        attribute(6, WGPUVertexFormat_Unorm8x4, 28)};
    auto vertices = WGPU_VERTEX_BUFFER_LAYOUT_INIT;
    vertices.arrayStride = sizeof(GSVertex); vertices.stepMode = WGPUVertexStepMode_Vertex;
    vertices.attributeCount = std::size(attributes); vertices.attributes = attributes;
    auto color = WGPU_COLOR_TARGET_STATE_INIT;
    color.format = rt ? rt->native_format : WGPUTextureFormat_Undefined;
    color.writeMask = config.colormask.wrgba;
    auto native_blend = WGPU_BLEND_STATE_INIT;
    if (blend.enable) {
        static constexpr WGPUBlendFactor factors[] = {
            WGPUBlendFactor_Src, WGPUBlendFactor_OneMinusSrc, WGPUBlendFactor_Dst, WGPUBlendFactor_OneMinusDst,
            WGPUBlendFactor_Src1, WGPUBlendFactor_OneMinusSrc1, WGPUBlendFactor_SrcAlpha, WGPUBlendFactor_OneMinusSrcAlpha,
            WGPUBlendFactor_DstAlpha, WGPUBlendFactor_OneMinusDstAlpha, WGPUBlendFactor_Src1Alpha, WGPUBlendFactor_OneMinusSrc1Alpha,
            WGPUBlendFactor_Constant, WGPUBlendFactor_OneMinusConstant, WGPUBlendFactor_One, WGPUBlendFactor_Zero};
        static constexpr WGPUBlendOperation operations[] = {WGPUBlendOperation_Add, WGPUBlendOperation_Subtract, WGPUBlendOperation_ReverseSubtract};
        if (blend.op >= std::size(operations)) Unsupported("blend operation");
        native_blend.color.srcFactor = factors[blend.src_factor]; native_blend.color.dstFactor = factors[blend.dst_factor];
        native_blend.color.operation = operations[blend.op];
        native_blend.alpha.srcFactor = factors[blend.src_factor_alpha]; native_blend.alpha.dstFactor = factors[blend.dst_factor_alpha];
        native_blend.alpha.operation = WGPUBlendOperation_Add;
        color.blend = &native_blend;
    }
    auto pixel = WGPU_FRAGMENT_STATE_INIT;
    pixel.module = fragment; pixel.entryPoint = {"main", 4};
    pixel.targetCount = ps.no_color ? 0 : 1; pixel.targets = ps.no_color ? nullptr : &color;
    auto descriptor = WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
    descriptor.layout = pipeline_layout[nonfiltering];
    descriptor.vertex.module = vertex; descriptor.vertex.entryPoint = {"main", 4};
    if (config.vs.expand == GSHWDrawConfig::VSExpand::None) {
        descriptor.vertex.bufferCount = 1; descriptor.vertex.buffers = &vertices;
    }
    static constexpr WGPUPrimitiveTopology topologies[] = {WGPUPrimitiveTopology_PointList, WGPUPrimitiveTopology_LineList, WGPUPrimitiveTopology_TriangleList};
    if (unsigned(config.topology) >= std::size(topologies)) Unsupported("primitive topology");
    descriptor.primitive.topology = topologies[unsigned(config.topology)];
    auto ds = WGPU_DEPTH_STENCIL_STATE_INIT;
    if (ds_texture) {
        static constexpr WGPUCompareFunction tests[] = {WGPUCompareFunction_Never, WGPUCompareFunction_Always, WGPUCompareFunction_GreaterEqual, WGPUCompareFunction_Greater};
        ds.format = ds_texture->native_format; ds.depthCompare = tests[config.depth.ztst];
        ds.depthWriteEnabled = config.depth.zwe ? WGPUOptionalBool_True : WGPUOptionalBool_False;
        descriptor.depthStencil = &ds;
    }
    descriptor.fragment = &pixel;
    context.begin_scope();
    auto pipeline = wgpuDeviceCreateRenderPipeline(context.device, &descriptor);
    Validate("GS selector render pipeline");
    pipelines.emplace(key, pipeline); pipeline_creations++;
    return pipeline;
}

void GSDeviceWGPU::RenderHW(GSHWDrawConfig& config)
{
    const bool fixed_expansion = config.vs.UseFixedExpandIndexBuffer();
    const bool indexed_expansion = config.vs.UseVSExpandIndexBuffer();
    const u32 expansion = GetExpansionFactor(config.vs.expand);
    if ((!config.rt && !config.ds) || !config.verts || (!config.indices && !fixed_expansion) || !config.nverts || !config.nindices)
        throw std::runtime_error("GSDeviceWGPU missing draw inputs");
    if (config.line_expand || (config.vs.point_size &&
        (config.topology != GSHWDrawConfig::Topology::Point ||
         config.vs.expand != GSHWDrawConfig::VSExpand::None ||
         config.cb_vs.point_size.x != 1.0f || config.cb_vs.point_size.y != 1.0f)))
        Unsupported("native wide points/lines");
    if (config.tex_hazard != GSHWDrawConfig::TEX_HAZARD_NONE) Unsupported("source texture hazard");
    if (config.blend_multi_pass.enable) Unsupported("blend multi-pass");
    if (config.destination_alpha != GSHWDrawConfig::DestinationAlphaMode::Off &&
        config.destination_alpha != GSHWDrawConfig::DestinationAlphaMode::Full)
        Unsupported("stencil or primitive DATE");
    if (config.tex && (config.tex == config.rt || config.tex == config.ds)) Unsupported("undeclared sampled attachment alias");
    using ClipMode = GSHWDrawConfig::ColClipMode;
    if (unsigned(config.colclip_mode) > unsigned(ClipMode::EarlyResolve)) Unsupported("colclip mode");
    auto* original_rt = static_cast<GSTextureWGPU*>(config.rt);
    auto* previous_clip = static_cast<GSTextureWGPU*>(GetColorClipTexture());
    const bool early_resolve = previous_clip && config.colclip_mode == ClipMode::EarlyResolve;
    const bool resolve_after = config.colclip_mode == ClipMode::ResolveOnly || config.colclip_mode == ClipMode::ConvertAndResolve;
    auto* clip = early_resolve ? nullptr : previous_clip;
    std::unique_ptr<GSTexture> created_clip;
    if (early_resolve && !original_rt) throw std::runtime_error("GS colclip resolve without original target");
    if (config.ps.colclip_hw && !clip) {
        if (!original_rt) throw std::runtime_error("GS colclip initialization without original target");
        created_clip.reset(CreateFeedbackTarget(original_rt->GetWidth(), original_rt->GetHeight(), GSTexture::Format::ColorClip, false));
        clip = static_cast<GSTextureWGPU*>(created_clip.get());
    }
    if (clip && resolve_after && !original_rt) throw std::runtime_error("GS colclip resolve without original target");
    if (clip && original_rt && clip->GetSize() != original_rt->GetSize())
        throw std::runtime_error("GS colclip target extent mismatch");
    const bool original_colclip = config.ps.colclip_hw;
    const ScopedGuard restore_target([&] { config.rt = original_rt; config.ps.colclip_hw = original_colclip; });
    if (clip) { config.rt = clip; config.ps.colclip_hw = 1; }
    if (config.tex && config.tex == config.rt) Unsupported("undeclared sampled attachment alias");
    auto* rt = static_cast<GSTextureWGPU*>(config.rt);
    auto* depth = static_cast<GSTextureWGPU*>(config.ds);
    const auto& extent = rt ? *rt : *depth;
    last_target_width = extent.GetWidth(); last_target_height = extent.GetHeight();
    const auto scissor = config.scissor.rintersect(extent.GetRect());
    if (scissor.rempty() && !clip && !early_resolve) return;
    if (fixed_expansion && config.nindices > expansion_indices.size())
        throw std::runtime_error("GS fixed expansion exceeds upstream index buffer");
    const u16* index_data = fixed_expansion ? expansion_indices.data() : config.indices;
    for (u32 i = 0; i < config.nindices; i++) {
        const u32 source_index = indexed_expansion ? index_data[i] : index_data[i] / expansion;
        if (source_index >= config.nverts) throw std::runtime_error("GS expanded index outside vertex buffer");
    }
    // Original GS order: main draw, then alpha draw with its own selectors and
    // AREF. Keep geometry, texture snapshots and vertex constants shared.
    std::optional<GSHWDrawConfig> alpha;
    if (config.alpha_second_pass.enable) {
        alpha.emplace(config);
        const auto& second = config.alpha_second_pass;
        alpha->ps = second.ps; alpha->colormask = second.colormask; alpha->depth = second.depth;
        alpha->cb_ps.FogColor_AREF.a = second.ps_aref;
        alpha->require_one_barrier = second.require_one_barrier;
        alpha->require_full_barrier = second.require_full_barrier;
    }
    const GSHWDrawConfig* passes[] = {&config, alpha ? &*alpha : nullptr};
    const bool nonfiltering = unfilterable_source(config);
    bool feedback = false, depth_feedback = false, full_barrier = false;
    for (const auto* pass : passes) if (pass) {
        if (pass->ps.rov_color || unsigned(pass->ps.rov_depth)) Unsupported("ROV draw");
        if (!pass->ps.no_color && !rt) throw std::runtime_error("GS color pass without color target");
        if (pass->ps.iip != pass->vs.iip) throw std::runtime_error("GS VS/PS interpolation mismatch");
        // The original depth/channel paths use texelFetch, independent of the
        // GS sampler bits. Do not silently change an ordinary filtered read.
        if (nonfiltering && pass->ps.tfx != 4 && !pass->ps.depth_fmt && !pass->ps.channel && !pass->ps.tex_is_fb &&
            (pass->sampler.IsMagFilterLinear() || pass->sampler.IsMinFilterLinear() || pass->sampler.IsMipFilterLinear()))
            Unsupported("filtered float32 source");
        if (pass->ps.sw_aniso) Unsupported("software anisotropic filtering");
        if (pass->depth.date || pass->depth.date_one) Unsupported("stencil DATE");
        if (pass->ps.no_color && !depth) continue; // No writable attachment.
        const bool rt_feedback = pass->IsFeedbackLoopRT(pass->ps);
        const bool ds_feedback = pass->IsFeedbackLoopDepth(pass->ps);
        if (ds_feedback && !depth) throw std::runtime_error("GS depth feedback without depth target");
        if (rt_feedback && !rt) throw std::runtime_error("GS color feedback without color target");
        if ((pass->require_one_barrier || pass->require_full_barrier) && !(rt_feedback || ds_feedback))
            throw std::runtime_error("GS barrier without supported feedback");
        feedback |= rt_feedback; depth_feedback |= ds_feedback; full_barrier |= pass->require_full_barrier;
    }
    if (full_barrier) {
        if (!config.drawlist || !config.drawlist_bbox || config.drawlist->empty() ||
            config.drawlist->size() != config.drawlist_bbox->size() || !config.indices_per_prim)
            throw std::runtime_error("GS full feedback requires drawlist/bounds");
        size_t primitives = 0;
        for (size_t count : *config.drawlist) primitives += count;
        if (primitives * config.indices_per_prim != config.nindices) throw std::runtime_error("GS drawlist index count mismatch");
    }
    WGPURenderPipeline pass_pipelines[2]{};
    for (unsigned i = 0; i < 2; i++)
        if (passes[i] && !(passes[i]->ps.no_color && !depth)) pass_pipelines[i] = Pipeline(*passes[i]);

    const auto blit_clip = [&](GSTexture* source, GSTexture* target, const GSVector4i& rectangle, ShaderConvert shader) {
        if (rectangle.rempty()) return;
        const GSVector4 dr(rectangle);
        DoStretchRect(source, dr / GSVector4(GSVector4i(source->GetSize()).xyxy()), target, dr, shader, Filter::Nearest);
    };
    if (early_resolve) {
        blit_clip(previous_clip, original_rt, config.colclip_update_area, ShaderConvert::COLCLIP_RESOLVE);
        SetColorClipTexture(nullptr); Recycle(previous_clip);
    }
    if (created_clip) {
        config.colclip_update_area = config.drawarea;
        if (original_rt->GetState() == GSTexture::State::Cleared) clip->SetClearColor(original_rt->GetClearColor());
        else if (original_rt->GetState() == GSTexture::State::Dirty)
            blit_clip(original_rt, clip, config.colclip_mode == ClipMode::ConvertOnly ? original_rt->GetRect() : config.drawarea,
                ShaderConvert::COLCLIP_INIT);
        SetColorClipTexture(created_clip.release());
    }
    if (rt) rt->CommitClear();
    if (depth) depth->CommitClear();
    auto* sampled = config.tex ? static_cast<GSTextureWGPU*>(config.tex) : dummy.get();
    sampled->CommitClear();
    const auto recycle = [this](GSTextureWGPU* texture) { Recycle(texture); };
    std::unique_ptr<GSTextureWGPU, decltype(recycle)> copy(nullptr, recycle), depth_copy(nullptr, recycle);
    if (feedback) {
        copy.reset(static_cast<GSTextureWGPU*>(CreateTexture(rt->GetWidth(), rt->GetHeight(), 1, rt->GetFormat(), true)));
        if (!copy) throw std::runtime_error("GS feedback texture allocation failed");
        CopyRect(rt, copy.get(), rt->GetRect(), 0, 0);
        feedback_copies++;
    }
    if (depth_feedback) {
        depth_copy.reset(static_cast<GSTextureWGPU*>(FetchSurface(GSTexture::FeedbackDepth,
            depth->GetWidth(), depth->GetHeight(), 1, depth->GetFormat(), false, true)));
        if (!depth_copy) throw std::runtime_error("GS depth feedback allocation failed");
        CopyRect(depth, depth_copy.get(), depth->GetRect(), 0, 0);
        depth_copy->CommitClear(); feedback_copies++;
    }
    gswgpu::UploadSlice vertices{}, indices{}, vs{}, ps_buffers[2]{};
    WGPUBindGroup textures = nullptr;
    WGPUSampler sampler = nullptr;
    const ScopedGuard release([&] {
        if (textures) wgpuBindGroupRelease(textures);
        if (sampler) wgpuSamplerRelease(sampler);
    });
    context.begin_scope();
    vertices = Upload(config.verts, size_t(config.nverts) * sizeof(GSVertex));
    indices = Upload(index_data, size_t(config.nindices) * sizeof(u16));
    vs = Upload(&config.cb_vs, sizeof(config.cb_vs));
    // Queue writes happen before encoder submission; different AREF values
    // need distinct upload ranges so later writes cannot change the earlier pass.
    for (unsigned i = 0; i < 2; i++) if (passes[i])
        ps_buffers[i] = Upload(&passes[i]->cb_ps, sizeof(config.cb_ps));
    auto bind = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    auto sd = WGPU_SAMPLER_DESCRIPTOR_INIT;
    sd.magFilter = !nonfiltering && config.sampler.IsMagFilterLinear() ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest;
    sd.minFilter = !nonfiltering && config.sampler.IsMinFilterLinear() ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest;
    sd.mipmapFilter = !nonfiltering && config.sampler.IsMipFilterLinear() ? WGPUMipmapFilterMode_Linear : WGPUMipmapFilterMode_Nearest;
    sd.addressModeU = config.sampler.tau ? WGPUAddressMode_Repeat : WGPUAddressMode_ClampToEdge;
    sd.addressModeV = config.sampler.tav ? WGPUAddressMode_Repeat : WGPUAddressMode_ClampToEdge;
    // Same clamp contract as pinned GSDeviceVK::GetSampler.
    sd.lodMaxClamp = (config.sampler.lodclamp || !config.sampler.UseMipmapFiltering()) ? 0.25f : 32.0f;
    sampler = Sampler(sd);
    auto* palette = config.pal ? static_cast<GSTextureWGPU*>(config.pal) : dummy.get();
    palette->CommitClear();
    WGPUBindGroupEntry images[5] = {WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT,
        WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT};
    images[0].binding = 0; images[0].textureView = sampled->sample_view;
    images[1].binding = 2; images[1].textureView = copy ? copy->sample_view : dummy->sample_view;
    images[2].binding = 8; images[2].sampler = sampler;
    images[3].binding = 4; images[3].textureView = depth_copy ? depth_copy->sample_view : dummy_depth->sample_view;
    images[4].binding = 1; images[4].textureView = palette->sample_view;
    bind.layout = textures_layout[nonfiltering]; bind.entryCount = 5; bind.entries = images;
    textures = wgpuDeviceCreateBindGroup(context.device, &bind);
    Validate("GS draw resources");
    for (unsigned pass_index = 0; pass_index < (alpha ? 2u : 1u); pass_index++) {
        const auto& pass_config = *passes[pass_index];
        if (scissor.rempty() || (pass_config.ps.no_color && !depth)) continue;
        const auto pipeline = pass_pipelines[pass_index];
        const auto ps = ps_buffers[pass_index];
        auto draw = [&](u32 first, u32 count) {
            context.begin_scope();
            GSHWDrawConfig::VSPushConstants offsets;
            offsets.base_index = indexed_expansion ? first : 0;
            const auto push = Upload(&offsets, sizeof(offsets));
            WGPUBindGroup constants = nullptr;
            const ScopedGuard release_group([&] { if (constants) wgpuBindGroupRelease(constants); });
            WGPUBindGroupEntry cb[5] = {WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT,
                WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT};
            cb[0].buffer = vs.buffer; cb[0].offset = vs.offset; cb[0].size = sizeof(pass_config.cb_vs);
            cb[1].buffer = ps.buffer; cb[1].offset = ps.offset; cb[1].size = sizeof(pass_config.cb_ps);
            cb[2].buffer = vertices.buffer; cb[2].offset = vertices.offset; cb[2].size = vertices.size;
            cb[3].buffer = indices.buffer; cb[3].offset = indices.offset; cb[3].size = indices.size;
            cb[4].buffer = push.buffer; cb[4].offset = push.offset; cb[4].size = sizeof(offsets);
            for (unsigned i = 0; i < 5; i++) cb[i].binding = i;
            auto descriptor_group = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
            descriptor_group.layout = constants_layout; descriptor_group.entryCount = 5; descriptor_group.entries = cb;
            constants = wgpuDeviceCreateBindGroup(context.device, &descriptor_group);
            auto pass = BeginHWPass(pass_config.ps.no_color ? nullptr : rt->view, depth ? depth->view : nullptr);
            wgpuRenderPassEncoderSetPipeline(pass, pipeline);
            wgpuRenderPassEncoderSetBindGroup(pass, 0, constants, 0, nullptr);
            wgpuRenderPassEncoderSetBindGroup(pass, 1, textures, 0, nullptr);
            if (pass_config.vs.expand == GSHWDrawConfig::VSExpand::None)
                wgpuRenderPassEncoderSetVertexBuffer(pass, 0, vertices.buffer, vertices.offset, size_t(pass_config.nverts) * sizeof(GSVertex));
            if (!indexed_expansion)
                wgpuRenderPassEncoderSetIndexBuffer(pass, indices.buffer, WGPUIndexFormat_Uint16, indices.offset, size_t(pass_config.nindices) * sizeof(u16));
            wgpuRenderPassEncoderSetScissorRect(pass, scissor.x, scissor.y, scissor.width(), scissor.height());
            const double factor = pass_config.blend.constant / 128.0;
            const WGPUColor constant{factor, factor, factor, factor};
            wgpuRenderPassEncoderSetBlendConstant(pass, &constant);
            if (indexed_expansion) wgpuRenderPassEncoderDraw(pass, count * expansion, 1, 0, 0);
            else wgpuRenderPassEncoderDrawIndexed(pass, count, 1, first, 0, 0);
            Validate("GS RenderHW draw");
            if (rt && !pass_config.ps.no_color) rt->MarkDirty();
            if (depth && pass_config.depth.zwe) depth->MarkDirty();
            draw_calls++;
            expansion_draws[unsigned(pass_config.vs.expand)]++;
            aa1_draws[unsigned(pass_config.ps.aa1)]++;
        };
        // The initial snapshot already orders the main pass. An alpha-pass
        // barrier must see main-pass writes, not that earlier snapshot.
        if (pass_index && pass_config.require_one_barrier && !pass_config.require_full_barrier) {
            if (copy && pass_config.IsFeedbackLoopRT(pass_config.ps)) {
                CopyRect(rt, copy.get(), rt->GetRect(), 0, 0); feedback_copies++;
            }
            if (depth_copy && pass_config.IsFeedbackLoopDepth(pass_config.ps)) {
                CopyRect(depth, depth_copy.get(), depth->GetRect(), 0, 0);
                depth_copy->CommitClear(); feedback_copies++;
            }
        }
        if (pass_config.require_full_barrier) {
            u32 first = 0;
            for (size_t group = 0; group < pass_config.drawlist->size(); group++) {
                const u32 count = pass_config.drawlist->at(group) * pass_config.indices_per_prim;
                auto bounds = pass_config.drawlist_bbox->at(group);
                if (pass_config.ps.aa1 != GSHWDrawConfig::PS_AA1::NONE) {
                    // GS drawlist bboxes have one physical pixel of padding. AA1
                    // expansion reaches one native pixel, which grows with upscale.
                    const int x = int(std::ceil(std::abs(pass_config.cb_vs.point_size.x) * extent.GetWidth() * 0.5f));
                    const int y = int(std::ceil(std::abs(pass_config.cb_vs.point_size.y) * extent.GetHeight() * 0.5f));
                    bounds += GSVector4i(-x, -y, x, y);
                }
                bounds = bounds.rintersect(pass_config.drawarea).rintersect(extent.GetRect());
                if (!bounds.rempty()) {
                    if (copy && pass_config.IsFeedbackLoopRT(pass_config.ps)) { CopyRect(rt, copy.get(), bounds, bounds.x, bounds.y); feedback_copies++; }
                    if (depth_copy && pass_config.IsFeedbackLoopDepth(pass_config.ps)) {
                        CopyRect(depth, depth_copy.get(), depth->GetRect(), 0, 0);
                        depth_copy->CommitClear(); feedback_copies++;
                    }
                    draw(first, count);
                }
                first += count;
            }
        } else draw(0, pass_config.nindices);
    }
    if (clip) {
        config.colclip_update_area = config.colclip_update_area.runion(config.drawarea);
        if (resolve_after) {
            blit_clip(clip, original_rt, config.colclip_update_area, ShaderConvert::COLCLIP_RESOLVE);
            SetColorClipTexture(nullptr); Recycle(clip);
        }
    }
    config.colclip_mode = ClipMode::NoModify;
}

void GSDeviceWGPU::DoStretchRect(GSTexture* source, const GSVector4& source_rectangle,
                               GSTexture* destination, const GSVector4& destination_rectangle,
                               ShaderConvertSelector selector, Filter filter)
{
    if (!source || !destination || !destination->IsRenderTargetOrDepthStencil()) Unsupported("utility target or presentation");
    if (selector.StencilOutput()) Unsupported("stencil utility shader");
    if (selector.DepthOutput() != destination->IsDepthStencil())
        throw std::runtime_error("GS utility depth output/target mismatch");
    if (selector.Float32Input() && filter != Filter::Nearest)
        Unsupported("filtered depth conversion");
    switch (selector.Shader()) {
    case ShaderConvert::COPY:
    case ShaderConvert::RTA_CORRECTION:
    case ShaderConvert::RTA_DECORRECTION:
    case ShaderConvert::COLCLIP_INIT:
    case ShaderConvert::COLCLIP_RESOLVE:
    case ShaderConvert::TRANSPARENCY_FILTER:
    case ShaderConvert::RGB5A1_TO_16_BITS:
    case ShaderConvert::DEPTH_COPY:
    case ShaderConvert::DEPTH32_TO_16_BITS:
    case ShaderConvert::DEPTH32_TO_32_BITS:
    case ShaderConvert::DEPTH32_TO_RGBA8:
    case ShaderConvert::DEPTH32_TO_RGB8:
    case ShaderConvert::DEPTH16_TO_RGB5A1:
    case ShaderConvert::RGBA8_TO_DEPTH32:
    case ShaderConvert::RGBA8_TO_DEPTH24:
    case ShaderConvert::RGBA8_TO_DEPTH16:
    case ShaderConvert::RGB5A1_TO_DEPTH16:
    case ShaderConvert::DEPTH32_TO_DEPTH24:
        break;
    default: Unsupported(selector.Name());
    }
    auto& src = *static_cast<GSTextureWGPU*>(source);
    auto& dst = *static_cast<GSTextureWGPU*>(destination);
    if (&src == &dst) {
        GSTextureWGPU snapshot(*this, src.IsDepthStencil() ? GSTexture::FeedbackDepth : GSTexture::Texture, src.GetWidth(), src.GetHeight(), 1, src.GetFormat());
        CopyRect(&src, &snapshot, src.GetRect(), 0, 0);
        DoStretchRect(&snapshot, source_rectangle, destination, destination_rectangle, selector, filter);
        return;
    }
    src.CommitClear(); dst.CommitClear();
    std::ostringstream key;
    key << "utility:" << unsigned(selector.Shader()) << ':' << unsigned(selector.Mask()) << ':' << dst.native_format << ':' << selector.Biln() << ':' << selector.DepthOutput();
    WGPURenderPipeline pipeline = nullptr;
    if (const auto cached = pipelines.find(key.str()); cached != pipelines.end()) pipeline = cached->second;
    else {
        std::ostringstream macros;
        macros << "#version 450\n#define FRAGMENT_SHADER 1\n#define " << selector.EntryPoint() << " main\n"
               << "#define HAS_BILN " << selector.Biln() << "\n#define HAS_STENCIL_OUTPUT 0\n#define HAS_INTEGER_OUTPUT "
               << (selector.IntegerOutputBpp() != 0) << "\n#define HAS_DEPTH_OUTPUT " << selector.DepthOutput()
               << "\n#define HAS_FLOAT32_INPUT " << selector.Float32Input()
               << "\n#define HAS_FLOAT32_OUTPUT " << selector.Float32Output() << "\n";
        context.begin_scope();
        auto vs = shader(*this, "#version 450\n#define VERTEX_SHADER 1\n#define main gs_main\n" + convert_source +
                         "\n#undef main\nvoid main(){gs_main();gl_Position.y=-gl_Position.y;}\n", WGPUShaderStage_Vertex);
        auto ps = shader(*this, macros.str() + convert_source, WGPUShaderStage_Fragment);
        const ScopedGuard modules([&] { wgpuShaderModuleRelease(vs); wgpuShaderModuleRelease(ps); });
        Validate("GS utility shader modules");
        WGPUVertexAttribute attributes[2] = {WGPU_VERTEX_ATTRIBUTE_INIT, WGPU_VERTEX_ATTRIBUTE_INIT};
        attributes[0].shaderLocation = 0; attributes[0].format = WGPUVertexFormat_Float32x4;
        attributes[1].shaderLocation = 1; attributes[1].format = WGPUVertexFormat_Float32x2; attributes[1].offset = 16;
        auto vertices = WGPU_VERTEX_BUFFER_LAYOUT_INIT;
        vertices.arrayStride = sizeof(GSVertexPT1); vertices.stepMode = WGPUVertexStepMode_Vertex;
        vertices.attributeCount = 2; vertices.attributes = attributes;
        auto color = WGPU_COLOR_TARGET_STATE_INIT;
        color.format = dst.native_format; color.writeMask = selector.Mask();
        auto fragment = WGPU_FRAGMENT_STATE_INIT;
        fragment.module = ps; fragment.entryPoint = {"main", 4};
        if (!selector.DepthOutput()) { fragment.targetCount = 1; fragment.targets = &color; }
        auto depth = WGPU_DEPTH_STENCIL_STATE_INIT;
        depth.format = dst.native_format; depth.depthCompare = WGPUCompareFunction_Always;
        depth.depthWriteEnabled = WGPUOptionalBool_True;
        auto descriptor = WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
        descriptor.vertex.module = vs; descriptor.vertex.entryPoint = {"main", 4};
        descriptor.vertex.bufferCount = 1; descriptor.vertex.buffers = &vertices;
        descriptor.fragment = &fragment; descriptor.primitive.topology = WGPUPrimitiveTopology_TriangleStrip;
        if (selector.DepthOutput()) descriptor.depthStencil = &depth;
        context.begin_scope();
        WGPUBindGroupLayoutEntry bindings[2] = {WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT, WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT};
        bindings[0].binding = 0; bindings[0].visibility = WGPUShaderStage_Fragment;
        bindings[0].texture.sampleType = selector.Float32Input() ? WGPUTextureSampleType_UnfilterableFloat : WGPUTextureSampleType_Float;
        bindings[0].texture.viewDimension = WGPUTextureViewDimension_2D;
        bindings[1].binding = 8; bindings[1].visibility = WGPUShaderStage_Fragment;
        bindings[1].sampler.type = selector.Float32Input() ? WGPUSamplerBindingType_NonFiltering : WGPUSamplerBindingType_Filtering;
        auto group_descriptor = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
        group_descriptor.entryCount = 2; group_descriptor.entries = bindings;
        const auto group_layout = wgpuDeviceCreateBindGroupLayout(context.device, &group_descriptor);
        auto layout_descriptor = WGPU_PIPELINE_LAYOUT_DESCRIPTOR_INIT;
        layout_descriptor.bindGroupLayoutCount = 1; layout_descriptor.bindGroupLayouts = &group_layout;
        const auto layout = wgpuDeviceCreatePipelineLayout(context.device, &layout_descriptor);
        const ScopedGuard release_layout([&] { wgpuPipelineLayoutRelease(layout); wgpuBindGroupLayoutRelease(group_layout); });
        descriptor.layout = layout;
        pipeline = wgpuDeviceCreateRenderPipeline(context.device, &descriptor);
        Validate("GS utility pipeline");
        pipelines.emplace(key.str(), pipeline); pipeline_creations++;
    }
    // Same utility quad and viewport math as pinned GSDeviceVK::DrawStretchRect.
    const float inv_x = 2.0f / dst.GetWidth(), inv_y = 2.0f / dst.GetHeight();
    const float left = destination_rectangle.x * inv_x - 1.0f, right = destination_rectangle.z * inv_x - 1.0f;
    const float top = 1.0f - destination_rectangle.y * inv_y, bottom = 1.0f - destination_rectangle.w * inv_y;
    const auto& r = source_rectangle;
    const GSVertexPT1 vertices[] = {
        {GSVector4(left, top, 0.5f, 1.0f), GSVector2(r.x, r.y)},
        {GSVector4(right, top, 0.5f, 1.0f), GSVector2(r.z, r.y)},
        {GSVector4(left, bottom, 0.5f, 1.0f), GSVector2(r.x, r.w)},
        {GSVector4(right, bottom, 0.5f, 1.0f), GSVector2(r.z, r.w)}};
    const auto scissor = GSVector4i(destination_rectangle).rintersect(dst.GetRect());
    if (scissor.rempty()) return;
    gswgpu::UploadSlice buffer{}; WGPUSampler sampler = nullptr;
    WGPUBindGroupLayout layout = nullptr; WGPUBindGroup group = nullptr;
    const ScopedGuard cleanup([&] {
        if (group) wgpuBindGroupRelease(group); if (layout) wgpuBindGroupLayoutRelease(layout);
        if (sampler) wgpuSamplerRelease(sampler);
    });
    context.begin_scope();
    buffer = Upload(vertices, sizeof(vertices));
    auto sd = WGPU_SAMPLER_DESCRIPTOR_INIT;
    sd.magFilter = sd.minFilter = filter == Filter::Biln ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest;
    sd.lodMaxClamp = 0.25f;
    sampler = Sampler(sd);
    layout = wgpuRenderPipelineGetBindGroupLayout(pipeline, 0);
    WGPUBindGroupEntry entries[2] = {WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT};
    entries[0].binding = 0; entries[0].textureView = src.sample_view;
    entries[1].binding = 8; entries[1].sampler = sampler;
    auto bind = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    bind.layout = layout; bind.entryCount = 2; bind.entries = entries;
    group = wgpuDeviceCreateBindGroup(context.device, &bind);
    auto color = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
    color.view = dst.view; color.loadOp = WGPULoadOp_Load; color.storeOp = WGPUStoreOp_Store;
    auto descriptor = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
    auto depth = WGPU_RENDER_PASS_DEPTH_STENCIL_ATTACHMENT_INIT;
    if (selector.DepthOutput()) {
        depth.view = dst.view; depth.depthLoadOp = WGPULoadOp_Load; depth.depthStoreOp = WGPUStoreOp_Store;
        depth.stencilLoadOp = WGPULoadOp_Load; depth.stencilStoreOp = WGPUStoreOp_Store;
        descriptor.depthStencilAttachment = &depth;
    } else { descriptor.colorAttachmentCount = 1; descriptor.colorAttachments = &color; }
    auto pass = wgpuCommandEncoderBeginRenderPass(Encoder(), &descriptor);
    wgpuRenderPassEncoderSetPipeline(pass, pipeline);
    wgpuRenderPassEncoderSetBindGroup(pass, 0, group, 0, nullptr);
    wgpuRenderPassEncoderSetVertexBuffer(pass, 0, buffer.buffer, buffer.offset, sizeof(vertices));
    wgpuRenderPassEncoderSetScissorRect(pass, scissor.x, scissor.y, scissor.width(), scissor.height());
    wgpuRenderPassEncoderDraw(pass, 4, 1, 0, 0);
    wgpuRenderPassEncoderEnd(pass); wgpuRenderPassEncoderRelease(pass);
    Validate("GS utility draw");
    dst.MarkDirty();
    conversion_draws[unsigned(selector.Shader())]++;
}
