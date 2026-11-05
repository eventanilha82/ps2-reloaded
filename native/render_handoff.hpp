// Cross-thread window size and render progress. The SDL thread owns the UI;
// the render thread owns GS/wgpu. Size updates coalesce; frame counts do not.
#pragma once
#include <atomic>
#include <cstdint>

namespace ps2::host {
class RenderHandoff {
public:
    struct Progress { std::uint64_t frames; double gpu_ms; };

    void resize(std::uint32_t width, std::uint32_t height) {
        if (width && height)
            size_.store((std::uint64_t(width) << 32) | height, std::memory_order_release);
    }
    bool take_size(std::uint32_t &width, std::uint32_t &height) {
        const auto size = size_.exchange(0, std::memory_order_acquire);
        if (!size) return false;
        width = static_cast<std::uint32_t>(size >> 32);
        height = static_cast<std::uint32_t>(size);
        return true;
    }
    void presented(double gpu_ms) {
        gpu_ms_.store(gpu_ms, std::memory_order_relaxed);
        frames_.fetch_add(1, std::memory_order_release);
    }
    Progress progress() const {
        const auto frames = frames_.load(std::memory_order_acquire);
        return {frames, gpu_ms_.load(std::memory_order_relaxed)};
    }

private:
    alignas(128) std::atomic<std::uint64_t> size_{0};
    alignas(128) std::atomic<std::uint64_t> frames_{0};
    std::atomic<double> gpu_ms_{0};
};
} // namespace ps2::host
