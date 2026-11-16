// SPDX-License-Identifier: GPL-3.0-or-later
// Host GPU ownership and surface policy; GS rendering remains in AotSession.
#pragma once
#include "../Context.h"
#include <cstdint>

namespace gswgpu::host {
class Device final {
public:
    Device();
    ~Device();
    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;
    WGPUInstance instance = nullptr;
    WGPUAdapter adapter = nullptr;
    WGPUDevice device = nullptr;
private:
    void release() noexcept;
};

class Surface final : public Presentation {
public:
    Surface(Device& gpu, void* metal_layer, std::uint32_t width, std::uint32_t height);
    ~Surface() override;
    bool has_surface() const noexcept override { return surface != nullptr; }
    PresentTarget acquire() override;
    void finish(bool present) noexcept override;
    void resize(std::uint32_t width, std::uint32_t height);
    void stop() noexcept { stopping = true; }
    std::uint64_t acquired = 0, suspended = 0, skipped = 0, errors = 0;
private:
    void configure();
    Device& gpu;
    WGPUSurface surface = nullptr;
    WGPUTextureView view = nullptr;
    WGPUSurfaceTexture active = WGPU_SURFACE_TEXTURE_INIT;
    WGPUTextureFormat format = WGPUTextureFormat_Undefined;
    WGPUPresentMode mode = WGPUPresentMode_Fifo;
    std::uint32_t width, height;
    bool stopping = false;
};
}
