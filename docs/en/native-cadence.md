# Native cadence and audio

[Português (Brasil)](../native-cadence.md) · [Documentation](README.md)

November 5, 2026. The existing GS/Metal consumer now runs separately from SDL
UI on macOS, and transient acquisition failures preserve the surface. This
targets window-event stalls without changing mixer gain, sample rate or game clock.

Profiling found `CAMetalLayer.nextDrawable` waits on the same main thread
processing AppKit/SDL events. Present mode was already **Immediate**. The pinned
[wgpu-native header](https://github.com/gfx-rs/wgpu-native/blob/v29.0.1.1/ffi/wgpu.h)
states that Occluded leaves the surface valid. The runtime reconfigured on
every failure, including Timeout/Occluded. The
[Surface API](https://docs.rs/wgpu/29.0.1/wgpu/struct.Surface.html) describes
configuration synchronization. Apple's
[Metal render-loop reference](https://github.com/apple/game-porting-toolkit/blob/main/game-porting-skills/skills/presenting-metal-drawables/references/render-loop-detail.md)
supports separating graphics work from UI processing.

## Implementation and comparisons

Pending GPU work is submitted before skipping transient presentation.
Other recovery paths remain as before. SDL/AppKit stays on main; one worker
consumes the existing GS FIFO on the Metal path. Resize coalesces complete
dimension pairs; progress uses atomics. Stats travel through the same FIFO
and wait for completion, avoiding concurrent emulator access to GS state.
The appended message preserves existing IDs. Scoped pools use public ObjC
runtime APIs; the consumer is joined before audio/SDL teardown. SDL fallback
and single-thread capture remain available. No new renderer or game patch.

Tests load the same GoW II SCUS_974.81 first-arena checkpoint on M4, scale 1×,
run 900 frames, minimize at the third title sample and restore at the sixth.
Private cards; no capture, profiler or pool diagnostics in clean comparisons.

| Surface recovery only | Configurations | PCM shortages | State → frame limit |
|---|---:|---:|---:|
| Previous | 478 | 13 | 16.865 s |
| Preserve transient surface | 1 | 2 | 15.830 s |

Next, the **same private executable**, stats fence and pools select UI or worker
rendering. Order A→B, then B→A:

| Path | Minimum GS counter/s | Median | PCM shortages | State → limit |
|---|---:|---:|---:|---:|
| UI A | 29.8 | 59.9 | 2 | 15.847 s |
| Worker A | 59.0 | 59.9 | 0 | 14.961 s |
| Worker B | 58.9 | 59.95 | 0 | 14.962 s |
| UI B | 30.0 | 60.0 | 2 | 15.866 s |

Both worker runs consumed all 720,000 stereo frames without drop/concealment.
All stopped by frame limit, without missing code. Private selection/window
hooks are excluded from the normal runner. SDL Minimize/Restore calls
themselves took less than 1 ms; this implicates event processing rather than
assigning the whole pause to those calls. Two pairs are not a campaign benchmark.

The final normal runner also completed 900 combat frames in 14.974 s and
1,800 cinematic frames in 29.985 s, with zero shortages and median GS 59.9/s.
The 512×448 tutorial frame stayed byte-identical. A private host probe resized
twice, injected SDL_QUIT, drained PCM and stopped on `window closed`.
157 game source/object pairs retained size/mtime. See
[evidence](../evidence/native-cadence.json) and [runtime notes](RUNTIME_NOTES.md).

## Regression evidence and limits

Fifteen Metal surface cases mock only driver acquisition/configuration and
check pending color/Z work; the old code fails, the fix passes. The stats test
returns early on the base and passes with ordered processing. Handoff tests
200,000 concurrent publications/resize updates, including ThreadSanitizer.
Synthetic ObjC objects are destroyed before worker exit with a scoped pool,
versus zero destruction in the unpooled control.

A separate diagnostic recorded no missing pools in the host's main, emulation
or rendering threads, but 2,533 warnings in eleven other process threads.
Their full cause remains unresolved; the loaded diagnostic run is not a benchmark.

The title counts consumed GS present commands, including occluded frames,
not unique game/movie images. GPU percentage is extrapolated, not hardware
utilization. Zero PCM shortages does not certify listening, sync or driver
output after SDL. Full campaign, save points, physical input, differential
replay and internal 4K remain pending. Quality is assessed by measured capability,
not by boot or a favorable FPS title. Local drafts C10/C11 are unpublished.
