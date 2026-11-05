#include "native/render_handoff.hpp"
#include <cstdio>
#include <thread>

int main() {
    ps2::host::RenderHandoff channel;
    std::uint32_t width = 0, height = 0;
    if (channel.take_size(width, height)) return 1;
    channel.resize(640, 480);
    channel.resize(1920, 1080);
    if (!channel.take_size(width, height) || width != 1920 || height != 1080) return 1;
    channel.resize(0, 480);
    if (channel.take_size(width, height)) return 1;

    // Rendering can finish while the UI is busy and consumes no progress.
    constexpr unsigned count = 200000;
    std::thread renderer([&] {
        for (unsigned i = 1; i <= count; ++i) channel.presented(i);
    });
    renderer.join();
    if (channel.progress().frames != count || channel.progress().gpu_ms != count) return 1;

    ps2::host::RenderHandoff observed;
    std::thread publishing([&] {
        for (unsigned i = 1; i <= count; ++i) observed.presented(i);
    });
    std::uint64_t seen = 0;
    bool progress_valid = true;
    while (seen < count) {
        const auto progress = observed.progress();
        progress_valid &= progress.frames >= seen && progress.gpu_ms >= progress.frames;
        seen = progress.frames;
    }
    publishing.join();
    if (!progress_valid) return 1;

    // Concurrent resize events never split a width/height pair. Coalescing
    // intermediate sizes is intentional; the final size must be delivered.
    std::atomic<bool> done{false};
    std::thread ui([&] {
        for (unsigned i = 1; i <= count; ++i) channel.resize(i, i ^ 0x55u);
        done.store(true, std::memory_order_release);
    });
    unsigned latest = 0;
    bool passed = true;
    while (!done.load(std::memory_order_acquire)) {
        if (channel.take_size(width, height)) {
            passed &= width >= latest && height == (width ^ 0x55u);
            latest = width;
        }
    }
    ui.join();
    if (channel.take_size(width, height)) {
        passed &= width >= latest && height == (width ^ 0x55u);
        latest = width;
    }
    if (!passed || latest != count) return 1;
    std::fprintf(stderr, "[render-handoff] passed: busy UI, 200000 frame publications, whole/coalesced resize pairs\n");
}
