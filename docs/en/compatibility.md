# Observed compatibility

[Português (Brasil)](../compatibility.md) · [Documentation](README.md)

Sessions: November 4–10, 2026; macOS 27 ARM64, Apple M4, Clang 21,
Rust 1.99.1. Build, boot, menu, gameplay and campaign are distinct states.
Status checked November 10; chronological record, with
[M3 progression and saves](gow2-m3.md).
[Master-plan checklist](master-plan.md).

| Criterion | Original synthetic fixture | God of War II | God of War I |
|---|---|---|---|
| Build completed | Tested | SCUS_974.81 compiled | SCUS_973.99 compiled on the shared PS2 Web Recomp base |
| Native ARM64 executable | Header checked | Mach-O checked | Game Mach-O ARM64 checked |
| Process initialized | Ran and exited | SDL2/wgpu/Metal on Apple M4 | 9,001 Metal frames, stopped at the limit |
| Functional menu | Not applicable | Menu and introduction reached | New Game selected and opening cinematic executed |
| Functional gameplay | Not applicable | Two encounters completed; Bathhouse/Palace saves; puzzle, lift and cinematic up to Eastern Ramparts beam entry | Initial ship gameplay with Kratos, enemies and HUD |
| Correct graphics | AA1, PCRTC composition and 4,096 RGBA values per CPU/Metal sampler | Native tutorial compared after composition; residual differences and full replay pending | Unverified |
| Functional audio | Sanitized mixer, concurrent ring, SDL dummy | 48 kHz stereo; ten Bathhouse minutes without PCM shortage; user confirmed clean cinematics/screen in a separate session consuming all 9,414,912 PCM frames without shortage; full coverage and sync pending | Unverified |
| Functional input | 18 keyboard/gamepad and 20 scripted SIO2 checks | Attacks/responses observed; C14/C17 deployed; replacement controller pending | Unverified |
| Functional saves | Eight SIO2/filesystem persistence, reopening, failure and shutdown cases | Real cycles at Bathhouse and Rhodes Palace passed; Bathhouse overwrite and interoperability with existing PCSX2 passed; later points pending | Unverified |
| Preserved timing | No intentional clock change; independent reference pending | Unverified | Unverified |
| Complete campaign | Not applicable | Unverified | Unverified |

GoW I now uses PS2 Web Recomp → wgpu → Metal at the owner's request.
Build/architecture and initial gameplay do not certify complete gameplay or campaign.
The EGL/GLSL probe belongs to the other reference and was retired from the
integration path. [M4 and historical evidence](gow1-m4.md).

The synthetic EE fixture checks delay slots, branch-likely annulment, 64-bit
stores, FPU addition, 128-bit LQ/SQ and nonreturning Exit. Upstream VU tests
compare native/Wasm results. This does not certify all R5900 instructions,
exceptions, alignment, NaNs, denormals or VU hardware behavior.

## Performance and VU coverage

The user first observed 15 FPS with frame capture, which disables upstream
workers, then 20 FPS without capture. Profiling found interpreted VU work.
424 missing programs were captured and coverage reached 590 AOT entries.
The user then reported 60 FPS and apparently good audio. One 1,800-frame run
changed from 89.34 s to 32.49 s including startup; the former also sampled CPU.
These are separate runs with different overhead, not a statistical benchmark.

At least 152,100 sampled calls in a 300-frame AOT/interpreter comparison
reported no difference. The reference shares the runtime and may share bugs;
it is not a PS2/PCSX2 hardware comparison. No game clocks or combat logic changed.

## Graphics, audio and lifecycle

Tutorial text and symbols are distinct: glyphs are textures; the faint Square
outline exposed missing AA1 geometry. General AA1 replaced the narrow prototype.
Reference fixtures cover 1,600 geometries and 53,869 edge fragments; 28,800 CPU
and Metal draws were validated in the broader matrix. Flat RGB/alpha/depth are
exact; Gouraud RGB permits one level. Native samples at 2×/3× were checked,
which does not certify every fractional sample or GS feature.

The SPU2 master multiplication overflow was reproduced and fixed with int64
intermediates. Stable PCM is unchanged by SDL transport; short ramps apply at
transitions. Neither fix alone proved the cause of the reported cinematic pops.

Cadence-validation runner:
`08a9bc7bbe3a96bcc39ad92acda134df8c37cea956fe74f1b0c5d4f37fd4cd7a`.
GS/Metal runs separately from UI on macOS; Timeout/Occluded preserves the
surface. Two short minimize/restore comparisons recorded two PCM shortages
per UI-path run and zero per worker run. Final normal combat (900 frames) and
movie (1,800 frames) also recorded zero, with a 59.9/s median GS counter.
The counter includes consumed present commands while occluded and does not
measure unique images. GPU percentage is an extrapolated runtime estimate.

The 512×448 tutorial frame remained byte-identical. A private SDL probe
resized twice and stopped normally on `window closed`; the physical close
button was not clicked. Runtime refresh preserved size/mtime of 157 game
sources and 157 objects. No real persistent card existed for content comparison.

Storage update C12 changes the current runner to
`0043705b1faacbfa422b9f45fe78e545cb7b3256d93d8a7ea7a9a1f12a785ba4`.
Eight storage cases passed; a fresh 1,800-frame combat clip consumed all
1,440,000 stereo frames without a PCM shortage. Save-point validation
remains pending; [storage evidence and limits](memory-cards.md).

Experimental C13 runner, withdrawn from use after owner evaluation:
`1c7d632f388c29f4d5305f741e8f34295cf67f328009d2a6b6b99892b32223a1`.
Smooth HiDPI presentation preserves the 1× raster. Seven hardware-sampler
cases and four-field PCSX2 SW replay completed; full GS fidelity remains
unverified. User listening confirmed the earlier two short combat clips
clean and current free-session sound apparently okay.
[Method and limits](font-presentation.md).

The executable in use was restored to C12 above. On November 6, C13 was
withdrawn from source and staging was changed to restore the pinned original
blit over older policies too. Regression and full synthetic Metal suite passed.
The GoW II refresh encountered a missing local Ninja and restored the previous
executable; receipt, 157 EE/VU source/object pairs and saves were preserved.
Runner deployment awaits retry; [evidence](../evidence/presentation-withdrawal.json).

Physical controller diagnosis remains partial. Independent IOKit capture
received 11,699 Bluetooth reports and, in a later test, 37,969 USB reports
of 64 bytes. Reference inputs responded; all four face-button bits stayed
zero in both transports during those initial tests. USB data enumeration was
confirmed. The owner later reported all four face buttons working after
instructions for individual bridges from 9 (GND) to 11/12/13/14. The panel
confirmed all four in SDL and SIO2. This validates those inputs under bridge
and points to film, mating contacts, common return or seating, without
identifying a faulty part. Full normal physical input, another host and any
repair remain unverified. Metadata:
`../evidence/controller-input-diagnostic.json`.

Full text/effect fidelity, long audio listening and sync, physical input,
later save points, campaign and internal 4K remain pending. Default is 1×;
the backend currently limits scale to 3×. GoW I now runs through the shared
base; its compatibility is recorded separately under [M4](gow1-m4.md).

Serial recognition is not certification: commercial revisions remain
`fingerprinted-unverified`. Evidence is shared under `../evidence/`, especially
[native cadence](../evidence/native-cadence.json),
[AA1/audio](../evidence/aa1-audio-validation.json) and
[VU check](../evidence/gow2-vu-check.json).

## PCRTC update C15 — November 6

The refresh retry passed, and `verify gow2` confirmed runner
`59414ee8ddfb2e2e1f177db974b0028811d7d3540906dd211caf686c58cb1c60`.
It deploys C14 and two-circuit PCRTC composition C15, with the original blit.
All 157 EE/VU source/object pairs retained size/mtime; saves stayed empty.
The same 512×448 tutorial was recaptured with the game's requested merge.
31 CPU and 547 CPU/Metal cases at each of 1×/2×/3× passed. One no-capture
combat pair retained the same median presentation counter and zero PCM
shortages with dummy audio. Final scene reference, physical listening/sync,
save points and campaign remain pending. [Method](gs-pcrtc.md).

## Texture precision C16 — November 7

Current runner: `bf746e208d1331522c3b0c805e13f9cd8b404593b9302ae1d860ed0cf1ddbf32`.
Refresh and `verify gow2` passed; all 157 EE/VU pairs and saves were preserved.
Four-bit weights and per-axis truncation correct existing CPU/GS/AA1 samplers.
The already-installed PCSX2 v2.8.2 supplied 4,096 original UV/STQ RGBA values
in a separate process, exact in points and AA1 interiors. Metal was checked
at 1×/2×/3×; the game test remains 1×.

Matched post-merge tutorial font error dropped from 1.536 to 0.119 per channel.
Canonical recapture equals the candidate; 24 of 19,344 font-region pixels
still differ by more than two levels. Automatic and Off matched on this held
frame. Motion, FFMD=1, complete GS fidelity, prolonged listening, game saving
and campaign remain pending. [Method and limits](gs-texture-filter.md).

## Input composition C17 — status November 8

Current runner: `faebdb848f01e9dcc970c321ea32f65c05c195285157f5996474ab4aa8234be0`.
Scripts compose left-stick directions with explicit axes and yield to live
input after the final event. Twenty parser/application/SIO2 checks pass;
thirteen baseline checks differed. Normal/native checks, full Metal
integration, refresh and game verification passed on November 7.
All 157 EE/VU pairs and saves were preserved.

Colossus navigation resumed with a private card, still without a game save.
The actual save-point cycle and replacement physical controller remain
pending; C17 does not certify them. [Method](input.md).

## C18 presentation — November 10, 2026

The user confirmed the horizontal line disappeared in GoW I's opening.
A 1,200-frame control consumed all PCM without starvation; prolonged
listening, AV sync and complete GoW I audio remain pending. Eight internal
images and final cycles matched before/after. This validates this specific
presentation defect, not all rendering. M4 closes initial functional
integration only. [C18 and limits](gs-vsync.md).
