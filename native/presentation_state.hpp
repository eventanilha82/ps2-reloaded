// AppKit publishes availability; GS continues offscreen while the window waits.
#ifndef PS2_RELOADED_PRESENTATION_STATE_HPP
#define PS2_RELOADED_PRESENTATION_STATE_HPP
#include <atomic>
#include <cstdint>

namespace ps2::host {
// The low bit is availability. Advancing on each change also distinguishes
// requests issued before a suspend/resume that the renderer did not observe.
inline std::atomic<std::uint64_t> surface_state{1};
inline std::uint64_t presentation_epoch() {
    const auto state = surface_state.load(std::memory_order_acquire);
    return (state & 1) ? state : 0;
}
inline bool presentation_available() { return presentation_epoch() != 0; }
inline void set_presentation_available(bool available) {
    auto state = surface_state.load(std::memory_order_relaxed);
    while (bool(state & 1) != available &&
           !surface_state.compare_exchange_weak(state, state + 1, std::memory_order_release, std::memory_order_relaxed)) {}
}
} // namespace ps2::host
#endif
