// SPDX-License-Identifier: GPL-3.0-or-later
// Request/surface policy derives from PS2 Web Recomp's native GPU host (MIT).
#include "HostGPU.h"
#include "presentation_state.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace gswgpu::host {
namespace {
void release(WGPUAdapter value) { wgpuAdapterRelease(value); }
void release(WGPUDevice value) { wgpuDeviceRelease(value); }
template<class T> struct Request {
    std::mutex mutex;
    T value{};
    std::string error;
    std::atomic<bool> done{false};
    ~Request() { if (value) release(value); }
};
template<class T> using CallbackOwner = std::shared_ptr<Request<T>>;
template<class T> void complete(void* userdata, T value, bool success, WGPUStringView message) {
    const std::unique_ptr<CallbackOwner<T>> callback(static_cast<CallbackOwner<T>*>(userdata));
    auto& state = **callback;
    const std::lock_guard lock(state.mutex);
    if (success) state.value = value;
    else {
        if (value) release(value);
        if (message.data && message.length) state.error.assign(message.data, message.length);
    }
    state.done.store(true, std::memory_order_release);
}
template<class T> T await(WGPUInstance instance, const CallbackOwner<T>& state) {
    const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!state->done.load(std::memory_order_acquire)) {
        if (std::chrono::steady_clock::now() >= until)
            throw std::runtime_error("GS host GPU callback deadline exceeded");
        wgpuInstanceProcessEvents(instance);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    const std::lock_guard lock(state->mutex);
    if (!state->value) throw std::runtime_error("GS host GPU request failed: " + state->error);
    return std::exchange(state->value, nullptr);
}
[[noreturn]] void fatal(const char* operation, WGPUStringView message) {
    std::fprintf(stderr, "EXPLICIT_STOP: GS host %s: %.*s\n", operation,
        int(std::min(message.length, size_t(4096))), message.data ? message.data : "");
    std::fflush(stderr); std::_Exit(4);
}
}
Device::Device()
{
    try {
        WGPUInstanceExtras extras{};
        extras.chain.sType = static_cast<WGPUSType>(WGPUSType_InstanceExtras);
        extras.backends = WGPUInstanceBackend_Primary;
        auto descriptor = WGPU_INSTANCE_DESCRIPTOR_INIT; descriptor.nextInChain = &extras.chain;
        instance = wgpuCreateInstance(&descriptor);
        if (!instance) throw std::runtime_error("GS host GPU instance creation failed");
        auto options = WGPU_REQUEST_ADAPTER_OPTIONS_INIT;
        options.backendType = WGPUBackendType_Metal;
        options.powerPreference = std::getenv("PS2_GPU_LOW_POWER") ? WGPUPowerPreference_LowPower : WGPUPowerPreference_HighPerformance;
        options.forceFallbackAdapter = std::getenv("PS2_GPU_FALLBACK") != nullptr;
        auto requested = std::make_shared<Request<WGPUAdapter>>();
        auto callback = WGPU_REQUEST_ADAPTER_CALLBACK_INFO_INIT;
        callback.mode = WGPUCallbackMode_AllowSpontaneous;
        callback.userdata1 = new CallbackOwner<WGPUAdapter>(requested);
        callback.callback = [](WGPURequestAdapterStatus status, WGPUAdapter value, WGPUStringView message, void* out, void*) {
            complete(out, value, status == WGPURequestAdapterStatus_Success, message);
        };
        wgpuInstanceRequestAdapter(instance, &options, callback); adapter = await(instance, requested);
        std::vector<WGPUFeatureName> features{
            WGPUFeatureName_DualSourceBlending, WGPUFeatureName_Depth32FloatStencil8,
            WGPUFeatureName(WGPUNativeFeature_TextureFormat16bitNorm),
            WGPUFeatureName(WGPUNativeFeature_TextureAdapterSpecificFormatFeatures)};
        for (const auto feature : features)
            if (!wgpuAdapterHasFeature(adapter, feature)) throw std::runtime_error("GS host adapter lacks a required GS feature");
        if (wgpuAdapterHasFeature(adapter, WGPUFeatureName_PrimitiveIndex)) features.push_back(WGPUFeatureName_PrimitiveIndex);
        auto device_descriptor = WGPU_DEVICE_DESCRIPTOR_INIT;
        device_descriptor.requiredFeatureCount = features.size(); device_descriptor.requiredFeatures = features.data();
        device_descriptor.uncapturedErrorCallbackInfo.callback = [](WGPUDevice const*, WGPUErrorType, WGPUStringView message, void*, void*) {
            fatal("uncaptured GPU error", message);
        };
        device_descriptor.deviceLostCallbackInfo.mode = WGPUCallbackMode_AllowSpontaneous;
        device_descriptor.deviceLostCallbackInfo.callback = [](WGPUDevice const*, WGPUDeviceLostReason reason, WGPUStringView message, void*, void*) {
            if (reason != WGPUDeviceLostReason_Destroyed && reason != WGPUDeviceLostReason_CallbackCancelled && reason != WGPUDeviceLostReason_FailedCreation)
                fatal("device lost", message);
        };
        auto requested_device = std::make_shared<Request<WGPUDevice>>();
        auto device_callback = WGPU_REQUEST_DEVICE_CALLBACK_INFO_INIT;
        device_callback.mode = WGPUCallbackMode_AllowSpontaneous;
        device_callback.userdata1 = new CallbackOwner<WGPUDevice>(requested_device);
        device_callback.callback = [](WGPURequestDeviceStatus status, WGPUDevice value, WGPUStringView message, void* out, void*) {
            complete(out, value, status == WGPURequestDeviceStatus_Success, message);
        };
        wgpuAdapterRequestDevice(adapter, &device_descriptor, device_callback); device = await(instance, requested_device);
    } catch (...) { release(); throw; }
}
Device::~Device() { release(); }
void Device::release() noexcept {
    if (device) wgpuDeviceRelease(std::exchange(device, nullptr));
    if (adapter) wgpuAdapterRelease(std::exchange(adapter, nullptr));
    if (instance) wgpuInstanceRelease(std::exchange(instance, nullptr));
}
Surface::Surface(Device& gpu, void* layer, std::uint32_t width, std::uint32_t height)
    : gpu(gpu), width(width), height(height)
{
    if (!layer || !width || !height) throw std::invalid_argument("GS host surface requires a layer and nonzero extent");
    auto metal = WGPU_SURFACE_SOURCE_METAL_LAYER_INIT; metal.layer = layer;
    auto descriptor = WGPU_SURFACE_DESCRIPTOR_INIT; descriptor.nextInChain = &metal.chain;
    surface = wgpuInstanceCreateSurface(gpu.instance, &descriptor);
    if (!surface) throw std::runtime_error("GS host surface creation failed");
    auto caps = WGPU_SURFACE_CAPABILITIES_INIT;
    try {
        if (wgpuSurfaceGetCapabilities(surface, gpu.adapter, &caps) != WGPUStatus_Success)
            throw std::runtime_error("GS host surface capabilities failed");
        for (size_t i = 0; i < caps.formatCount; ++i)
            if (caps.formats[i] == WGPUTextureFormat_BGRA8Unorm || caps.formats[i] == WGPUTextureFormat_RGBA8Unorm) { format = caps.formats[i]; break; }
        for (size_t i = 0; i < caps.presentModeCount; ++i)
            if (caps.presentModes[i] == WGPUPresentMode_Mailbox) mode = WGPUPresentMode_Mailbox;
        if (format == WGPUTextureFormat_Undefined) throw std::runtime_error("GS host requires non-sRGB RGBA/BGRA presentation");
        configure();
    } catch (...) { wgpuSurfaceCapabilitiesFreeMembers(caps); wgpuSurfaceRelease(surface); surface = nullptr; throw; }
    wgpuSurfaceCapabilitiesFreeMembers(caps);
    std::fprintf(stderr, "[GS/wgpu] host surface ready: %ux%u %s vsync\n", width, height, mode == WGPUPresentMode_Mailbox ? "mailbox" : "fifo");
}
Surface::~Surface() { finish(false); if (surface) { wgpuSurfaceUnconfigure(surface); wgpuSurfaceRelease(surface); } }
void Surface::configure() {
    if (active.texture) throw std::logic_error("GS host cannot reconfigure a borrowed surface target");
    auto config = WGPU_SURFACE_CONFIGURATION_INIT; config.device = gpu.device;
    config.format = format; config.usage = WGPUTextureUsage_RenderAttachment;
    config.width = width; config.height = height; config.presentMode = mode; config.alphaMode = WGPUCompositeAlphaMode_Auto;
    wgpuSurfaceConfigure(surface, &config);
}
void Surface::resize(std::uint32_t w, std::uint32_t h) {
    if (width == w && height == h) return;
    width = w; height = h; if (width && height) configure();
}
PresentTarget Surface::acquire() {
    if (active.texture) throw std::logic_error("GS host surface target is already borrowed");
    if (stopping || !width || !height || !ps2::host::presentation_available()) { ++suspended; return {}; }
    wgpuSurfaceGetCurrentTexture(surface, &active);
    if (active.status != WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal && active.status != WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal) {
        const auto status = active.status; finish(false); ++skipped;
        if (status == WGPUSurfaceGetCurrentTextureStatus_Timeout || uint32_t(status) == uint32_t(WGPUSurfaceGetCurrentTextureStatus_Occluded)) return {};
        if (status == WGPUSurfaceGetCurrentTextureStatus_Outdated || status == WGPUSurfaceGetCurrentTextureStatus_Lost) { configure(); return {}; }
        throw std::runtime_error("GS host surface acquisition failed: " + std::to_string(unsigned(status)));
    }
    view = wgpuTextureCreateView(active.texture, nullptr);
    if (!view) { finish(false); throw std::runtime_error("GS host surface view creation failed"); }
    ++acquired; return {active.texture, view, format, width, height};
}
void Surface::finish(bool present) noexcept {
    if (present && active.texture && wgpuSurfacePresent(surface) != WGPUStatus_Success) ++errors;
    if (view) wgpuTextureViewRelease(std::exchange(view, nullptr));
    if (active.texture) wgpuTextureRelease(active.texture);
    active = WGPU_SURFACE_TEXTURE_INIT;
}
}
