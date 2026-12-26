# Performance

[Português (Brasil)](../performance.md) · **English**

## Warm execution

The game uses its existing C++ AOT executable. Normal startup neither
translates MIPS nor recompiles VU. The Rust launcher checks the ISO, ELF and
runner before starting the process; full-file reads are preparation time.
`refresh-runtime` rebuilds invalidated dependencies and regenerates EE when
the generator revision changes. Saves live outside this cache.

Bootstrap and `script/build_and_run.sh` use the Rust release profile by default.
Checks retain the development profile; `--debug` in the script opens the
development build in LLDB. Release preserves the same SHA-256, receipt,
architecture and process-supervision checks.

In the initial Apple M4 measurement, `verify` fell from about 64 s to 4 s for
each title. This is one paired pass per game, with uncontrolled OS file cache.
It measures neither compilation, FPS nor time to gameplay.
[Values, commands and limits](../evidence/launcher-profile.json).

## Game profiling

Measure the final path with UI, GS consumer and audio active. Frame capture,
dummy audio, disabled GS and `PS2_TIME` change work or scheduling; they serve
separate diagnostics. Record scene, runner, scale, backend, frame times,
CPU/GPU/VU work and audio failures. Window FPS and clean listening do not
establish timing equivalence with PS2.

## GS/Metal command time

The host enables the original GS timing API and accumulates completed command
buffer time. Presentation delivers its sample through the existing callback;
owner-thread collection drains only the remainder. SDL reads use the existing
atomic handoff. Polling introduces no GPU flush or wait.

`GPU cmd … ms/f` divides the interval increment by completed host frames. It
is an asynchronous GS command average, not whole-chip utilization or the latency
of a specific frame. Unsupported devices retain `GPU timing n/d`. Final logs
report `available` and `completed_command_ms`. Timestamp reads follow
[Metal completion semantics](https://developer.apple.com/documentation/metal/mtlcommandbuffer/gpustarttime).

The explicit `ps2_reloaded_gs_runtime_checks` target is excluded from normal
builds and checks real GPU work, pixels, handoff, state and lifecycle at 1×/2×/4×.
Both-game 2× replays preserve images, commands, cycles and final snapshots.
Capture, readback and save/load add work and do not accept interactive
performance. [Evidence and limits](../evidence/gs-metal-timing.json).

### Headless diagnostic at 1×–4×

One pass per scale on the M4 replayed each game's load sequence in fresh
processes with dummy audio. All eight runs stopped at the frame limit with
zero GS host errors. EE cycles, GIF qwords and interpreted VU1 call counts
match across scales within each title. Primitive counts differ at 1×.

| Average Metal command time per guest frame | 1× | 2× | 3× | 4× |
|---|---:|---:|---:|---:|
| GoW I | 2.40 ms | 3.53 ms | 4.25 ms | 4.43 ms |
| GoW II | 1.89 ms | 3.28 ms | 3.71 ms | 3.86 ms |

Metal time covers the whole process. CPU time and the interval bounded by
two GS waits are recorded separately. Presented FPS, physical audio and
4K output require a windowed session.
[Measurements and commands](../evidence/gs-metal-headless-scales.json).

### Measuring window transitions

The 2× sessions are prepared for The Hydra Attacks in GoW I and the Rhodes
bathhouse in GoW II. Headless controls retain final state, PCM and cycles
with instrumentation. The visible GoW II session measured `nextDrawable`
at 1,019 ms on focus loss and 604–808 ms during fullscreen changes.
CoreAudio kept requesting samples while the GS queue held up the PCM producer.
[Preparation](../evidence/metal-attended-preparation.json) ·
[Rhodes transitions](../evidence/metal-window-drawable-audio.json)

The GS prefetches one drawable at a time off its render queue. The 8 ms
wait budget applies to a request for the current window state and layer
generation. After suspension or resize, the worker finishes the earlier
request and discards its result. Subsequent GS calls take the frame-skip
path while that request finishes. Detaching the layer also invalidates the
request. The C1135 probe holds the acquisition and checks suspension and
resize. The test surface preserves the layer, VRAM and reference snapshots
at 1×, 2× and 4×.
[C1135](../evidence/metal-stale-drawable-wait-c1135.json).

In the C505 interactive repeat, the GS queue had a median of 59.9 FPS.
Audio had zero underruns in the 1.5 seconds after each of six fullscreen
commands and one underrun outside those intervals. An earlier run had a
frame-rate drop and audio underruns. M6 requires listening and presented
frame times across transitions in both games.
[Evidence and scope](../evidence/metal-window-drawable-audio.json)

During play with the DualShock 4, the owner still heard cuts. Three
underruns occurred within 1.5 seconds of the AppKit transitions starting in
the first fullscreen cycle, and one in the second. The session recorded 49 in
total. A separate 600-frame headless control generated PCM identical to
`c4ed8b1`.
[Attended runs and PCM control](../evidence/metal-window-drawable-audio.json)

### Rhodes with focus and CoreAudio at 1×–4×

On the Apple M4, each run uses its own scale checkpoint and measures three
focus losses and three returns. macOS records the app switches and the
game window confirms each event. All four runs stop at frame 5,040 with
matching EE cycles and GS qwords and zero interpreted VU1 calls.

| Measurement with the window focused | 1× | 2× | 3× | 4× |
|---|---:|---:|---:|---:|
| p99 between Metal presentations | 16.67 ms | 16.67 ms | 16.67 ms | 16.67 ms |
| Median GPU command time per frame | 3.49 ms | 4.56 ms | 7.28 ms | 9.62 ms |
| Median process CPU relative to one core | 87% | 87% | 87% | 87% |

Presentation intervals cover continuous focus. The largest interval was
33.334 ms. Each run's 2,065 CoreAudio callbacks record zero
underruns. The window produces a 1920×1440 drawable. Listening, 4K output
and longer sessions retain their own validation. [Raw data and reproduction](../evidence/metal-rhodes-live-scales.json).

### Hydra transitions at 2×

GoW I uses The Hydra Attacks checkpoint. Three runs confirm three cycles
each of app switching, fullscreen and minimize/restore. Each run records
zero underruns in 2,065 CoreAudio callbacks. The drawable is 1920×1440
windowed and 4480×2520 fullscreen. The p99 between focused presentations
is 16.67 ms in each run. The replay still executes 44,880 interpreted VU1
calls. Listening remains open. [Hydra measurements](../evidence/metal-hydra-window-focus.json).

### Windowed runners from the ARM64 ZIP

The runners produced by the `4890034` ZIP replay The Hydra Attacks and
Rhodes at Metal 2× with CoreAudio on the Mac's built-in output. The lab app
bundles use ad hoc signing. They preserve the registered runner's Mach-O
sections and library bytes. For each game, one run confirms app switching,
macOS fullscreen and minimize/restore. The other confirms F11 entry and
exit before and after minimize/restore, with window focus checked before
each key event.

| Scene | Run | Focused median GS cadence | Median Metal command time per host frame | Median CPU relative to one core |
|---|---|---:|---:|---:|
| Hydra | macOS actions | 59.8 FPS | 5.23 ms | 80% |
| Hydra | F11 | 59.9 FPS | 5.49 ms | 79% |
| Rhodes | macOS actions | 59.9 FPS | 5.085 ms | 86% |
| Rhodes | F11 | 59.9 FPS | 4.92 ms | 85% |

Each run completes 2,640 guest frames with the same EE cycles as the
package's headless replay and zero interpreted VU1 calls. The audio queue
records zero underruns in 2,065 callbacks per run. GS cadence uses roughly
one-second samples. C537 measures displayed frames with the same package.
Listening remains open. [Data and commands](../evidence/metal-package-window-coreaudio.json).

### Fullscreen at 4480×2520 from the ARM64 ZIP

C1189 reanalyzes the Metal 2× presentation trace from C1151. The interval
starts 500 ms after AppKit confirms fullscreen and ends 250 ms before
the exit request. In GoW I, 38 presentation intervals span two display
periods. Of those, 29 fall in the second half of the sample. Drawable
acquisition p99 is 28.93 ms in GoW I and 11.60 ms in GoW II. Both samples
have zero nil acquisitions. Finding the cause and listening on the device
require a new run. [C1189](../evidence/macos-fullscreen-trace-recheck-c1189.json).

The C1150 ZIP CLI rebuilds both runners in C1191. The test restores the
executables from the private ZIP. Once the build intermediates are in
Trash, both reopen the same checkpoints in headless Metal 2× and advance
121 frames with the same cycles as the initial run, preserved cards and
zero interpreted VU1 calls. The rebuilt executables have their own hashes.
[C1191](../evidence/macos-package-window-runners-restore-c1191.json).

At 2× and 4480×2520 fullscreen, C1193 measures 57.26 presentations/s in
GoW I and 57.64 in GoW II, over 48.23 seconds each. The 99th-percentile
interval is 33.33 ms in both games, with 132 and 114 two-refresh
intervals. The built-in CoreAudio device records no underruns and no
callback gaps above twice the nominal interval during the transitions.
Each checkpoint runs with zero interpreted VU1 calls. Sustained 60 FPS
and attended listening remain open. [C1193](../evidence/macos-metal-sustained-fullscreen-c1193.json).

The C1196 diagnostic runners select 8 or 13 ms for the drawable wait.
Both replay the headless 2× checkpoints with the same cycles and cards.
The live comparison requires the Windows VM to be stopped. [C1196](../evidence/macos-metal-drawable-wait-preparation-c1196.json).

C1212 runs 8, 13, 13 and 8 ms in sequence, with 48.23 s per trial in
fullscreen at 2× and 4480×2520. At 13 ms, GoW I rises from 57.06–57.10 to
59.32–59.34 presentations/s and GoW II from 57.35–57.57 to 59.40–59.52.
The 8 ms trials record 114–140 expired waits. The 13 ms trials record 20–30.
Built-in CoreAudio records zero underruns across the eight trials. An
83.33 ms interval in GoW I at 13 ms leaves sustained cadence qualification
open. Attended listening, application switching and minimize/restore
have their own acceptance checks. [C1212](../evidence/macos-metal-drawable-wait-live-c1212.json).

C1239 correlates acquisition and presentation across the same eight
trials. At the 13 ms wait, the next presented drawable had already been
acquired 32.72 to 33.09 ms before the first expected refresh at 60 Hz in
all 114 intervals of two or more display periods. One of the 114 contains
a wait expiration timestamp. The trace records acquisition and
presentation. Command submission and GPU completion still need to be
timed for the same drawable.
[C1239](../evidence/macos-fullscreen-drawable-phase-c1239.json).

C1242 matches Metal command submission and completion to 3,591 GoW I
presentations. In the 1920×1440 windowed run, the command associated with
the next displayed drawable completed on the GPU 14.84 to 36.22 ms before the first expected refresh
in all four long intervals. The longest interval was 66.67 ms. Focus
confirmation and a fullscreen repeat remain open.
[C1242](../evidence/macos-metal-present-command-phase-c1242.json).

C1246 uses the same probe in GoW I at Metal 2× with focus confirmed.
A 4480×2520 drawable delivers 59.67 presentations/s over 48.23 s.
All 2,817 runtime audio callbacks record zero underruns. In the 16
intervals of 33.33 ms, the command associated with the next drawable
finishes 10.88 to 13.94 ms before the first expected refresh. Ten
one-period intervals have margins in the same range. Listening and
transition acceptance in both games remain in validation.
[C1246](../evidence/macos-metal-focused-command-phase-c1246.json).

C1247 repeats the 2× measurement in GoW II with focus and fullscreen
confirmed. It measures 59.42 presentations/s over 48.23 s and zero
underruns across 2,817 runtime audio callbacks. The next drawable's
command finishes before the first expected refresh in all 28 two-period
intervals. The completion margins overlap with those of one-period
intervals. The cause of the irregular cadence and listening across
transitions remain in validation.
[C1247](../evidence/macos-metal-rhodes-focused-command-phase-c1247.json).

C1249 reanalyses the two sessions. Median time from drawable acquisition
to `presentDrawable:` rises from 0.055 to 16.695 ms in GoW I and from
0.105 to 16.763 ms in GoW II in two-period intervals. In all 44 long
intervals, the presentations are consecutive in the command trace, with
zero recorded wait expiries between acquisition and `commit`. The time
at which the graphics thread receives the drawable remains unmeasured.
[C1249](../evidence/macos-metal-drawable-bind-timing-c1249.json).

In GoW II, C1250 adds a marker when the `Present` encoder is labelled.
Median time from acquisition to that marker is 16.856 ms across the 21
two-period intervals. From the marker to `presentDrawable:`, the median
is 0.004 ms in both groups. The drawable handoff to GS and the work that
precedes encoder creation remain unmeasured.
[C1250](../evidence/macos-metal-present-encoder-phase-c1250.json).

C1251 times `BeginPresent` entry and `take` return in GoW II. In the
19 two-period intervals, the drawable had been acquired for a median
of 17.166 ms on entry to `BeginPresent`. The longest `take` call in
these intervals measures 0.333 µs. The wait before `BeginPresent`
still needs to be measured across frame submission, the GS queue
and host scheduling.
[C1251](../evidence/macos-metal-drawable-handoff-phase-c1251.json).

C1252 follows the same frame from EE to Metal in GoW II. In 27 of the 28
longer intervals, `CAMetalLayer.nextDrawable` had returned when the EE began posting.
The median lead in the group is 11.689 ms. The VU-to-GS relay has a median
of 0.147 ms. The 50 ms interval has a 58.186 ms wait from the post to the
VU relay. With CoreAudio output, the runtime records 2,817 callbacks and
zero underruns. The AudioQueue probe records 2,824 callbacks. The effect
of host pacing still needs a controlled test in the same scene.
[C1252](../evidence/macos-metal-present-queue-phase-c1252.json).

C1256 shortens the CoreAudio callback period from 21.333 to 10.667 ms in
the same GoW II scene. Presentation rises from 59.52 to 59.73 per second.
The largest gap grows from 33.33 to 83.34 ms, with a 74.52 ms wait between
the VU relay and GS consumption in the longest interval. The run with
512 audio frames records 84 interpreted VU1 calls and ends three cycles
earlier. The runtime reports zero audio underruns in either run. The
512-frame profile remains outside acceptance.
[C1256](../evidence/macos-metal-coreaudio-period-pair-c1256.json).

### UHD presentation

The test resizes the window through SDL and confirms 3840×2160 on the
drawables presented by Metal. Each run on the Apple M4 uses the matching
internal-scale checkpoint and records 2,640 guest frames and 2,065
CoreAudio callbacks. All three runs record zero audio underruns and zero
interpreted VU1 calls.

| Scene | Internal scale | Focused presentations per second | p99 between presentations | p50 GPU command time per frame |
|---|---:|---:|---:|---:|
| Hydra | 2× | 59.85 | 16.67 ms | 5.10 ms |
| Hydra | 4× | 59.68 | 16.67 ms | 8.92 ms |
| Rhodes | 4× | 59.83 | 16.67 ms | 9.60 ms |

Presentation metrics cover continuous focused intervals in UHD. The Hydra
test uses C524's expanded AOT. Listening and integrated launcher acceptance
remain open. [VU1 replay](../evidence/metal-hydra-vu-window-span.json) · [UHD measurements](../evidence/metal-uhd-presentation.json).

### Preview ZIP UHD scale matrix

The ARM64 ZIP at `70de457` builds the Metal runners measured on the M4.
Athens (*God of War*) and Rhodes (*God of War II*) each use the same menu
sequence and memory card across all four scales. Each run creates a
checkpoint at its test scale and measures 28 seconds in focus with neutral
input and a 3840 × 2160 drawable.

| Internal scale | Athens (presentations/s) | Rhodes (presentations/s) | Athens p99 (ms) | Rhodes p99 (ms) |
|---|---:|---:|---:|---:|
| 1× | 59.75 | 60.00 | 16.67 | 16.67 |
| 2× | 59.71 | 59.75 | 16.67 | 16.67 |
| 3× | 60.00 | 59.96 | 16.67 | 16.67 |
| 4× | 59.68 | 59.75 | 16.67 | 16.67 |

At 4×, the largest gap between presentations was 33.33 ms in both scenes.
Metal command time averaged 12.12 ms per guest frame in Athens and
12.05 ms in Rhodes. EE RAM in the starting checkpoints matches within
each game across all four scales.

The audio queue recorded zero underruns across 13,904 runtime audio
callbacks via CoreAudio over the eight runs. Listening through transitions
and coverage of other scenes have separate acceptance.
[C1278](../evidence/macos-metal-preview-scales-c1278.json).

### ARM64 package presentation cadence

C537 reads `MTLDrawable.presentedTime` in measurement bundles containing the
runners built by the `4890034` ZIP. The probe uses Metal's reported display
time for each frame.
Hydra and Rhodes use neutral input and the checkpoint for the corresponding
scale. Each windowed run executes 2,640 guest frames. Each UHD run executes
5,280, with about 85 s of focused presentation measured.
[Metal presentation API](https://developer.apple.com/documentation/metal/mtldrawable/presentedtime).

| Internal scale | Output | Hydra (presentations/s) | Rhodes (presentations/s) | p99 in both games |
|---|---|---:|---:|---:|
| 1× | 1920×1440 | 59.88 | 59.79 | 16.67 ms |
| 2× | 1920×1440 | 59.77 | 59.81 | 16.67 ms |
| 3× | 1920×1440 | 59.46 | 59.53 | 16.67 ms |
| 4× | 1920×1440 | 59.79 | 59.86 | 16.67 ms |
| 4× | 3840×2160 | 59.79 | 59.81 | 16.67 ms |

The longest interval is about 33.3 ms in UHD and 50 ms at 3× in both
games. The UHD median Metal command time per host frame is 9.28 ms at
the Hydra and 9.36 ms at Rhodes. The data also records median CPU and
VU wait figures and the sampled raster dimensions for each checkpoint.

In the Rhodes 2× window transition run, the p99 in focused windowed
intervals was 33.33 ms. Presentation resumed during restoration. After a
second Accessibility read confirmed the restored window, the next 1920×1440
drawable appeared after 5.26 ms at the Hydra and 7.36 ms at Rhodes. CoreAudio
recorded zero underruns across 28,910 callbacks in the 12 measured runs. In-game
listening remains open.
[Matrix, raw data and reproduction](../evidence/metal-package-presentation.json).

### Delivery ZIP runner offscreen at 2× and 4×

C1035 uses the runners built by the `5e4574b` ARM64 ZIP on an Apple M4
with Metal and SDL dummy audio. The package rejected the older v47
checkpoints at frame zero. Each game generated a v46 checkpoint through
its own menu at each scale before measurement.

| Segment | Internal scale | Guest frames per wall second | Metal command time per guest frame | Interpreted VU1 calls |
|---|---:|---:|---:|---:|
| Hydra | 2× | 74.31 | 1.507 ms | 774,098 |
| Hydra | 4× | 72.16 | 4.296 ms | 774,098 |
| Rhodes | 2× | 37.35 | 2.783 ms | 2,298,998 |
| Rhodes | 4× | 35.75 | 7.776 ms | 2,298,998 |

Each trial runs 5,460 Hydra frames or 2,640 Rhodes frames. The two scales
preserve EE cycles, GS counters, final EE/IOP/SPU2 memory, and PCM for
each game. The wall rate includes state load, dumps and runner shutdown.
The Hydra 2× trial uses the process receipt timestamps. Metal time comes
from asynchronously completed commands. Displayed cadence, listening and
4K output for this revision remain open.
[Data and reproduction](../evidence/metal-delivery-offscreen-c1035.json).

### Rhodes with expanded VU1 AOT

C1037 recompiles 206 VU1 entry points observed during the Rhodes replay with
the package's `compile-vu --native-gs`. A control built with
`refresh-runtime --native-gs` preserves the original VU1 coverage and
uses the candidate's SDL and GS/Metal inputs. Each run executes 2,640
frames from the same checkpoint and test card for its scale.

| Internal scale | Offscreen control | Offscreen expanded AOT |
|---|---:|---:|
| 2× | 36.10 guest frames/s | 96.25 guest frames/s |
| 4× | 34.63 guest frames/s | 102.12 guest frames/s |

Interpreted VU1 calls drop from 2,298,998 to zero at each scale. Cycles,
GS counters, final EE/IOP/SPU2 memory and PCM match. The test card stays
intact. The wall rate includes load, dumps and shutdown, with one run per
profile and scale. Default-build validation, windowed cadence, listening
through transitions and 4K output remain open.
[Data and reproduction](../evidence/gow2-rhodes-delivery-vu-c1037.json).

C1038 applies the same entries with the CLI from a fresh extraction of
the `5e4574b` ZIP. The registered runner replays Rhodes at four scales.

| Internal scale | Raster at checkpoint | Guest frames per wall second |
|---|---:|---:|
| 1× | 512×448 | 104.08 |
| 2× | 1024×896 | 100.82 |
| 3× | 1536×1344 | 103.93 |
| 4× | 2048×1792 | 103.02 |

Each offscreen replay executes 2,640 frames with neutral input and zero
interpreted VU1 calls. Cycles, GIF traffic, final RAM and PCM match the
reference at every scale. Full GS counters also match the same-scale
controls at 2× and 4×. Displayed cadence, listening and UHD output remain
open for this runner.
[Measurements from the extracted ZIP](../evidence/macos-rhodes-native-package-c1038.json).

C1069 verifies effective internal scales of 2×, 3× and 4× through the
ordinary CLI in the `677d06f` ARM64 ZIP, using both GoW caches. Each
headless run stops at 1,500 frames. Within each game, cycles, all GS
counters, 36 MiB of memory and PCM match across the three scales, with
zero interpreted VU1 calls. Displayed cadence, 4K output and listening
on CoreAudio have separate acceptance.
[C1069](../evidence/macos-retail-default-scales-c1069.json).

### Hydra replay in the native-default ZIP

C1075 adds 130 VU1 entries with the ordinary `compile-vu` command in
the `677d06f` ARM64 ZIP. In a separate state directory, `refresh-runtime`
rebuilds the control with the original discovery data. Both runners use
the same GS/Metal component, libraries and Metal resources. At each scale,
the pair uses the same checkpoint and 5,460 frames of input.

| Internal scale | Control (guest frames/s) | Updated (guest frames/s) | Process CPU (control → updated) |
|---|---:|---:|---:|
| 2× | 73.56 | 123.90 | 74.39 s → 44.58 s |
| 4× | 72.69 | 131.63 | 75.95 s → 42.63 s |

The 774,098 interpreted VU1 calls fall to zero at both scales. EE cycles,
GS counters, RAM, PCM and the card match. Each condition has one run. The
control runs first at 2× and last at 4×. Wall time includes writing the
dumps. Windowed cadence, 4K output and CoreAudio listening remain open for
these runners. [C1075](../evidence/gow1-hydra-native-default-vu-aot-c1075.json).

### CPU time in The Hydra Attacks replay

Four sequential runs in ABBA order on the M4 at 2× headless replayed the
GoW I slot-4 load. With VU1 AOT expanded from 435 to 514 recordings, mean
process CPU time (user plus system) fell from 18.46 s to 17.75 s, a 3.8%
reduction in this series. The 14,501 interpreted VU1 calls fell to zero.
All four runs completed the same 3,121 frames, EE cycles, GIF qwords and
primitives. The measurement covers a finite route with dummy audio.
Presented FPS and physical audio retain separate acceptance.
[Measurements and equivalence check](../evidence/gow1-vu-poseidon.json).

### CPU time in The Gates of Athens replay

In The Gates of Athens, the post-Hydra AOT candidate records 66,218
interpreted VU1 calls from the menu through the first dock encounter in
headless Metal 2×. The 32 recorded VU1 dispatch keys correspond to 18
distinct micro-memory images. The generator emits all 32 keys and extends
the table from 522 to 554 entries, retaining the previous bindings.
[C418](../evidence/gow1-gates-of-athens-dock.json).

C419 links the table on ARM64 and takes those 66,218 calls to zero. The
paired Metal 2× replays retain the whole state, EE cycles, PCM, card and
43 captures. The Hydra regression retains five captures and the original
segment's state, PCM and cycles. In four ABBA runs without a window, PCM
recording or screen captures, mean CPU time falls from 65.78 s to 64.68 s
(1.68%). [C419](../evidence/gow1-athens-vu-aot.json).

In the ARM64 package, the CLI starts from a direct ISO build and adds 52
recordings with `compile-vu`. The registry grows from 500 to 554 bindings
and includes C419's 32 Athens keys. The 2× replay goes from 68,573 interpreted
calls to zero with matching 43 captures, state, cycles, PCM and card. The CLI
reopens the cache headlessly from 1× through 4×. Presented FPS and physical
audio retain separate acceptance. [C420](../evidence/macos-athens-vu-package.json).

### VU1 in The Road to Athens fight

In C763, `compile-vu` adds the program recorded during the Minotaur fight.
In headless Metal 2×, interpreted calls fall from 76 to zero between saved
frames 8,640 and 9,456. The replays preserve cycles, GS counters, final
state, 48 kHz stereo PCM, the card and 17 captures. Windowed frame
pacing remains in validation. [C763](../evidence/gow1-athens-fight-vu-aot-c763.json).

### VU1 on the Suicide Bluff bridge

The C1150 ARM64 ZIP CLI refreshes the GoW I profile and recompiles
the program recorded on the bridge in C1182. In headless Metal 2×,
interpreted VU1 calls fall from 26 to zero over 454 frames. Both
replays preserve cycles, final state, RAM, card, and five captures.
[C1183](../evidence/gow1-suicide-bluff-metal-vu-aot-c1183.json).

### VU1 at Typhon's entrance and altar

The packaged CLI's `compile-vu` uses 293 recordings from the route in
isolated state. In headless Metal 2×, interpreted VU1 calls fall from
8,249,318 to zero over the 8,944-frame replay. The candidate preserves whole
state, EE cycles, 48 kHz stereo PCM, the card, and 89 captures. This test
counts interpreter calls. Sustained FPS and audio output require separate
sessions. [C210](../evidence/gow2-typhon-vu-aot.json).

The same AOT set loads slot 7 at Typhon's Cavernous Prison. Over 2,700
headless Metal 2× frames, 1,608,578 interpreted calls fall to zero. Whole
state, PCM, EE cycles, the card, and all 36 captures match.
[C217](../evidence/gow2-typhon-slot7-vu-aot.json).

### VU1 through Typhon's bow route and return

`compile-vu --native-gs` preserves the original 387 recordings and adds 23.
With headless Metal 2×, the replay from the ramp to the slot 8 selection
eliminates 7,562 interpreted calls over 9,528 frames. Another replay after
the slot 8 altar eliminates 786 over 420 frames. The 33 shared captures,
whole state, PCM, cycles, and card match within the pairs. The measurement
covers VU1 dispatch and replay fidelity. [C272](../evidence/gow2-typhon-post-bane-vu-aot.json).

### VU1 on the Lahkesis balcony

The packaged `bae1ffe` CLI adds 285 recordings via `compile-vu` on a copy
of the Metal profile. Interpreted calls fall from 2,185,480 to zero over
1,440 combat frames. The v46 state and seven captures match C629. The
48 kHz stereo PCM matches a fresh run of the original runner. Cycles and
the card match in both comparisons. The no-attack control also reaches zero
calls and preserves cycles, GS counters, the card and seven captures.

Across four 480-frame replays in ABBA order, with headless Metal 2× and
capture disabled, mean CPU time drops from 17.33 s to 4.76 s (72.5%).
Presentation cadence and physical audio have separate measurements.
[C631](../evidence/gow2-lahkesis-vu-aot-c631.json).

C632 repeats the fight windowed at Metal 2× with 1920×1440 output and
built-in CoreAudio. Both runners complete 1,440 frames from the same state
and report the same cycles and GS counters. Drawable timestamps show
24.27 → 59.96 presentations/s, with p99 falling from 50.00 to 16.67 ms.
CoreAudio underruns fall from 264 to zero. External focus confirmation,
window transitions and attended listening remain open.
[C632](../evidence/gow2-lahkesis-metal-window-c632.json).

C633 uses the C631 runner in a locally signed test bundle and preserves
its Mach-O sections. With the Metal 2× window, presentation resumes within
13 ms of the system confirming return to focus, entry to or exit from
fullscreen, or window restoration. Metal presents no frames during 1.73 s
of stable minimization.
CoreAudio records zero underruns in all three runs.

The 3840×2160 UHD window presents 59.95 frames/s over 20.93 s with a 16.67 ms
p99. Native fullscreen at 4480×2520 presents 53.86 frames/s in a 2.93 s
sample. Both outputs use 2× internal scale. Attended listening remains open.
[C633](../evidence/gow2-lahkesis-metal-transitions-c633.json).

### Windowed GoW I at the Hydra

C634 creates a v46 checkpoint at The Hydra Attacks through the original
game menu. Measurements resume from that checkpoint at Metal 2× with the
runner built by the `bae1ffe` CLI in C621 and launched in a locally
test-signed app. The focused control measures 51.66 presentations/s
and 67 CoreAudio underruns. The run with six macOS-confirmed transitions
measures 45.06 presentations/s and 114 underruns. Both runs complete the
same 1,440 frames with matching cycles and GS counters. A headless repeat
reproduces all 312,604 interpreted VU1 calls and records 112 missing keys.
[C634](../evidence/gow1-hydra-metal-transitions-c634.json).

C635 recompiles the 112 keys and repeats the scene at Metal 2×. Over 1,440
headless frames, interpreted calls fall to zero and CPU time falls from
28.69 s to 15.33 s in one run per profile. Both runners match on the stop
frame, cycles, GS counters, capture at frame 4,480, produced PCM, and
memory card.

| Windowed measurement | C634 | C635 |
|---|---:|---:|
| Presentations/s with continuous focus | 51.66 | 59.74 |
| CoreAudio underruns with continuous focus | 67 | 0 |
| CoreAudio underruns in the six-transition run | 114 | 0 |
| Presentations/s at 4480×2520 in fullscreen | 42.03 | 55.69 |

The C635 fullscreen sample lasts 3.02 s at 2× internal scale. At each of
the four returns, the first frame appears within 13.35 ms of macOS
confirmation. Attended listening remains open.
[C635](../evidence/gow1-hydra-vu-aot-c635.json).

### Hydra internal scale and output

C636 replays 1,440 frames in seven configurations using the C635 runner.
The 1×, 3×, and 4× checkpoints use the same save and menu script as 2×.
The runs match on the stop frame, cycles, and GIF qword count, with zero
interpreted VU1 calls and zero CoreAudio underruns. At 1× the frontend
counts fewer primitives, as in [C519](../evidence/metal-hydra-scale-checkpoints.json).

| Internal scale | Measured output | Presentations/s | p99 |
|---|---|---:|---:|
| 1× | 1920×1440 window | 59.81 | 16.67 ms |
| 2× | 1920×1440 window | 59.91 | 16.67 ms |
| 3× | 1920×1440 window | 59.61 | 16.67 ms |
| 4× | 1920×1440 window | 59.70 | 16.67 ms |
| 4× | 3840×2160 UHD window | 59.68 | 16.67 ms |
| 2× | 4480×2520 native fullscreen | 56.62 | 33.33 ms |
| 4× | 4480×2520 native fullscreen | 55.72 | 33.33 ms |

The UHD window has 18.83 s measured in focus. For each fullscreen run,
the median of the focused GS samples is 59.9 FPS, including samples
before the mode change. Each fullscreen presentation sample lasts about
20 s. Fullscreen presentation cadence remains under investigation.
Attended listening and sustained acceptance remain open.
[C636](../evidence/gow1-hydra-metal-scale-c636.json).

C637 replays the same scene at Metal 2× on the C635 runner. At native
fullscreen 4480×2520, it alternates command-buffer and scheduled-handler
submission in A, B, B, A order. Each fullscreen sample lasts about 20 s.

| Output and submission route | Presentations/s | Presentation p99 | `nextDrawable` p50 |
|---|---:|---:|---:|
| 1920×1440 window, command buffer | 59.75 | 16.67 ms | 6.99 ms |
| Fullscreen, command buffer | 57.45–57.88 | 33.33 ms | 13.96–14.20 ms |
| Fullscreen, scheduled handler | 57.64–58.02 | 33.33 ms | 14.41–14.49 ms |

The two fullscreen submission routes produce overlapping ranges. The
layer keeps display synchronization and a limit of three drawables.
All focused attempts return a drawable, and CoreAudio records zero
underruns across all five runs. The `nextDrawable` timer runs on the
acquisition thread. The cause of the long presentation intervals remains open.
[C637](../evidence/gow1-hydra-fullscreen-drawable-c637.json).

C638 measures the GS wait on a diagnostic relink. In the stable, focused
intervals of four fullscreen Metal 2× samples, the GS ends 242 attempts without a
drawable after reaching the 8 ms limit. In 213 of those attempts, the
worker's in-flight `nextDrawable` call returns within 4 ms of the logged
timeout.

The two samples with the original `EndPresent` request record 60 and
64 timeouts. The two with an additional `BeginPresent` request record
61 and 57. Presentation p99 is 33.33 ms in all four samples. Including
the windowed control, all five runs match on cycles and GIF qword count,
with zero interpreted VU1 calls and zero CoreAudio underruns.
[C638](../evidence/gow1-hydra-fullscreen-prefetch-c638.json).

C640 compares 8 ms and 13 ms in the synthetic ARM64 drawable handoff fixture.
Both variants pass the held-worker and detach checks, suspend/resume
epoch checks, and resize invalidation checks. A suspended surface also
starts no new request in six checks per variant.

| Scheduled worker delay | First `take()` at 8 ms | First `take()` at 13 ms |
|---|---:|---:|
| 9.25 ms | 10/12 | 12/12 |
| 12.00 ms | 4/12 | 12/12 |
| 16.25 ms | 0/12 | 10/12 |

The second `take()` receives the remaining valid drawables. Wall-clock
measurements record deliveries after the nominal wait with both
settings. The longest measured first `take()` at 13 ms lasts 16.27 ms.
[C640](../evidence/metal-drawable-wait-fixture-c640.json).

C639 uses 8, 13, 13, and 8 ms waits in that order in fullscreen on
the same diagnostic runner, replaying 1,440 Hydra frames at Metal 2×.
All runs use command-buffer submission, display synchronization, and
a limit of three drawables. Presentation intervals are measured during
stable, focused playback.

| Output and wait | Presentations/s | Presentation p99 | Focused timeouts |
|---|---:|---:|---:|
| 4480×2520 fullscreen, 8 ms | 57.87–58.66 | 33.33 ms | 43 and 27 |
| 4480×2520 fullscreen, 13 ms | 59.45–59.70 | 16.67 ms | 10 and 6 |
| 1920×1440 window, 13 ms | 59.91 | 16.67 ms | 1 |

The two 13 ms fullscreen runs still have 11 and 6 intervals above
25 ms. All five runs match in cycles and GIF qword counts, with zero
interpreted VU1 calls and zero CoreAudio underruns.
[C639](../evidence/gow1-hydra-fullscreen-wait-c639.json).

C641 (Hydra) and C642 (Lahkesis) run each wait once at Metal 2×,
using the same executable within each title. All four runs confirm
the expected states of the six focus, fullscreen, and
minimize/restore actions. CoreAudio consumes all 1,153,152 frames produced
per run with zero underruns or concealed audio frames.
Each stable fullscreen segment lasts about 3 s.

| Scene and wait | Windowed presentations/s | Fullscreen presentations/s | Video recovery after focus confirmation |
|---|---:|---:|---:|
| Hydra, 8 ms | 60.00 | 58.04 | 3.51 ms |
| Hydra, 13 ms | 60.00 | 60.00 | 6.59 ms |
| Lahkesis, 8 ms | 59.16 | 60.00 | 11.40 ms |
| Lahkesis, 13 ms | 58.59 | 59.37 | 74.80 ms |

The 13 ms Lahkesis run records an unscripted activation about 810 ms
before the planned focus change. The game is already out of focus
at the scripted action, which confirms activation of the test app.
[C641/C642](../evidence/metal-drawable-wait-transitions-c642.json).

C643 repeats Lahkesis at 13 ms and then at 8 ms with the same
executable. Both runs confirm each change of window state and
keep the game focused during the three required intervals.

| Wait | Windowed presentations/s | Fullscreen presentations/s | Stable fullscreen timeouts | CoreAudio underruns for the session |
|---|---:|---:|---:|---:|
| 13 ms | 59.37 | 60.00 | 0 | 1 |
| 8 ms | 60.00 | 53.04 | 21 | 0 |

Each stable fullscreen segment lasts about 3 s. The 13 ms run
records 1,120 concealed audio frames. The audio counters cover the
whole session. The timing of the queue shortfall remains unknown.
[C643](../evidence/gow2-lahkesis-controlled-focus-c643.json).

C644 records each CoreAudio callback timestamp, the queue level,
and the latest producer write timestamp in RAM. The trace is written
after the device closes. Each complete run records 1,127 callbacks and
zero underruns. The 8 ms run had an unscripted focus loss about
449 ms after fullscreen exit confirmation, which invalidates the
matched comparison with 13 ms. The C643 underrun remains unreproduced.
Production uses 8 ms while the candidate awaits a longer instrumented
replay, attended listening, and package validation.
[C644](../evidence/gow2-lahkesis-audio-timeline-c644.json).

C646 starts four windowed processes at Lahkesis in Metal 2× with
waits of 13, 8, 8 and 13 ms. All four stop at frame 5,811 with equal
cycle counts. The first 13 ms run records one underrun. Both 8 ms
runs and the second 13 ms run record zero. Another app became active
about 5.4 s after window focus was confirmed in the last run.
All four retain observed focus from 0.1 to 2 s after the first callback.

The first 13 ms run records the underrun about 597 ms after its first
callback, during a 73.79 ms call to `post_present`. The callback interval
is 21.34 ms. The queue holds 928 of the 1,024 requested audio frames,
and the producer last wrote 69.93 ms earlier. C645 records the same 96
missing frames at about 597 ms, during a 75.63 ms call to `post_present`.
C645 was windowed and the underrun precedes the first scripted focus
change. These traces locate the two events in time. The operation
behind the prolonged `post_present` call and the time of the aggregate
C643 underrun remain open.
[C645/C646](../evidence/gow2-lahkesis-startup-audio-c646.json).

C648 aligns the audio callbacks with the retained Metal events.
The C645 and C646 underruns coincide with gaps of 70.21 and
69.28 ms between successful drawable acquisitions, respectively.
The gap between displayed frames is 66.67 ms in both cases.
During each `post_present` call, the trace records one successful
acquisition and zero handoff timeouts. The probe timestamps the
successful return of `nextDrawable`. Measuring acquisition duration
also requires its start time.
[C648](../evidence/gow2-lahkesis-drawable-gap-c648.json).

### Sustained Hydra presentation at 4×

The same runner with compiled VU1 replays 5,460 frames from the altar to
combat on Apple M4. Both runs use a 2048×1792 internal raster and measure
drawable presentation times with the game in focus after initial warmup.

| Mode and drawable resolution | Time in focus | Presentations/s | p99 | Intervals above 25 ms |
|---|---:|---:|---:|---:|
| UHD window, 3840×2160 | 86.28 s | 59.74 | 16.67 ms | 16 |
| Native fullscreen, 4480×2520 | 86.43 s | 56.91 | 33.33 ms | 260 |

The GS reports a median of 59.9 FPS in both sessions. Built-in audio
records zero underruns in 4,271 callbacks per session. The fullscreen
measurement confirms longer intervals between displayed frames on this
route. Both setups record a running Windows VM.
[UHD window C736](../evidence/gow1-hydra-expanded-display-c736.json) ·
[Fullscreen C738](../evidence/gow1-hydra-native-fullscreen-c738.json).

C742 compares two drawable wait limits in the same diagnostic executable
in native fullscreen. At 8 ms it records 56.03 presentations/s over 86.47
continuous seconds in focus and 346 timeouts during the run. At 13 ms it
records 58.76 presentations/s over 67.52 continuous seconds and 85
timeouts. Both replays finish with the same frames and cycles and zero
underruns in 4,271 CoreAudio callbacks. Each limit ran once, in order from
8 ms to 13 ms. The check before each run reported the Windows VM as
inactive. Host load varied between the runs. Acceptance requires repeating
the tests in alternating order in both titles and listening during package
transitions.
[C742](../evidence/gow1-hydra-fullscreen-wait-c742.json).

## GPU raster

The GoW II Palace profile at 2× on Apple M4 places about 96% of summed GPU
time in rasterization. C28 uses 64-thread groups with the same primitive bins;
raster time went from 19.594 to 18.050 ms per frame in the instrumented
interval, a reduction of about 7.9%.

This is one 12-frame pass per version. The profiler separates dispatches into
passes and waits for timestamp readback; presentation and audio are outside
this measurement. FPS with a window and audio remains a separate criterion.
The focused 2× baseline showed 49.8 FPS; a comparable focused candidate run
is still missing.

The [C28 record](../evidence/gpu-raster-scheduling.json) includes stage timings,
negative controls and VRAM/subpixel/replay equivalence. Group tuning follows
the principle of measuring kernel resource limits described by
[Apple](https://developer.apple.com/videos/play/tech-talks/10580/).
Register occupancy and gains on other devices remain unmeasured.

C29 precomputes format descriptors. Four ABBA replays with 12-frame
intervals measured 18.002 ms of raster time in the C28 baseline and
15.987 ms in the candidate (means per version), an 11.2% reduction.
Padding alone had little effect; compact descriptors were slower than
full descriptors. Each setup grows from 100 to 160 bytes. These are
separate-pass profiler timings; final-path FPS/audio and gains on other
devices remain independent criteria.
[C29 evidence](../evidence/gpu-format-descriptors.json).

## C34 upscaled filtering cost

GoW II bathhouse checkpoint, Apple M4/Metal, 2×: four sequential
1,800-frame sessions, real audio, no capture, snapshot or GPU profiler.

| Session | Median focused interval rate | Audio underruns | Measurement boundary |
|---|---|---|---|
| C33 A1 | 59.8 FPS | 6 | 27 intervals after warmup; supervisor did not collect exit code |
| C34 B1 | 47.9 FPS | 108 | 29 intervals; stop and conditions verified |
| C34 B2 | 47.8 FPS | 96 | 26 intervals; stop and conditions verified |
| C33 A2 | 59.8 FPS | 5 | 16 intervals, below the planned minimum of 20; exit code not collected |

All recorded a frame-limit stop and PID disappearance. The complete ABBA
sequence failed its protocol: A1/A2 have a supervision limitation, and A2
also lacks sufficient focus. Values are GS processed-frame counters per
second, not independent flips or unique-frame measurements. The user heard
audio failures in both C34 sessions and improvement on returning to the
control. C34 did not meet the 2× 60 FPS target in this segment.

A separate 12-frame diagnostic per version measured raster at 15.992 ms
for C33 and 20.079 ms for C34; snapshots rose from 0.405 to 0.767 ms.
Command counts match. Separate-pass timestamps locate cost without
replacing interactive measurements or establishing complete causality.
[C34 evidence](../evidence/gpu-source-provenance.json).

The next step is the [graphics backend assessment](architecture.md#hardware-graphics-backend--under-assessment),
before further compute micro-optimizations. Results establish neither an
algorithmic ceiling nor a hardware limitation.

## Reused GS over wgpu

The initial 2× comparison uses GoW II/Rhodes Bathhouse on the same Apple M4,
AOT/runtime and SDL/audio host, at 1024×896 internally and 1920×1440 FIFO
output. The intervals below last about one second, between frames 1,500–2,600,
with confirmed focus. FPS measures completed host-queue cadence; GPU time
was not measured. CPU uses 100% per core.

| Path | Intervals | Weighted FPS | Mean CPU | PCM shortages in segment |
|---|---:|---:|---:|---:|
| Native GS/Metal | 19 | 59.77 | 77% | 0 |
| GS/wgpu before upload caches | 10 | 57.55 | 190% | 4 |
| GS/wgpu with batched uploads, caches and combined submission | 19 | 59.60 | 179% | 1 |

These collections precede render-pass reuse. They are indicative and use
separate processes: windowed GS streams are not identical and do not
constitute a statistical benchmark. The user accepted the Metal segment
and did not watch the wgpu version in the table. The complete sessions had
two shortages on Metal and four on that wgpu version.

With persistent passes, the 2,700-frame collection completed with zero audio
underruns, zero concealed samples and no surface errors. It used 91,653 passes
for 218,871 draws. The window remained unfocused; this collection does not
certify interactive fluency or replace the user's listening check. Per-draw
timing probes were disabled, so the gain cannot be attributed solely to pass
reuse. **2× acceptance remains pending; 4× awaits that closure.**

The device reduces destination-buffer creation and staging calls: in the
headless replay, 1,074,562 uploads use two buffers and 5,201 write calls.
Copies and internal driver allocations still exist. Batched staging occurs
at submission; isolated phase timings do not represent the total cost.
FIX remains dynamic, and VS/PS modules are reused across pipelines. Normal
draw and presentation work share one submission. HW passes remain open while
color and depth attachments match; copies, clears and utility commands end
the pass before continuing. This reduces native encoder creation while
preserving barriers.

The candidate's three 2× frames retained their pixels after these changes.
Comparison with Metal retains small differences and known strict-control
failures. Warming a finite selector set moves observed compilation out of
play; it does not cover future scenes or provide a persistent GPU-binary
cache. [Method, hashes and limits](../evidence/gs-wgpu-host.json).

## Resolution

Internal scale multiplies the GS raster; window size and HiDPI concern
presentation. Record actual pixels: a 4K window does not establish internal
4K. The measured GoW I/II segments produce 512×448 scanout at 1×; other
modes/scenes may change that size. For this scanout, arithmetic dimensions are:

| Scale | Raster |
|---|---|
| 1× | 512×448 |
| 2× | 1024×896 |
| 3× | 1536×1344 |
| 4× | 2048×1792 |
| 6× | 3072×2688 |
| 8× | 4096×3584 |

4K UHD describes 3840×2160 output; multipliers are not fixed resolutions.
Preserve the game's original aspect ratio and record raster, viewport and
monitor mode separately. Larger framebuffers cannot invent detail absent
from the original textures.

Use `run <game> --scale N` to override the manifest's
`graphics.resolution_scale` (default 1). The runner reports requested/effective
after creating its device and pipelines. The launcher requires matching
confirmation for upscaled runs; switching N recreates neither cards nor AOT.
wgpu/Metal pipeline initialization still belongs to each process's startup.

Scales above 1× are experimental: both games produced 4096×3584 captures
after a real load at 8×. C34 fixes eligible rendered-source bilinear;
the POINT/STQ control at 3× and effect comparisons remain open. Dimensions
and integration do not certify complete fidelity or sustained FPS.
[C34 and limits](../evidence/gpu-source-provenance.json).

Memory grows approximately with N². Per-resource API limits do not guarantee
total available memory, sustained FPS or audio synchronization. The developer
test `native_smoke.py --gpu --max-scale 8` expands synthetic coverage on the
chosen device; the standard check retains its normal scope.
[C26 evidence and limits](../evidence/internal-resolution.json).

[Rendering](rendering.md) · [Audio/cadence](audio-timing.md) ·
[M5–M7 plan](master-plan.md).
