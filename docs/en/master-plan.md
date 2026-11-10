# Master-plan checklist

[Português (Brasil)](../master-plan.md) · **English**

Status checked on **November 10, 2026**, against the original M0–M7 milestones.
Completion applies to the stated scope. Synthetic tests, initial gameplay
and a complete campaign remain different evidence levels.

| Milestone | Status | Delivered | Still required |
|---|---|---|---|
| M0 — Research and audit | Initial audit complete | References, revisions/licenses, REUSE/ADAPT matrix and minimal architecture | Revisit components for concrete needs; not an exhaustive audit of all upstream code |
| M1 — Native runtime | Complete on macOS ARM64 | Existing runner built, native M4/Metal execution and original ISO-independent tests | Other platforms belong to M7; not complete PS2 semantic certification |
| M2 — Rust launcher | Initial CLI scope complete | Pinned SDK, inspect/build/run/verify, manifests, logs, save paths, runtime refresh and incremental VU | GUI and end-user packaging are outside this CLI milestone |
| M3 — God of War II | Functional round consolidated; acceptance partial | Two encounters, two save points, puzzle/lift/cinematic up to Eastern Ramparts, clean listening and Bathhouse interoperability | Remaining scenes and save points, replacement controller, long sessions, timing and campaign |
| M4 — God of War I | Complete for initial functional integration | Shared PS2 Web base; ARM64 build, menu, cinematic and ship gameplay; 500 VU entries, 9,001-frame control and validated VSync; [M4](gow1-m4.md) | Original integration scope delivered; complete GoW I acceptance remains in the matrix and M5/M6 |
| M5 — Differential testing | Partial | Independent AA1, sampler and scanout; matched 1× tutorial and qualitative 361-frame input replay | EE/FPU/memory states, physics, collisions, AI, animation, timing and moving scenes |
| M6 — Optimization and enhancements | Partial | VU AOT coverage, CPU/cadence investigation, GS/UI separation, general 1× fixes and synthetic 2×/3× checks | Unique-image FPS, real GPU profiling, sustained performance, in-game 2×/3× and 4K; complete widescreen/VSync/HiDPI validation |
| M7 — Distribution | Pending | macOS development build and private Git/CI infrastructure | Packages, signing/notarization, end-user validation and Linux x86_64/Windows x86_64 runtimes |

## The eleven GoW II criteria

- [x] Build completed for the local SCUS_974.81 edition.
- [x] ARM64 executable generated and checked.
- [x] Native process initialized with SDL2/wgpu/Metal.
- [x] Menus and the beginning of the introduction executed.
- [x] Initial gameplay observed; this is not a complete campaign.
- [ ] Correct graphics across all scenes. AA1, PCRTC and sampler tests exist;
  the matched tutorial improved, but residual/temporal differences remain.
- [ ] Audio throughout the game. Cinematics/screen listening was confirmed
  clean in a session without PCM shortage; prolonged listening/sync remain pending.
- [ ] Complete physical input with the replacement controller. Keyboard,
  SDL polling and scripted composition have SIO2 regressions.
- [x] Two real save points: fresh processes without runtime snapshots loaded
  Rhodes Bathhouse and Rhodes Palace through the menu.
  Overwriting and two slots passed on isolated copies, including bidirectional
  interoperability with the existing PCSX2; later points and additional slots
  remain. [Evidence and scope](gow2-m3.md).
- [ ] Preserved timing demonstrated by an independent comparison.
- [ ] Complete campaign validated.

## Delivered engineering foundation

- [x] Reuse existing SDK, recompilers and runtimes; retain game logic.
- [x] Read-only ISO/ELF inputs; commercial artifacts ignored under `.work/`.
- [x] Pinned dependencies and exact-preimage/result source adaptations.
- [x] Rebuild/refresh reuse existing AOT code and preserve saves; invalidated objects may recompile, as recorded for each update.
- [x] PT/EN documentation, sanitized evidence, focused commits and private CI.
- [x] GoW II runs independently of PCSX2/Wine; PCSX2 is a reference only.

C17 is implemented, tested and deployed locally: twenty scripted-input
checks pass, following thirteen baseline mismatches. This host fix does not
establish physical input or game save-point persistence.

## Next completion order

On November 10 the user requested M3 consolidation and advancement to GoW I.
GoW II acceptance criteria remain open; no waivers were added.

1. Extend GoW I acceptance: actual saves, prolonged listening, physical input and independent comparison on the already integrated shared base.
2. Resume GoW II progression from preserved saves and repeat persistence at later points.
3. Validate the replacement controller and prolonged audio/sync sessions.
4. Broaden GoW II scene coverage and independent behavioral/timing comparison.
5. Consolidate 2×/3× and advance to 4K with real measurements.
6. Prepare distribution and validate every advertised platform.

M5/M6 started early where needed to fix M3; partial results do not close the
remaining milestones. No global completion percentage is assigned: campaign,
each game and distribution have different scopes.

Status sources: [compatibility](compatibility.md), [progress](progress.md),
[input](input.md), [cards](memory-cards.md),
[texture precision](gs-texture-filter.md) and [runtime notes](RUNTIME_NOTES.md).

## M4 closure and next milestones

Original M4 requires integration, runtime reuse and gameplay. The owner's
later explicit shared-PS2-Web decision replaces the initial KIexster choice.
Build/ARM64, menu, cinematic, gameplay, tests, logs and reproducible steps
are delivered, closing M4 on November 10 for initial functional integration.
This does not mark all eleven acceptance criteria complete or certify a campaign.

- **M5:** independent state/behavior comparisons; broaden scenes, timing,
  physics, animation and fidelity; actual GoW I saves, replacement-controller
  checks and prolonged audio/sync for both games.
- **M6:** measure CPU/GPU/VU and frame time; optimize the existing base,
  validate 2×/3× and advance to 4K while preserving game clocks. SPU2 reverb
  and other fidelity gaps remain identified; no untested DSP is imported.
- **M7:** macOS ARM64 package, signing/notarization and user experience,
  followed by separately built/tested Linux x86_64 and Windows x86_64 targets.

Remaining M3/GoW II acceptance stays recorded without a waiver.
[Compatibility](compatibility.md) · [Development and organization](development.md).
