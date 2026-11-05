# macOS GS queue wakeups

[Português (Brasil)](../gs-queue.md) · [Documentation](README.md)

In the pinned runtime, `Ring::post` notified an atomic counter while the
macOS consumer waited on a condition variable. An idle consumer could receive
work and remain asleep until timeout; the producer also cleared a waiting flag
without waking that wait.

`patches/ps2-web-recomp-macos-queue.toml` makes publication and waiting use
the same address/mechanism: public `os_sync_wait_on_address`, its timed variant
and `os_sync_wake_by_address_all`, available since macOS 14.4. `post` reuses
`wake`; Linux/Wasm retain their existing paths. Rust verifies exact hashes
and applies the adaptation only in staging.

`tests/gs_queue.cpp` parks a consumer, posts a payload and requires wakeup
before the safety timeout. The original source fails this condition on macOS.
Eighteen cases check sixteen payload wakeups, timeout duration and generic waits.

This demonstrates a synchronization fix, not the end of all audio pops.
Historical runs still had empty SDL queues, and performance varied even with
the immutable previous binary. Queue emptiness at production is not a hardware
underrun counter. Gain, sample rate and emulated clocks were not changed here.

Later SDL SPSC/callback transport added PCM-shortage counters; subsequent native
cadence work separated UI and GS. Those are independent changes with their own
tests and limits in [AA1/audio](aa1-audio-research.md) and
[native cadence](native-cadence.md).

Reference: [Apple address-based wake documentation](https://developer.apple.com/documentation/os/os_sync_wake_by_address_all)
and the public SDK header `os/os_sync_wait_on_address.h` used by the build.
