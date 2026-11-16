// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <webgpu/webgpu.h>
#include <webgpu/wgpu.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

namespace gswgpu {
template<class T> struct AsyncResult
{
    T value{};
    std::atomic<bool> done{false};
};

struct ScopeError
{
    WGPUPopErrorScopeStatus status{};
    WGPUErrorType type{};
    std::string message;
};

struct PresentTarget
{
    WGPUTexture texture = nullptr;
    WGPUTextureView view = nullptr;
    WGPUTextureFormat format = WGPUTextureFormat_Undefined;
    uint32_t width = 0, height = 0;
};

// The existing host owns the surface and its acquisition/recovery policy.
// All calls run on the GS thread. A nonempty target is borrowed until finish;
// Both handles null means a skipped acquisition and requires no finish call.
// Partial targets are invalid leases and are discarded with finish(false).
class Presentation
{
public:
    virtual ~Presentation() = default;
    virtual bool has_surface() const noexcept = 0;
    virtual PresentTarget acquire() = 0;
    virtual void finish(bool present) noexcept = 0;
};

// Retains instance/device handles supplied by the existing host. The adapter
// that created the device is borrowed only for its identity query. Owns no
// adapter, surface, window, event loop or audio device. Use on the GS thread.
class Context final
{
public:
    Context(WGPUInstance host_instance, WGPUAdapter host_adapter, WGPUDevice host_device)
        : instance(host_instance), device(host_device)
    {
        if (!instance || !host_adapter || !device) throw std::invalid_argument("GS wgpu host handles are missing");
        // wgpu-native's DeviceGetAdapterInfo is unimplemented in the pin.
        // Query the host adapter instead.
        auto info = WGPU_ADAPTER_INFO_INIT;
        const auto status = wgpuAdapterGetInfo(host_adapter, &info);
        if (status != WGPUStatus_Success) {
            wgpuAdapterInfoFreeMembers(info);
            throw std::runtime_error("GS wgpu adapter identity query failed");
        }
        const std::string_view name(info.device.data ? info.device.data : "", info.device.data ? info.device.length : 0);
        // Same Apple-device match as pinned GSMTLDeviceInfo. Metal currently
        // reports vendorID=0 here, so its device name is also required.
        apple_shader_depth = info.backendType == WGPUBackendType_Metal &&
            (info.vendorID == 0x106b || name.find("Apple") != std::string_view::npos);
        wgpuAdapterInfoFreeMembers(info);
        wgpuInstanceAddRef(instance);
        wgpuDeviceAddRef(device);
    }
    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;
    ~Context()
    {
        wgpuDeviceRelease(device);
        wgpuInstanceRelease(instance);
    }

    bool needs_shader_depth_workaround() const noexcept { return apple_shader_depth; }

    void begin_scope() { wgpuDevicePushErrorScope(device, WGPUErrorFilter_Validation); }
    ScopeError end_scope()
    {
        AsyncResult<ScopeError> result;
        auto callback = WGPU_POP_ERROR_SCOPE_CALLBACK_INFO_INIT;
        callback.mode = WGPUCallbackMode_AllowSpontaneous;
        callback.userdata1 = &result;
        callback.callback = [](WGPUPopErrorScopeStatus status, WGPUErrorType type,
                               WGPUStringView message, void* output, void*) {
            auto& result = *static_cast<AsyncResult<ScopeError>*>(output);
            result.value.status = status;
            result.value.type = type;
            if (message.data && message.length) result.value.message.assign(message.data, message.length);
            result.done.store(true, std::memory_order_release);
        };
        wgpuDevicePopErrorScope(device, callback);
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (!result.done.load(std::memory_order_acquire)) {
            if (std::chrono::steady_clock::now() > deadline) {
                // A pending callback retains its userdata address. Terminating
                // prevents a timeout from unwinding into a dangling callback.
                std::fputs("EXPLICIT_STOP: GS wgpu validation callback deadline\n", stderr);
                std::_Exit(3);
            }
            wgpuDevicePoll(device, false, nullptr);
            wgpuInstanceProcessEvents(instance);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        return std::move(result.value);
    }

    WGPUInstance const instance;
    WGPUDevice const device;
    Presentation* presentation = nullptr; // Host-owned; outlives the GS device.

private:
    bool apple_shader_depth = false;
};
}
