// SPDX-License-Identifier: GPL-3.0-or-later
#include "MetalDevice.h"
#include "GS/Renderers/Metal/GSDeviceMTL.h"
#include <stdexcept>

namespace gswgpu::metal {
std::unique_ptr<GSDevice> create() { return std::make_unique<GSDeviceMTL>(); }
void flush() { @autoreleasepool { static_cast<GSDeviceMTL*>(g_gs_device.get())->FlushEncoders(); } }
void wait() { @autoreleasepool {
    auto& device = *static_cast<GSDeviceMTL*>(g_gs_device.get());
    // A new fence command buffer orders after work already submitted to the
    // same original queue. FlushEncodersForReadback alone is not a GPU drain.
    id<MTLCommandBuffer> fence = [device.GetRenderCmdBuf() retain];
    device.FlushEncoders();
    [fence waitUntilCompleted];
    const auto status = fence.status;
    [fence release];
    if (status == MTLCommandBufferStatusError) throw std::runtime_error("GS/Metal GPU drain failed");
} }
}
