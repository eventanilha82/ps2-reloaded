// Driver-boundary regression. Synthetic GS work and a real GPU; no window/game.
#include <webgpu/webgpu.h>
#include <webgpu/wgpu.h>
#include <cstdio>
#include <cstdint>
#include <vector>
#include "native/presentation_state.hpp"

namespace driver {
WGPUSurfaceGetCurrentTextureStatus status;
unsigned configured = 0, acquired = 0;
std::vector<WGPUPresentMode> supported_modes;
WGPUPresentMode selected_mode = WGPUPresentMode_Undefined;
WGPUSurface create(WGPUInstance, const WGPUSurfaceDescriptor *) {
    return reinterpret_cast<WGPUSurface>(std::uintptr_t{1});
}
WGPUStatus capabilities(WGPUSurface, WGPUAdapter, WGPUSurfaceCapabilities *output) {
    static const WGPUTextureFormat format = WGPUTextureFormat_BGRA8Unorm;
    *output = WGPU_SURFACE_CAPABILITIES_INIT;
    output->formatCount = 1;
    output->formats = &format;
    output->presentModeCount = supported_modes.size();
    output->presentModes = supported_modes.data();
    return WGPUStatus_Success;
}
void free_capabilities(WGPUSurfaceCapabilities) {}
void release(WGPUSurface) {}
void configure(WGPUSurface, const WGPUSurfaceConfiguration *config) {
    ++configured;
    selected_mode = config->presentMode;
}
void acquire(WGPUSurface, WGPUSurfaceTexture *output) {
    WGPUSurfaceTexture result = WGPU_SURFACE_TEXTURE_INIT;
    result.status = status;
    *output = result;
    ++acquired;
}
} // namespace driver

// Surface capabilities/acquisition are the fake driver boundary. Shaders,
// pending GS draws and readback still run through the real GPU.
#define wgpuInstanceCreateSurface driver::create
#define wgpuSurfaceGetCapabilities driver::capabilities
#define wgpuSurfaceCapabilitiesFreeMembers driver::free_capabilities
#define wgpuSurfaceRelease driver::release
#define wgpuSurfaceConfigure driver::configure
#define wgpuSurfaceGetCurrentTexture driver::acquire
#ifndef PS2_GPU_SOURCE
#define PS2_GPU_SOURCE "gs/gpu/gpu.cpp"
#endif
#include PS2_GPU_SOURCE
#undef wgpuInstanceCreateSurface
#undef wgpuSurfaceGetCapabilities
#undef wgpuSurfaceCapabilitiesFreeMembers
#undef wgpuSurfaceRelease
#undef wgpuSurfaceConfigure
#undef wgpuSurfaceGetCurrentTexture
#include "gs/gs.hpp"

int main() {
    namespace gs = ps2::gs;
    namespace gpu = ps2::gs::gpu;
    gs::init();
    if (!gpu::init(gpu::Mode::primary)) return 2;
    bool passed = true;
    struct Modes {
        const char *name;
        std::vector<WGPUPresentMode> available;
        WGPUPresentMode expected;
    };
    const Modes modes[]{
        {"fifo-only", {WGPUPresentMode_Fifo}, WGPUPresentMode_Fifo},
        {"metal", {WGPUPresentMode_Fifo, WGPUPresentMode_Immediate}, WGPUPresentMode_Fifo},
        {"metal-reversed", {WGPUPresentMode_Immediate, WGPUPresentMode_Fifo}, WGPUPresentMode_Fifo},
        {"mailbox", {WGPUPresentMode_Fifo, WGPUPresentMode_Mailbox}, WGPUPresentMode_Mailbox},
        {"all", {WGPUPresentMode_Immediate, WGPUPresentMode_Mailbox, WGPUPresentMode_Fifo}, WGPUPresentMode_Mailbox},
        {"relaxed", {WGPUPresentMode_FifoRelaxed, WGPUPresentMode_Immediate, WGPUPresentMode_Fifo}, WGPUPresentMode_Fifo},
    };
    gpu::SurfaceTarget target{};
    target.kind = gpu::SurfaceTarget::Metal;
    target.width = target.height = 64;
    for (const auto &test : modes) {
        driver::supported_modes = test.available;
        driver::configured = 0;
        if (!gpu::attach_surface(target) || driver::configured != 1 || driver::selected_mode != test.expected) {
            std::fprintf(stderr, "[gs-surface] %s: selected=%u expected=%u\n", test.name,
                         unsigned(driver::selected_mode), unsigned(test.expected));
            passed = false;
        }
        if (gpu::g_blit_group) wgpuBindGroupRelease(gpu::g_blit_group);
        if (gpu::g_blit) wgpuRenderPipelineRelease(gpu::g_blit);
        if (gpu::g_blit_params) wgpuBufferRelease(gpu::g_blit_params);
        gpu::g_blit_group = nullptr;
        gpu::g_blit = nullptr;
        gpu::g_blit_params = nullptr;
    }
    gpu::g_surface = reinterpret_cast<WGPUSurface>(std::uintptr_t{1});
    gpu::g_blit_params = gpu::make_buffer(32, WGPUBufferUsage_Uniform | WGPUBufferUsage_CopyDst);

    struct Case {
        const char *name;
        WGPUSurfaceGetCurrentTextureStatus status;
        unsigned reconfigurations;
        bool available = true;
        unsigned acquisitions = 3;
    };
    const Case cases[]{
        {"timeout", WGPUSurfaceGetCurrentTextureStatus_Timeout, 0},
        {"occluded", static_cast<WGPUSurfaceGetCurrentTextureStatus>(WGPUSurfaceGetCurrentTextureStatus_Occluded), 0},
        {"outdated", WGPUSurfaceGetCurrentTextureStatus_Outdated, 3},
        {"lost", WGPUSurfaceGetCurrentTextureStatus_Lost, 3},
        {"error", WGPUSurfaceGetCurrentTextureStatus_Error, 3},
#ifdef __APPLE__
        {"window-unavailable", WGPUSurfaceGetCurrentTextureStatus_Timeout, 0, false, 0},
        {"window-restored", WGPUSurfaceGetCurrentTextureStatus_Timeout, 0},
#endif
    };
    gpu::DisplaySource display{};
    display.pmode = 0xff21;
    display.circuits[0].fbw = 1;
    display.circuits[0].width = display.circuits[0].height = 64;
    display.width = display.height = 64;
    std::vector<std::uint32_t> clear(gs::kMemorySize / 4);
    unsigned draws = 0;
    for (const auto &test : cases) {
        ps2::host::set_presentation_available(test.available);
        driver::status = test.status;
        driver::configured = driver::acquired = 0;
        for (unsigned repetition = 0; repetition < 3; ++repetition) {
            gpu::write_state(clear, 1, {});
            gs::State state{};
            state.prim = 3;
            state.prmodecont = state.colclamp = 1;
            state.ctx[0].frame = 1u << 16;
            state.ctx[0].zbuf = 16;
            state.ctx[0].scissor = (63ull << 16) | (63ull << 48);
            state.ctx[0].test = (1u << 16) | (2u << 17);
            gs::Vertex vertices[3]{};
            const unsigned xy[3][2]{{8, 8}, {48, 8}, {8, 48}};
            for (unsigned n = 0; n < 3; ++n) {
                vertices[n].x = xy[n][0] * 16;
                vertices[n].y = xy[n][1] * 16;
                vertices[n].r = static_cast<std::uint8_t>(50 + draws);
                vertices[n].g = 120;
                vertices[n].b = 200;
                vertices[n].a = 128;
                vertices[n].q = 1;
                vertices[n].z = 100 + draws;
            }
            ++gs::g_setup_generation;
            gpu::draw(state, vertices, 3);
            passed &= gpu::present(display);
            gpu::download(gs::memory());
            const auto color = gs::read_pixel(gs::PSMCT32, 0, 1, 12, 12);
            const auto depth = gs::read_pixel(gs::PSMZ32, 16 * 32, 1, 12, 12);
            if (color != (0x80C87800u | (50 + draws)) || depth != 100 + draws) {
                std::fprintf(stderr, "[gs-surface] %s lost pending draw %u: color=%08X depth=%u\n", test.name, draws, color, depth);
                passed = false;
            }
            ++draws;
        }
        if (driver::acquired != test.acquisitions || driver::configured != test.reconfigurations) {
            std::fprintf(stderr, "[gs-surface] %s: acquires=%u configure=%u expected=%u\n", test.name, driver::acquired, driver::configured, test.reconfigurations);
            passed = false;
        }
    }
    ps2::host::set_presentation_available(true);
    gpu::g_surface = nullptr;
    wgpuBufferRelease(gpu::g_blit_params);
    gpu::g_blit_params = nullptr;
    if (passed) std::fprintf(stderr, "[gs-surface] 6 presentation and %zu acquisition/lifecycle cases passed: no tearing mode, transient surface preserved, pending color/Z completes\n", std::size(cases) * 3);
    return passed ? 0 : 1;
}
