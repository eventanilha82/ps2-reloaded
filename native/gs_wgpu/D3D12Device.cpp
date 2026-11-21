// SPDX-License-Identifier: GPL-3.0-or-later
#include "D3D12Device.h"
#include "GS/Renderers/DX12/GSDevice12.h"
#include "GS/Renderers/DX12/GSTexture12.h"
#include <fmt/format.h>
#include <cstring>
#include <algorithm>
#include <limits>
#include <stdexcept>

// Unchanged helper from pinned pcsx2/GS/GS.cpp (PCSX2 Dev Team, GPL-3.0+).
u32 GSGetMaxUpscaleMultiplier(u32 max_texture_size) { return std::max(max_texture_size / 1280, 1u); }
namespace gswgpu::direct3d12 {
std::unique_ptr<GSDevice> create() { return std::make_unique<GSDevice12>(); }
namespace {
void checked(HRESULT result, const char* operation) {
    if (FAILED(result)) throw std::runtime_error(fmt::format("GS/D3D12 {} failed: {:08x}", operation, u32(result)));
}
void submit(bool waiting) {
    auto& device = *GSDevice12::GetInstance();
    const auto fence = device.GetCurrentFenceValue();
    // Preserve the original high-level wrapper's end/submit/invalidate sequence,
    // while checking the underlying submission return and completion explicitly.
    device.EndRenderPass();
    const bool okay = device.ExecuteCommandList(waiting ? GSDevice12::WaitType::Sleep : GSDevice12::WaitType::None);
    device.InvalidateCachedState();
    if (!okay) throw std::runtime_error("GS/D3D12 command submission failed");
    checked(device.GetDevice()->GetDeviceRemovedReason(), "device status");
    if (waiting && device.GetCompletedFenceValue() < fence)
        throw std::runtime_error("GS/D3D12 snapshot fence did not complete");
}
std::vector<std::uint8_t> depth_planes(GSTexture& texture,
    std::span<const std::uint8_t> input, bool writing)
{
    if (texture.GetFormat() != GSTexture::Format::DepthStencil)
        throw std::invalid_argument("GS/D3D12 snapshot target is not depth/stencil");
    auto& source = static_cast<GSTexture12&>(texture);
    const std::size_t width = texture.GetWidth(), height = texture.GetHeight();
    if (!width || !height || width > 16384 || height > 16384 ||
            (writing && input.size() != width * height * 5))
        throw std::invalid_argument("GS/D3D12 snapshot depth/stencil dimensions differ");
    auto& device = *GSDevice12::GetInstance();
    const auto description = source.GetResource()->GetDesc();
    if ((description.Format != DXGI_FORMAT_R32G8X24_TYPELESS &&
            description.Format != DXGI_FORMAT_D32_FLOAT_S8X24_UINT) || description.MipLevels != 1 ||
            description.DepthOrArraySize != 1 || description.SampleDesc.Count != 1 ||
            description.Width != width || description.Height != height)
        throw std::invalid_argument("GS/D3D12 native depth resource layout differs");
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprints[2]{};
    UINT rows[2]{}; UINT64 row_bytes[2]{}, total = 0;
    device.GetDevice()->GetCopyableFootprints(&description, 0, 2, 0, footprints, rows, row_bytes, &total);
    if (!total || total == UINT64_MAX || total > std::numeric_limits<std::size_t>::max())
        throw std::runtime_error("GS/D3D12 invalid depth copy footprints");
    for (unsigned plane = 0; plane < 2; ++plane) {
        const auto& layout = footprints[plane];
        const auto bytes = width * (plane ? 1 : 4);
        if (rows[plane] != height || row_bytes[plane] != bytes || layout.Footprint.Width != width ||
                layout.Footprint.Height != height || layout.Footprint.Depth != 1 ||
                layout.Footprint.Format != (plane ? DXGI_FORMAT_R8_TYPELESS : DXGI_FORMAT_R32_TYPELESS) ||
                layout.Footprint.RowPitch < bytes || layout.Offset > total ||
                (height - 1) * std::size_t(layout.Footprint.RowPitch) + bytes > total - layout.Offset)
            throw std::runtime_error("GS/D3D12 unexpected native depth/stencil copy footprint");
    }
    const D3D12_HEAP_PROPERTIES heap{writing ? D3D12_HEAP_TYPE_UPLOAD : D3D12_HEAP_TYPE_READBACK,
        D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 1, 1};
    const D3D12_RESOURCE_DESC buffer_description{D3D12_RESOURCE_DIMENSION_BUFFER, 0, total, 1, 1, 1,
        DXGI_FORMAT_UNKNOWN, {1,0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE};
    wil::com_ptr_nothrow<ID3D12Resource> buffer;
    checked(device.GetDevice()->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &buffer_description,
        writing ? D3D12_RESOURCE_STATE_GENERIC_READ : D3D12_RESOURCE_STATE_COPY_DEST,
        nullptr, IID_PPV_ARGS(buffer.put())), "depth staging allocation");
    if (writing) {
        const D3D12_RANGE no_read{0,0}; void* mapped = nullptr;
        checked(buffer->Map(0, &no_read, &mapped), "depth staging upload map");
        std::memset(mapped, 0, std::size_t(total));
        for (unsigned plane = 0; plane < 2; ++plane) {
            auto* destination = static_cast<u8*>(mapped) + footprints[plane].Offset;
            const auto* data = input.data() + (plane ? width * height * 4 : 0);
            for (std::size_t row = 0; row < height; ++row)
                std::memcpy(destination + row * footprints[plane].Footprint.RowPitch, data + row * row_bytes[plane], std::size_t(row_bytes[plane]));
        }
        const D3D12_RANGE written{0, std::size_t(total)}; buffer->Unmap(0, &written);
        source.SetState(GSTexture::State::Dirty);
    } else source.CommitClear();
    device.EndRenderPass();
    const auto previous = source.GetResourceState();
    source.TransitionToState(writing ? GSTexture12::ResourceState::CopyDst : GSTexture12::ResourceState::CopySrc);
    const auto& command = device.GetCommandList();
    // The API exposes D32 and S8 as separate full-size R32/R8 subresources.
    // Use its exact footprints and copy whole planes, with no conversion shader.
    // https://learn.microsoft.com/windows/win32/api/d3d12/nf-d3d12-id3d12graphicscommandlist-copytextureregion
    for (unsigned plane = 0; plane < 2; ++plane) {
        D3D12_TEXTURE_COPY_LOCATION image{}; image.pResource = source.GetResource();
        image.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX; image.SubresourceIndex = plane;
        D3D12_TEXTURE_COPY_LOCATION staging{}; staging.pResource = buffer.get();
        staging.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; staging.PlacedFootprint = footprints[plane];
        command.list4->CopyTextureRegion(writing ? &image : &staging, 0, 0, 0, writing ? &staging : &image, nullptr);
    }
    source.TransitionToState(previous == GSTexture12::ResourceState::Undefined ? GSTexture12::ResourceState::DepthWriteStencil : previous);
    source.SetUseFenceCounter(device.GetCurrentFenceValue());
    submit(true); // Only snapshot boundaries wait; the original GS owns submission.
    if (writing) return {};
    std::vector<u8> result(width * height * 5);
    const D3D12_RANGE reading{0,std::size_t(total)}; void* mapped = nullptr;
    checked(buffer->Map(0, &reading, &mapped), "depth staging read map");
    for (unsigned plane = 0; plane < 2; ++plane) {
        const auto* data = static_cast<const u8*>(mapped) + footprints[plane].Offset;
        auto* destination = result.data() + (plane ? width * height * 4 : 0);
        for (std::size_t row = 0; row < height; ++row)
            std::memcpy(destination + row * row_bytes[plane], data + row * footprints[plane].Footprint.RowPitch, std::size_t(row_bytes[plane]));
    }
    const D3D12_RANGE no_write{0,0}; buffer->Unmap(0, &no_write);
    return result;
}
}
void flush() { submit(false); }
void wait() { submit(true); }
std::vector<std::uint8_t> read_depth(GSTexture& texture) { return depth_planes(texture, {}, false); }
void write_depth(GSTexture& texture, std::span<const std::uint8_t> planes) { depth_planes(texture, planes, true); }
}
