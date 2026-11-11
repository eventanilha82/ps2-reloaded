// AppKit publishes availability; GS continues offscreen while the window waits.
#ifndef PS2_RELOADED_PRESENTATION_STATE_HPP
#define PS2_RELOADED_PRESENTATION_STATE_HPP
#include <atomic>

namespace ps2::host {
inline std::atomic<bool> surface_available{true};
inline bool presentation_available() { return surface_available.load(std::memory_order_acquire); }
inline void set_presentation_available(bool available) { surface_available.store(available, std::memory_order_release); }
} // namespace ps2::host
#endif
