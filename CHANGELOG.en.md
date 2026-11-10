# Changelog

[Português (Brasil)](CHANGELOG.md) · **English**

## Unreleased

- M4 completed for its original functional integration scope: ARM64 GoW I, menu, cinematic and initial gameplay on the shared base. Full per-game acceptance stays in the matrix; the master plan defines M5–M7.
- C18 synchronizes presentation in the existing runtime using advertised Mailbox or FIFO. Fixes confirmed tearing during Kratos's fall; six selection cases, fifteen acquisition cases and image/cycle controls passed. The user confirmed the line disappeared.
- Maintenance archives retired branches in a verified bundle, closes a superseded PR and uses recoverable cleanup. A PT/EN development guide documents code responsibilities, caches, review and the Git lifecycle.

- GoW I now uses the same PS2 Web Recomp → wgpu → Metal base as GoW II. Experimental manifest, ARM64 build, menu, cinematic and initial Metal gameplay; separate recompiled code and saves. PS2Recomp/KIexster probe removed from the CLI/build pins; historical evidence retained.
- GoW II progressed through the Palace puzzle, lift and cinematic to the Eastern Ramparts beam entrance. A 35,421-frame continuous control reproduced assisted-route cycles and image with an unchanged card; the installed PCSX2 processed a long replay without numerical timing equivalence.
- CI fetches the same SDK-pinned Gitleaks 8.30.1 through the official API, checking version/SHA-256 after repeated release-link HTTP 504 failures; the full secret scan remains mandatory.

- Scripted input composes left-stick directions with explicit axes and yields after the final events. Twenty parser/input/SIO2 checks; thirteen baseline mismatches reproduced.
- GS sampler uses four-bit weights and per-axis truncation on CPU/Metal. Independent 4,096-sample RGBA UV/STQ reference and matched post-merge 1× tutorial comparison preserve original atlas/game logic.
- General two-circuit PCRTC composition on CPU/Metal: PMODE, formats, offsets, magnification and captured BGCOLOR. 31 CPU cases and 547 CPU/Metal cases at each of 1×/2×/3×; runtime refresh and 1× tutorial recapture completed, preserving 157 EE/VU source/object pairs.
- Connected port-1 gamepad owns gameplay input; disconnecting restores keyboard input. Eighteen SIO2 cases, with base priority failure reproduced; full replacement-controller validation remains pending.
- C13 smooth-presentation experiment withdrawn at the owner's request. Staging restores the pinned original blit in older builds too; regression and full synthetic Metal suite passed.
- Whole-file memory-card commit, failure retry, truncated-input refusal and forced shutdown commit; eight real SIO2/filesystem cases, six reproduced base regressions. The first GoW II save/fresh-menu-load cycle, overwrite and two slots with native↔PCSX2 interoperability passed on November 9. Later points/additional slots remain pending.
- Official name PS2 Reloaded; package and CLI `ps2-reloaded`.
- Native Rust CLI over pinned REA SDK: inspect/build/run/verify/doctor,
  incremental compile-vu and runtime-only refresh.
- Experimental GoW I/II manifests share one base, with compatibility recorded per title.
- Reused native PS2 Web pipeline, private staging, receipts, logs, locks and saves.
- Bash 3.2, CMake shader quoting and Exit-unwind adaptations with synthetic regressions.
- Fresh signed development copies of tools/runners, preserving previous artifacts.
- GoW II menus/introduction/short combat on M4; user reported 20→60 FPS after
  VU coverage expansion. 590 native VU entries; sampled interpreter checks recorded.
- General GS AA1 for textured/Gouraud/fog lines/triangles; independent synthetic
  geometry and CPU/Metal validation, with full GS fidelity still pending.
- Matching address-based GS queue wait/wake on macOS; keyboard right stick and
  L3/R3, with sixteen real-SIO2 protocol cases.
- Wide SPU2 mix/master intermediates after reproducing signed overflow.
- Bounded SPSC/SDL callback audio, 64 ms prefill, short transient ramps,
  backpressure, bounded drain, exact steady PCM and concurrency tests.
- Surface Timeout/Occluded preserves a valid surface; fifteen real-GPU regression cases.
- macOS GS/Metal consumer separated from SDL UI; atomic resize/progress,
  ordered stats and scoped temporary objects. Short minimize/restore pairs
  improved PCM continuity; full listening/campaign remain pending.
- Audited 28 references and recorded revisions/licenses; current SDK pin retained.
- Initial focused Git history, source-only publication, PT/EN documentation,
  contribution templates and automated repository/Rust/CLI checks.
