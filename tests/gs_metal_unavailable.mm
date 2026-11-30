// Exercise the native runner's missing-device path on Macs with a GPU.
#include <Metal/Metal.h>
#include <cstdio>

static NSArray<id<MTLDevice>>* unavailable_devices()
{
    std::fputs("[metal-probe] No enumerated devices.\n", stderr);
    return nil;
}

static id<MTLDevice> unavailable_default_device()
{
    std::fputs("[metal-probe] No default device.\n", stderr);
    return nil;
}

struct Interpose {
    const void* replacement;
    const void* system_function;
};

__attribute__((used, section("__DATA,__interpose")))
static const Interpose unavailable[] = {
    {reinterpret_cast<const void*>(unavailable_devices), reinterpret_cast<const void*>(MTLCopyAllDevices)},
    {reinterpret_cast<const void*>(unavailable_default_device), reinterpret_cast<const void*>(MTLCreateSystemDefaultDevice)},
};
