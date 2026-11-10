# Audio, queues and cadence

[Português (Brasil)](../audio-timing.md) · **English**

PS2 Web's SPU2 produces 48 kHz stereo PCM; the SDL host transports samples
to the device. Mixing, transport and scheduling are separate responsibilities;
failures need diagnosis at the corresponding layer.

## Mixer and transport

The mixer uses 64-bit intermediates before final saturation, preserving
polarity in large sums/products. A 16,384-frame SPSC ring uses atomic indices
and explicit backpressure; unread frames are never overwritten.

Playback begins after 64 ms of PCM is available. The callback does not
allocate, block, sleep, log or call device APIs. Short ramps cover startup,
shortage and recovery; steady PCM receives no gain, compression, resampling
or time-stretch. The device clock regulates the output queue without
changing emulated clocks.

At shutdown, the producer signals EOF before UI/GS teardown. The callback
acquires EOF before reading the write index, making preceding pushes visible.
The consumer drains the queue; the host closes the device with a bounded deadline. Counters
separate written/consumed frames, underruns, concealment, refills, stalls
and final queue depth. Complete consumption alone does not prove clean
playback or AV synchronization.

## UI and GS consumer

SDL/AppKit stay on the main thread. An existing-runtime worker consumes
GS/Metal on macOS; resize/progress use atomic handoff. Statistics traverse
the same FIFO as render work. Temporary object pools are scoped per thread/batch.

Queue waiting uses public macOS address-based APIs on the same atomic
counter. Notifications, timeouts and rechecks share one protocol. Separating
UI reduces resize/minimization interference with PCM production. Focus,
host load and GPU work still affect execution and must be identified in measurements.

## Status and limits

GoW II has clean listening confirmation for observed segments. The final
9,001-frame GoW I control consumed all PCM without underrun/concealment.
C19 validates EOF before UI/GS teardown and final-PCM publication; the
original shortage was not conclusively attributed to this defect.
Campaign listening/AV sync, upscaled performance and SPU2 reverb remain open.
Reverb is not modeled; transport smoothing does not implement it.

Implementation: `native/audio_output.hpp`, `native/render_handoff.hpp`,
`native/macos_autorelease.hpp` and host/SPU2/queue adaptations under `patches/`.
[Evidence](../evidence/aa1-audio-validation.json) ·
[Cadence](../evidence/native-cadence.json) · [Compatibility](compatibility.md).

[EOF and final control](../evidence/audio-shutdown.json).
