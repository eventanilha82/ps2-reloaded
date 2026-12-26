// Synthetic host audio transport, including concurrent publication/consumption.
#include "native/audio_output.hpp"
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

void require(bool condition, const char *message) {
    if (!condition) { std::fprintf(stderr, "[audio-output] FAIL: %s\n", message); std::exit(1); }
}

int main() {
    using ps2::host::AudioOutput;
    AudioOutput buffer(1024);
    std::vector<std::int16_t> input(4096 * 2, 30000), output(2048 * 2);
    buffer.push(input.data(), 512);
    buffer.pull(output.data(), 256);
    require(buffer.queued() == 512 && std::all_of(output.begin(), output.begin() + 512, [](auto s) { return s == 0; }), "prefill consumes source or emits noise");
    buffer.push(input.data(), 1536);
    buffer.pull(output.data(), 1024);
    require(output[0] > 0 && output[0] < 30000 && output[254] == 30000, "startup ramp is not bounded");
    require(std::all_of(output.begin() + 256, output.begin() + 2048, [](auto s) { return s == 30000; }), "steady PCM changed");
    buffer.pull(output.data(), 2048);
    require(output[2048] > 0 && output[2048] < 30000 && output[2302] == 0 && output[4095] == 0, "gap did not fade to silence");
    require(buffer.statistics().underruns == 1 && buffer.statistics().concealed_frames == 1280, "underrun accounting is incorrect");
    std::fill(input.begin(), input.end(), -30000);
    buffer.push(input.data(), 1024);
    buffer.pull(output.data(), 1024);
    require(output[0] < 0 && output[0] > -30000 && output[254] == -30000, "recovery did not ramp from silence");
    require(std::all_of(output.begin() + 256, output.begin() + 2048, [](auto s) { return s == -30000; }), "recovered PCM changed");
    // A full ring rejects writes explicitly, preserves unread samples and wraps.
    AudioOutput full(1);
    input.resize(AudioOutput::capacity * 2, 1234);
    require(full.push(input.data(), AudioOutput::capacity) == AudioOutput::capacity && full.push(input.data(), 1) == 0, "full buffer overwrote unread samples");
    full.pull(output.data(), 2048);
    require(full.push(input.data(), 2048) == 2048 && full.queued() == AudioOutput::capacity, "ring wrap lost samples");

    AudioOutput short_stream(1024);
    short_stream.push(input.data(), 32);
    short_stream.finish();
    short_stream.pull(output.data(), 256);
    require(short_stream.drained() && short_stream.queued() == 0 && short_stream.statistics().consumed == 32 &&
            short_stream.statistics().underruns == 0 && output[511] == 0, "short stream did not drain/fade as EOF");
    AudioOutput small_callbacks(1);
    small_callbacks.push(input.data(), 128);
    small_callbacks.pull(output.data(), 128);
    small_callbacks.finish();
    for (unsigned i = 0; i < 4; ++i) {
        small_callbacks.pull(output.data(), 32);
        if (i < 3) require(!small_callbacks.drained() && output[63] != 0, "EOF fade stopped before its duration");
    }
    require(small_callbacks.drained() && output[63] == 0 && small_callbacks.statistics().underruns == 0, "EOF fade restarted on each callback");

    AudioOutput concurrent(1024);
    constexpr std::uint32_t total = 200000;
    const auto value = [](std::uint32_t frame) { return static_cast<std::int16_t>(static_cast<int>(frame % 60000) - 30000); };
    std::atomic<bool> done{false};
    std::thread producer([&] {
        std::uint32_t frame = 0;
        std::int16_t block[64];
        while (frame < total) {
            const auto n = std::min(32u, total - frame);
            for (unsigned i = 0; i < n; ++i) { block[i * 2] = value(frame + i); block[i * 2 + 1] = -value(frame + i); }
            const auto written = concurrent.push(block, n);
            frame += written;
            if (!written) std::this_thread::yield();
        }
        done.store(true, std::memory_order_release);
    });
    while (!concurrent.ready()) std::this_thread::yield();
    std::uint32_t consumed = 0;
    while (consumed < total) {
        const auto available = concurrent.queued();
        if (available < 128 && !done.load(std::memory_order_acquire)) { std::this_thread::yield(); continue; }
        const auto n = std::min(available, 128u);
        if (!n) continue;
        concurrent.pull(output.data(), n);
        for (unsigned i = 0; i < n; ++i)
            if (consumed + i >= AudioOutput::ramp_frames)
                require(output[i * 2] == value(consumed + i) && output[i * 2 + 1] == -value(consumed + i), "concurrent stream was reordered, lost or modified");
        consumed += n;
    }
    producer.join();
    const auto stats = concurrent.statistics();
    require(stats.written == total && stats.consumed == total && stats.underruns == 0 && concurrent.queued() == 0, "concurrent accounting differs");
    // Exercise final push/EOF publication without a separate ready/done acquire
    // that would hide a stale write-index snapshot in the consumer.
    for (unsigned repeat = 0; repeat < 128; ++repeat) {
        AudioOutput eof(1);
        std::atomic<bool> start{false};
        std::thread final_push([&] {
            while (!start.load(std::memory_order_acquire)) std::this_thread::yield();
            eof.push(input.data(), 32);
            eof.finish();
        });
        start.store(true, std::memory_order_release);
        while (!eof.drained()) {
            eof.pull(output.data(), 128);
            std::this_thread::yield();
        }
        final_push.join();
        const auto final = eof.statistics();
        require(final.written == 32 && final.consumed == 32 && eof.queued() == 0,
                "EOF did not publish all preceding PCM");
    }
    AudioOutput paced(1);
    ps2::host::AudioPacingClock clock;
    constexpr std::uint64_t frequency = 48000;
    std::uint64_t tick = 1000;
    const auto now = [&] { return tick; };
    paced.push(input.data(), 3584);
    require(!clock.should_wait(paced, frequency, now), "clock waited without a submitted callback");
    paced.push(input.data(), 1024);
    require(clock.should_wait(paced, frequency, now), "software backlog was ignored before the first callback");
    clock.begin_callback();
    paced.pull(output.data(), 1024);
    require(clock.should_wait(paced, frequency, now), "pacer crossed an unfinished callback");
    clock.end_callback(tick, 1024);
    require(clock.should_wait(paced, frequency, now), "fresh device packet was omitted from the backlog");
    tick += 767;
    require(clock.should_wait(paced, frequency, now), "pacer crossed the target a frame early");
    ++tick;
    require(!clock.should_wait(paced, frequency, now), "pacer missed the target between callbacks");
    tick += 8000;
    require(!clock.should_wait(paced, frequency, now), "expired device packet increased the backlog");
    tick = 1000;
    clock.reset();
    require(!clock.should_wait(paced, frequency, now), "device reopen retained the old clock");
    std::puts("[audio-output] passed: prefill, PCM, ramps, wrap, concurrency, EOF races and device pacing");
}
