// SPDX-FileCopyrightText: 2002-2026 PCSX2 Dev Team
// SPDX-License-Identifier: GPL-3.0+
// Merge/interlace sequencing and quad mappings derive from pinned GSDeviceVK/MTL.
#include "GSDeviceWGPU.h"
#include "common/ScopedGuard.h"
#include <array>
#include <sstream>

namespace {
WGPUShaderModule display_shader(GSDeviceWGPU& owner, const std::string& text, WGPUShaderStage stage)
{
    WGPUShaderSourceGLSL glsl{};
    glsl.chain.sType = WGPUSType(WGPUSType_ShaderSourceGLSL);
    glsl.stage = stage; glsl.code = {text.data(), text.size()};
    auto descriptor = WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
    descriptor.nextInChain = &glsl.chain;
    return wgpuDeviceCreateShaderModule(owner.context.device, &descriptor);
}
}

void GSDeviceWGPU::DrawDisplayQuad(GSTexture* source, const GSVector4& sr,
    GSTexture* destination, const GSVector4& dr, const std::string& code,
    const std::string& entry, Filter filter, const void* constants, bool blend, u32 write_mask)
{
    if (!source || source->IsDepthStencil() || (destination && !destination->IsRenderTarget()) ||
        (!destination && !presenter))
        Unsupported("display quad texture format");
    auto& src = *static_cast<GSTextureWGPU*>(source);
    auto* dst = static_cast<GSTextureWGPU*>(destination);
    const u32 width = dst ? dst->GetWidth() : present_target.width;
    const u32 height = dst ? dst->GetHeight() : present_target.height;
    const auto format = dst ? dst->native_format : present_target.format;
    const auto view = dst ? dst->view : present_target.view;
    if (!dst && src.texture == present_target.texture) Unsupported("sampled presentation attachment alias");
    const auto scissor = GSVector4i(dr).rintersect(GSVector4i(0, 0, width, height));
    if (scissor.rempty()) return;
    if (&src == dst) {
        GSTextureWGPU snapshot(*this, GSTexture::Texture, src.GetWidth(), src.GetHeight(), 1, src.GetFormat());
        CopyRect(&src, &snapshot, src.GetRect(), 0, 0);
        DrawDisplayQuad(&snapshot, sr, dst, dr, code, entry, filter, constants, blend, write_mask);
        return;
    }
    src.CommitClear(); if (dst) dst->CommitClear();
    std::ostringstream key;
    key << "display:" << entry << ':' << format << ':' << blend << ':' << write_mask << ':' << code;
    WGPURenderPipeline pipeline = nullptr;
    if (const auto cached = pipelines.find(key.str()); cached != pipelines.end()) pipeline = cached->second;
    else {
        context.begin_scope();
        auto vertex = display_shader(*this, "#version 450\n#define VERTEX_SHADER 1\n#define main gs_main\n" + code +
            "\n#undef main\nvoid main(){gs_main();gl_Position.y=-gl_Position.y;}\n", WGPUShaderStage_Vertex);
        auto fragment = display_shader(*this, "#version 450\n#define FRAGMENT_SHADER 1\n#define " + entry +
            " main\n#define HAS_INTEGER_OUTPUT 0\n#define HAS_DEPTH_OUTPUT 0\n#define HAS_FLOAT32_INPUT 0\n"
            "#define HAS_FLOAT32_OUTPUT 0\n#define HAS_STENCIL_OUTPUT 0\n" + code, WGPUShaderStage_Fragment);
        const ScopedGuard modules([&] { wgpuShaderModuleRelease(vertex); wgpuShaderModuleRelease(fragment); });
        Validate("GS display shader modules");

        WGPUVertexAttribute attributes[2] = {WGPU_VERTEX_ATTRIBUTE_INIT, WGPU_VERTEX_ATTRIBUTE_INIT};
        attributes[0].shaderLocation = 0; attributes[0].format = WGPUVertexFormat_Float32x4;
        attributes[1].shaderLocation = 1; attributes[1].format = WGPUVertexFormat_Float32x2; attributes[1].offset = 16;
        auto vertices = WGPU_VERTEX_BUFFER_LAYOUT_INIT;
        vertices.arrayStride = sizeof(GSVertexPT1); vertices.stepMode = WGPUVertexStepMode_Vertex;
        vertices.attributeCount = 2; vertices.attributes = attributes;
        auto color = WGPU_COLOR_TARGET_STATE_INIT;
        color.format = format; color.writeMask = write_mask;
        auto blending = WGPU_BLEND_STATE_INIT;
        if (blend) {
            blending.color.srcFactor = WGPUBlendFactor_SrcAlpha;
            blending.color.dstFactor = WGPUBlendFactor_OneMinusSrcAlpha;
            blending.alpha.srcFactor = WGPUBlendFactor_One;
            blending.alpha.dstFactor = WGPUBlendFactor_Zero;
            color.blend = &blending;
        }
        auto pixels = WGPU_FRAGMENT_STATE_INIT;
        pixels.module = fragment; pixels.entryPoint = {"main", 4}; pixels.targetCount = 1; pixels.targets = &color;
        auto descriptor = WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
        descriptor.vertex.module = vertex; descriptor.vertex.entryPoint = {"main", 4};
        descriptor.vertex.bufferCount = 1; descriptor.vertex.buffers = &vertices;
        descriptor.fragment = &pixels; descriptor.primitive.topology = WGPUPrimitiveTopology_TriangleStrip;
        context.begin_scope();
        WGPUBindGroupLayoutEntry bindings[3] = {WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT,
            WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT, WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT};
        bindings[0].binding = 0; bindings[0].texture.sampleType = WGPUTextureSampleType_Float;
        bindings[0].texture.viewDimension = WGPUTextureViewDimension_2D;
        bindings[1].binding = 8; bindings[1].sampler.type = WGPUSamplerBindingType_Filtering;
        bindings[2].binding = 9; bindings[2].buffer.type = WGPUBufferBindingType_Uniform;
        bindings[2].buffer.minBindingSize = 16;
        for (auto& binding : bindings) binding.visibility = WGPUShaderStage_Fragment;
        auto group_descriptor = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
        group_descriptor.entryCount = 3; group_descriptor.entries = bindings;
        const auto group_layout = wgpuDeviceCreateBindGroupLayout(context.device, &group_descriptor);
        auto layout_descriptor = WGPU_PIPELINE_LAYOUT_DESCRIPTOR_INIT;
        layout_descriptor.bindGroupLayoutCount = 1; layout_descriptor.bindGroupLayouts = &group_layout;
        const auto layout = wgpuDeviceCreatePipelineLayout(context.device, &layout_descriptor);
        const ScopedGuard release_layout([&] { wgpuPipelineLayoutRelease(layout); wgpuBindGroupLayoutRelease(group_layout); });
        descriptor.layout = layout;
        pipeline = wgpuDeviceCreateRenderPipeline(context.device, &descriptor);
        Validate("GS display pipeline");
        pipelines.emplace(key.str(), pipeline); pipeline_creations++;
    }
    const float ix = 2.0f / width, iy = 2.0f / height;
    const float left = dr.x * ix - 1.0f, right = dr.z * ix - 1.0f;
    const float top = 1.0f - dr.y * iy, bottom = 1.0f - dr.w * iy;
    const GSVertexPT1 vertices[] = {
        {GSVector4(left, top, 0.5f, 1.0f), GSVector2(sr.x, sr.y)},
        {GSVector4(right, top, 0.5f, 1.0f), GSVector2(sr.z, sr.y)},
        {GSVector4(left, bottom, 0.5f, 1.0f), GSVector2(sr.x, sr.w)},
        {GSVector4(right, bottom, 0.5f, 1.0f), GSVector2(sr.z, sr.w)}};
    gswgpu::UploadSlice vb{}, cb{}; WGPUSampler sampler = nullptr;
    WGPUBindGroupLayout layout = nullptr; WGPUBindGroup group = nullptr;
    const ScopedGuard release([&] {
        if (group) wgpuBindGroupRelease(group); if (layout) wgpuBindGroupLayoutRelease(layout);
        if (sampler) wgpuSamplerRelease(sampler);
    });
    const std::array<u32, 4> zero{};
    context.begin_scope();
    vb = Upload(vertices, sizeof(vertices));
    cb = Upload(constants ? constants : zero.data(), 16);
    auto sd = WGPU_SAMPLER_DESCRIPTOR_INIT;
    sd.magFilter = sd.minFilter = filter == Filter::Biln ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest;
    sd.lodMaxClamp = 0.25f;
    sampler = wgpuDeviceCreateSampler(context.device, &sd);
    layout = wgpuRenderPipelineGetBindGroupLayout(pipeline, 0);
    WGPUBindGroupEntry bindings[3] = {WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT};
    bindings[0].binding = 0; bindings[0].textureView = src.sample_view;
    bindings[1].binding = 8; bindings[1].sampler = sampler;
    bindings[2].binding = 9; bindings[2].buffer = cb.buffer; bindings[2].offset = cb.offset; bindings[2].size = 16;
    auto bind = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    bind.layout = layout; bind.entryCount = 3; bind.entries = bindings;
    group = wgpuDeviceCreateBindGroup(context.device, &bind);
    Validate("GS display draw resources");
    context.begin_scope();
    auto color = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
    color.view = view; color.loadOp = WGPULoadOp_Load; color.storeOp = WGPUStoreOp_Store;
    auto descriptor = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
    descriptor.colorAttachmentCount = 1; descriptor.colorAttachments = &color;
    auto pass = wgpuCommandEncoderBeginRenderPass(Encoder(), &descriptor);
    wgpuRenderPassEncoderSetPipeline(pass, pipeline);
    wgpuRenderPassEncoderSetBindGroup(pass, 0, group, 0, nullptr);
    wgpuRenderPassEncoderSetVertexBuffer(pass, 0, vb.buffer, vb.offset, sizeof(vertices));
    wgpuRenderPassEncoderSetScissorRect(pass, scissor.x, scissor.y, scissor.width(), scissor.height());
    wgpuRenderPassEncoderDraw(pass, 4, 1, 0, 0);
    wgpuRenderPassEncoderEnd(pass); wgpuRenderPassEncoderRelease(pass);
    Validate("GS display quad");
    if (dst) dst->MarkDirty();
}

void GSDeviceWGPU::PresentRect(GSTexture* source, const GSVector4& sr, GSTexture* destination,
    const GSVector4& dr, PresentShader shader, float, Filter filter)
{
    if (shader != PresentShader::COPY) Unsupported("presentation filter");
    // Both upstream present/COPY and convert/COPY return sample_c(v_tex).
    // Reuse that audited shader, sampler and quad boundary for the host view.
    DrawDisplayQuad(source, sr, destination, dr, convert_source, "ps_copy", filter, nullptr, false, 0xf);
}

void GSDeviceWGPU::DoMerge(GSTexture* source[3], GSVector4* sr, GSTexture* destination,
    GSVector4* dr, const GSRegPMODE& pmode, const GSRegEXTBUF& extbuf, u32 color, Filter filter)
{
    const bool write2 = pmode.EN2 && source[2] && extbuf.FBIN == 1;
    const bool write1 = pmode.EN1 && source[2] && extbuf.FBIN == 0;
    const bool feedback_then_background = write2 && pmode.SLBG == 1;
    ClearRenderTarget(destination, color);
    if (source[1] && (pmode.SLBG == 0 || feedback_then_background))
        StretchRect(source[1], sr[1], destination, pmode.SLBG ? dr[2] : dr[1], ShaderConvert::COPY, filter);

    // Same original YUV shader, with its push constants mapped to a uniform.
    auto yuv_source = convert_source;
    const std::string from = "layout(push_constant) uniform cb10";
    const std::string to = "layout(std140, set = 0, binding = 9) uniform cb10";
    for (size_t pos = 0; (pos = yuv_source.find(from, pos)) != std::string::npos; pos += to.size())
        yuv_source.replace(pos, from.size(), to);
    const std::array<u32, 4> yuv{extbuf.EMODA, extbuf.EMODC, 0, 0};
    const GSVector4 full(0.0f, 0.0f, 1.0f, 1.0f);
    if (write2) DrawDisplayQuad(destination, full, source[2], dr[2], yuv_source, "ps_yuv", filter, yuv.data(), false, 0xf);
    if (feedback_then_background) ClearRenderTarget(destination, color);
    if (source[0]) {
        const GSVector4 background = GSVector4::unorm8(color);
        DrawDisplayQuad(source[0], sr[0], destination, dr[0], merge_source,
            pmode.MMOD ? "ps_main1" : "ps_main0", filter, &background, true, pmode.AMOD ? 0x7 : 0xf);
    }
    if (write1) DrawDisplayQuad(destination, full, source[2], dr[2], yuv_source, "ps_yuv", filter, yuv.data(), false, 0xf);
    static_cast<GSTextureWGPU*>(destination)->CommitClear();
}

void GSDeviceWGPU::DoInterlace(GSTexture* source, const GSVector4& sr, GSTexture* destination,
    const GSVector4& dr, ShaderInterlace shader, Filter filter, const InterlaceConstantBuffer& cb)
{
    if (unsigned(shader) >= unsigned(ShaderInterlace::Count)) Unsupported("interlace selector");
    DrawDisplayQuad(source, sr, destination, dr, interlace_source, "ps_main" + std::to_string(unsigned(shader)),
        filter, &cb, false, 0xf);
}
