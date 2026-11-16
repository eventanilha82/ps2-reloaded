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

// Retains handles supplied by the existing host. Owns no adapter, surface,
// window, event loop, or audio device. Use from the GS submission thread.
class Context final
{
public:
    Context(WGPUInstance host_instance, WGPUDevice host_device)
        : instance(host_instance), device(host_device)
    {
        if (!instance || !device) throw std::invalid_argument("GS wgpu host handles are missing");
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
};
}
