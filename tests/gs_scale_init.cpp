// Fail only the external device-creation boundary; use the actual staged GS init.
#include <webgpu/webgpu.h>
#include <webgpu/wgpu.h>

namespace scale_driver {
bool fail = true;
WGPUFuture fail_device(WGPUAdapter adapter, const WGPUDeviceDescriptor *descriptor, WGPURequestDeviceCallbackInfo info) {
    if (!fail) return wgpuAdapterRequestDevice(adapter, descriptor, info);
    constexpr char message[] = "injected device creation failure";
    info.callback(WGPURequestDeviceStatus_Error, nullptr, {message, sizeof(message) - 1},
                  info.userdata1, info.userdata2);
    return {};
}
}

#define wgpuAdapterRequestDevice scale_driver::fail_device
#include "gs/gpu/gpu.cpp"
#undef wgpuAdapterRequestDevice

#include <cstdio>
#include <cstdlib>
#include <cstring>
int main(int argc, char **argv) {
    const bool mirror = argc == 2 && std::strcmp(argv[1], "--mirror") == 0;
    if (argc > 1 && !mirror) return 2;
    scale_driver::fail = !mirror;
    setenv("PS2_GS", mirror ? "both" : "gpu", 1);
    ps2::gs::init();
    if (mirror) {
        if (ps2::gs::gpu::mode() != ps2::gs::gpu::Mode::mirror) return 1;
        std::puts("[gpu-scale-init] mirror retained CPU presentation");
        return 0;
    }
    if (ps2::gs::gpu::mode() != ps2::gs::gpu::Mode::off) return 1;
    std::puts("[gpu-scale-init] failed device preserved software fallback");
}
