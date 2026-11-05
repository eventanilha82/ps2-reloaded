// Original host-thread fixture. No PS2 executable, BIOS, or game data.
#include "gs/queue.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <future>
#include <thread>

int main() {
    using namespace ps2::gs::queue;
    using namespace std::chrono_literals;
    for (unsigned iteration = 0; iteration < 16; ++iteration) {
        Ring ring;
        ring.start(256);
        std::promise<void> entering, complete;
        auto entered = entering.get_future();
        auto completed = complete.get_future();
        bool payload_ok = false;
        std::thread consumer([&] {
            entering.set_value();
            ring.wait_for_work(1000);
            Header header{};
            const std::uint8_t *data = nullptr;
            if (ring.peek(header, data)) {
                std::uint32_t payload = 0;
                std::memcpy(&payload, data, sizeof payload);
                payload_ok = header.type == kGif && header.arg0 == iteration && payload == 0x12345678;
                ring.pop(header);
            }
            complete.set_value();
        });
        entered.wait();
        // Park the idle consumer before posting. A broken notification must
        // fail here instead of being hidden by a short polling timeout.
        // The longer safety timeout also bounds cleanup of a broken queue.
        std::this_thread::sleep_for(20ms);
        const std::uint32_t payload = 0x12345678;
        ring.post(kGif, iteration, 0, &payload, sizeof payload);
        const bool woken_by_post = completed.wait_for(250ms) == std::future_status::ready;
        consumer.join();
        if (!woken_by_post || !payload_ok) {
            std::fprintf(stderr, "[gs-queue] FAIL: posted work did not wake an idle consumer (iteration %u)\n", iteration);
            return 1;
        }
    }
    Ring idle;
    idle.start(256);
    const auto start = std::chrono::steady_clock::now();
    idle.wait_for_work(20);
    const auto elapsed = std::chrono::steady_clock::now() - start;
    if (elapsed < 10ms || elapsed > 500ms) {
        std::fputs("[gs-queue] FAIL: timed wait duration is invalid\n", stderr);
        return 1;
    }
    std::atomic<std::uint32_t> event{0};
    std::promise<void> ready, finished;
    auto ready_future = ready.get_future();
    auto finished_future = finished.get_future();
    std::thread waiter([&] { ready.set_value(); wait(event, 0); finished.set_value(); });
    ready_future.wait();
    std::this_thread::sleep_for(20ms);
    event.store(1, std::memory_order_release);
    notify(event);
    if (finished_future.wait_for(250ms) != std::future_status::ready) {
        std::fputs("[gs-queue] FAIL: generic wait/notify did not wake\n", stderr);
        std::_Exit(1); // No worker survives a failed infinite-wait test.
    }
    waiter.join();
    std::puts("[gs-queue] 18 cases passed: idle wakeups, payloads, timeout, generic wait/notify");
    return 0;
}
