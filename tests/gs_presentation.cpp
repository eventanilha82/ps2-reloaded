// Synthetic presentation regression: real blit WGSL vs fixed-function linear sampling.
// No game archive, texture, state or window is used.
#include "gs/gpu/gpu.cpp"
#include "gs/gs.hpp"
#include <array>
#include <stdexcept>

namespace {
namespace gpu = ps2::gs::gpu;
using Pixels = std::vector<std::uint32_t>;
void require(bool ok, const char *message) { if (!ok) throw std::runtime_error(message); }

const char reference_shader[] = R"WGSL(
@group(0) @binding(0) var image: texture_2d<f32>;
@group(0) @binding(1) var filtering: sampler;
struct V { @builtin(position) p: vec4<f32>, @location(0) uv: vec2<f32> }
@vertex fn vs(@builtin(vertex_index) i: u32) -> V {
    let q = vec2<f32>(f32((i << 1u) & 2u), f32(i & 2u));
    var v: V; v.p = vec4<f32>(q * 2.0 - 1.0, 0.0, 1.0);
    v.uv = vec2<f32>(q.x, 1.0 - q.y); return v;
}
@fragment fn fs(v: V) -> @location(0) vec4<f32> {
    return vec4<f32>(textureSampleLevel(image, filtering, v.uv, 0.0).rgb, 1.0);
}
)WGSL";

struct Blit {
    WGPURenderPipeline pipeline{};
    WGPUBindGroup group{};
    WGPUBuffer input{};
    WGPUBuffer params{};
    WGPUTexture texture{};
    WGPUTextureView view{};
    WGPUSampler sampler{};

    Blit(const Pixels &pixels, unsigned width, unsigned height, bool hardware) {
        WGPUShaderSourceWGSL source = WGPU_SHADER_SOURCE_WGSL_INIT;
        source.code = gpu::view(hardware ? reference_shader : kBlitShader);
        WGPUShaderModuleDescriptor module_desc = WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
        module_desc.nextInChain = &source.chain;
        auto module = wgpuDeviceCreateShaderModule(gpu::g_device, &module_desc);
        WGPUColorTargetState color = WGPU_COLOR_TARGET_STATE_INIT;
        color.format = WGPUTextureFormat_RGBA8Unorm;
        WGPUFragmentState fragment = WGPU_FRAGMENT_STATE_INIT;
        fragment.module = module; fragment.entryPoint = gpu::view("fs");
        fragment.targetCount = 1; fragment.targets = &color;
        WGPURenderPipelineDescriptor desc = WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
        desc.vertex.module = module; desc.vertex.entryPoint = gpu::view("vs");
        desc.fragment = &fragment;
        pipeline = wgpuDeviceCreateRenderPipeline(gpu::g_device, &desc);
        wgpuShaderModuleRelease(module);
        require(pipeline != nullptr, "presentation pipeline");
        auto layout = wgpuRenderPipelineGetBindGroupLayout(pipeline, 0);
        WGPUBindGroupEntry entries[2] = {WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT};
        entries[0].binding = 0; entries[1].binding = 1;
        if (hardware) {
            WGPUTextureDescriptor td = WGPU_TEXTURE_DESCRIPTOR_INIT;
            td.size = {width, height, 1}; td.format = WGPUTextureFormat_RGBA8Unorm;
            td.usage = WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst;
            texture = wgpuDeviceCreateTexture(gpu::g_device, &td);
            view = wgpuTextureCreateView(texture, nullptr);
            WGPUTexelCopyTextureInfo copy = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
            copy.texture = texture;
            WGPUTexelCopyBufferLayout row = WGPU_TEXEL_COPY_BUFFER_LAYOUT_INIT;
            row.bytesPerRow = width * 4; row.rowsPerImage = height;
            WGPUExtent3D extent{width, height, 1};
            wgpuQueueWriteTexture(gpu::g_queue, &copy, pixels.data(), pixels.size() * 4, &row, &extent);
            WGPUSamplerDescriptor sd = WGPU_SAMPLER_DESCRIPTOR_INIT;
            sd.magFilter = sd.minFilter = WGPUFilterMode_Linear;
            sampler = wgpuDeviceCreateSampler(gpu::g_device, &sd);
            entries[0].textureView = view; entries[1].sampler = sampler;
        } else {
            input = gpu::make_buffer(pixels.size() * 4, WGPUBufferUsage_Storage | WGPUBufferUsage_CopyDst);
            wgpuQueueWriteBuffer(gpu::g_queue, input, 0, pixels.data(), pixels.size() * 4);
            params = gpu::make_buffer(32, WGPUBufferUsage_Uniform | WGPUBufferUsage_CopyDst);
            entries[0].buffer = input; entries[0].size = WGPU_WHOLE_SIZE;
            entries[1].buffer = params; entries[1].size = 32;
        }
        WGPUBindGroupDescriptor bd = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
        bd.layout = layout; bd.entryCount = 2; bd.entries = entries;
        group = wgpuDeviceCreateBindGroup(gpu::g_device, &bd);
        wgpuBindGroupLayoutRelease(layout);
        require(group != nullptr, "presentation bindings");
    }
    ~Blit() {
        wgpuBindGroupRelease(group); wgpuRenderPipelineRelease(pipeline);
        if (params) wgpuBufferRelease(params);
        if (input) wgpuBufferRelease(input);
        if (sampler) wgpuSamplerRelease(sampler);
        if (view) wgpuTextureViewRelease(view);
        if (texture) wgpuTextureRelease(texture);
    }

    Pixels render(unsigned width, unsigned height, unsigned out_width, unsigned out_height) {
        if (params) {
            const std::uint32_t settings[8]{width, height, 0, 0, 0, out_width, out_height, 0};
            wgpuQueueWriteBuffer(gpu::g_queue, params, 0, settings, sizeof(settings));
        }
        WGPUTextureDescriptor td = WGPU_TEXTURE_DESCRIPTOR_INIT;
        td.size = {out_width, out_height, 1}; td.format = WGPUTextureFormat_RGBA8Unorm;
        td.usage = WGPUTextureUsage_RenderAttachment | WGPUTextureUsage_CopySrc;
        auto target = wgpuDeviceCreateTexture(gpu::g_device, &td);
        auto target_view = wgpuTextureCreateView(target, nullptr);
        const unsigned stride = (out_width * 4 + 255) & ~255u;
        auto buffer = gpu::make_buffer(stride * out_height, WGPUBufferUsage_CopyDst | WGPUBufferUsage_CopySrc);
        auto encoder = wgpuDeviceCreateCommandEncoder(gpu::g_device, nullptr);
        WGPURenderPassColorAttachment color = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
        color.view = target_view; color.loadOp = WGPULoadOp_Clear; color.storeOp = WGPUStoreOp_Store;
        WGPURenderPassDescriptor pd = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
        pd.colorAttachmentCount = 1; pd.colorAttachments = &color;
        auto pass = wgpuCommandEncoderBeginRenderPass(encoder, &pd);
        wgpuRenderPassEncoderSetPipeline(pass, pipeline);
        wgpuRenderPassEncoderSetBindGroup(pass, 0, group, 0, nullptr);
        wgpuRenderPassEncoderDraw(pass, 3, 1, 0, 0);
        wgpuRenderPassEncoderEnd(pass); wgpuRenderPassEncoderRelease(pass);
        WGPUTexelCopyTextureInfo src = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
        src.texture = target;
        WGPUTexelCopyBufferInfo dst = WGPU_TEXEL_COPY_BUFFER_INFO_INIT;
        dst.buffer = buffer; dst.layout.bytesPerRow = stride; dst.layout.rowsPerImage = out_height;
        WGPUExtent3D extent{out_width, out_height, 1};
        wgpuCommandEncoderCopyTextureToBuffer(encoder, &src, &dst, &extent);
        auto command = wgpuCommandEncoderFinish(encoder, nullptr);
        wgpuQueueSubmit(gpu::g_queue, 1, &command);
        wgpuCommandBufferRelease(command); wgpuCommandEncoderRelease(encoder);
        Pixels padded(stride / 4 * out_height), result(out_width * out_height);
        gpu::read_back(buffer, padded.size() * 4, padded.data());
        for (unsigned y = 0; y < out_height; ++y)
            std::copy_n(padded.data() + y * stride / 4, out_width, result.data() + y * out_width);
        wgpuBufferRelease(buffer); wgpuTextureViewRelease(target_view); wgpuTextureRelease(target);
        return result;
    }
};
}

int main() {
    try {
        ps2::gs::init();
        require(gpu::init(gpu::Mode::primary), "real GPU required");
        constexpr unsigned width = 16, height = 16;
        Pixels source(width * height);
        for (unsigned y = 0; y < height; ++y)
            for (unsigned x = 0; x < width; ++x)
                source[y * width + x] = 0xFF000000u | ((x * 73 + y * 17) & 255) |
                    (((y * 61 + x * 7) & 255) << 8) | ((((x ^ y) & 1) * 255) << 16);
        Blit actual(source, width, height, false), reference(source, width, height, true);
        const unsigned sizes[][2]{{16,16},{32,32},{48,48},{53,31},{15,11},{1,1},{960,720}};
        unsigned cases = 0;
        for (const auto &size : sizes) {
            const auto a = actual.render(width, height, size[0], size[1]);
            const auto b = reference.render(width, height, size[0], size[1]);
            for (unsigned i = 0; i < a.size(); ++i)
                for (unsigned channel = 0; channel < 32; channel += 8)
                    if (std::abs(int((a[i] >> channel) & 255) - int((b[i] >> channel) & 255)) > 1) {
                        std::fprintf(stderr, "[gs-presentation] mismatch %ux%u pixel=%u actual=%08X linear=%08X\n", size[0], size[1], i, a[i], b[i]);
                        return 1;
                    }
            if (size[0] == width && size[1] == height) require(a == source, "native pixel centers must be exact");
            ++cases;
        }
        std::fprintf(stderr, "[gs-presentation] %u cases passed: native identity, integer/fractional scaling, downscale and clamp against hardware linear sampler\n", cases);
        return 0;
    } catch (const std::exception &e) { std::fprintf(stderr, "[gs-presentation] %s\n", e.what()); return 1; }
}
