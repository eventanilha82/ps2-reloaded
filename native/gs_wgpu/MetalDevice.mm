// SPDX-License-Identifier: GPL-3.0-or-later
#include "MetalDevice.h"
#include "GS/Renderers/Metal/GSDeviceMTL.h"
#include "GS/Renderers/Metal/GSTextureMTL.h"
#include <cstring>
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

namespace {
std::vector<std::uint8_t> depth_planes(GSTexture& texture,
    std::span<const std::uint8_t> input, bool writing)
{ @autoreleasepool {
    if (texture.GetFormat() != GSTexture::Format::DepthStencil)
        throw std::invalid_argument("GS snapshot depth plane has another format");
    auto& source = static_cast<GSTextureMTL&>(texture);
    id<MTLTexture> image = source.GetTexture();
    if (image.pixelFormat != MTLPixelFormatDepth32Float_Stencil8)
        throw std::invalid_argument("GS snapshot depth/stencil Metal layout differs");
    const std::size_t w = texture.GetWidth(), h = texture.GetHeight();
    if (!w || !h || w > 16384 || h > 16384 || (writing && input.size() != w * h * 5))
        throw std::invalid_argument("GS snapshot depth/stencil dimensions differ");
    const std::size_t dp = (w * 4 + 255) & ~std::size_t(255);
    const std::size_t sp = (w + 255) & ~std::size_t(255), so = dp * h;
    MRCOwned<id<MTLBuffer>> buffer = MRCTransfer([image.device newBufferWithLength:so + sp * h
        options:MTLResourceStorageModeShared]);
    if (!buffer) throw std::runtime_error("GS snapshot depth/stencil buffer allocation failed");
    auto* bytes = static_cast<std::uint8_t*>([buffer contents]);
    if (writing) {
        std::memset(bytes, 0, so + sp * h);
        for (std::size_t y = 0; y < h; ++y) {
            std::memcpy(bytes + y * dp, input.data() + y * w * 4, w * 4);
            std::memcpy(bytes + so + y * sp, input.data() + w * h * 4 + y * w, w);
        }
        source.SetState(GSTexture::State::Dirty);
    } else source.FlushClears();
    auto& device = *static_cast<GSDeviceMTL*>(g_gs_device.get());
    device.EndRenderPass();
    id<MTLBlitCommandEncoder> encoder = [device.GetRenderCmdBuf() blitCommandEncoder];
    [encoder setLabel:@"PS2 Reloaded snapshot depth/stencil planes"];
    for (unsigned plane = 0; plane < 2; ++plane) {
        const auto option = plane ? MTLBlitOptionStencilFromDepthStencil : MTLBlitOptionDepthFromDepthStencil;
        const auto offset = plane ? so : 0, pitch = plane ? sp : dp;
        if (writing) {
            [encoder copyFromBuffer:buffer sourceOffset:offset sourceBytesPerRow:pitch
                sourceBytesPerImage:pitch * h sourceSize:MTLSizeMake(w, h, 1) toTexture:image
                destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(0, 0, 0) options:option];
        } else {
            [encoder copyFromTexture:image sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0)
                sourceSize:MTLSizeMake(w, h, 1) toBuffer:buffer destinationOffset:offset
                destinationBytesPerRow:pitch destinationBytesPerImage:pitch * h options:option];
        }
    }
    [encoder endEncoding];
    wait(); // Both planes and their shared buffer complete on the original queue.
    if (writing) return {};
    std::vector<std::uint8_t> result(w * h * 5);
    for (std::size_t y = 0; y < h; ++y) {
        std::memcpy(result.data() + y * w * 4, bytes + y * dp, w * 4);
        std::memcpy(result.data() + w * h * 4 + y * w, bytes + so + y * sp, w);
    }
    return result;
} }
}
std::vector<std::uint8_t> read_depth(GSTexture& texture) { return depth_planes(texture, {}, false); }
void write_depth(GSTexture& texture, std::span<const std::uint8_t> planes) { depth_planes(texture, planes, true); }
}
