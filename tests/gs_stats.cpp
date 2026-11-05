// A stats request from the emulation thread must follow queued render work.
#include "gs/gs.hpp"
#include "gs/queue.hpp"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

int main() {
    namespace gs = ps2::gs;
    gs::init();
    gs::start_thread();
    gs::post_present();
    std::atomic<bool> calling{false}, returned{false};
    std::thread emulation([&] {
        calling.store(true, std::memory_order_release);
        calling.notify_one();
        gs::stats();
        returned.store(true, std::memory_order_release);
    });
    calling.wait(false, std::memory_order_acquire);
    const auto blocked_until = std::chrono::steady_clock::now() + std::chrono::milliseconds(100);
    while (!returned.load(std::memory_order_acquire) && std::chrono::steady_clock::now() < blocked_until)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    const bool returned_before_render = returned.load(std::memory_order_acquire);
    unsigned presents = 0;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (!returned.load(std::memory_order_acquire) && std::chrono::steady_clock::now() < deadline) {
        gs::render_pending([&](const gs::DisplayRegs &) { ++presents; }, 8.0);
        std::this_thread::yield();
    }
    if (!returned.load(std::memory_order_acquire)) {
        std::fprintf(stderr, "[gs-stats] render fence did not complete\n");
        std::_Exit(2);
    }
    emulation.join();
    if (returned_before_render || presents != 1) {
        std::fprintf(stderr, "[gs-stats] request returned before queued work: early=%u presents=%u\n", returned_before_render, presents);
        return 1;
    }
    std::fprintf(stderr, "[gs-stats] passed: request waits for prior render work and completes on the render thread\n");
}
