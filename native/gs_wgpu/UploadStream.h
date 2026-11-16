// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <webgpu/webgpu.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace gswgpu {
// Borrowed until the owning device is destroyed. Offsets remain reserved until
// submit(); command encoders must reference both the handle and the offset.
struct UploadSlice
{
    WGPUBuffer buffer = nullptr;
    uint64_t offset = 0, size = 0;
};

// GS-thread-only upload pages. Each slice is copied into owned CPU storage.
// submit() stages used page ranges before their commands, then recycles the
// offsets. Later staged writes follow this submission in queue order, so reuse
// needs no CPU/GPU wait. Ranges within a submission are distinct and aligned.
class UploadStream final
{
public:
    static constexpr uint64_t page_size = 1024 * 1024;
    UploadStream(WGPUDevice device, WGPUQueue queue) : device(device), queue(queue)
    {
        auto limits = WGPU_LIMITS_INIT;
        if (!device || !queue || wgpuDeviceGetLimits(device, &limits) != WGPUStatus_Success)
            throw std::runtime_error("GS upload stream requires device limits");
        alignment = std::max({uint64_t(4), uint64_t(limits.minUniformBufferOffsetAlignment),
            uint64_t(limits.minStorageBufferOffsetAlignment)});
        maximum = limits.maxBufferSize;
        if ((alignment & (alignment - 1)) || maximum < alignment)
            throw std::runtime_error("GS upload stream invalid device alignment");
    }
    UploadStream(const UploadStream&) = delete;
    UploadStream& operator=(const UploadStream&) = delete;
    ~UploadStream() { for (const auto& page : pages) wgpuBufferRelease(page.buffer); }

    UploadSlice upload(const void* data, size_t bytes)
    {
        if (!data || !bytes || bytes > maximum)
            throw std::runtime_error("GS upload outside device buffer limit");
        const uint64_t size = (uint64_t(bytes) + 3) & ~uint64_t(3);
        if (size < bytes || size > maximum) throw std::runtime_error("GS upload padding exceeds buffer limit");
        while (current < pages.size()) {
            const auto& page = pages[current];
            const uint64_t offset = (page.used + alignment - 1) & ~(alignment - 1);
            if (offset <= page.capacity && size <= page.capacity - offset) break;
            current++;
        }
        if (current == pages.size()) {
            auto descriptor = WGPU_BUFFER_DESCRIPTOR_INIT;
            descriptor.size = std::max(size, std::min(page_size, maximum & ~uint64_t(3)));
            descriptor.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_CopySrc | WGPUBufferUsage_Vertex |
                WGPUBufferUsage_Index | WGPUBufferUsage_Uniform | WGPUBufferUsage_Storage;
            const auto buffer = wgpuDeviceCreateBuffer(device, &descriptor);
            if (!buffer) throw std::runtime_error("GS upload page creation failed");
            try { pages.push_back({buffer, descriptor.size, 0, std::vector<uint8_t>(descriptor.size)}); }
            catch (...) { wgpuBufferRelease(buffer); throw; }
            buffer_creations++;
        }
        auto& page = pages[current];
        const uint64_t offset = (page.used + alignment - 1) & ~(alignment - 1);
        std::memcpy(page.staging.data() + offset, data, bytes);
        if (size != bytes) std::memset(page.staging.data() + offset + bytes, 0, size - bytes);
        page.used = offset + size;
        allocations++;
        uploaded_bytes += bytes;
        return {page.buffer, offset, size};
    }

    // Keep staging, queue submission and range recycling together: neither a
    // later AREF nor the next frame may overwrite an earlier draw's upload.
    void submit(WGPUCommandBuffer command)
    {
        if (!command) throw std::runtime_error("GS upload stream requires a command buffer");
        for (const auto& page : pages) if (page.used) {
            wgpuQueueWriteBuffer(queue, page.buffer, 0, page.staging.data(), page.used);
            write_calls++; staged_bytes += page.used;
        }
        wgpuQueueSubmit(queue, 1, &command);
        submissions++;
        for (auto& page : pages) page.used = 0;
        current = 0;
    }

    uint64_t allocations = 0, buffer_creations = 0, uploaded_bytes = 0;
    uint64_t write_calls = 0, staged_bytes = 0, submissions = 0;

private:
    struct Page { WGPUBuffer buffer; uint64_t capacity, used; std::vector<uint8_t> staging; };
    WGPUDevice device;
    WGPUQueue queue;
    uint64_t alignment = 0, maximum = 0;
    size_t current = 0;
    std::vector<Page> pages;
};
}
