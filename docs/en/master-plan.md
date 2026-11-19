# Master plan

[Português (Brasil)](../master-plan.md) · **English**

| Milestone | Status | Scope |
|---|---|---|
| M0 — Research/architecture | Complete for initial phase | Base/SDK selection, provenance and minimal contracts |
| M1 — Native runtime | Complete on macOS ARM64 | Existing native tools/runner integrated |
| M2 — Rust launcher | Complete for CLI scope | Inspect/build/run/verify, manifests, supervision, integrity, incremental VU and refresh |
| M3 — GoW II | Functional integration delivered; partial acceptance | Gameplay/two save points; complete progression open |
| M4 — GoW I | Complete for initial functional integration | Shared PS2 Web base, ARM64 build, menu/cinematic and ship gameplay |
| M5 — Differential validation | Partial | EE/FPU oracles with external data and GS/input/save components; game states, behavior and timing to expand |
| M6 — Optimization/quality | Partial | VU AOT, general fixes, measured release launcher and opt-in 1–8× scaling; sustained profiling and enhanced fidelity open |
| M7 — Distribution | Partial preparation | macOS CLI candidate; signing/notarization and separate Linux/Windows validation open |

Original M4 requires integration, runtime reuse and gameplay. The owner
selected shared PS2 Web for both titles. Functional integration closure
preserves full acceptance in the [per-game matrix](compatibility.md).

## Next sequence

The goal is to complete M5, M6 and M7 with reproducible evidence and separate
per-game/platform gates. Missing external prerequisites leave the corresponding
gate open; build, gameplay, campaign and distribution are different states.

The graphics priority is reused GS/Metal on macOS ARM64, retaining EE/VU AOT
and the SDL/audio host. Rust selects Metal/macOS, Vulkan/Linux and Direct3D 12/
Windows; only the macOS ARM64 builder is implemented. Ordinary runners stay
preserved until the replacement is accepted. GS/wgpu remains experimental,
with its retirement condition recorded in the
[architecture](architecture.md#hardware-graphics-backend--under-assessment).

### M5 — Differential validation

- [x] DMA branch condition: six published observations and eight BC0 delay/annul
  contracts, plus 196,914 own MMIO/state checks. No whole-DMA timing acceptance.
  [C60](../evidence/dma-condition.json).
- [x] Finite EE/FPU, VIF and VU sets with external expectations and separate
  controls: [method, sources and limits](differential-testing.md).
- [x] Partial UNPACK NUM readback against the original core: 80 cases,
  48→0 differences and own partial-payload restoration controls.
  [C49](../evidence/vif-partial-num.json).
- [x] Same-PC GPR/FPR/RAM capture qualified with an own program: two points,
  every lane and a negative control. Initial GoW I TIMER0 observations retain
  different states/intervals; global acceptance remains open.
  [Method and limits](../evidence/ee-pc-alignment.json).
- [x] VIF V4_32 continuation: 80 streams/160 register, ROW and VU-memory
  observations against both original EE modes. Aborted resets retain a separate
  diagnostic; physical visibility/timing open. [Scope](../evidence/vif-stream.json).
- [x] Steady cadence in six CRT modes and deadlines without accumulated
  overshoot; 30 AOT runs and two state cycles. [C48](../evidence/video-timing.json).
- [x] GoW I second Hydra and submerged transition revalidated in C47 and the
  original reference from different checkpoints. This is not whole-state or
  timing equality. [Progression](../evidence/gow1-hydra-c47.json).
- [x] Real save/load in both games. GoW I adds native slot 3 creation,
  slot 2 overwrite and original-core readback of all three entries. The
  reference rewrites the third; both runtimes load it through fresh menu boots.
  One save point, normal cards preserved.
  [GoW I](../evidence/gow1-save-slot-interop.json) · [GoW II](../evidence/gow2-save-cycle.json).
- [x] GoW I nine-hour difference isolated to OSD configuration with the same
  untouched card and unchanged production default. [Calendar](../evidence/osd-calendar.json).
- [x] DICR/DICR2: 792 writes and 5,148 completion/ack/enable sequences
  against original handlers; 24 DMA cases check deadlines/registers/RAM.
  Both-game card loads revalidated; HLE dispatch and additional cases remain open.
  [C52](../evidence/iop-dma-irq.json).
- [ ] Compare both games' EE/FPU/RAM states, physics, collisions, AI,
  animation, timing and AV sync with independent references.
- [ ] Extend arithmetic flags/numerical boundaries beyond the covered finite
  sets, plus VU instructions/flags, retaining the AOT/runtime binding.
- [x] VIF interrupts/MARK: six console observations, eight differing words
  corrected and 360 ASan/UBSan state/role checks. FIFO, chains and timing
  remain open. [C59](../evidence/vif-interrupts.json).
- [ ] Resolve VIF format/filling differences: a 3,984-stream diagnostic
  retains 2,652 differing observations without promoting candidates.
  C++/JIT cross-check retains every failure and makes oracle limits explicit.
  [Matrix](../evidence/vif-formats.json) · [Cross-check](../evidence/vif-reference-engines.json).
- [ ] Extend unmasked VIF and partial execution beyond the V4_32 subset,
  formats/cycles, DMA chains/IRQs and concurrency; check CRT phases,
  hsync/blanking and timers beyond steady cadence.
- [ ] Extend save points/progression and interoperability combinations
  beyond the three Shipwrecked Vessel slots. A regional profile and complete
  modern OSD API need their own implementation.
- [ ] Validate a replacement physical controller when available.

Local comparison covers two functions per game, reusing each normal archive
and identical original input. One agrees on all 171 words/32 MiB per title;
the other differs in 13 words/eight bytes in GoW I and nine words/six bytes
in GoW II. SQRT/DIV differences between the SSE/PS2Float models still lack
hardware expectations for these new operands. The global criteria above
remain open.
[GoW I](../evidence/gow1-leaf-state.json) · [GoW II](../evidence/gow2-leaf-state.json).

Published console observations and original-core executions are separate
sources. Normalizing clocks, images or bytes to force equality does not pass
the gate. The [per-game matrix](compatibility.md) keeps partial acceptance
and full campaigns explicit.

### M6 — GPU, performance and quality

- [x] Rust/CMake GS/Metal build with coherent AOT for both games and owner
  teardown; component at 1×/2×/4× and real menu loads at 2×.
  [Build](../evidence/gs-metal-build.json) · [C48](../evidence/video-timing.json).
- [ ] Validate the current app at 2× in both games with focus, real audio and
  window transitions; confirm recovery from minimization/fullscreen.
- [x] Opt-in native GS CLI flow: `build-gs`, `verify/run --native-gs`, atomic
  publication and resources independent of build caches; own program at
  1×/2×/4× and refusal controls. [Contract](development.md#experimental-gs-runner-build).
- [ ] Promote the accepted backend into the default CLI build/run flow with
  origin, cache and state verification; preserve previous runners until acceptance.
- [ ] Extend scene/effect fidelity, feedback, alpha/PCRTC and state rebuilds.
  C56/C57 cover measured 2× intervals and unfinished-primitive transport.
  Flush invariance, interlacing and extended scenes remain open.
  [Targets](../evidence/gs-metal-target-state.json) · [Primitives](../evidence/gs-primitive-state.json).
- [x] Isolate color-history loss at 2×: a private counterfactual restores both
  games' first frame and 96 own histories at 1×/2×/4×; a subpixel control
  retains binary/state/metadata and breaks equality again.
  [Proof and limits](../evidence/gs-target-pixels.json).
- [x] Integrate typed GS3 state in GS/Metal: color, depth/stencil, metadata,
  epochs, transfers and GIF; bounds/refusals before Defrost. Fresh processes
  retain all 61 post-load images, entire final state and PCM in both games.
  Own 1×/2×/4× histories and >16 MiB capacity checked; general fidelity and
  interactive acceptance remain open. [C56](../evidence/gs-metal-target-state.json).
- [x] Transport unfinished vertices/cursors in GS4, retaining GS1/2/3 reads.
  918 own cases, buffer growth and both-game 2× replays checked. Original-core
  flush invariance still fails; no general fidelity acceptance. The no-Flush
  control does not transport pending batches or change that gate.
  [C57](../evidence/gs-primitive-state.json) · [Diagnostic](../evidence/gs-freeze-boundary.json).
- [x] Expose original GS/Metal command timing without new GPU waits;
  own 1×/2×/4× controls and both-game replays preserved.
  [Metric and limits](../evidence/gs-metal-timing.json).
- [x] Stabilize RGBA32/Z32 point-readback phase: 576 own comparisons at
  1×–8× and both-game 2× replays. Other formats and general Flush invariance
  remain open. [C58](../evidence/gs-readback-center.json).
  Shifting filtered uploads recovers values but worsens physical registration;
  candidate not adopted. [Diagnostic](../evidence/gs-preload-phase.json).
- [ ] Measure CPU/GPU/VU and frame times on the final path at 1×/2×/3×/4× and
  4K output, declaring both internal and output resolution. Headless capture
  does not accept FPS/audio. [Protocol](performance.md).
- [x] Diagnose SPU2 offline with own inputs and an original-source reference:
  strict routing/envelope differences retained, without changing the mixer.
  [Method and failures](../evidence/spu2-routing.json).
- [x] Qualify the original ARM64 DSP candidate on the real IOP: explicit
  Rust/CMake targets, 20 inputs/120 reference-equal files, 115 DMA/IRQ/state
  checks and two fresh-process resumptions. No game adoption.
  [Scope](../evidence/spu2-runtime-bridge.json).
- [x] Rust/CLI/CMake SPU2 selection: opt-in candidate, cache/receipt/log
  identity and separate v12/v13 snapshots. Own-program CLI, an older receipt
  and both-game loads checked. The C56 v13/GS3 replays retain all 61 post-load
  frames, entire final state and PCM per game. The C56 package reproduces this
  gate with fresh AOT; default adoption and listening/AV sync retain their criteria.
  [C54 build](../evidence/spu2-build-selection.json) · [C56 package](../evidence/macos-gs3-package.json).
- [x] Candidate PCM finalization before EOF: 64 own sample counts, every
  residue modulo 32, WAV and the existing transport against original PCM.
  No new cycles; not listening/AV sync acceptance. [C53](../evidence/spu2-producer-eof.json).
- [ ] Fix and validate SPU2 dry/wet routing, inter-core mixing and reverb,
  reusing original DSP. Interpolation/envelopes, listening and AV sync retain
  separate acceptance; preserve game clocks and behaviour.
- [ ] For the current renderer, resolve the POINT/STQ control at 3× and
  validate bin-list capacity/allocation; extreme loads need splitting or
  explicit refusal while retaining order.
- [ ] Retire replaced components after acceptance, keeping the project small
  and its evidence/history recoverable.

Comparable Apple M4 targets: approximately 60 FPS at 2×/4× and near 50 FPS
at 8× in the reference segment. These remain targets without sustained
acceptance. No wgpu API performance limit was established. Widescreen stays
on the radar: proportions, HUD and framing/projection need separate validation;
stretched output does not satisfy the requirement.

### M7 — Distribution

- [x] Preserve boot identity in new GS artifacts. Own MIPS observes `argv[0]`,
  origin/name are confined and the legacy layout remains readable; a package
  containing the fix and both-game rebuilds are locally qualified.
  [C55](../evidence/native-gs-boot-identity.json) · [Package](../evidence/macos-native-gs-update.json).
- [x] Clean-`main` macOS ARM64 CLI candidate: inventory/notices, ad hoc signing,
  extraction and same-host cached-dependency consumption without network/Rust;
  synthetic GPU test passed. [Package and limits](distribution.md).
- [x] Pinned GS/Metal transitive dylibs/notices copied by hash with relative
  load paths. Own outside-project probe and both-game boots with Homebrew/GS
  caches denied. [Scope](../evidence/macos-gs-libraries.json).
- [x] Clean-main opt-in GS4/C57/C58 package: hashed sources/shaders,
  bootstrap/build without consumer Rust/Cargo and component gates.
  Fresh AOT for both GoWs preserves all 61 post-load images, entire state,
  cycles and PCM at 2×. Earlier graphical GS3 state loads and can be resaved
  as GS4; five frames/PCM checked per game. Prepared dependencies;
  no window/FPS or clean-machine acceptance.
  [GS4 scope](../evidence/macos-gs4-package.json).
- [x] Manual same-path GS3→GS4 update: preflight/inventory, altered-candidate
  refusal and preserved cards, additional settings, AOT and GS3 artifacts.
  The new CLI runs old executables; rebuilding GS4 reuses existing AOT.
  Both GoWs retain all 61 images, PCM and cycles in migration; entire state
  is compared only between the same GS3 runners. Atomicity, interruption
  recovery, automatic updating, clean machines and default adoption retain
  separate acceptance. [Update scope](../evidence/macos-gs4-update.json).

- [x] Same-path C59→C60 consumer update: altered payloads refused and
  17,323 private entries, AOT/cards/old artifacts retained. DMA condition:
  six differing words become zero; new GS runners reuse AOT. Both games
  retain 61 post-load images, entire final state, cycles and PCM in C60 at 2×.
  Cross-update raw state differences remain visible. [Scope](../evidence/macos-c60-update.json).

- [ ] Bring the accepted backend and its pinned GPU sources/resources into
  dependency preparation and consumer packaging, with verified install/update.
- [ ] Actual Developer ID signing, Apple submission/notarization and validation.
  The required identity/paid account is unavailable in the current environment.
- [ ] Implement and run Linux x86_64/Vulkan and Windows x86_64/Direct3D 12
  builders/packages, with their own graphics/game tests. Target selection,
  Rust CI or a stopped VM does not demonstrate these deliveries.

Resume from preserved saves and extend per-game scenes. There is no single
campaign-completion percentage. [Decisions](research.md) ·
[Development](development.md).
