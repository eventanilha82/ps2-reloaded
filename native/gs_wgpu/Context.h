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
};
}
