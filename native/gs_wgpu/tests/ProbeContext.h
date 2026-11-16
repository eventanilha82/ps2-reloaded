// SPDX-License-Identifier: GPL-3.0-or-later
// Test-only Metal adapter selection; production receives the host device.
#pragma once
#include <webgpu/webgpu.h>
#include <webgpu/wgpu.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>

template<class T> struct AsyncResult {T value{};std::atomic<bool> done{false};};
template<class T> void await_result(WGPUInstance instance,AsyncResult<T>& result) {
    const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(10);
    while(!result.done.load(std::memory_order_acquire)) {
        if(std::chrono::steady_clock::now()>until){std::fputs("GPU probe callback deadline\n",stderr);std::_Exit(3);}
        wgpuInstanceProcessEvents(instance);std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}
struct ScopeError {WGPUPopErrorScopeStatus status{};WGPUErrorType type{};std::string message;};
struct ProbeContext {
    WGPUInstance instance=nullptr;WGPUAdapter adapter=nullptr;WGPUDevice device=nullptr;
    ProbeContext() {
        auto id=WGPU_INSTANCE_DESCRIPTOR_INIT;instance=wgpuCreateInstance(&id);if(!instance)std::exit(2);
        auto options=WGPU_REQUEST_ADAPTER_OPTIONS_INIT;options.backendType=WGPUBackendType_Metal;options.powerPreference=WGPUPowerPreference_HighPerformance;
        AsyncResult<WGPUAdapter> a;auto acb=WGPU_REQUEST_ADAPTER_CALLBACK_INFO_INIT;acb.mode=WGPUCallbackMode_AllowSpontaneous;acb.userdata1=&a;
        acb.callback=[](WGPURequestAdapterStatus status,WGPUAdapter value,WGPUStringView,void* out,void*) {
            auto& r=*static_cast<AsyncResult<WGPUAdapter>*>(out);if(status==WGPURequestAdapterStatus_Success)r.value=value;r.done.store(true,std::memory_order_release);
        };
        wgpuInstanceRequestAdapter(instance,&options,acb);await_result(instance,a);adapter=a.value;if(!adapter)std::exit(2);
        std::vector<WGPUFeatureName> features;
        for(auto feature:{WGPUFeatureName_DualSourceBlending,WGPUFeatureName_PrimitiveIndex,WGPUFeatureName_Depth32FloatStencil8,
            WGPUFeatureName(WGPUNativeFeature_TextureFormat16bitNorm),WGPUFeatureName(WGPUNativeFeature_TextureAdapterSpecificFormatFeatures)})
            if(wgpuAdapterHasFeature(adapter,feature))features.push_back(feature);
        auto descriptor=WGPU_DEVICE_DESCRIPTOR_INIT;descriptor.requiredFeatureCount=features.size();descriptor.requiredFeatures=features.data();
        descriptor.uncapturedErrorCallbackInfo.callback=[](WGPUDevice const*,WGPUErrorType,WGPUStringView message,void*,void*) {
            std::fprintf(stderr,"UNSCOPED GPU ERROR: %.*s\n",int(message.length),message.data);std::_Exit(4);
        };
        AsyncResult<WGPUDevice> d;auto cb=WGPU_REQUEST_DEVICE_CALLBACK_INFO_INIT;cb.mode=WGPUCallbackMode_AllowSpontaneous;cb.userdata1=&d;
        cb.callback=[](WGPURequestDeviceStatus status,WGPUDevice value,WGPUStringView message,void* out,void*) {
            auto& r=*static_cast<AsyncResult<WGPUDevice>*>(out);if(status==WGPURequestDeviceStatus_Success)r.value=value;
            else std::fprintf(stderr,"GPU device error: %.*s\n",int(message.length),message.data);r.done.store(true,std::memory_order_release);
        };
        wgpuAdapterRequestDevice(adapter,&descriptor,cb);await_result(instance,d);device=d.value;if(!device)std::exit(2);
    }
    ProbeContext(const ProbeContext&)=delete;
    ~ProbeContext(){if(device)wgpuDeviceRelease(device);if(adapter)wgpuAdapterRelease(adapter);if(instance)wgpuInstanceRelease(instance);}
    void begin_scope(){wgpuDevicePushErrorScope(device,WGPUErrorFilter_Validation);}
    ScopeError end_scope() {
        AsyncResult<ScopeError> result;auto cb=WGPU_POP_ERROR_SCOPE_CALLBACK_INFO_INIT;cb.mode=WGPUCallbackMode_AllowSpontaneous;cb.userdata1=&result;
        cb.callback=[](WGPUPopErrorScopeStatus status,WGPUErrorType type,WGPUStringView message,void* out,void*) {
            auto& r=*static_cast<AsyncResult<ScopeError>*>(out);r.value.status=status;r.value.type=type;
            if(message.data&&message.length)r.value.message.assign(message.data,message.length);r.done.store(true,std::memory_order_release);
        };
        wgpuDevicePopErrorScope(device,cb);await_result(instance,result);return std::move(result.value);
    }
};
