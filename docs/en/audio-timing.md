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

### Metal presentation cadence

With 1,024-frame callbacks at 48 kHz, the software ring drains in batches
of about 21.33 ms. The C1268 candidate uses the host monotonic clock to
estimate the remaining fraction of the latest SDL callback buffer and
adds that estimate to the measured ring occupancy. The control and
candidate share the 3,840-frame threshold and PCM production path. The
change affects the producer's wait between emulated frames.
[Rhodes comparison](../evidence/macos-metal-coreaudio-pacing-c1268.json).

The Apple Silicon Metal host enables this estimate on the CoreAudio driver
with a 48 kHz, stereo S16, 1,024-frame SDL callback. The host configures the
clock while the device is paused. Other audio device configurations pace
the producer from ring occupancy. The estimate uses the most recent SDL
callback buffer as an input to pacing. Audible latency requires its own
measurement.

The C1269 observer uses the presentation clock to record VU inbox waits,
wake notifications, packets lasting at least 0.4 ms and waits for space in
the GS queue. CPU time between consecutive relays helps distinguish active
work from waiting. Per-frame correlation links waits to presentation gaps.
[VU worker trace](../evidence/macos-metal-vu-relay-trace-c1269.json).

## SPU2 fidelity

Transport correctness is separate from mixer accuracy. The current offline
diagnostic retains strict MMIX/VMIX, inter-core output and envelope differences.
The reference is the pinned PCSX2 SPU2: eight own ADPCM inputs, 512 frames each,
without a guest CPU, window or physical audio. A same-body mixer observer
preserves 40 original-control files; final samples are captured before DC
filtering and transport.

Core1 master/MMIX are zero in all eight inputs. Reference final output is zero,
but the runtime emits samples in seven cases. Dry-bus samples and ENVX also
differ; matching silence cases do not accept waveform fidelity. Expectations
are losslessly encoded captured samples with hashes, without alignment,
gain adjustment or tolerance.

The reproducible diagnostic requires an existing normal AOT build:

```sh
python3 scripts/spu2_routing_probe.py --build-dir <native-cmake-directory>
```

It currently returns **1** and writes its comparison under `.work/spu2-routing/`.
This failing diagnostic is separate from the passing regression suite. Unit
tests validate reader/comparator integrity; they do not accept the mixer.

Existing states from both games show core1 reverb enabled with nonzero effect
volume. The next correction must qualify dry/wet routing, inter-core mixing
and reverb together, reusing original DSP implementations. Interpolation,
envelopes, timing, listening and AV sync retain separate acceptance. This
diagnostic changes no product code and does not attribute prior crackles to
these gaps. [Samples, controls and limits](../evidence/spu2-routing.json).

### Original DSP component on ARM64

`native/spu2` reuses the original mixer, ADSR, interpolation, reverb,
register, DMA and Freeze/Thaw units from the same PCSX2 revision as the GS.
Sources are hash-verified without changing DSP calculations. The bridge binds
bus accesses to live existing IOP RAM and DMA registers; its hardware jobs
continue processing IRQ/DMA while interrupts are suspended. Timing remains
one sample per 768 IOP cycles, with 32-frame batches delivered to the sink.
This gate has neither a parallel RAM copy nor a guest CPU.

State retains the decoded ADPCM blocks still referenced by voices, their
null/non-null cache relationships, pending DMA IRQs and PCM. This supplements
the pinned Freeze/Thaw: clearing the cache while restoring a non-null pointer
loses the block being consumed. An independent original-source control reproduces
the divergence; retaining actual data removes the transient without changing
DSP. Component format 2 is separate from game snapshot formats.

Rust/CMake exposes explicit check targets. On Mac, use the `build/`
directory produced by `build_gs_runner`. [Development build](development.md#experimental-gs-runner-build).

~~~sh
python3 scripts/spu2_native_smoke.py --build-dir <native-gs-cmake-directory>
~~~

Twenty-four own inputs match 144 reference files and 16 MMIO transcripts
byte for byte, including whole RAM, buses, ENVX and pre-transport PCM. The
four added cases exercise core 1 reverb with input from core 0 and a local
voice on dry and wet routes. The external-wet-only control goes silent when
the effect is disabled. The 136 DMA/IRQ/state checks use the actual IOP
scheduler and hardware. DMA and reverb on both cores retain whole state
in fresh processes. In the core 1 case, saving after 95 frames retains
31 pending frames. Resuming delivers the 1,056 stereo frames in the
original recording's `[64, 1120)` range. [Routing](../evidence/spu2-core1-routing.json) ·
[Resumption and control](../evidence/spu2-core1-restore.json).

C573 runs the same 24 inputs and checks the MMIO transcripts from both
mixers. `web-recomp` matches 36 of the 160 pinned reference outputs and
transcripts. `pcsx2` matches all 160, including all 24 final PCM streams.
With core 1 reverb disabled and external input on the wet route alone,
`web-recomp` produces the same waveform as when reverb is enabled. `pcsx2`
reproduces the reference silence. [C573](../evidence/spu2-mixer-comparison-c573.json).

Both runs record RAM, output buses and ENVX at the expected cycle of the last
stereo frame. `web-recomp` delivers its final 32 frames when the IOP advances one
cycle. `pcsx2` delivers them by the observation cycle. Complete PCM is
compared byte for byte in capture order. In-game listening, A/V sync and
performance remain pending. [C573](../evidence/spu2-mixer-comparison-c573.json).

C580 adds AutoDMA to the native SPU2 check. Four streams of 2,304 stereo
samples match the original DSP, including every read of `MADR`, `TADR`
and the active bit. On both cores, the control changes eight words still
in IOP RAM and produces the same PCM change in the original and the
candidate. A fresh process loads the sample 97 snapshot and preserves the
whole IOP state, DMA reads and PCM starting at the pending sample.
[C580](../evidence/spu2-autodma-c580.json).

C581 reads four retained checkpoints from Athens and the Titan's hand.
Reserializing each DSP section preserves every byte. Over the 504-frame
GoW I interval and the 209-frame GoW II interval, the sample counts advance
by 403,604 and 167,368 respectively, at 768 IOP cycles per sample. At all
four points, the last DSP tick is within one sample of the EE clock synced
to the IOP. These measurements cover the emulated clocks. Listening and
sync at the Mac output remain pending. [C581](../evidence/spu2-retail-clock-state-c581.json).

C982 extends the original SPU2 check to seven checkpoints and five
intervals from *Treasure Room* and the Titan's hand. The SPU2 section of
each checkpoint reserializes byte for byte, and each interval advances at
768 IOP cycles per sample.
The greatest EE-to-DSP phase difference at a checkpoint is 5,814 EE cycles,
below the 6,144 cycles of one sample. Both GoW II PCM pairs preserve the
stereo frame count and differ in content when the input changes.
[C982](../evidence/spu2-treasury-pegasus-clock-c982.json).

The default path retains the previous SPU2, which still fails the diagnostic above.
The candidate refuses DMA crossing the contiguous IOP backing end; mirrored
mapping, other MMIO/DMA forms and DSP domains need broader coverage. Adoption
requires backend/state identity, packaged integration, game runs, listening,
AV sync and performance qualification. PCM finalization has its own contract
below. ASan exercises
candidate units; reused archives are not wholly instrumented.
[Gate and limits](../evidence/spu2-runtime-bridge.json) ·
[Earlier isolated proof](../evidence/spu2-native-component.json).

Private linkage to both games' AOT/GS/Metal completes 600-frame boots to the
menu with nonzero PCM. Against the current mixer, 2/10 GoW I and 3/9 GoW II
captures remain equal; GoW I's same-binary repeat retains every image and PCM.
Event batching does not recover the earlier GS command count. These differences
require independent game-timing comparison; they establish neither an isolated
cause nor an accepted fidelity improvement/regression. Gameplay, game-state,
listening and performance remain unaccepted.
[Linkage and controls](../evidence/spu2-game-linkage.json).

### DMA and loading phase

Same-bus observation preserves control and candidate images/PCM. GoW I's first
313 DMA requests agree, while the previous path and original DSP accumulate
different completion times, on the order of 24 frames during loading. Across
24 own inputs, the original controller and counter confirm candidate deadlines,
addresses, flags and RAM after C52.

Boot image differences alone do not establish a renderer defect. Game clocks
remain intact; neither image alignment nor latency adjustment forces agreement
with the previous mixer. Independent scene comparison, listening, AV sync and
performance remain necessary.
[Observation, IOP correction and limits](../evidence/iop-dma-irq.json).

### PCM producer finalization

Before returning from the execution loop, the producer submits its already
computed partial PCM batch. This precedes WAV dumping and SDL transport EOF.
The earlier mixer emits only complete batches and its finalization is empty;
the original-DSP candidate can hold up to 31 pending samples. Repeated
finalization does not duplicate data. No new cycles execute and DSP arithmetic,
gain, clocks and state format remain unchanged.

The component gate uses 64 explicit sample counts: 0–31 and 4,064–4,095. It
compares pre-transport PCM to exact prefixes of the frozen original reverb
capture, checks WAV and drains the existing transport. The transport retains
its presentation ramp, which stays outside the DSP comparison. Physical-device
listening, AV sync and campaigns require their own acceptance.
[Evidence and limits](../evidence/spu2-producer-eof.json).

### SPU2 selection and snapshots

Build-gs accepts --spu2 web-recomp (default) or --spu2 pcsx2 (candidate,
GS/Metal only). Rust includes selection in the cache key and origin; the
receipt must agree and new runners report the actually linked mixer.
CMake replaces the corresponding source units without manual relinking.

Snapshot header v12 identifies GS/Metal with the current mixer; v13 identifies
the original DSP. Validation precedes the CPU/RAM block. States are not
converted between mixers; use the memory card, whose format and persistent
directory remain unchanged. Older receipts without an SPU2 field retain
their previous contract. This neither promotes the candidate to default
nor accepts listening, AV sync or performance.
[Build, controls and limits](../evidence/spu2-build-selection.json).

In both GoW v13 replays, the entire final snapshot and post-load PCM match
the continuous run. The checkpoint retains 15 pending stereo frames; the
comparison uses the observed submission boundary without alignment searches.
All 61 resumed images are compared: the first differs at 2× in both games,
and the following 60 match. The all-images gate therefore remains failed.
This is finite same-runtime consistency, without independent PS2 accuracy,
listening or AV sync acceptance.
[Replays, input controls and limits](../evidence/spu2-game-state-roundtrip.json).

## UI and GS consumer

SDL/AppKit stay on the main thread. An existing-runtime worker consumes
GS/Metal on macOS; resize/progress use atomic handoff. Statistics traverse
the same FIFO as render work. Temporary object pools are scoped per thread/batch.

Queue waiting uses public macOS address-based APIs on the same atomic
counter. Notifications, timeouts and rechecks share one protocol. Separating
UI reduces resize/minimization interference with PCM production. Focus,
host load and GPU work still affect execution and must be identified in measurements.

In the windowed runner, `post_present` posts a request to the EE outbox
for the GS, through the VU when it is active. The EE thread waits when
the GS has yet to process more than two requests. Posting can also
wait for space in the queue. At Lahkesis, callbacks arrived at the
expected cadence during two startup underruns. In both cases, the producer
stopped delivering PCM during a prolonged call to `post_present`.
[Startup trace](../evidence/gow2-lahkesis-startup-audio-c646.json).

In a startup with zero underruns, C660 measures 69.84 ms between posting
and entry to the consumer that releases the queue. The C661 probe repeats
the wait across eight GIF jobs using 1.09 ms of render-thread CPU.
[C660/C661](../evidence/gow2-lahkesis-render-queue-c660-c661.json).

C662 measures 68.605 ms in 16 synchronous Metal calls that specialize
shaders and create pipelines. Those calls run across eight GIF jobs and
account for almost all of the 68.945 ms before the consumer starts.
In the following five starts using the same resources, every GIF job
finishes in under 2 ms. The macOS cache state is outside the measurement.
All six starts record 2,256 callbacks with zero underruns.
[C662](../evidence/gow2-lahkesis-metal-compiler-c662.json).

In C664, the same GS pipeline creation code prepares 67 variants at
startup and finishes 150.4 ms before the first callback.
The control → warmup → control sequence creates 67 → 0 → 67 pipelines
during drawing. The three states at frame 5810 have the same SHA-256, and
the three runs record 1,128 callbacks with zero underruns. The profile
comes from the same replay and the macOS cache state is outside the
measurement. Package integration and window-transition acceptance remain open.
[C664](../evidence/gow2-lahkesis-metal-warmup-c664.json).

In a macOS window with `--native-gs`, the launcher saves up to 256
selectors observed by GS/Metal. Each game and scale has its own profile,
which loads only for the same verified runner origin. GS tries the
selectors at startup. The launcher removes entries that GS rejects.
After 250 ms, warmup stops starting new compilations. An in-flight
synchronous call can run past that threshold. GS uses the original
creation path when a draw requests a missing variant.

On the synthetic ISO, the CLI reopens the profile, recovers from a bad
checksum and drops a rejected selector. In headless 2× replays, Hydra and
Lahkesis prebuild 37 and 67 pipelines and match the earlier runner's
state, PCM and sampled image. Listening through package window
transitions remains in qualification.
[C665/C666](../evidence/gs-metal-launcher-profile-c665-c666.json).

C667 repeats 1,440 frames at Lahkesis on the Mac's built-in audio output.
AppKit confirms focus switching, entering and exiting fullscreen, and
minimizing and restoring in each run. Both record 1,127 CoreAudio
callbacks with zero underruns. With the 67-variant profile, GS creates
ten pipelines during drawing. On demand it creates 77. The first
presented frame after confirmed restoration arrives in 10.95 ms with
the profile and 12.53 ms in the control. The timings describe these two runs.
[C667](../evidence/gow2-lahkesis-metal-coreaudio-c667.json).

In Metal 2× at C818, the CRT-corrected runners resume presentation
after focus switching, fullscreen exit, and window restoration.
GoW I records zero underruns in 1,314 callbacks. The first GoW II
run records one underrun and 2,144 concealed frames in 1,317 callbacks.
The fixed-window control and transition repeat record zero underruns,
with the same cycles and GS counters in all three GoW II runs.
Fullscreen exit in the run with the underrun takes 60.46 ms from
AppKit confirmation to the next presentation. Audio counters are
aggregated per run. The underrun timestamp and listening acceptance
remain open. [C818](../evidence/metal-crt-coreaudio-transitions-c818.json).

At C819, GoW II on Metal at 2× records zero underruns in 3,942 callbacks
across three qualified runs. Two include all six transitions. An initial
fixed-window run loses focus unexpectedly and records a shortage of 96
frames 597.27 ms after the first callback. That callback occurs during an
82.86 ms call to `post_present`. The producer last delivered a batch 67.78 ms
earlier. The cause and listening acceptance remain open.
[C819](../evidence/gow2-crt-coreaudio-callback-timeline-c819.json).

C863 checks coverage for each transition on the shared clock. CoreAudio
callbacks bracket all six observed window changes. Focus return, entering
and leaving fullscreen, and restore also require a displayed frame after
confirmation. Reanalyzing the four C825 sessions confirms all six events
in each session and preserves the first cold run's focus-loss underrun.
The fixed-window, missing restore frame, truncated audio, and empty C855
window traces leave coverage incomplete. Listening on the delivery revision
remains open. [C863](../evidence/macos-transition-coverage-c863.json).

C20 publishes window availability from AppKit. During fullscreen transitions,
minimization, occlusion or closing, GS submits its work without acquiring
a new presentation image. This avoids `nextDrawable` waits in that state;
the pinned wgpu holds a device-fence lock during acquisition that also
participates in GPU submission.

Fullscreen callbacks suspend before calling SDL and resume after its completion
callback, including failure recovery. Notifications cover minimization, occlusion
and closing. The monitor restores the original delegate on teardown. Clocks,
prefill, gain and PCM are unchanged. An acquisition already in progress is not
cancelled; the check-to-acquire race remains. SDL callback completion also does
not confirm that the worker has applied the queued resize; that handoff remains
separate.

Pinned-version contract: [acquisition](https://github.com/gfx-rs/wgpu/blob/v29.0.3/wgpu-core/src/present.rs#L154)
and [submission](https://github.com/gfx-rs/wgpu/blob/v29.0.3/wgpu-core/src/device/queue.rs#L1121).

### Metal surface suspension

In native GS/Metal, the layer stays attached during temporary unavailability.
Original `BeginPresent` checks host availability and enters its existing
skipped-presentation branch before `nextDrawable`. GIF, drawing, VRAM and GS
submission continue; the owner destroys the surface when stopping. This
avoids AppKit detach/attach `dispatch_sync` on each transition. PCM queues,
clocks, prefill and gain are unchanged.

The explicit `ps2_reloaded_gs_surface_checks` target occupies the main queue
for 400 ms with a parentless `NSView`. Eight draws and VRAM readbacks
complete while presentation is suspended. On restore, the test resizes the
drawable from 64×64 to 80×64 and checks the first frame and its pixels at
1×/2×/4×. A separate timing trace confirms acquisition and submission to
Metal. In-game window transitions, audible output and the race with an
acquisition in progress have their own validation.
[Evidence and controls](../evidence/metal-surface-lifecycle.json).

At 1×, 2×, and 4×, the combined Metal and SDL dummy callback test preserved
the test PCM during suspension and the first draw after restore. An injected
synchronous wait in the producer caused a shortage. An injected SDL pause
left more than 400 ms between callbacks while recording complete consumption
and zero underruns. Record callback intervals when diagnosing audio across
window transitions. [C224](../evidence/metal-surface-audio-callback.json).

Both updated GoW runners retain whole state, PCM, cycles and two images in
paired 2× continuations, including an input control. Public cached launch
preserves AOT/cards. This is a finite regression within the same runtime;
interactive acceptance remains open. [Game regression](../evidence/metal-surface-games.json).

### Metal worker scheduling

With a Metal surface attached, the macOS host requests
`QOS_CLASS_USER_INITIATED` when starting the EE, VU and GS workers with
default or unspecified classes. These workers sustain windowed execution
and PCM production. [Apple service classes](https://developer.apple.com/documentation/apple-silicon/tuning-your-code-s-performance-for-apple-silicon/) ·
[Rhodes measurements](../evidence/metal-worker-qos.json).

## Status and limits

One GoW II session with external capture recorded a short shortage; the
no-capture trace and final cycles were clean. Its cause remains open. Counters
do not establish audible defects or AV synchronization.

GoW II has clean listening confirmation for observed segments. The C19
9,001-frame GoW I control consumed all PCM without underrun/concealment.
C19 validates EOF before UI/GS teardown and final-PCM publication; the
original shortage was not conclusively attributed to this defect.
Campaign listening/AV sync, upscaled performance and SPU2 reverb remain open.
Reverb is not modeled; transport smoothing does not implement it.

Implementation: `native/audio_output.hpp`, `native/render_handoff.hpp`,
`native/macos_window.mm`, `native/presentation_state.hpp`,
`native/macos_autorelease.hpp` and host/SPU2/queue adaptations under `patches/`.
[Evidence](../evidence/aa1-audio-validation.json) ·
[Cadence](../evidence/native-cadence.json) · [Compatibility](compatibility.md).

[EOF and final control](../evidence/audio-shutdown.json).

[Presentation availability — C20](../evidence/presentation-lifecycle.json).
