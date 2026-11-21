// SPDX-License-Identifier: GPL-3.0-or-later
#include "VulkanDevice.h"
#include "GS/Renderers/Vulkan/GSDeviceVK.h"
#include "GS/Renderers/Vulkan/GSTextureVK.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

// Version identity consumed by the unmodified, pinned GS Vulkan frontend.
namespace BuildVersion { int GitTagHi = 2, GitTagMid = 8, GitTagLo = 2; }

// Unchanged helper from pcsx2/GS/GS.cpp in the pinned PCSX2 source.
// SPDX-FileCopyrightText: 2002-2026 PCSX2 Dev Team
u32 GSGetMaxUpscaleMultiplier(u32 max_texture_size)
{
    // Maximum GS target size is 1280x1280. Assume we want to upscale the max size target.
    return std::max(max_texture_size / 1280, 1u);
}

namespace gswgpu::vulkan {
std::unique_ptr<GSDevice> create() { return std::make_unique<GSDeviceVK>(); }
void flush() { GSDeviceVK::GetInstance()->ExecuteCommandBuffer(false); }
void wait() {
    auto& device = *GSDeviceVK::GetInstance();
    const auto fence = device.GetCurrentCommandBufferFence();
    device.ExecuteCommandBuffer(true);
    // The original submission method returns void even after a device error.
    // Do not consume/destroy staging data unless its actual fence completed.
    if (vkGetFenceStatus(device.GetDevice(), fence) != VK_SUCCESS)
        throw std::runtime_error("GS/Vulkan GPU drain failed");
}

std::uint32_t snapshot_flags() { return GSDeviceVK::GetInstance()->Features().stencil_buffer ? 0u : 1u; }
void validate_depth_planes(std::span<const std::uint8_t> planes, std::uint32_t width, std::uint32_t height) {
    if (!width || !height || width > 16384 || height > 16384 ||
            planes.size() != std::size_t(width) * height * 5)
        throw std::invalid_argument("GS/Vulkan snapshot depth/stencil dimensions differ");
    if (snapshot_flags() && std::any_of(planes.begin() + std::size_t(width) * height * 4,
            planes.end(), [](std::uint8_t value) { return value != 0; }))
        throw std::invalid_argument("GS/Vulkan snapshot has data for an absent stencil plane");
}

namespace {
class Buffer {
public:
    VkBuffer buffer = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    VmaAllocationInfo mapped{};
    explicit Buffer(std::size_t bytes, bool writing) {
        VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        info.size = bytes;
        info.usage = writing ? VK_BUFFER_USAGE_TRANSFER_SRC_BIT : VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        VmaAllocationCreateInfo memory{};
        memory.usage = VMA_MEMORY_USAGE_AUTO;
        memory.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT | (writing ?
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT : VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT);
        if (vmaCreateBuffer(GSDeviceVK::GetInstance()->GetAllocator(), &info, &memory,
                &buffer, &allocation, &mapped) != VK_SUCCESS)
            throw std::runtime_error("GS/Vulkan snapshot staging allocation failed");
    }
    ~Buffer() { vmaDestroyBuffer(GSDeviceVK::GetInstance()->GetAllocator(), buffer, allocation); }
    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
};

std::vector<std::uint8_t> depth_planes(GSTexture& texture,
    std::span<const std::uint8_t> input, bool writing)
{
    if (texture.GetFormat() != GSTexture::Format::DepthStencil)
        throw std::invalid_argument("GS/Vulkan snapshot depth plane has another format");
    auto& source = static_cast<GSTextureVK&>(texture);
    const bool stencil = source.GetVkFormat() == VK_FORMAT_D32_SFLOAT_S8_UINT;
    if ((!stencil && source.GetVkFormat() != VK_FORMAT_D32_SFLOAT) || stencil != (snapshot_flags() == 0))
        throw std::invalid_argument("GS/Vulkan snapshot depth layout differs from its device contract");
    const std::size_t width = texture.GetWidth(), height = texture.GetHeight();
    if (!width || !height || width > 16384 || height > 16384 ||
            (writing && input.size() != width * height * 5))
        throw std::invalid_argument("GS/Vulkan snapshot depth/stencil dimensions differ");
    if (writing) validate_depth_planes(input, width, height);
    const auto depth_bytes = width * height * 4, bytes = stencil ? width * height * 5 : depth_bytes;
    Buffer buffer(bytes, writing);
    auto& device = *GSDeviceVK::GetInstance();
    if (writing) {
        std::memcpy(buffer.mapped.pMappedData, input.data(), bytes);
        if (vmaFlushAllocation(device.GetAllocator(), buffer.allocation, 0, bytes) != VK_SUCCESS)
            throw std::runtime_error("GS/Vulkan snapshot upload flush failed");
        source.SetState(GSTexture::State::Dirty);
    } else source.CommitClear();
    device.EndRenderPass();
    const auto previous = source.GetLayout();
    source.TransitionToLayout(writing ? GSTextureVK::Layout::TransferDst : GSTextureVK::Layout::TransferSrc);
    const auto command = device.GetCurrentCommandBuffer();
    VkBufferImageCopy planes[2]{};
    for (unsigned plane = 0; plane < 2; ++plane) {
        auto& copy = planes[plane];
        copy.bufferOffset = plane ? depth_bytes : 0;
        copy.imageSubresource.aspectMask = plane ? VK_IMAGE_ASPECT_STENCIL_BIT : VK_IMAGE_ASPECT_DEPTH_BIT;
        copy.imageSubresource.layerCount = 1;
        copy.imageExtent = {std::uint32_t(width), std::uint32_t(height), 1};
    }
    if (writing) {
        vkCmdCopyBufferToImage(command, buffer.buffer, source.GetImage(),
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, stencil ? 2 : 1, planes);
    } else {
        vkCmdCopyImageToBuffer(command, source.GetImage(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            buffer.buffer, stencil ? 2 : 1, planes);
        VkBufferMemoryBarrier barrier{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.buffer = buffer.buffer; barrier.offset = 0; barrier.size = bytes;
        vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT,
            0, 0, nullptr, 1, &barrier, 0, nullptr);
    }
    // Undefined layouts cannot be a transition destination. The target keeps a
    // valid original attachment layout after uploading previously undefined data.
    source.TransitionToLayout(previous == GSTextureVK::Layout::Undefined ||
        previous == GSTextureVK::Layout::Preinitialized ? GSTextureVK::Layout::DepthStencilAttachment : previous);
    source.SetUseFenceCounter(device.GetCurrentFenceCounter());
    wait(); // Only snapshot boundaries wait; the original device owns submission.
    if (writing) return {};
    if (vmaInvalidateAllocation(device.GetAllocator(), buffer.allocation, 0, bytes) != VK_SUCCESS)
        throw std::runtime_error("GS/Vulkan snapshot download invalidate failed");
    const auto* first = static_cast<const std::uint8_t*>(buffer.mapped.pMappedData);
    // Canonical slots for a physically absent stencil plane are explicit zero,
    // with the layout bound in the Vulkan envelope before any restore mutation.
    std::vector<std::uint8_t> result(width * height * 5, 0);
    std::memcpy(result.data(), first, bytes);
    return result;
}
}
std::vector<std::uint8_t> read_depth(GSTexture& texture) { return depth_planes(texture, {}, false); }
void write_depth(GSTexture& texture, std::span<const std::uint8_t> planes) { depth_planes(texture, planes, true); }
}
