// Host audio transport for the existing SDL/SPU2 path. Does not mix, change
// gain, resample, or change emulated clocks. One producer and one consumer.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace ps2::host {
class AudioOutput {
public:
    static constexpr std::uint32_t capacity = 16384;
    static constexpr std::uint32_t ramp_frames = 128; // 2.67 ms at 48 kHz.
    struct Statistics {
        std::uint64_t written = 0, consumed = 0, callbacks = 0;
        std::uint64_t underruns = 0, concealed_frames = 0, refill_callbacks = 0, write_stalls = 0;
        std::uint32_t peak_queued = 0;
    };

    explicit AudioOutput(std::uint32_t prefill = 3072)
        : prefill_(std::clamp(prefill, 1u, capacity / 2)) {}

    std::uint32_t queued() const {
        const auto read = read_.load(std::memory_order_acquire);
        const auto write = write_.load(std::memory_order_acquire);
        return std::min(write - read, capacity);
    }
    bool ready() const { return queued() >= prefill_; }
    void finish() { finished_.store(true, std::memory_order_release); }
    bool drained() const { return drained_.load(std::memory_order_acquire); }

    // A full buffer applies backpressure to the caller. No sample is dropped.
    std::uint32_t push(const std::int16_t *samples, std::uint32_t frames) {
        const auto write = write_.load(std::memory_order_relaxed);
        const auto read = read_.load(std::memory_order_acquire);
        const auto count = std::min(frames, capacity - (write - read));
        const auto at = write & (capacity - 1);
        const auto first = std::min(count, capacity - at);
        std::memcpy(samples_.data() + at * 2, samples, first * 4);
        std::memcpy(samples_.data(), samples + first * 2, (count - first) * 4);
        write_.store(write + count, std::memory_order_release);
        written_ += count;
        if (count < frames) ++write_stalls_;
        peak_queued_ = std::max(peak_queued_, write + count - read);
        return count;
    }

    // Real-time callback: no allocation, locking, sleeps, logging or device APIs.
    void pull(std::int16_t *output, std::uint32_t frames) {
        ++callbacks_;
        const auto read = read_.load(std::memory_order_relaxed);
        // Observing EOF must also publish every preceding producer write.
        const bool finished = finished_.load(std::memory_order_acquire);
        const auto available = write_.load(std::memory_order_acquire) - read;
        if (filling_ && available < prefill_ && !finished) {
            ++refill_callbacks_;
            concealed_frames_ += frames;
            tail(output, frames);
            return;
        }
        if (filling_ && !ending_) {
            filling_ = false;
            ramp_left_ = ramp_frames;
            ramp_from_ = last_;
            tail_left_ = 0;
        }
        const auto count = std::min(frames, available);
        const auto at = read & (capacity - 1);
        const auto first = std::min(count, capacity - at);
        std::memcpy(output, samples_.data() + at * 2, first * 4);
        std::memcpy(output + first * 2, samples_.data(), (count - first) * 4);
        read_.store(read + count, std::memory_order_release);
        consumed_ += count;
        for (std::uint32_t i = 0; i < count && ramp_left_; ++i) {
            const auto progress = ramp_frames - --ramp_left_;
            for (unsigned side = 0; side < 2; ++side) {
                const int base = ramp_from_[side], delta = static_cast<int>(output[i * 2 + side]) - base;
                output[i * 2 + side] = static_cast<std::int16_t>(base + delta * static_cast<int>(progress) / static_cast<int>(ramp_frames));
            }
        }
        if (count) last_ = {output[(count - 1) * 2], output[(count - 1) * 2 + 1]};
        if (count < frames) {
            if (!finished) {
                ++underruns_;
                concealed_frames_ += frames - count;
            }
            filling_ = true;
            if (!finished || !ending_) {
                tail_from_ = last_;
                tail_left_ = ramp_frames;
            }
            ending_ = finished;
            tail(output + count * 2, frames - count);
            if (finished && !tail_left_) drained_.store(true, std::memory_order_release);
        }
    }

    // Read only after producer and callback have stopped.
    Statistics statistics() const {
        return {written_, consumed_, callbacks_, underruns_, concealed_frames_, refill_callbacks_, write_stalls_, peak_queued_};
    }

private:
    void tail(std::int16_t *output, std::uint32_t frames) {
        for (std::uint32_t i = 0; i < frames; ++i) {
            if (tail_left_) --tail_left_;
            for (unsigned side = 0; side < 2; ++side)
                output[i * 2 + side] = static_cast<std::int16_t>(static_cast<int>(tail_from_[side]) * static_cast<int>(tail_left_) / static_cast<int>(ramp_frames));
        }
        if (frames) last_ = {output[(frames - 1) * 2], output[(frames - 1) * 2 + 1]};
    }
    alignas(128) std::atomic<std::uint32_t> write_{0};
    std::uint64_t written_ = 0, write_stalls_ = 0;
    std::uint32_t peak_queued_ = 0;
    alignas(128) std::atomic<std::uint32_t> read_{0};
    std::uint64_t consumed_ = 0, callbacks_ = 0, underruns_ = 0, concealed_frames_ = 0, refill_callbacks_ = 0;
    bool filling_ = true, ending_ = false;
    std::atomic<bool> finished_{false}, drained_{false};
    std::uint32_t prefill_, ramp_left_ = 0, tail_left_ = 0;
    std::array<std::int16_t, 2> last_{}, ramp_from_{}, tail_from_{};
    alignas(128) std::array<std::int16_t, capacity * 2> samples_{};
};

// Estimate the backlog for pacing between physical device callbacks. The
// software ring remains the sole owner of PCM and its read/write positions.
class AudioPacingClock {
public:
    static constexpr std::uint32_t limit_frames = 80 * 48;

    // Reset while the device callback and emulator are stopped.
    void reset() {
        callback_counter_.store(0);
        callback_frames_.store(0);
        sequence_.store(0);
    }

    void begin_callback() { sequence_.fetch_add(1); }

    void end_callback(std::uint64_t counter, std::uint32_t frames) {
        callback_counter_.store(counter);
        callback_frames_.store(frames);
        sequence_.fetch_add(1);
    }

    template <typename ReadCounter>
    bool should_wait(const AudioOutput &output, std::uint64_t frequency, ReadCounter now) const {
        for (int attempt = 0; attempt < 2; ++attempt) {
            const auto sequence = sequence_.load();
            if (sequence & 1) continue;
            const auto queued = output.queued();
            const auto counter = callback_counter_.load();
            const auto frames = callback_frames_.load();
            if (sequence_.load() != sequence) continue;
            if (!counter || !frequency) return queued > limit_frames;

            const auto current = now();
            const auto elapsed = current > counter ? current - counter : 0;
            const auto played = elapsed * 48000.0 / frequency;
            const auto pending = played < frames ? frames - static_cast<std::uint32_t>(played) : 0;
            return queued + pending > limit_frames;
        }
        // Let the next pacing poll observe a completed callback.
        return true;
    }

private:
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free);
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free);

    // The odd/even guard pairs the ring observation with a complete callback.
    std::atomic<std::uint32_t> sequence_{0};
    std::atomic<std::uint32_t> callback_frames_{0};
    std::atomic<std::uint64_t> callback_counter_{0};
};
} // namespace ps2::host
