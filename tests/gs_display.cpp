// Synthetic scanout regression. No game data or reference-emulator code.
// GS User's Manual 6.0: read circuits, PMODE and framebuffer color formats.
#include <webgpu/webgpu.h>
#include <webgpu/wgpu.h>

namespace display_driver {
void acquire(WGPUSurface, WGPUSurfaceTexture* out) {
    WGPUSurfaceTexture value = WGPU_SURFACE_TEXTURE_INIT;
    value.status = WGPUSurfaceGetCurrentTextureStatus_Timeout;
    *out = value;
}
}

// Only acquisition is substituted. Scanout and readback use real GPU work.
#define wgpuSurfaceGetCurrentTexture display_driver::acquire
#include "gs/gpu/gpu.cpp"
#undef wgpuSurfaceGetCurrentTexture

#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {
using namespace ps2::gs;
using Pixels = std::vector<std::uint32_t>;
constexpr std::uint32_t red = 0xff0000ff, blue = 0xffff0000;
constexpr std::uint32_t green = 0xff00ff00, purple = 0xff7f0080;
bool accelerated = false;
unsigned cases = 0;

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

unsigned scale() { return gpu::mode() == gpu::Mode::primary ? gpu::g_scale : 1; }

std::uint64_t rectangle(unsigned x, unsigned y, unsigned w, unsigned h,
                        unsigned magh = 1, unsigned magv = 1) {
    return x | (std::uint64_t(y) << 12) | (std::uint64_t(magh - 1) << 23) |
           (std::uint64_t(magv - 1) << 27) | (std::uint64_t(w - 1) << 32) |
           (std::uint64_t(h - 1) << 44);
}

void configure(std::uint64_t pmode, unsigned w = 4, unsigned h = 4,
               unsigned psm0 = PSMCT32, unsigned psm1 = PSMCT32) {
    write_privileged(0x12000000, pmode);
    write_privileged(0x12000020, 0);
    write_privileged(0x12000070, (1ull << 9) | (std::uint64_t(psm0) << 15));
    write_privileged(0x12000090, 16ull | (1ull << 9) | (std::uint64_t(psm1) << 15));
    write_privileged(0x12000080, rectangle(0, 25, w, h));
    write_privileged(0x120000a0, rectangle(0, 25, w, h));
    write_privileged(0x120000e0, 0);
}

void upload() {
    if (!accelerated) return;
    Pixels vram(kMemorySize / 4);
    std::memcpy(vram.data(), memory(), kMemorySize);
    gpu::write_state(vram, 1, {});
}

void fill(std::uint32_t front = 0x800000ff, std::uint32_t back = 0x80ff0000,
          unsigned psm0 = PSMCT32, unsigned psm1 = PSMCT32) {
    std::memset(memory(), 0, kMemorySize);
    for (unsigned y = 0; y < 16; ++y) {
        for (unsigned x = 0; x < 16; ++x) {
            write_pixel(psm0, 0, 1, x, y, front);
            write_pixel(psm1, 512, 1, x, y, back);
        }
    }
    upload();
}

void compare(const char* name, const Pixels& actual, unsigned width, unsigned height,
             const Pixels& expected, unsigned ew, unsigned eh, unsigned tolerance = 0) {
    const auto factor = scale();
    require(width == ew * factor && height == eh * factor && actual.size() == width * height,
            "scanout dimensions changed");
    for (unsigned y = 0; y < height; ++y) {
        for (unsigned x = 0; x < width; ++x) {
            const auto got = actual[y * width + x], want = expected[(y / factor) * ew + x / factor];
            require((got >> 24) == 255, "host scanout must remain opaque");
            for (unsigned shift = 0; shift < 24; shift += 8) {
                const int delta = std::abs(int((got >> shift) & 255) - int((want >> shift) & 255));
                if (delta > int(tolerance)) {
                    std::fprintf(stderr, "[gs-display] %s (%u,%u) got=%08X expected=%08X\n", name, x, y, got, want);
                    throw std::runtime_error("PCRTC output mismatch");
                }
            }
        }
    }
    ++cases;
}

void expect(const char* name, const Pixels& pixels, unsigned ew = 4, unsigned eh = 4,
            unsigned tolerance = 0, const DisplayRegs* captured = nullptr) {
    Pixels actual;
    unsigned width = 0, height = 0;
    require(captured ? display(*captured, actual, width, height) : display(actual, width, height),
            "display returned no frame");
    compare(name, actual, width, height, pixels, ew, eh, tolerance);
}

void uniform(const char* name, std::uint32_t color, unsigned w = 4, unsigned h = 4,
             unsigned tolerance = 0, const DisplayRegs* captured = nullptr) {
    expect(name, Pixels(w * h, color), w, h, tolerance, captured);
}

// Independent oracle: the GPU fixed-function blend unit evaluates RGB.
// This shader supplies colors/alpha; it contains no RGB blend equation.
Pixels hardware_curve(float alpha_scale) {
    constexpr const char* shader = R"WGSL(
struct Params { rgb: vec3<f32>, alpha_scale: f32 }
@group(0) @binding(0) var<uniform> params: Params;
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4<f32> {
    let p = vec2<f32>(f32((i << 1u) & 2u), f32(i & 2u));
    return vec4<f32>(p * 2.0 - 1.0, 0.0, 1.0);
}
@fragment fn fs(@builtin(position) p: vec4<f32>) -> @location(0) vec4<f32> {
    let a = min(f32(u32(p.x)) / 255.0 * params.alpha_scale, 1.0);
    return vec4<f32>(params.rgb, a);
}
)WGSL";
    WGPUShaderSourceWGSL code = WGPU_SHADER_SOURCE_WGSL_INIT;
    code.code = gpu::view(shader);
    WGPUShaderModuleDescriptor md = WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
    md.nextInChain = &code.chain;
    auto module = wgpuDeviceCreateShaderModule(gpu::g_device, &md);
    WGPUBindGroupLayoutEntry le = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
    le.binding = 0; le.visibility = WGPUShaderStage_Fragment; le.buffer.type = WGPUBufferBindingType_Uniform;
    WGPUBindGroupLayoutDescriptor ld = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
    ld.entryCount = 1; ld.entries = &le;
    auto layout = wgpuDeviceCreateBindGroupLayout(gpu::g_device, &ld);
    WGPUPipelineLayoutDescriptor pld = WGPU_PIPELINE_LAYOUT_DESCRIPTOR_INIT;
    pld.bindGroupLayoutCount = 1; pld.bindGroupLayouts = &layout;
    auto pipeline_layout = wgpuDeviceCreatePipelineLayout(gpu::g_device, &pld);
    WGPUBlendState blend = WGPU_BLEND_STATE_INIT;
    blend.color.operation = WGPUBlendOperation_Add;
    blend.color.srcFactor = WGPUBlendFactor_SrcAlpha;
    blend.color.dstFactor = WGPUBlendFactor_OneMinusSrcAlpha;
    blend.alpha.operation = WGPUBlendOperation_Add;
    blend.alpha.srcFactor = WGPUBlendFactor_Zero;
    blend.alpha.dstFactor = WGPUBlendFactor_One;
    WGPUColorTargetState color = WGPU_COLOR_TARGET_STATE_INIT;
    color.format = WGPUTextureFormat_RGBA8Unorm; color.blend = &blend;
    WGPUFragmentState fs = WGPU_FRAGMENT_STATE_INIT;
    fs.module = module; fs.entryPoint = gpu::view("fs"); fs.targetCount = 1; fs.targets = &color;
    WGPURenderPipelineDescriptor pd = WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
    pd.layout = pipeline_layout; pd.vertex.module = module; pd.vertex.entryPoint = gpu::view("vs"); pd.fragment = &fs;
    auto pipeline = wgpuDeviceCreateRenderPipeline(gpu::g_device, &pd);
    require(pipeline != nullptr, "reference blend pipeline");
    auto params = gpu::make_buffer(16, WGPUBufferUsage_Uniform | WGPUBufferUsage_CopyDst);
    const float values[]{37.0f / 255, 149.0f / 255, 231.0f / 255, alpha_scale};
    wgpuQueueWriteBuffer(gpu::g_queue, params, 0, values, sizeof values);
    WGPUBindGroupEntry be = WGPU_BIND_GROUP_ENTRY_INIT;
    be.binding = 0; be.buffer = params; be.size = 16;
    WGPUBindGroupDescriptor bd = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    bd.layout = layout; bd.entryCount = 1; bd.entries = &be;
    auto group = wgpuDeviceCreateBindGroup(gpu::g_device, &bd);
    WGPUTextureDescriptor td = WGPU_TEXTURE_DESCRIPTOR_INIT;
    td.dimension = WGPUTextureDimension_2D; td.size = {256, 1, 1};
    td.format = WGPUTextureFormat_RGBA8Unorm; td.mipLevelCount = td.sampleCount = 1;
    td.usage = WGPUTextureUsage_RenderAttachment | WGPUTextureUsage_CopySrc;
    auto target = wgpuDeviceCreateTexture(gpu::g_device, &td);
    auto view = wgpuTextureCreateView(target, nullptr);
    auto buffer = gpu::make_buffer(1024, WGPUBufferUsage_CopyDst | WGPUBufferUsage_CopySrc);
    auto encoder = wgpuDeviceCreateCommandEncoder(gpu::g_device, nullptr);
    WGPURenderPassColorAttachment attachment = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
    attachment.view = view; attachment.loadOp = WGPULoadOp_Clear; attachment.storeOp = WGPUStoreOp_Store;
    attachment.clearValue = {211.0 / 255, 81.0 / 255, 17.0 / 255, 1.0};
    WGPURenderPassDescriptor pass_desc = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
    pass_desc.colorAttachmentCount = 1; pass_desc.colorAttachments = &attachment;
    auto pass = wgpuCommandEncoderBeginRenderPass(encoder, &pass_desc);
    wgpuRenderPassEncoderSetPipeline(pass, pipeline);
    wgpuRenderPassEncoderSetBindGroup(pass, 0, group, 0, nullptr);
    wgpuRenderPassEncoderDraw(pass, 3, 1, 0, 0);
    wgpuRenderPassEncoderEnd(pass); wgpuRenderPassEncoderRelease(pass);
    WGPUTexelCopyTextureInfo from = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT; from.texture = target;
    WGPUTexelCopyBufferInfo to = WGPU_TEXEL_COPY_BUFFER_INFO_INIT;
    to.buffer = buffer; to.layout.bytesPerRow = 1024; to.layout.rowsPerImage = 1;
    const WGPUExtent3D extent{256, 1, 1};
    wgpuCommandEncoderCopyTextureToBuffer(encoder, &from, &to, &extent);
    auto command = wgpuCommandEncoderFinish(encoder, nullptr);
    wgpuQueueSubmit(gpu::g_queue, 1, &command);
    wgpuCommandBufferRelease(command); wgpuCommandEncoderRelease(encoder);
    Pixels result(256); gpu::read_back(buffer, 1024, result.data());
    wgpuBufferRelease(buffer); wgpuTextureViewRelease(view); wgpuTextureRelease(target);
    wgpuBindGroupRelease(group); wgpuBufferRelease(params);
    wgpuRenderPipelineRelease(pipeline); wgpuPipelineLayoutRelease(pipeline_layout);
    wgpuBindGroupLayoutRelease(layout); wgpuShaderModuleRelease(module);
    return result;
}

void manual_cases() {
    fill();
    for (const auto& test : std::array<std::array<std::uint32_t, 2>, 8>{{
             {0x8023, purple}, {0xff23, red}, {0x0023, blue}, {0x0003, red},
             {0x8063, purple}, {0xff21, red}, {0x0002, blue}, {0x0021, 0xff000000}}}) {
        configure(test[0]); uniform("enable and fixed/pixel alpha", test[1]);
    }
    configure(0x80a3); write_privileged(0x120000e0, 0x00ff00);
    uniform("SLBG selects background", 0xff007f80);
    configure(0x0082); write_privileged(0x120000e0, 0x00ff00);
    uniform("circuit 2 disabled as OUT1 destination", green);
    configure(0x0021); write_privileged(0x120000e0, 0x00ff00);
    const auto captured = display_regs(); write_privileged(0x120000e0, 0xff0000);
    uniform("queued background is captured", green, 4, 4, 0, &captured);

    for (const auto& test : std::array<std::array<std::uint32_t, 2>, 5>{{
             {0, blue}, {1, 0xfffd0002}, {64, purple}, {127, 0xff0100fe}, {255, red}}}) {
        fill((test[0] << 24) | 0xff); configure(3);
        uniform("framebuffer alpha expand and clamp", test[1]);
    }
    fill(0x000000ff); configure(0x8023);
    uniform("MMOD fixed alpha ignores pixel alpha", purple);
    for (unsigned psm : {unsigned(PSMCT16), unsigned(PSMCT16S)}) {
        fill(0x801f, 0x80ff0000, psm); configure(3, 4, 4, psm);
        uniform("16-bit alpha set", 0xff0000f8);
        fill(0x001f, 0x80ff0000, psm); configure(3, 4, 4, psm);
        uniform("16-bit alpha clear", blue);
    }
    fill(0x000000ff, 0x80ff0000, PSMCT24); configure(3, 4, 4, PSMCT24);
    uniform("24-bit implicit alpha", red);

    fill(); configure(0x8023); write_privileged(0x120000e0, 0x00ff00);
    write_privileged(0x12000080, rectangle(100, 25, 4, 4));
    write_privileged(0x120000a0, rectangle(102, 25, 4, 4));
    Pixels horizontal;
    for (unsigned y = 0; y < 4; ++y)
        for (auto c : {0xff007f80u, 0xff007f80u, purple, purple, blue, blue}) horizontal.push_back(c);
    expect("independent DISPLAY offsets", horizontal, 6, 4);
    configure(0x8023); write_privileged(0x120000e0, 0x00ff00);
    write_privileged(0x120000a0, rectangle(0, 26, 4, 4));
    Pixels vertical;
    for (auto color : {0xff007f80u, purple, purple, purple, blue})
        vertical.insert(vertical.end(), 4, color);
    expect("independent vertical rectangles", vertical, 4, 5);

    configure(0xff23);
    const std::array<std::uint32_t, 4> pattern{red, green, blue, 0xffffffff};
    for (unsigned y = 0; y < 8; ++y)
        for (unsigned x = 0; x < 8; ++x) write_pixel(PSMCT32, 0, 1, x, y, pattern[x % 4]);
    upload();
    write_privileged(0x12000080, rectangle(0, 25, 8, 4, 2));
    write_privileged(0x120000a0, rectangle(0, 25, 8, 4));
    Pixels magnified;
    for (unsigned y = 0; y < 4; ++y)
        for (auto c : pattern) { magnified.push_back(c); magnified.push_back(c); }
    expect("independent horizontal magnification", magnified, 8, 4);
    configure(0xff23);
    for (unsigned y = 0; y < 8; ++y)
        for (unsigned x = 0; x < 8; ++x) write_pixel(PSMCT32, 0, 1, x, y, pattern[y % 4]);
    upload();
    write_privileged(0x12000080, rectangle(0, 25, 4, 8, 1, 2));
    write_privileged(0x120000a0, rectangle(0, 25, 4, 8));
    magnified.clear();
    for (auto c : pattern) magnified.insert(magnified.end(), 8, c);
    expect("independent vertical magnification", magnified, 4, 8);

    fill(); configure(0x8023);
    for (unsigned y = 0; y < 8; ++y)
        for (unsigned x = 0; x < 4; ++x) write_pixel(PSMCT32, 0, 1, x, y, (y & 1) ? red : blue);
    upload();
    write_privileged(0x12000070, (1ull << 9) | (1ull << 43));
    write_privileged(0x12000090, 1ull << 9);
    Pixels filtered;
    for (unsigned y = 0; y < 4; ++y) filtered.insert(filtered.end(), 4, (y & 1) ? 0xff80007f : purple);
    expect("shared buffer with DBY offset", filtered);
    // Preserve existing field expansion; this is not a deinterlace oracle.
    write_privileged(0x12000020, 3);
    filtered.clear();
    for (unsigned y = 0; y < 4; ++y) filtered.insert(filtered.end(), 4, (y / 2) ? 0xff80007f : purple);
    expect("legacy field expansion after merge", filtered);

    fill(); configure(0x8023);
    write_privileged(0x12000080, rectangle(650, 25, 20, 4, 5));
    write_privileged(0x120000a0, rectangle(650, 25, 20, 4, 5));
    uniform("VCK magnification preserves native dimensions", purple);
    configure(0);
    Pixels pixels; unsigned width = 99, height = 99;
    require(!display(pixels, width, height), "disabled scanout produced a frame"); ++cases;
    configure(0x8023, 4096, 4);
    require(!display(pixels, width, height), "unsupported canvas was not bounded"); ++cases;
}

void independent_blending() {
    const auto fixed = hardware_curve(1), per_pixel = hardware_curve(2);
    fill(0x00e79525, 0x801151d3);
    for (unsigned alpha = 0; alpha < 256; ++alpha) {
        configure((alpha << 8) | 0x23);
        gpu::g_mode = gpu::Mode::off;
        uniform("CPU vs hardware ALP", fixed[alpha], 4, 4, 1);
        gpu::g_mode = gpu::Mode::primary;
        uniform("GPU vs hardware ALP", fixed[alpha], 4, 4, 1);
    }
    configure(3, 16, 16);
    for (unsigned i = 0; i < 256; ++i) write_pixel(PSMCT32, 0, 1, i % 16, i / 16, (i << 24) | 0x00e79525);
    upload();
    gpu::g_mode = gpu::Mode::off;
    expect("CPU pixel alpha vs hardware", per_pixel, 16, 16, 1);
    gpu::g_mode = gpu::Mode::primary;
    expect("GPU pixel alpha vs hardware", per_pixel, 16, 16, 1);
}

void queued_paths() {
    fill(); configure(0x8023);
    Pixels pixels; unsigned width = 0, height = 0;
    bool ready = false;
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!ready && std::chrono::steady_clock::now() < end) {
        ready = copy_frame(pixels, width, height);
        if (!ready) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    require(ready, "async scanout did not complete");
    compare("copy_frame composes both circuits", pixels, width, height, Pixels(16, purple), 4, 4);
    gpu::g_surface = reinterpret_cast<WGPUSurface>(std::uintptr_t{1});
    gpu::g_blit_params = gpu::make_buffer(32, WGPUBufferUsage_Uniform | WGPUBufferUsage_CopyDst);
    gpu::g_surface_width = gpu::g_surface_height = 4 * scale();
    const auto field = gpu::field_base(gpu::g_field);
    require(present(), "present rejected valid scanout");
    gpu::g_surface = nullptr;
    wgpuBufferRelease(gpu::g_blit_params); gpu::g_blit_params = nullptr;
    const auto size = 16 * scale() * scale();
    auto buffer = gpu::make_buffer(size * 4, WGPUBufferUsage_CopySrc | WGPUBufferUsage_CopyDst);
    auto encoder = wgpuDeviceCreateCommandEncoder(gpu::g_device, nullptr);
    wgpuCommandEncoderCopyBufferToBuffer(encoder, gpu::g_scratch, std::uint64_t(field) * 4, buffer, 0, size * 4);
    auto command = wgpuCommandEncoderFinish(encoder, nullptr);
    wgpuQueueSubmit(gpu::g_queue, 1, &command);
    wgpuCommandBufferRelease(command); wgpuCommandEncoderRelease(encoder);
    pixels.resize(size); gpu::read_back(buffer, size * 4, pixels.data()); wgpuBufferRelease(buffer);
    compare("present composes both circuits", pixels, 4 * scale(), 4 * scale(), Pixels(16, purple), 4, 4);
}
}

int main(int argc, char**) {
    try {
        init();
        accelerated = argc > 1;
        if (accelerated) require(gpu::init(gpu::Mode::primary), "GPU initialization failed");
        manual_cases();
        if (accelerated) { independent_blending(); queued_paths(); }
        std::printf("[gs-display] %u cases passed (%s, scale %u): PMODE, formats, rectangles, DBY and magnification%s\n",
                    cases, accelerated ? "CPU/Metal" : "CPU", scale(),
                    accelerated ? "; 256 ALP and 256 pixel-alpha hardware blend references; async/present" : "");
        return 0;
    } catch (const std::exception& error) {
        gpu::g_surface = nullptr;
        std::fprintf(stderr, "[gs-display] FAIL: %s\n", error.what());
        return 1;
    }
}
