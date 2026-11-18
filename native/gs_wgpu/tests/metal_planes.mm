// SPDX-License-Identifier: GPL-3.0-or-later
// Test-only independent authoring of the stencil plane, without blit I/O.
#include "gs_wgpu/MetalDevice.h"
#include "GS/Renderers/Metal/GSDeviceMTL.h"
#include "GS/Renderers/Metal/GSTextureMTL.h"
void snapshot_test_clear_stencil(GSTexture& texture, std::uint8_t value)
{ @autoreleasepool {
    auto& device = *static_cast<GSDeviceMTL*>(g_gs_device.get());
    auto& native = static_cast<GSTextureMTL&>(texture); native.FlushClears(); device.EndRenderPass();
    auto* descriptor = [MTLRenderPassDescriptor renderPassDescriptor];
    descriptor.depthAttachment.texture = native.GetTexture();
    descriptor.depthAttachment.loadAction = MTLLoadActionLoad; descriptor.depthAttachment.storeAction = MTLStoreActionStore;
    descriptor.stencilAttachment.texture = native.GetTexture();
    descriptor.stencilAttachment.loadAction = MTLLoadActionClear; descriptor.stencilAttachment.storeAction = MTLStoreActionStore;
    descriptor.stencilAttachment.clearStencil = value;
    auto encoder = [device.GetRenderCmdBuf() renderCommandEncoderWithDescriptor:descriptor];
    [encoder endEncoding]; gswgpu::metal::wait();
} }
