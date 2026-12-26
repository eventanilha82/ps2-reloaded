# Master plan

[Português (Brasil)](../master-plan.md) · **English**

| Milestone | Status | Scope |
|---|---|---|
| M0 — Research/architecture | Complete for initial phase | Base/SDK selection, provenance and minimal contracts |
| M1 — Native runtime | Complete on macOS ARM64 | Existing native tools/runner integrated |
| M2 — Rust launcher | Complete for CLI scope | Inspect/build/run/verify, manifests, supervision, integrity, incremental VU and refresh |
| M3 — GoW II | Functional integration delivered; partial acceptance | Gameplay/three save points; complete progression open |
| M4 — GoW I | Complete for initial functional integration | Shared PS2 Web base, ARM64 build, menu/cinematic and ship gameplay |
| M5 — Differential validation | Partial | PCSX2 comparisons, regressions and DualShock 4 acceptance in GoW II. Campaigns, timing and differences remain in qualification |
| M6 — Optimization/quality | Partial | VU AOT, general fixes, measured release launcher and opt-in 1–8× scaling; sustained profiling and enhanced fidelity open |
| M7 — Distribution | Partial | Preview with an ad hoc macOS ARM64 ZIP and experimental Linux and Windows x86_64 packages. General distribution has separate CI, hardware and trust criteria. [Distribution](distribution.md) |
| M8 — Generalization | Planned | Third title from ISO through gameplay, save/load and cached launch. Coverage deferred from the preview |
| M9 — Frontend and automatic setup | Planned | ISO selection, measured graphics profiles per machine and title, controller detection and setup |

Original M4 requires integration, runtime reuse and gameplay. The owner
selected shared PS2 Web for both titles. Functional integration closure
preserves full acceptance in the [per-game matrix](compatibility.md).

## Approved technical preview scope

The first player-facing build uses macOS ARM64 as its reference and includes
experimental Linux and Windows x86_64 packages. Each player supplies an ISO
of a game they own. The table defines preview acceptance. The engineering
checklists below retain the coverage to be expanded in M8.

[v0.1.0-preview.1](https://github.com/eventanilha82/ps2-reloaded/releases/tag/v0.1.0-preview.1) · [Installation](distribution.md#install-the-technical-preview).

| Milestone | Essential for the preview | Evidence and open checks |
|---|---|---|
| M5 | GoW I (`SCUS_973.99`) and GoW II (`SCUS_974.81`) on Mac. Launch from the player's ISO, play a scene, check input, save/load and reopen from cache. | Gameplay, replay input and persistence verified in both games. [Physical DualShock 4 in GoW II](../evidence/macos-dualshock4-physical.json). Save and cache launches in new processes recorded in [C1260](../evidence/macos-arm64-retail-save-reopens-c1260.json) and [C1270](../evidence/macos-metal-package-pacing-c1270.json). |
| M6 | Metal at 2× close to 60 presentations/s in representative scenes on M4, a 1× option, and audio through focus changes, minimize, restore and fullscreen. | [C1270](../evidence/macos-metal-package-pacing-c1270.json) measures about 60 presentations/s in both scenes and zero audio underruns through transitions. Listening on the delivery build has separate acceptance. The delivery ZIP matrix measures 1× to 4× in both scenes at 3840 × 2160. [C1278](../evidence/macos-metal-preview-scales-c1278.json). |
| M7 | Build the three packages from one revision, verify extraction, CLI, inventory and SHA-256, include licenses and PT/EN guides, and review the batch. Sign the Mac build locally ad hoc. | All three local packages match revision `70de457`. Linux and Windows have experimental status backed by VM evidence. Developer ID and notarization apply when the macOS distribution channel requires them. [Receipt](../evidence/technical-preview-packages.json). [Distribution](distribution.md#install-the-technical-preview). |

### Preview outreach

1. Use the PS2 Reloaded GitHub repository as the source for the preview.
   Show the own-ISO workflow, the two reference games and the support level
   of each platform. Keep archives, checksums, PT/EN instructions and credits
   together. Collect bugs with game, edition, hardware and backend on
   GitHub Issues. Use a project thread for results when Discussions is
   enabled. Keep game and BIOS files out of reports.
   [GitHub Releases](https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases) ·
   [GitHub Discussions](https://docs.github.com/en/discussions/collaborating-with-your-community-using-discussions/about-discussions).
2. In Portuguese, introduce the project to Brazilian players on Reddit and
   share the engineering behind AOT, the native GS and cached builds on
   TabNews. Check each community's rules before posting.
   [r/gamesEcultura](https://www.reddit.com/r/gamesEcultura/) ·
   [TabNews](https://www.tabnews.com.br/termos-de-uso).
3. In English, start with the recompilation community and the Apple Silicon
   audience. Share the technical work on PSX-Place and Show HN once the
   packages are accessible. r/emulation welcomes advances in libraries and
   recompilation techniques. Ask its moderators about a specific technical
   write-up before posting.
   [r/recomps](https://www.reddit.com/r/recomps/comments/1vmo0bl/community_poll_results_new_subreddit_rules_and/) ·
   [r/macgaming](https://www.reddit.com/r/macgaming/) ·
   [PSX-Place forum](https://www.psx-place.com/forums/) ·
   [Show HN](https://news.ycombinator.com/showhn.html) ·
   [r/emulation rules](https://www.reddit.com/r/emulation/comments/1x6rvvz/rule_changes_static_recompilationbased_ports/).
4. Credit upstream authors in the announcement and invite collaboration
   in venues that welcome the topic. Send upstream fixes as small, reproducible
   contributions. Use project Discussions or Discord for relevant exchanges,
   and check with moderators before promoting the preview.
   [Credits](credits.md) ·
   [PCSX2 Discussions](https://github.com/PCSX2/pcsx2/discussions) ·
   [Official PCSX2 Discord](https://pcsx2.net/discord/) ·
   [PCSX2 Forum](https://forums.pcsx2.net/).

## Product contract

The platform takes a valid PS2 ISO through identification, EE/VU discovery,
per-target native build, execution, save/load and cached launch. The runtime
is shared; each game has its own AOT, identity, receipts and saves.
GoW I/II form the initial regression baseline. Expansion now selects
different engines and mechanisms through the same public flow.

Image, audio, input, physics, collisions, AI, animation and timing are
evaluated together. Game logic stays original; integration differences lead
to general fixes with regression checks on previously verified titles.
Compatibility for each edition/backend grows with observed execution.
[Test set and criteria](compatibility.md#generalization-test-set).

## Next sequence

The goal is to complete M5, M6 and M7 with reproducible evidence and separate
per-game/platform gates. Missing external prerequisites leave the corresponding
gate open; build, gameplay, campaign and distribution are different states.

The graphics priority is reused GS/Metal on macOS ARM64, retaining EE/VU AOT
and the SDL/audio host. Rust selects Metal/macOS, Vulkan/Linux and Direct3D 12/
Windows. The isolated GS/Vulkan component passed the Rust builder and own
fixtures in Linux x86_64/Lavapipe CI. Direct `build-gs --iso` passed discovery/
AOT, registration, execution and continuation with an own ISO on Mac and Linux
x86_64, including normal/warm virtual X11 windows. Linux gameplay, physical GPU,
audio and performance retain their own acceptance. Ordinary runners stay
preserved until the replacement is accepted. GS/wgpu remains experimental,
with its retirement condition recorded in the
[architecture](architecture.md#hardware-graphics-backend--under-assessment).

### Execution order

M7 takes precedence. With all three candidates verified, M5 moves forward
on tests that can run independently of the distribution environments.
Promoting the backend to the default package depends on backend acceptance.
The table organizes technical dependencies. The M5–M7 checklists retain the
full scope. A fix enters the product only after comparing the previous
execution and the candidate.
After M7, the sequence continues with M5, including the physical controller,
and then M6 for audio, window behavior and performance. M5–M7 use GoW I
and II as reference titles. M8 qualifies a third title outside the GoW series.
M9 uses M6 measurements and the M8 game set to qualify automatic setup
in the frontend.

| Order | Work | Evidence required to advance |
|---|---|---|
| 1 | GS/Metal coherence and coverage | Physical rendering and native VRAM, whole fields, subpixel coordinates, AA1, formats and scales; regression and changed-input controls |
| 2 | EE/VU/VIF/IOP and DSP accuracy | Identified external expectations, resolved arithmetic/transfer differences and states compared at equivalent execution points |
| 3 | GoW acceptance | Expand regression coverage of scenes, behavior, campaigns and AV sync |
| 4 | Final-path performance and host | Comparable focused sessions with audio, frame times and CPU/GPU/VU at 1×/2×/3×/4× and 4K output; minimize/restore/fullscreen |
| 5 | macOS product | Accepted backend in the default flow, independent package, clean installation and recoverable updates; retire components under architecture conditions |
| 6 | Distribution across all targets | Own builds and game runs on Linux/Vulkan and Windows/D3D12; macOS Developer ID/notarization when credentials are available |

Internal scale, output resolution and FPS are recorded separately. Apple M4
performance targets remain approximately 60 FPS at 2×/4× and close to 50 FPS
at 8× in the reference segment; 4K output needs its own measurement. True
16:9 with correct projection/HUD stays on the radar, outside the renderer's
immediate priority.

### Completion criteria

| Milestone | Condition for completion |
|---|---|
| M5 | Differential and per-game checklists satisfied, including behavior, timing, progression/campaigns, persistence and physical input; differences and oracle limits explicitly addressed |
| M6 | Accepted fidelity/state coherence, validated audio/DSP and transitions, measured final-path performance and qualified default integration; retain component retirement conditions |
| M7 | Verifiable packages, sources, licenses and inventories, qualified installation and updates, execution on all three targets, Apple trust where applicable, native CI and option coverage |
| M8 | A third game validated through the same distribution flow, from ISO through gameplay, save/load and cached launch |
| M9 | The frontend recommends and applies the highest graphics profile that sustains the original cadence in measured scenes, maps the detected controller, and lets the user adjust or restore preferences |

Own programs, boots, short replays and packages on the same prepared Mac
prove only their stated scope. Comparisons retain original fields and bytes;
crops, clock normalization or oracle changes do not close failures.
Each delivery records sources/hashes, commands, actual stop reason, reaped
processes, negative controls, independent review and limits.

### Decisions and dependencies

| Topic | Established direction |
|---|---|
| Execution | Reuse PS2 Web EE/VU AOT and SDL/audio host; Rust orchestrates builds and target selection |
| GPU | Prioritize GS/Metal on Mac; Vulkan/Linux and D3D12/Windows remain targets; GS/wgpu stays experimental until replacement acceptance |
| Fixes | General and reproducible, preserving commercial logic/inputs; reuse GS without game-, screen- or asset-specific rules |
| Maintenance | Only `main`, focused commits, PT/EN documentation, installed tools, persistent saves and preserved evidence |

| Owner dependency | Handling |
|---|---|
| Working physical controller | Bluetooth DualShock 4 accepted in GoW II on Mac. [C499](../evidence/macos-dualshock4-physical.json) |
| Window/audio observation | Arrange the visible session before opening; automated probes remain without windows or physical audio |
| Linux and Windows environments | Own access/execution must be confirmed when required; target selection is not a substitute |
| Apple credentials | Developer ID/notarization remain pending until provided |

Routine technical decisions are resolved through investigation and tests.
When a step depends on the owner, present evidence, options, a recommendation
and impact before acting. Missing external prerequisites leave their gate
open while independent work may continue.

### M5 — Differential validation

- [x] One EE multiplication product shared by six opcodes: 72 published
  lines in 148 AOT contexts, including aliases and four own cancellations.
  C112 diagnostic: 34→16; current MAC composition is covered below.
  [Product scope](../evidence/fpu-mul.json).
- [x] EE/ACC arithmetic: 380 published rows in 430 AOT contexts; numerical
  results retained by the current gate. Persistent CPU/context history,
  current/legacy component records across fresh processes and an own complete
  snapshot checked. Full arithmetic flags, VU, timing and independent game
  fidelity remain open. [Scope](../evidence/ee-accumulator.json).

- [x] EE flags: seven published FCR31 values checked with the same ELF;
  O/U/SO/SU carried by the existing model, with 19 own alias/sequence controls
  and whole-machine persistence. Own ACC/MIN/MAX status remains separate
  from published numerical values. Full physical flags and timing remain
  open. [Scope](../evidence/ee-arithmetic-flags.json).

- [x] C77 snapshot requests: safe point and shutdown queue closure, actual
  errors and callbacks checked in 18 own Mac cases. Both GoWs at 2× resume
  exact-halt saves with whole state/PCM/cycles/images equal to continuation.
  Campaigns, wider persistence and physical input retain separate acceptance.
  [Scope](../evidence/state-request-lifecycle.json).
- [x] EE MIN/MAX: logical encoding selection, 72 published lines in 432 AOT
  contexts; relational/VU keys preserved. Flags follow the EE adapter above;
  published numerical data remain identical. Fresh GoW
  AOT/GS and short 2× restores checked; additional physical data and broader
  progression remain open. [C67](../evidence/fpu-minmax.json).
- [x] Field-wise EE threads with legacy reading: 10,784 own controls,
  four-family matrix and normal cadence checked. Both GoWs at 2× resume
  new/old states and match the continuous raw final state, cycles, sampled
  images and PCM. Other POD/ABI dependencies and global acceptance remain
  open. [C68](../evidence/kernel-thread-fields.json).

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
- [x] EE VBlank, GS VSINT/FIELD, and EE end order in five CRT modes.
  Intervals match within one Timer0 tick against both PCSX2 EE modes.
  A snapshot with VSINT pending resumes with matching cycles and mailbox.
  [C365](../evidence/video-phase.json).
- [x] Replay the same Hydra and Prometheus segments in GS/Metal at 2× before
  and after the fix. Both GoWs load v27 checkpoints and reach the configured
  cutoff. The candidate writes v37 and resumes in a new process. PCM and
  capture differences leave scene fidelity open.
  [C366](../evidence/video-phase-metal-gow.json).
- [x] Check interlaced NTSC in the Hydra deck segment. The candidate
  schedules VSINT and VBlank end at the same offsets as PCSX2, using
  independent checkpoints. A v37 restore with VSINT pending preserves the
  terminal snapshot, one capture and the PCM suffix. [C367](../evidence/gow1-hydra-vblank-continuation.json).
- [x] Check interlaced NTSC in the GoW II segment after Prometheus.
  Scheduled VSINT and VBlank end offsets match the PCSX2 timing intervals.
  A v37 restore preserves the state, cycle, one capture and the PCM suffix.
  [C368](../evidence/gow2-prometheus-vblank-continuation.json).
- [x] GoW I second Hydra and submerged transition revalidated in C47 and the
  original reference from different checkpoints. This is not whole-state or
  timing equality. [Progression](../evidence/gow1-hydra-c47.json).
- [x] Real save/load in both games. GoW I qualifies three slots at
  Shipwrecked Vessel and bidirectional exchange in slot 4 at
  [The Hydra Attacks](../evidence/gow1-pcsx2-continuous-hydra.json).
  GoW II qualifies three across Bathhouse/Palace: reference
  creates the third, native overwrites it and both read the final card through
  fresh menu boots. Eastern Ramparts adds a third point: a native write to
  an empty slot and readback of that same card in fresh boots of both runtimes;
  old slots also load natively. Canonical cards preserved; whole filesystems,
  interrupted writes, state/timing and campaigns retain their own acceptance.
  [GoW I](../evidence/gow1-save-slot-interop.json) · [GoW II exchange](../evidence/gow2-save-slot-interop.json) · [Eastern Ramparts](../evidence/gow2-eastern-ramparts-save.json).
- [x] GoW I nine-hour difference isolated to OSD configuration with the same
  untouched card and unchanged production default. [Calendar](../evidence/osd-calendar.json).
- [x] DICR/DICR2: 792 writes and 5,148 completion/ack/enable sequences
  against original handlers; 24 DMA cases check deadlines/registers/RAM.
  Both-game card loads revalidated; HLE dispatch and additional cases remain open.
  [C52](../evidence/iop-dma-irq.json).
- [ ] Compare both games' EE/FPU/RAM states, physics, collisions, AI,
  animation, timing and AV sync with independent references.
  At The Hydra Attacks, both menu replays cancel the save prompt and reach
  the same chests. Both count 480 vblanks and 480 last-job entries in 480 frames.
  EE intervals differ by two cycles. Post-vblank timestamp increments differ
  by 35 ticks.
  RAM and absolute phase differ. [Altar](../evidence/gow1-hydra-altar-timing.json).
  From the slot-4 snapshots, both runtimes pass the chests, climb the net,
  and trigger the upper-deck cutscene using the same relative inputs.
  The card copies remain intact. [Upper deck](../evidence/gow1-hydra-upper-deck.json).
  Both runtimes return to player control and enter the Hydra fight.
  The initial sample had zero capture labels at the same relative frame.
  In three short PCSX2 runs, the last label was one frame before the stop.
  With capture enabled for every frame, Reloaded shows `2 Hits` in 60
  consecutive crops. PCSX2 shows zero counters in the 75 inspected crops.
  [Fight](../evidence/gow1-hydra-combat.json) ·
  [C312–C313](../evidence/gow1-hydra-capture-phase.json).
  C314 shows zero counters in 75 PCSX2 HUD crops per center (127 and 128)
  and in the 73 Reloaded HUD crops without Square and Triangle.
  At center 128, seven snapshot pairs match all 18 bytes in both EE
  buffers and the game's stored current and previous digital words
  and four axes.
  [C314–C316](../evidence/gow1-hydra-input-controls.json).
  At six samples through 540 combat frames, both runtimes add the same number
  of vblanks and last-job entries. The absolute counts already differ at the
  first retained checkpoint after loading slot 4. In PCSX2, the same starting
  state and inputs yield zero hit counters in 75 HUD crops per renderer,
  software and Metal. At relative frame +425, Reloaded shows `2 Hits` and
  a red section in the lower left meter. The meter's fill is green in the
  PCSX2 software capture. In guest RAM, hit counter and enemy meter 2
  differ at +401/+405/+425 (2/91 in Reloaded, 0/100 in PCSX2). Removing Square
  and Triangle yields 0/100 in Reloaded at +425. The native probe records the
  0→2 and 100→91 writes. Final state, PCM, cycles and card match the untraced
  C320 replay with the same attacks. The broad PCSX2 memcheck changed RAM.
  The probe at three selected `SW` instructions preserves 13 of the 16 C320
  state members, including EE/IOP RAM and PAD. PCSX2 writes zero to the
  counter at +204. The two Reloaded writes, 0 and 2, share the reference
  return address. In the stock replays, meters 2 and 3 reach 100 at
  +204 in PCSX2 and +207 in Reloaded. The controls without Square and Triangle
  also read 100 at those samples. Between +396 and +397, the counter and
  meter 2 change from 0/100 to 2/91 in Reloaded. Both PCSX2 readbacks show
  0/100. Advancing attacks and the later stick hold by three frames leaves
  PCSX2 at 0/100 in both samples aligned to meter activation. In Reloaded,
  the object word that feeds the counter changes from 0 to 1 and then to 2.
  The word holds 2 when the HUD receives 2. In the PCSX2 replay, both
  values are zero. The probe records one event at the HUD counter store
  and zero at the two increment-related sites. EE/IOP RAM, PAD, card and stop
  match each runtime's control replay. In the preceding routine, both
  replays show the same caller return address. At branch `0x00190770`,
  the low word of `a0` is 1 in two of 30 Reloaded observations and zero
  in all 28 PCSX2 observations. Reloaded reaches the increment call
  twice at +395. PCSX2 first records the routine at +396 and records no
  increment calls. The starting states differ. In the first collision
  comparison, both Reloaded values are below their 40/56 thresholds.
  The PCSX2 values are above them. In each runtime the collision input
  preserves the 16 bytes read from the cached matrix at index 8. The vectors
  already differ at that read. A separate Reloaded replay records two
  writes with the first word received by the test at the same frame label.
  The index-8 store confirms the same positions. Its local translation
  matches and the parent at index 7 already differs. At index 1 both
  runtimes preserve all 16 local translation bytes through the copy, with
  Y of −54.092514 and 0.840202 at the observed frames. The difference is
  already present in the source memory for that copy. Both replays use
  the same channel update routine and receive different times before its
  first instruction. The first observed update is at +242 in Reloaded
  and +355 in PCSX2. In emission order, all 88 PCSX2 updates use the same
  samples and channel as the first 88 in Reloaded, with frame labels 112
  or 113 later. The first observed evaluation for that sequence's
  context/descriptor pair enters at phase zero at +207 in Reloaded and
  +320 in PCSX2, 35 frame labels before the first update in each. The
  time bits stay equal from the caller entry in all paired
  cases. Both replays use the same creation chain and request clip 7 at
  +206 in Reloaded and +319 in PCSX2. Transition `0x004af874` is read from
  the action queue and dispatched in the same frame of each replay.
  In PCSX2, the queue also dispatches `0x004af82c` at +204, which requests
  clip 31. All three observed dispatches pass the same comparison with
  both phase and threshold equal to 1. The queue producer already
  receives distinct keys for the first action. In all three draws, the
  eligible choices are 6, 9 and 4 with weights 45, 20 and 35. The first
  draw selects key 6 in Reloaded and key 4 in PCSX2. The initial generator
  states already differ at the C307 checkpoints. After 148 simulated
  steps from the PCSX2 checkpoint, all 412 generator bytes match the
  Reloaded checkpoint. The model reproduces the three observed draws.
  The first retained checkpoint pair after loading slot 4 already shows
  a 96-step difference. Cold-boot replays observe the same seed and initial
  412 bytes before the first draw. The pair using the historical inputs
  records 223 draws in Reloaded and 127 in PCSX2. With both stick centers
  set to 128, the schedules with and without Start record 223 and 124.
  The first 124 pairs match in value and caller. The first draw has raw
  frame labels 2,115 and 2,295. The interval through 825 labels after
  that event contains 134 and 124 draws, and the offset changes at the
  17th pair. Extending the replay to the 3,721-frame limit preserves
  equality of all 222 paired draw values by ordinal. Callers first
  differ at draw 135. The routine that permits the three draws returns
  one in 21 Reloaded calls, each with counter 31 and limit 30. All
  4,278 observed PCSX2 calls return zero. The two actors that permit the
  triple have counterparts with the same actor address, class,
  configuration, and outer return address. Their auxiliary pointers
  differ. For the first pair, the operands already differ before the
  floating-point comparison at both the same invocation ordinal and
  the same last-job count. The original reads show that the actor
  position first differs on the second paired call and the target on
  the 61st. At Reloaded's first acceptance, the same path selects
  index 5 in Reloaded and 4 in the reference. All seven observed indices
  retain the same table contents across runtimes. In the first call of
  the series, both input vectors are identical, subtraction differs by
  1 ULP on Z, and the independent threshold already differs. Both return
  before the counter test. The one-guard-bit control explains Reloaded's
  result. The link to the later choice requires separate evidence.
  The game derives the actor's time scale from the interval between the
  preceding call's second TIMER0 read and the current call's first read.
  At boot job 2, before the first scheduled input, the interval between
  post-wait timestamps is 5,247/6,709 ticks. The phase of the next read
  yields 4,673/6,512 ticks. At job 2,876, the two final time scales are
  identical and the targets differ. The FINISH flag is already 2 at both
  sampled polling points in all 3,408 pairs. At job 1,988, the interval
  between VBlank handlers differs by 2,825 cycles and the interval between
  post-wait reads by 1,216,385.
  The changing phase after the handler accounts for most of the gap in
  this pair. Work before the wait and the target selection remain open.
  [C317–C364](../evidence/gow1-hydra-cadence-renderers.json).
  From the same v27 checkpoint, the ARM64 packages before and after the
  VBlank fix repeat the HUD transition from 0 hits and a meter value of 100
  at +396 to 2 hits and 91 at +397. At +425, PCSX2 and the controls without
  attacks report 0 and 100. The saved state from the current package records
  VSINT and VBlank end deadlines at +65,601/+421,724 cycles from VBlank
  start. This experiment starts from the earlier state.
  [C373](../evidence/gow1-hydra-combat-current.json).
  Continuous replays from the menu reach combat in both runtimes. At the
  altar, the generator state matches 223 model steps for the current ARM64
  package and 127 for PCSX2. With the opening Start press omitted, two runs
  of the current package reach that altar with 157 steps. The legacy runner
  repeats 223 with and without Start. In combat, the current package shows
  2 hits and a meter value of 91 at f8104. PCSX2 shows 0 and 96 at f8108.
  Omitting Square and Triangle in the arena leaves 0 and 100 in both
  runtimes at the same capture cadence.
  [C374](../evidence/gow1-hydra-cold-combat.json).
  The trace confirms 223 calls to the generator with either input schedule
  in the earlier package. In the current package it confirms 223 with
  Start and 157 without, with the first caller change at call 135. All 157
  no-Start calls match the longer PCSX2 reference prefix in order and value,
  with different frame labels. The condition behind the first caller
  change remains open.
  [C375](../evidence/gow1-hydra-cold-rng-trace.json).
  In the combat sample, toggling Start preserves the HUD within each runtime.
  Reloaded reports 2 hits and a meter value of 91 with 3,098/2,891 generator
  model steps. PCSX2 reports 0 and 96 with 3,272 steps in both variants.
  The Reloaded control with neither attacks nor Start reports 0 and 100.
  The collision and timing divergence remains open. [C376](../evidence/gow1-hydra-start-combat.json).
  In the cold Hydra route, the v37 and v47 runners match all 24 images
  through sample frame 2,160 and differ from sample 2,250 onward. At frame
  2,700, EE RAM differs and the EE/IOP clocks are one cycle apart. IPU
  totals and cycles at the frame-2,701 stop match.
  [C384](../evidence/gow1-hydra-cold-sample-window.json).
  With the same AOT archive, C385 replaces only the IPU object. Relinking
  the current object repeats the original runner. Restoring the previous
  `IPU_CTRL`/`IPU_BP` reads together repeats all 30 v37 images and the PCM
  of the previous IPU. Restoring FDEC alone preserves the current images and
  PCM. Conformance and the effect of each register retain separate checks.
  [C385](../evidence/gow1-hydra-ipu-registers.json).
  C401 extends the comparison through combat with the same AOT archive.
  The previous `IPU_BP` read alone reproduces all nine sampled v37 images
  and the HUD values of 2 hits and enemy meter 91. The previous `IPU_CTRL`
  read alone preserves v47 images, PCM and HUD, with different final RAM.
  The current read matches all 16 isolated CPU FIFO cases against PCSX2.
  The old `IPU_BP` read differs in eight, ruling out that reversion.
  With both enemy meters active, the runtimes read the same 18 PAD bytes
  during the first Square pulse at relative frame +19. At the final sample,
  the second enemy meter reads 96 in Reloaded with attacks and 100 in the
  other arms. Kratos's health reads 51 in the controls and 48 with attacks
  in both runtimes. The pulse edge and contact geometry retain their own checks.
  [C401](../evidence/gow1-hydra-ipu-bp-combat.json).
  In C402, consecutive cuts find the first consumed Square edge at +17
  in Reloaded and +16 in PCSX2. Advancing all twelve scripted events by
  one frame matches the first reference edge in Reloaded. The second
  enemy meter changes from 96 to 100 and all four final HUD values match
  PCSX2. The memory watch records the original drop from 100 to 96 in
  execution context `0x001d04e8`. In C403, the native observer preserves
  the original replay results and records zero executions at the four contact
  sites used by the historical route. The exact store instruction and
  contact geometry retain their own checks.
  [C402/C403](../evidence/gow1-hydra-pad-edge.json).
  In C404, both replays knock down the left head after restoring their own
  checkpoints. PCSX2 also triggers the platform and keeps the left meter at
  zero after 270 frames without input. The interaction remains open in
  Reloaded. The native segment records 1,021 interpreted VU1 calls and six
  recordings for AOT profile expansion. Continuous campaign and timing
  equivalence remain open. [C404](../evidence/gow1-hydra-left-head.json).
  In C405, the original generator preserves all 514 VU1 registry entries
  and adds eight. With the same non-VU objects, the candidate reduces
  1,021 interpreted calls to zero. Final state, PCM, five captures, stop
  cycle and card match. The candidate remains isolated for validation.
  [C405](../evidence/gow1-hydra-vu-incremental.json).
  In C406, the shorter route saves the top-crate checkpoint 130 frames earlier.
  With the aligned jump, both ARM64 runners pin the left head and its meter
  falls from 52 to zero during 270 frames without input. Snapshots, ten captures,
  stop cycles and card match. The C405 candidate reduces 1,564 interpreted
  VU1 calls to zero across those two segments. In PCSX2, the right head falls
  with the left still pinned, and Kratos reaches the first red crate.
  [C406](../evidence/gow1-hydra-platform-progression.json).
  In C407, both runtimes pin the right head and reach the mast platform.
  Both ARM64 runners repeat the platform drop and the 270 neutral frames
  with matching snapshots, eleven captures and stop cycles. The candidate
  reduces interpreted VU1 calls from 1,565 to zero in those segments.
  The same scheduled inputs for the mast fight take the main meter from
  100 to 88 in Reloaded and from 100 to 97 in PCSX2. The rest of the main
  fight and continuous campaign remain open from the separate checkpoints.
  [C407](../evidence/gow1-hydra-main-fight-entry.json).
  In C408, Circle pulses trigger the first strike against the mast in
  PCSX2. A neutral replay from the same state lets the prompt expire. The
  resumed and single-process routes stop at the same cycle, with differences
  in all five shared captures after the cut and in final EE RAM. In Reloaded,
  the main meter reaches 65. Two ARM64 runners repeat a 1,152-frame segment
  with matching snapshots, stop cycles and 16 captures. The first strike
  in Reloaded and victory remain open. [C408](../evidence/gow1-hydra-mast-circle.json).
  In C409, Circle also triggers the first mast strike in Reloaded. Neutral
  input lets the prompt expire. In a single process, aligning the first
  pulse after the checkpoint frame matches five captures, the final
  snapshot and stop cycle. A second control reproduces the guard and
  attack sequence by aligning its first analog-stick event. All 14 shared
  captures match, up from 0/14 with the original schedule. The second strike
  and victory remain open. [C409](../evidence/gow1-hydra-mast-recovery.json).
  In C410, Circle triggers the second impact in both runtimes. In the
  neutral controls, the prompt expires and ordinary combat resumes. The
  single-process Reloaded run matches the resumed run on 20 captures
  before the cut and six after it, along with the final snapshot and stop.
  In PCSX2, 1,162 input-movie rows and the final cycle match. All 13 shared
  captures after the restore and 144,514 final EE RAM bytes differ. Guarding
  before the next gust keeps Kratos on the platform in Reloaded. Neutral
  input from the same state drops him to the deck. In PCSX2, the third impact
  breaks the mast. Breaking it in Reloaded and victory remain open.
  [C410](../evidence/gow1-hydra-second-strike.json).
  In C411, the third impact in Reloaded also breaks the mast and exposes
  the spike. The mast stays tall with neutral input. Aligning the first
  pulse matches 24 captures before the cut, six after the restore, the
  final snapshot and the stop. The Reloaded sequence that covers both
  Circle prompts triggers the finisher, empties the Hydra's meter and
  starts the victory scene. The single-process repeat matches 14 captures,
  the stop and EE RAM, with nine differing snapshot bytes outside that RAM.
  Input takes Kratos into the Hydra's mouth after the scene. Neutral input
  leaves him on the deck. The PCSX2 descent and return preserve the final
  phase meters. Victory there remains open.
  [C411](../evidence/gow1-hydra-mast-break.json).
  In C412, single-process continuations from victory into the mouth and
  from the mouth to the key reveal reproduce their resumed
  counterparts. Each pair matches final state, stop cycle and 20 and 22
  shared captures, respectively. From the same R2-prompt checkpoint, one
  press triggers the scene and neutral input keeps the prompt active. The
  game confirms the key and Kratos returns to the deck. In PCSX2, the
  counterattack lowers the Hydra's meter from 41 to 37 and the player's
  health rises from 40 to 55 in that segment. Reference victory and the
  next Reloaded save remain open.
  [C412](../evidence/gow1-hydra-captain-key.json).
  In C413, two Circle windows in PCSX2 empty the main meter and start
  the victory scene. Neutral input from the same checkpoint keeps the
  meter at 50. The single-process route also wins, with six of 15
  matching captures after the cut, an 11-cycle EE stop difference and
  distinct snapshots. The reference returns to play, acquires the key and
  exits to the deck using the inputs already tested in Reloaded.
  Reloaded climbs the crates and net to the rope platform.
  [C413](../evidence/gow1-hydra-reference-finish.json).
  In C414, the six Reloaded climb segments take PCSX2 to the rope platform
  in a single 2,256-frame run. With the same relative inputs, two jump
  trials end on the deck and on the crates, respectively, in both runtimes.
  The third returns to the tip after one jump. The full uninterrupted
  sequence also ends at the platform. The Reloaded single and resumed
  runs match the snapshot, stop and five shared captures. In the
  reference, the final cycle matches and the snapshot and five capture
  hashes differ.
  [C414](../evidence/gow1-hydra-rope-platform.json).
  In C415, jumping with the vertical axis reversed during the camera turn
  catches the rope and takes both runtimes to the next ship. The game
  saves Shipwrecked Vessel in the empty fourth slot of two formatted
  card copies. Both runtimes load each card through the main menu and
  return to the same altar. This establishes the crossing and persistence
  at that point. State and timing equivalence and the rest of the campaign
  retain separate acceptance criteria.
  [C415](../evidence/gow1-hydra-rope-save.json).
  In C416, both runtimes descend to the archer deck, climb the net,
  use the key with R2 and enter the captain's cabin. Both remain outside
  with the same movement when R2 is omitted. The entry also works in
  one process per runtime, over 5,040 frames in Reloaded and 5,304 in
  PCSX2. The continuous Reloaded run matches the final resumed snapshot,
  EE RAM, stop and all 20 shared captures. In PCSX2, the stop cycle
  matches, the EE RAM and snapshot differ, and one of 19 captures is
  identical. The resumed runs from the first corridor reach the second
  door with the same inputs. R2 starts the cinematic in both. When play
  resumes, the same stick commands reach the next altar.
  [C416](../evidence/gow1-captains-cabin.json).
  In C417, each runtime writes Docks of Athens to the fourth slot of its
  card copy, replacing Shipwrecked Vessel. Canceling the overwrite leaves
  each copy byte-for-byte unchanged. In four fresh processes, both runtimes
  load both saves from the main menu and return to the altar. Source cards
  and read copies remain intact.
  [C417](../evidence/gow1-docks-of-athens-save.json).
  In C418, both Reloaded and PCSX2 load Docks of Athens from the same card.
  R2 opens the magic chest below deck and starts the dialogue with Athena
  on deck. The controls without R2 keep the chest closed and leave the
  interaction prompt by the statue. Both climb the ladder and cross the
  gangplank to the first encounter. Health starts at 58 in both. Holding
  L1 ends at 58 on Reloaded and 46 on PCSX2. With neutral input, it ends at
  54 and 44. The first group yields different outcomes with the same attacks.
  One continuous run per runtime from the main menu reaches the dock
  barrier at the frame-8,256 checkpoint. Reloaded matches the final resumed
  snapshot, EE RAM and all 30 shared captures. PCSX2 matches its stop cycle,
  with differences in the snapshot, EE RAM and all 26 shared captures.
  [C418](../evidence/gow1-gates-of-athens-dock.json).
  C470 resumes the dock states and reaches the top of the first lift on both
  runtimes. The common sequence reaches the wooden walkway on both and ends
  with a fall into the water on PCSX2. Adjusted movement, jump and R2 timing
  complete the route on the reference. The native control without R2 stays
  at the lower level. The resumed runs preserve the memory card.
  [C470](../evidence/gow1-athens-first-lift.json).
  In C472, both runtimes finish the first Minotaur and recover health.
  The Cross-only control loses ten points in each runtime. The same
  relative sequence in a single process repeats the first finisher with
  final health, RAM and captures that differ from the segmented runs.
  Both reach the blue chest after adapting inputs to their positions during
  the remaining fight. [C472](../evidence/gow1-athens-minotaur-encounter.json).
  From the chest to the courtyard, C473 confirms opening the chest and taking
  the second lift with R2, the gate cutscene and return to player control in
  segmented and single-process runs from the after-battle checkpoints.
  [C473](../evidence/gow1-athens-courtyard.json).
  In C474, both runtimes defeat the Cyclopes and enter the hallway. Combat
  routes diverge after the shared opening inputs. Reloaded's single-process
  QTE preserves the final state, cycles and 11 captures from the segmented run.
  [C474](../evidence/gow1-athens-cyclopes.json).
  C518 confirms arrival at the crate room and a crate dropping after attacks
  on its support, with a neutral control in both runtimes. The final
  checkpoints retain the position beside the rim.
  [C518](../evidence/gow1-athens-crates.json).
  C522 confirms the climb with Cross and preserves checkpoints on top of
  the first crate.
  [C522](../evidence/gow1-athens-first-crate.json).
  C526 confirms that the strikes reveal stepped platforms in both runtimes
  and preserves the state in each.
  [C526](../evidence/gow1-athens-platform-support.json).
  C531 starts from those states and checks the three Cross climbs against
  neutral controls. Both runtimes reach the ledge above the ladder.
  [C531](../evidence/gow1-athens-ladder-crest.json).
  C535 verifies reaching the adjacent crate, jumping to the net and climbing
  to the top with Cross in both runtimes. Replays with the same Cross presses
  and Up held end in a fall. [C535](../evidence/gow1-athens-netting.json).
  C540 confirms that striking the wooden support near the wall lowers the
  stack and exposes the doorway in both runtimes. The controls use the same
  stick input and keep the support intact. The same input route returns via
  the ladder and net, crosses the doorway and triggers the Aphrodite scene.
  Both reach the Medusa fight and have a checkpoint before petrification.
  [C540](../evidence/gow1-athens-crate-doorway.json).
  In C541, the shared opening leaves Kratos fighting in Reloaded and ends
  in death by petrification in PCSX2. Both finish Medusa and acquire the
  magic through their own input routes, then shatter petrified Minotaurs.
  [C541](../evidence/gow1-athens-medusa.json).
  C542 confirms that Reloaded clears the training, crosses the corridor and
  writes *Fortress of Athens* to slot 4 beside the ballista. Declining the
  overwrite preserves the control card. Both runtimes load that save in
  fresh processes and return to the altar. [C542](../evidence/gow1-athens-fortress-save.json).
  C543 compares the ballista from that card. Holding R2 grabs it in both
  runtimes. Pulling the stick back until it fires breaks the side wall.
  The lever rotates the ballista. The second shot opens the first wooden
  door, and the shared route reaches the corridor ladder.
  The continuous 4,344-frame run also reaches the ladder. The segmented
  and continuous runs record the same terminal cycle in each runtime.
  The Reloaded states match byte for byte. The PCSX2 states differ,
  including in EE RAM.
  [C543](../evidence/gow1-athens-fortress-ballista.json).
  C544 confirms the climb and terrace entry with 69 health in both
  runtimes. The combat positions diverge before the first scripted
  strike. The segmented and continuous PCSX2 replays record 61 and 64
  health. The Reloaded final states match byte for byte. A control from
  another PCSX2 state at the same frame leads to a different courtyard.
  Reloaded crosses the first wall gap. On the earlier PCSX2 route,
  restarting after defeat returns to training with 100 health and Medusa’s
  Gaze. The reference clears the fight and writes *Fortress of Athens* to
  slot 4 beside the ballista. Confirming changes the copy and declining
  preserves the control card. Both runtimes load the PCSX2 save from the
  menu and return to the altar in fresh processes.
  [C544](../evidence/gow1-athens-fortress-terrace.json).
  C545 extends the C544 evidence through all three gaps and the lower
  ledge in both runtimes. At the second gap, the same sequence works from
  a separate starting state for each runtime. During the PCSX2 descent, the
  route with alternating horizontal stick input escapes the grapple. The
  control without the alternation ends in a fatal fall at the same frame,
  with the same HUD health value. Recording the Reloaded descent yields
  seven VU1 blocks and preserves state, cycles and all 16 images.
  [C545](../evidence/gow1-athens-fortress-wall.json).
  C546 applies the same R2 sequence from separate approach states.
  Both runtimes topple the statue, regain control after the scene and use
  the same input to descend to the courtyard and read the damaged gate.
  [C546](../evidence/gow1-athens-fortress-statue.json).
  C547 repeats the 1,776-frame route from the gate to the upper
  terrace via the statue head and both ladders. The uninterrupted run
  reaches the same playable area and preserves Reloaded’s final state
  byte for byte. PCSX2 matches cycles and HUD, with eight of its 16
  saved-state members differing, including EE RAM.
  [C547](../evidence/gow1-athens-fortress-high-ladder.json).
  In C548, the same attacks lower the second pillar. The successful first
  climb in PCSX2 uses a wait and adjusted steering. From there the same
  inputs reach the roof and the second ballista’s R2 prompt. The
  uninterrupted 984- and 1,104-frame
  replays also reach the roof. Reloaded’s state matches the segmented run
  byte for byte. PCSX2 matches the final cycles, with ten saved-state
  members differing and health of 13 and 11. The patrol interrupted the
  attempt to ready the ballista in this run.
  [C548](../evidence/gow1-athens-fortress-rooftop.json).
  In C549, restarting after the rooftop defeat returns to the statue head
  with 30 health in PCSX2. Both runtimes spend 1,500 orbs to upgrade the
  Blades of Chaos to level 2 and activate Rage after dismissing the tutorial.
  The 3,672-frame combat replay clears the patrol. The same inputs fire
  the second ballista, set the rope, and grab it with a forward double jump.
  The shared 2,244-frame uninterrupted run also reaches the rope fight and
  preserves Reloaded’s whole state. PCSX2 matches the final cycle, with ten
  saved-state members differing and health of 31 in the segmented run and
  41 in the uninterrupted run. The landing, door and save remain open.
  [C549](../evidence/gow1-athens-second-ballista.json).
  In C550, analog-stick trials started after the grab end in a fall in
  both profiles. A preemptive Square and Circle sequence throws an enemy
  in each. The resulting states reload to attempt the far-side platform.
  The door and save remain open. [C550](../evidence/gow1-athens-rope-combat.json).
  C552 checks all 384 frames of each vertical and diagonal trial against
  Reloaded’s SIO2 responses and the active PCSX2 movie. Both profiles show
  defeat. Two later checkpoints reload in their respective runtimes to
  compare the next approach. [C552](../evidence/gow1-athens-rope-input.json).
  C714 retains states after further rope combat. Both reopen for
  240 frames, and another guard approaches in each. The far platform
  and next save remain open. [C714](../evidence/gow1-athens-rope-frontier-c714.json).
  In C722, PCSX2 reaches the rope anchor, climbs down the ladder and
  reopens on the floor next to the green chest. Reloaded reopens on
  the rope with the grab already in progress. The hold persists under
  neutral input. The Reloaded crossing and the next save remain open.
  [C722](../evidence/gow1-athens-ladder-c722.json).
  In C724, alternating the horizontal stick breaks the hold in Reloaded.
  Kratos reaches the rope anchor, transfers to the ladder with Cross and
  reaches the floor. Both runtimes open the green chest with the same
  approach and R2 inputs, and both reach 100 health after reopening in
  fresh processes. The controls without R2 stay at 58 in Reloaded and 30 in
  PCSX2. The next door, a new save and full state comparison remain open.
  [C724](../evidence/gow1-athens-rope-response-c724.json).
  In C727, the same approach and R2 display the reinforced door hint in
  both runtimes. The movement controls preserve the scene without the
  hint. The dialog survives a checkpoint reload and Cross dismisses it.
  [C727](../evidence/gow1-athens-reinforced-door-c727.json).
  In C728, both runtimes lift the side gate with the same R2 taps, cross
  it and return to the first ballista. Holding R2 and pulling the stick
  down fires at the reinforced door and starts the minotaur cutscene.
  Holding R2 alone leaves the door intact. The post-cutscene checkpoints
  reopen near the ballista with the memory cards unchanged. The fight, a
  new in-game save and state and timing equivalence remain open.
  [C728](../evidence/gow1-athens-gate-ballista-c728.json).
  In C732, the second shot produces red orbs near the minotaurs in both
  runtimes. The third ends at 100 health in Reloaded and 95 in PCSX2.
  The same run with two evades reaches the ladder landing at 100 health
  in both. Without the evades, both remain in the corridor.
  Jumping with Cross reaches the base of the ladder in both runtimes.
  Fresh resumes preserve 100 health and both memory cards. The same route
  from the base reaches the soldiers in the lower corridor. The exterior
  and next save remain open. [C732](../evidence/gow1-athens-minotaur-passage-c732.json).
  C737 resumes before the fork. The stick is held left for 31 frames in
  Reloaded and 38 in PCSX2. Both reach the main hallway at 100 health,
  then use the same walking inputs to reach the ladder and green chest.
  After jumping and moving to the left of the ladder, both checkpoints
  reopen for 120 frames with 100 health and unchanged memory cards.
  The exterior, bridge and next save remain open.
  [C737](../evidence/gow1-athens-main-hall-c737.json).
  C741 follows the lower corridor. Walking with three rolls brings both
  runtimes to the same gate with an R2 prompt and 97/98 health. Both
  checkpoints reopen for 120 frames with unchanged memory cards. Crossing
  the gate and reaching the next save remain open. [C741](../evidence/gow1-athens-exit-gate-c741.json).
  In C744, advancing during the R2 pulses and rolling for the first time
  174 frames after resuming takes Reloaded and PCSX2 through the gate.
  Both reopen outside for 120 frames with unchanged memory cards. The bridge
  and next save remain open. [C744](../evidence/gow1-athens-courtyard-crossing-c744.json).
  C747 resumes in the main hallway from C737. Matching inputs take Reloaded
  and PCSX2 down the shaft at the second ladder, along the lower corridor
  and out onto the terrace. Both checkpoints reopen. The cutscene begins
  in both runs with movement toward the center. The neutral control stays
  on the terrace for 120 frames. Both memory cards remain unchanged. The
  C747 replays stop during the cutscene.
  [C747](../evidence/gow1-athens-lower-ladder-c747.json).
  C748 ends the cutscene, crosses the bridge and reaches the lookout altar
  in *The Road to Athens* in both runtimes. Each writes slot 4 on a memory
  card copy. Both load both saves from the menu in fresh processes and
  return to the altar. All reads and cancel controls preserve the cards.
  [C748](../evidence/gow1-road-to-athens-save-c748.json).
  C753 resumes the same save in both runtimes. Both finish the Ares
  cutscene, descend the side stairs and reproduce the impact that closes
  the gate behind Kratos. The checkpoints reopen in the Minotaur room
  and advance 360 frames with neutral input, preserving the cards.
  [C753](../evidence/gow1-athens-minotaur-room-c753.json).
  In C754, stepping on the floor switch raises the gate in both runtimes.
  The beam hits the Minotaur at the switch in Reloaded and the one on the
  right in PCSX2. Reloaded crosses and resumes in the passage. PCSX2
  remains in the room. The difference also appears in a single process
  per runtime. Both controls without the spell stay on the room side.
  [C754](../evidence/gow1-athens-pressure-plate-c754.json).
  C758 compares the analog approach from frame 7906 with no buttons
  pressed. In saves at frames 8492 and 8493, the health field drops
  from 100 to 98 in PCSX2 and stays at 100 in Reloaded. Delaying
  movement by 16 frames leaves both health fields at 100 in the
  frame-8506 save. The cause and crossing with the delayed input
  remain open. [C758](../evidence/gow1-athens-approach-c758.json).
  C759 keeps the 16-frame delay in the full input sequence. Both
  replays end with 97 on the health meter and the final captures put
  both on the room side. A PCSX2 variation shows the gate open at
  frame 8928 and closed at 8976. Both the jump and the second cast
  from that checkpoint reach the closed gate.
  [C759](../evidence/gow1-athens-gate-replay-c759.json).
  In C762, PCSX2 shatters one Minotaur and opens the magic chest.
  Kratos returns to the switch with the enemy approaching. The
  landing in the control run guides the cast timing in the jump and
  dodge trials. Both end on the room side.
  The checkpoint by the switch reopens with the card preserved.
  [C762](../evidence/gow1-athens-minotaur-lure-c762.json).
  In C764, PCSX2 shatters the second original Minotaur and a replacement
  appears near the gate. A resumed run completes the Circle finisher
  and preserves the card. [C764](../evidence/gow1-athens-replacement-c764.json).
  C766 resumes PCSX2 after the finisher, petrifies the Minotaur on the
  switch and crosses the gate along two paths. In the control with the
  same movement and no spell, Kratos stays on the room side of the gate. The
  checkpoint reopens beside the health chest with the card preserved.
  PCSX2 reaches the same archway Reloaded reached in C754 and continues
  onto the street. Timing comparison at this passage and the next save
  remain open.
  [C766](../evidence/gow1-athens-reference-crossing-c766.json).
  In C767, the same input takes both runtimes from the archway to the
  colonnade. The neutral controls stay at the archway. By the archers,
  health ends at 100 in Reloaded and 93 in PCSX2. Adding L1 keeps
  Reloaded at 100 and brings PCSX2 to 98. On the route through the
  middle of the street, both reach the first Gorgon with 94 health.
  Paired captures show different Gorgon actions during the approach
  and fight. [C767](../evidence/gow1-athens-paired-street-c767.json).
  In two C771 trials, alternating the analog stick breaks petrification
  in Reloaded. Both runtimes reach the arched door. PCSX2
  enters the building. In Reloaded, the escape variant keeps Kratos alive
  on the steps. [C771](../evidence/gow1-athens-gorgon-recovery-c771.json).
  In C773, the same backward roll and movement return both to the street.
  Both reach the armored Minotaurs and resume combat in fresh processes
  with the same retreat and guard sequence.
  [C773](../evidence/gow1-athens-armored-minotaurs-c773.json).
  In C775, Cross confirms the same Gorgon immunity notice in both runtimes.
  Both reach a view of the roadblock. PCSX2 breaks through the planks and
  resumes below. Reloaded retains a checkpoint before dying in combat.
  [C775](../evidence/gow1-athens-immunity-roadblock-c775.json).
  In C776, alternating the analog stick frees Kratos from petrification in
  Reloaded. Strikes break the planks with the same dodge sequence as the
  control. A fresh process reaches the lower area already observed in PCSX2.
  [C776](../evidence/gow1-athens-roadblock-crossing-c776.json).
  In C777, Reloaded grabs the first rope with two Cross presses,
  dismisses the tutorial, swings with Circle and reaches the second rope.
  Fresh processes resume on the second rope and on the street beyond it.
  The run reaches the road in front of the stairs.
  [C777](../evidence/gow1-athens-rope-crossing-c777.json).
  In C778, PCSX2 breaks through the right end of the roadblock and grabs
  the first rope with two Cross presses. From the first rope to the
  Athens Town Square entrance, both runtimes use the same inputs relative
  to their own checkpoints. Both reach the first Cyclops.
  A shorter PCSX2 replay of the roadblock opening matches eight of nine
  captures. The remaining image differs by 26 pixels.
  [C778](../evidence/gow1-athens-town-square-c778.json).
  In C781, both runtimes show the Circle prompt above the first Cyclops and
  reopen during the fight in fresh processes. With one Circle press after
  approaching, Reloaded grabs a smaller character. The seven captures in
  that replay pair match in PCSX2.
  [C781](../evidence/gow1-athens-cyclops-c781.json).
  In C782, the same 3,120-frame sequence from each runtime's own checkpoint
  reaches the wave with two active Cyclopes. The states reopen in that wave
  in fresh processes. Separate tests capture the Medusa's Gaze beam in both
  runtimes.
  [C782](../evidence/gow1-athens-cyclops-wave-c782.json).
  In C783, both runtimes clear the wave and the fire barrier at the exit
  disappears. Both cross the corridor, climb the stairs from the mural room
  and reach the first exterior balcony. Corridor inputs match relative to
  the separate checkpoints. The climb uses route-specific inputs.
  [C783](../evidence/gow1-athens-square-exit-c783.json).
  In C787, both reach the lower courtyard after the jump and climb the
  ladder back to the original balcony. The 276-frame replay uses matching
  relative inputs and records the same 1,357,953,120 EE cycles between saved
  states.
  [C787](../evidence/gow1-athens-balcony-recovery-c787.json).
  In C789, ten replays with matching relative inputs take both runtimes
  from the balcony jump to the save menu. Each runtime writes *Athens
  Town Square* on a card copy. In fresh processes without savestates,
  each loads the card written by the other from the menu and returns to
  the same save point.
  [C789](../evidence/gow1-athens-balcony-save-c789.json).
  In C790, both descend to the square, accept the key and return to
  gameplay with matching inputs. The neutral control stays in the scene,
  and declining dismisses the question and returns to the square. On a
  separate path across the right balcony, R2 shows the locked hatch
  before the key. Checkpoints preserve the square and hatch branches.
  [C790](../evidence/gow1-athens-square-key-c790.json).
  In C793, both return through the corridor with the key and enter the
  shielded-guard fight in the mural room. After 560 frames, the neutral
  controls end with 94/88 health, and the attack runs end with 98/100 on
  Reloaded and PCSX2. After another 780 frames of attacks, both checkpoints
  still show combat. The stairs and the hatch with the key remain open.
  [C793](../evidence/gow1-athens-mural-shields-c793.json).
  In C794, matching inputs take both runtimes to the Gorgon landing.
  After runtime-specific alignment, the same two jumps cross the gap
  between the balconies. The stick-only variant descends into the lower
  courtyard in both. Later jumps with a changed approach yield different
  outcomes. The retained checkpoints support further validation of the
  hatch.
  [C794](../evidence/gow1-athens-key-balcony-crossing-c794.json).
  In C796, both return to the save balcony and reach the hatch. The R2
  control displays the key confirmation, and declining leaves the lock
  in place. After accepting, approaching the handle and using the same
  R2 pulses opens the lid. Walking into the opening takes both to the
  gate in the lower passage.
  [C796](../evidence/gow1-athens-key-hatch-c796.json).
  In C797, R2 raises both gates in each runtime. No-R2 controls keep
  the gates shut. Matching inputs pass the second gate and reach the
  staircase. Each runtime writes *Tunnel Passage* on a card copy, loads
  the other runtime's card through the title menu in a fresh process, and
  returns to the save point. The staircase is retained as a resume point.
  [C797](../evidence/gow1-athens-tunnel-passage-c797.json).
  In C799, both runtimes enter *Rooftops of Athens*, climb the ivy, and
  show the double-jump tutorial. One Cross press dismisses the tutorial
  while Kratos stays on the wall. Matching stick input and two Cross
  presses then clear the gap to the opposite ivy in both runtimes. The
  variant with closer presses and a longer stick hold ends in the
  courtyard. The opposite ivy is the resume point.
  [C799](../evidence/gow1-athens-rooftops-c799.json).
  In C802, both climb the opposite wall. With matching stick input and
  the same first Cross press, the second press reaches higher on the
  right-side wall. Both runtimes resume there and climb, with cards
  preserved. [C802](../evidence/gow1-athens-second-wall-jump-c802.json).
  In C804, both runtimes double-jump from the upper ivy to the rooftop
  with the chests. The control with matching stick input and one Cross
  press reaches the ivy below the rooftop. Fresh processes resume from
  the landing checkpoints and enter the room with matching commands.
  The input cards remain intact. [C804](../evidence/gow1-athens-upper-landing-c804.json).
  In C806, four matching input sequences cover the enemy introduction,
  the return of control, and the start of combat in both runtimes. Health
  reads 73 in both when control returns. At the end of the combat sample,
  it reads 62 in Reloaded and 63 in PCSX2. The final captures show the barrier.
  [C806](../evidence/gow1-athens-rooftop-encounter-c806.json).
  In C810, Metal with the CRT fix repeats the C806 fight entry with
  identical cycles, EE RAM, and HUD values. From each runtime's own fight
  state, three matching input sequences cover 1,990 frames per side.
  Dodges bring Kratos closer to the chest. The selected captures show it
  closed and the fight still underway. The final states record 27 health
  in Reloaded and 42 in PCSX2. Clearing the fight and reaching the next save
  remain open. [C810](../evidence/gow1-athens-rooftop-fight-c810.json).
  In C811, both of C810's final states reopen in fresh processes. With
  a separate approach on each runtime, the captures show Kratos beside
  the closed chest during combat. The selected continuation states record
  23 health in Reloaded and 41 in PCSX2. The cards retain their hashes.
  Opening the chest and leaving the room remain under validation.
  [C811](../evidence/gow1-athens-rooftop-chest-c811.json).
  In C812, both runtimes return to C804's outside landing before the
  encounter. Matching movement and sustained R2 presses open the green
  chest, increasing health from 73 to 100, and then the blue chest, with
  magic visibly replenished on the HUD. The retained states are outside
  the room. [C812](../evidence/gow1-athens-rooftop-supplies-c812.json).
  In C813, both runtimes reopen those states, enter the room, and pass
  the cinematic with 100 health. Matching schedules cover 3,396 combat
  frames per runtime. Both show Poseidon's Rage. The first combat segment
  ends with hit counters of 10 in Reloaded and 32 in PCSX2. The final
  states record 82 and 100 health, respectively. Enemies remain active
  in the captures. Leaving the room and reaching the next save remain
  open. [C813](../evidence/gow1-athens-recharged-fight-c813.json).
  In C814, both states reopen during combat. In Reloaded, Kratos leaves
  the corner by the barrier and reaches the foot of the wooden stairs.
  With matching ascent inputs from each runtime's position, PCSX2
  shows Kratos on the stairs while Reloaded returns to the foot after
  the jump. The checkpoints and test cards are retained.
  [C814](../evidence/gow1-athens-wraith-grabs-c814.json).
  In C815, Reloaded goes around the foot of the stairs and climbs.
  The following segment repeats 468 frames of controls from each
  runtime's position. Both reach the upper landing and continue to the
  opening by the torch using separately adjusted movement. The retained
  states record 69 health in Reloaded and 98 in PCSX2, with the cards
  preserved. [C815](../evidence/gow1-athens-stair-landing-c815.json).
  In C823, the double-jump sequence crosses the low wall by the torch and
  returns to the arena floor in both runtimes. In the walking sequence,
  Kratos stays next to the low wall. The approach with R2 ends with the chest
  shut and less health in both. The retained checkpoints precede that
  attempt and preserve the cards and each runtime's starting health.
  [C823](../evidence/gow1-athens-torch-opening-c823.json).
  In C827, PCSX2 reaches the left side of the chest with the shared
  415-frame input plan. Reloaded reaches the right side after adjusting
  its direction. The chest remains shut and the fight continues. The
  selected checkpoints retain 47 health in Reloaded and 93 in PCSX2,
  with the cards preserved. [C827](../evidence/gow1-athens-rooftop-route-c827.json).
  C840 reopens the two checkpoints and runs the same combat inputs for
  760 frames. Health ends at 26 in Reloaded and 84 in PCSX2. The captures
  show the fight in progress.
  [C840](../evidence/gow1-athens-rooftop-combat-c840.json).
  In C844/C845, both runtimes resume the C815 landing checkpoints and
  use three shared sequences to descend the stairs to the lower floor.
  The retained states preserve 63 and 97 health and intact cards.
  Clearing the exit and reaching the next save remain pending.
  [C844/C845](../evidence/gow1-athens-rooftop-descent-c845.json).
  In C853, the same input sequence breaks the wooden boards in the
  alcove beside the torch on both runtimes. The chest is exposed while
  enemies remain active. Both new checkpoints preserve their memory cards.
  [C853](../evidence/gow1-athens-side-alcove-c853.json).
  In C857, the shared input sequence takes Reloaded to the green chest
  by the active barrier. PCSX2 stays at the alcove. Both cards are preserved,
  and the Reloaded checkpoint is retained for the next replay. Clearing
  the exit and reaching the next save remain open.
  [C857](../evidence/gow1-athens-hall-gate-c857.json).
  In C859, an alternate shared route takes both runtimes out of the alcove
  and into the hall by the barrier. The fight continues. Both checkpoints
  and cards are preserved. [C859](../evidence/gow1-athens-niche-exit-c859.json).
  In C865, Reloaded opens the green chest and recovers from 41 to 100 health.
  PCSX2 reaches the chest with active enemies and ends at 74 health. Both
  states are retained. Opening the chest in the reference, the barrier,
  and the next save remain open. [C865](../evidence/gow1-athens-green-chest-c865.json).
  In C869, the same diagonal jump from the C815 checkpoints takes
  Kratos from the torch landing to the upper arena in both runtimes.
  The captures show the Cyclops fall in Reloaded. Enemies remain active in
  PCSX2 and the Cyclops defeat remains unconfirmed in the reference.
  Both checkpoints and memory cards are preserved. Clearing the exit and
  reaching the next save remain open. [C869](../evidence/gow1-athens-upper-arena-c869.json).
  In C870, both runtimes resume combat with the same input sequence and
  return from the upper arena to the torch landing with the same
  diagonal jump. The next leg reaches the stairs in both. The checkpoints
  on the way down preserve the memory cards. [C870](../evidence/gow1-athens-rooftop-stairs-c870.json).
  In C871, the same descent takes both runtimes to the lower floor with
  active enemies. Reloaded reaches the still-red barrier. PCSX2 shows the
  barrier before the final approach and combat at the foot of the stairs
  in the last capture. Clearing the exit and reaching the next save remain
  open. [C871](../evidence/gow1-athens-lower-exit-c871.json).
  In C872, the same 610-frame input sequence takes both runtimes to the
  archer on the stairs. In a later replay, the PCSX2 state at frame 43,788
  shows the main doorway clear of the barrier. The Reloaded checkpoint
  preserves combat on the stairs. Crossing the doorway and reaching the
  next save remain open. [C872](../evidence/gow1-athens-archer-c872.json).
  In C873, Reloaded repeats the 610-frame combat input that released
  the barrier in PCSX2 and also shows the doorway clear. With individually
  adjusted approaches, both cross the doorway in gameplay and reach the
  exterior path. Both checkpoints and memory cards are preserved. The next
  save remains open. [C873](../evidence/gow1-athens-barrier-crossing-c873.json).
  In C874, both runtimes reach the exterior bridge, use the same double-jump
  timing and land on the stone platform beyond the first gap. The checkpoints
  preserve the memory cards. [C874](../evidence/gow1-athens-first-bridge-gap-c874.json).
  In C875, holding forward for 52 additional frames lets Reloaded attach
  to the vines on the first pillar. The PCSX2 replays end in a fall. The
  continuation uses a checkpoint on the vines in Reloaded and the stone
  platform checkpoint in PCSX2. The next save remains open.
  [C875](../evidence/gow1-athens-first-vines-c875.json).
  In C876, PCSX2 advances to the edge and reaches the upper vines with a
  double jump. Reloaded retains its position on the lower patch.
  [C876](../evidence/gow1-athens-pillar-grip-c876.json).
  In C877, Reloaded starts from the C874 platform, adjusts its approach
  left and reaches the same upper patch with 24 frames between the two
  Cross presses at the platform edge, as in PCSX2. One balcony attempt in
  PCSX2 returns to the vines and another ends in a fall. Both upper
  checkpoints preserve the memory cards. The balcony and the next save
  remain open.
  [C877](../evidence/gow1-athens-upper-vines-c877.json).
  In C878, the same input takes both runtimes around the right side of
  the first pillar. The jump with a backward lead-in ends in a fall in
  both. [C878](../evidence/gow1-athens-pillar-faces-c878.json).
  In C879, both reach the edge side-on. Holding right through a double
  jump with 22 frames between Cross presses takes both to the vines on
  the second pillar. The checkpoints preserve both memory cards.
  [C879](../evidence/gow1-athens-second-pillar-c879.json).
  In C880, the climb and upper traverse leave both runtimes on the arrival
  face. The lower vines take PCSX2 around to the side that faces the bridge.
  [C880](../evidence/gow1-athens-second-pillar-rim-c880.json).
  In C881, Reloaded repeats the lower route to the same side. PCSX2
  crosses the gap, grabs the lip and climbs onto the bridge. The initial
  jump in Reloaded ends in a fall and the delayed trial stays on the
  vines. The checkpoints preserve the memory cards.
  [C881](../evidence/gow1-athens-broken-bridge-c881.json).
  In C882, Reloaded climbs for less time, moves the jump inputs 59 frames
  earlier, grabs the lip and climbs onto the bridge. PCSX2 follows the road
  and enters the save-point building. Both memory cards remain intact.
  Reloaded records 24 interpreted VU1 calls on the bridge and road.
  [C882](../evidence/gow1-athens-east-road-c882.json).
  In C883, Reloaded enters the same room. In PCSX2, breaking the barrels
  gives access to the save point. R2 opens the confirmation and Cross
  opens the selection for memory card 1. The card keeps its input hash.
  [C883](../evidence/gow1-athens-rooftops-altar-c883.json).
  In C884, PCSX2 writes the first slot on a memory-card copy. A new
  Reloaded process loads *Treasure Room* through the menu and returns to
  the same save point. In C886, Reloaded writes to a second copy and a
  new PCSX2 process loads it through the menu and returns to the same
  beam. Both authored cards retain their hashes during loading.
  [C884](../evidence/gow1-athens-treasure-room-save-c884.json) ·
  [C885](../evidence/gow1-athens-native-save-approach-c885.json) ·
  [C886](../evidence/gow1-athens-treasure-room-reciprocal-c886.json).
  With that card, Reloaded dismisses the save confirmation with Cross
  and breaks the vases to reach the ladder. PCSX2 goes around the vases
  and lines up from the right. In C898, both climb through the same hatch
  and reach the roof. The checkpoints preserve the test card.
  [C897/C898](../evidence/gow1-athens-treasure-ladder-c898.json).
  In C899, both attack on the rooftop with the same inputs. Final health
  differs. In separate replays from the same starting checkpoints, both
  return to the foot of the ladder and preserve the card.
  [C899](../evidence/gow1-athens-treasure-roof-return-c899.json).
  In C900, both cross the room with the same inputs. Reloaded goes back
  outside through the entrance used in C882. PCSX2 stops inside beside
  the vases. The checkpoints preserve the card.
  [C900](../evidence/gow1-athens-treasure-room-entrance-c900.json).
  In C901, PCSX2 breaks the vases and leaves through the same door. Both
  reach the bridge crest under fire. Reloaded keeps a checkpoint on the
  bridge, and PCSX2 continues to the courtyard. Card hashes are unchanged.
  [C901](../evidence/gow1-athens-archers-bridge-c901.json).
  In C902, Reloaded reaches the same courtyard. Both use the same R2
  sequence to grip and release the ballista. Both checkpoints remain next
  to the cart.
  [C902](../evidence/gow1-athens-ballista-grip-c902.json).
  In C903, both use matching R2 and analog-stick sequences to move the
  ballista across the courtyard to the corridor entrance. The checkpoints
  preserve the memory card. [C903](../evidence/gow1-athens-ballista-transport-c903.json).
  In C904, crossing the doorway triggers the kick tutorial. With R2 and
  Cross, both send the cart down the ramp and end beside it.
  [C904](../evidence/gow1-athens-ballista-corridor-c904.json).
  In C905, PCSX2 walks through the right-hand opening to the side door
  and stands on the platform. Reloaded passes the barrel, crosses the
  same opening, and reaches the center aisle. The cart stays in the
  corridor in these runs.
  [C905](../evidence/gow1-athens-rotation-chamber-c905.json).
  In C906, twenty R2 presses seven frames apart partly raise the side door
  in both runtimes. The door lowers after the sequence ends.
  [C906](../evidence/gow1-athens-helmet-door-lift-c906.json).
  In C907, eighty presses six frames apart open the door and trigger the
  first wave in both runtimes. The combat replay shows defeat in PCSX2
  and an active fight in Reloaded. The opening checkpoints preserve the
  card. Victory and rotation remain under validation.
  [C907](../evidence/gow1-athens-helmet-door-encounter-c907.json).
  In C908, the same retreat inputs keep Kratos alive in both runtimes.
  In a separate replay from the handles, both open the door again, jump
  inside the chamber and see the R2 prompt. Both checkpoints preserve
  the initial health values and the card.
  [C908](../evidence/gow1-athens-helmet-side-room-c908.json).
  C909 tests R2 just after resuming inside the chamber. C910 moves the
  input earlier to the entry. Enemies remain active in both cases. A
  separate C909 fight shows the screen fading red in Reloaded, while
  PCSX2 is still fighting. Lever actuation and rotation remain open.
  [C909/C910](../evidence/gow1-athens-helmet-lever-probes-c910.json).
  In C912, both resume from the corridor entrance and hold R2 to push the
  ballista down the ramp to the corner. The same left adjustment, forward
  push, and right-turn attempt end against the corridor wall.
  [C911/C912](../evidence/gow1-athens-ballista-corner-c912.json).
  In C913, the same backing and alignment inputs move the ballista away
  from the wall and center it on the landing in both runtimes. The attack
  replay shows Kratos entering on foot while the cart stays in the corridor.
  [C913](../evidence/gow1-athens-ballista-central-landing-c913.json).
  In C914, both pull away from the far wall again and move the ballista
  sideways through the doorway. The longer input shows the cart on the
  chamber side near the entrance. [C914](../evidence/gow1-athens-ballista-doorway-c914.json).
  In C915, interior captures show the ballista inside the rotation
  chamber in both runtimes. C916 approaches the plate along the left
  side. The final checkpoints stop short of the plate, which remains
  visibly clear. [C915/C916](../evidence/gow1-athens-ballista-chamber-c916.json).
  In C917, a lateral adjustment and forward movement place the ballista
  base over the disk in both runtimes. The ballista stays on the plate
  after release. Lever actuation and rotation are still under validation.
  [C917](../evidence/gow1-athens-ballista-on-plate-c917.json).
  The C918/C919 samples with the ballista on the plate leave the door opening
  unconfirmed. C920 restarts at the handle with the plate empty, reproduces
  Poseidon's Rage and retains checkpoints with combat in progress.
  [C918–C920](../evidence/gow1-athens-helmet-wave-c920.json).
  In C921, the green Treasure Room chest restores health from 24 to 100
  in both runtimes. The checkpoints support replaying the route to the
  rotation chamber with full health and the test cards intact.
  [C921](../evidence/gow1-athens-treasure-refill-c921.json).
  C922 crosses the archers' bridge with the same inputs and retains a
  checkpoint by the first ballista, with 100 health in Reloaded and 98 in
  PCSX2. [C922](../evidence/gow1-athens-refilled-bridge-c922.json).
  C923 reproduces the transport, the Kick instruction and the ballista's
  descent down the ramp while preserving those health values.
  [C923](../evidence/gow1-athens-refilled-ramp-c923.json).
  C924 preserves health through entry into the rotation chamber. Reloaded
  retains a checkpoint in the center aisle and PCSX2 at the handle. The
  plate is empty in both. [C924](../evidence/gow1-athens-refilled-chamber-c924.json).
  C925 opens the door and resumes the fight from intermediate states. The
  final pair retains 76 health in Reloaded and 89 in PCSX2 with enemies
  active. Victory and rotation remain under validation.
  [C925](../evidence/gow1-athens-refilled-combat-c925.json).
  C926 resumes these states and executes two identical combat sequences in
  both runtimes. The final samples show a clear area around Kratos, with
  80 health in Reloaded and 90 in PCSX2.
  [C926](../evidence/gow1-athens-legionnaire-waves-c926.json).
  C927 preserves access to the open doorway. Reloaded reaches the lever and
  shows the R2 prompt on approach. PCSX2 stops by the doorway.
  [C927](../evidence/gow1-athens-post-combat-door-c927.json).
  C928 confirms entry to the side room in both runtimes. The lever retains
  its prior position in the samples of the R2 probe.
  [C928](../evidence/gow1-athens-side-room-switch-c928.json).
  In C929, R2 on approach turns the empty plate and lowers the ladder in
  Reloaded. The lever stays in its initial position in the PCSX2 samples.
  Both repeated PCSX2 approaches have matching stops, common captures and
  32 MiB of EE RAM across C927 and C929. The GS, SPU2 and internal
  structures state members differ.
  [C929](../evidence/gow1-athens-empty-turntable-c929.json).
  C930 centers Kratos between the tracks in PCSX2. R2 turns the empty
  plate and lowers the ladder. Both runtimes retain checkpoints with the
  ladder lowered. [C930](../evidence/gow1-athens-turntable-reference-c930.json).
  With a second R2 press, C931 reproduces the empty plate turning back and
  the ladder retracting. [C931](../evidence/gow1-athens-turntable-reset-c931.json).
  With the same inputs, both runtimes return to the ballista in the
  corridor, move it through the doorway and reach the edge of the plate.
  Health stays at 80 in Reloaded and 90 in PCSX2.
  [C932](../evidence/gow1-athens-return-to-ramp-c932.json) ·
  [C933](../evidence/gow1-athens-ballista-return-c933.json) ·
  [C934](../evidence/gow1-athens-ballista-near-reset-disc-c934.json).
  C935 moves the ballista farther onto the ring and preserves Kratos
  beside the lever in both runtimes. The lever stays at rest in the samples.
  [C935](../evidence/gow1-athens-loaded-disc-lever-approach-c935.json).
  After C936's lateral adjustments, the approach from the entrance
  activates the lever in C937. The plate turns with the ballista and the
  ladder descends in both runtimes. The checkpoints resume after the first
  loaded turn.
  [C936](../evidence/gow1-athens-loaded-lever-alignment-c936.json) ·
  [C937](../evidence/gow1-athens-first-loaded-turn-c937.json).
  C938 preserves the approach to the turned ballista. In C939, R2 at the
  first prompt lets both runtimes park it in the hall, with a visible gap
  between the base and the plate. C940 turns the empty plate back and
  retracts the ladder in both runtimes.
  [C938](../evidence/gow1-athens-turned-ballista-approach-c938.json) ·
  [C939](../evidence/gow1-athens-ballista-off-disc-c939.json) ·
  [C940](../evidence/gow1-athens-empty-disc-with-cart-parked-c940.json).
  C941 moves the ballista toward the center of the plate with the
  orientation from the first turn. In C942, the plate turns and the
  ladder descends in both runtimes. In Reloaded, the ballista now
  points along the hall. In PCSX2, it stays transverse with this placement.
  [C941](../evidence/gow1-athens-ballista-reloaded-c941.json) ·
  [C942](../evidence/gow1-athens-second-loaded-turn-c942.json).
  C943 captures the transverse bolt in PCSX2 with the door in view
  and aligns the Reloaded ballista in the hall.
  [C943](../evidence/gow1-athens-ballista-alignment-probe-c943.json).
  In C944, the Reloaded shot opens the reinforced door and reveals the
  stairs. The PCSX2 control returns to C941 and moves the base farther
  onto the plate. That checkpoint is preserved for another lever operation.
  [C944](../evidence/gow1-athens-reloaded-door-and-reference-seat-c944.json).
  In C945, the front-side lever approach from the adjusted placement
  turns the ballista with the plate in PCSX2. The hall frames confirm
  the bolt's direction. Reloaded reaches the foot of the open door's stairs.
  [C945](../evidence/gow1-athens-reference-turn-after-reseat-c945.json).
  In C946, PCSX2 aligns the ballista and opens the same door with a shot.
  Reloaded crosses the arch and reaches the torch-lit corridor to the right.
  [C946](../evidence/gow1-athens-ballista-door-both-runtimes-c946.json).
  In C947, PCSX2 crosses the open arch into the inner passage.
  Reloaded continues through the torch-lit corridor. Both continuation
  states are beyond the door.
  [C947](../evidence/gow1-athens-paired-arch-crossing-c947.json).
  In C948, PCSX2 reaches the end of the torch-lit corridor and
  Reloaded goes around the inner bend until the blue chamber is visible.
  [C948](../evidence/gow1-athens-inner-corridors-c948.json).
  In C949, both reach the room and open the central mural inscription
  with R2. In C950, the same controls dismiss it and trigger the Zeus
  cutscene. In C951, both acquire Zeus's Fury and confirm with Cross
  to reach the tutorial. The continuation states retain 80 health in
  Reloaded and 90 in PCSX2.
  [C949](../evidence/gow1-athens-zeus-mural-c949.json) ·
  [C950](../evidence/gow1-athens-zeus-scene-c950.json) ·
  [C951](../evidence/gow1-athens-zeus-fury-award-c951.json).
  In C954, the end of the cutscene opens the doorway and returns control
  in both runtimes. Holding the stick through the camera change makes both
  cross and return. In C956, shortening the vertical input from 83 to 47
  frames leaves both outside. The aim tutorial appears in both and remains
  in the continuation states.
  [C954](../evidence/gow1-athens-zeus-door-control-c954.json) ·
  [C956](../evidence/gow1-athens-zeus-aim-tutorial-c956.json).
  In C957, L2 alone and L2 with Square produce six matching captures in
  each runtime while the tutorial is open. In C958, after confirming with
  Cross, L2 starts aiming. Adding Square produces a visible bolt and
  shortens the blue meter in both. The continuation states retain the
  post-cast state with the hit counter at zero. The bridge encounter
  remains open.
  [C957](../evidence/gow1-athens-zeus-aim-confirm-c957.json) ·
  [C958](../evidence/gow1-athens-zeus-first-cast-c958.json).
  In C959, both leave the courtyard through the lit doorway and reach the
  descending corridor. In C961, that route returns to the ballista hall.
  In C962, exploring the other side of the courtyard reveals the red
  barrier. Both jump over the rubble ahead and reach the bridge with
  the rooftop archers and combat prompt visible.
  [C959](../evidence/gow1-athens-zeus-exterior-c959.json) ·
  [C961](../evidence/gow1-athens-ballista-hall-return-c961.json) ·
  [C962](../evidence/gow1-athens-zeus-archer-bridge-c962.json).
  In C963, the aim-only controls keep the hit counter at zero. The same
  firing schedule ends at six hits in Reloaded and two in PCSX2. Reloaded
  health stays at 80, while PCSX2 goes from 90 to 88. The C964
  continuation triggers the camera transition in both. In C965, both
  show the barrier gone and return to the bridge with the HUD. The
  checkpoints precede traversal through the open doorway.
  [C963](../evidence/gow1-athens-rooftop-archer-hits-c963.json) ·
  [C964](../evidence/gow1-athens-archer-transition-c964.json) ·
  [C965](../evidence/gow1-athens-archer-gate-cleared-c965.json).
  In C966, both return through the courtyard, jump over the rubble, and
  reach the Zeus room doorway with the blue floor. PCSX2 enters. In C968,
  Reloaded aligns stick input with the center of the doorway and enters
  the same room. PCSX2 resumes inside it. The input cards stay intact.
  The passage shown opening in the cutscene is to the right of the Zeus room.
  [C962](../evidence/gow1-athens-zeus-archer-bridge-c962.json) ·
  [C966](../evidence/gow1-athens-archer-bridge-return-c966.json) ·
  [C968](../evidence/gow1-athens-courtyard-door-c968.json).
  In C970, both reach the doorway shown in the cutscene, with the pots on
  the left and the column on the right. In C971, both cross the threshold
  and advance through the inner corridor.
  [C970](../evidence/gow1-athens-cleared-gate-c970.json) ·
  [C971](../evidence/gow1-athens-cleared-passage-c971.json).
  In C973, PCSX2 breaks the cracked wall. Reloaded ends with the wall
  standing after a different approach. The comparison still needs
  matched position and hit timing.
  [C973](../evidence/gow1-athens-chamber-wall-c973.json).
  At the other end of the bridge, C975 and C976 reach the beam and open
  the slot list. In C977, both save at *Treasure Room* on card copies
  and load one another's save from the title menu.
  [C975](../evidence/gow1-athens-save-fork-c975.json) ·
  [C976](../evidence/gow1-athens-save-beam-c976.json) ·
  [C977](../evidence/gow1-athens-post-archer-save-c977.json).
  In C981, both leave that save, climb the ladder and reach the roof with
  active enemies. Relative inputs match and both final states are retained,
  with different enemy positions.
  [C981](../evidence/gow1-athens-treasury-exit-c981.json).
  In C983, guarding first and jumping later takes both runtimes to the
  second roof. The same attacks break the barrier, with cards and final
  states preserved.
  [C983](../evidence/gow1-athens-next-roof-c983.json).
  In C987, the changed approach and jump timing take PCSX2 onto the third
  roof and leave Reloaded hanging from the ledge. After the next climb
  input, both are on the roof with the Minotaur active, and both states
  and cards are preserved. [C987](../evidence/gow1-athens-third-roof-c987.json).
  In C988, both petrify and shatter a Minotaur. Reloaded reaches that
  outcome with a longer spell cast and an adjusted approach before the
  strikes. Both cards remain intact. [C988](../evidence/gow1-athens-minotaur-shatter-c988.json).
  In C989, both break the stone barrier and expose the vines. The
  subsequent jumps end in falls. The retained checkpoints are at the
  opening, with both test cards intact.
  [C989](../evidence/gow1-athens-stone-barrier-c989.json).
  In C990, the same inputs take both to the ledge on the vine wall
  and, on resume, onto the opposite roof. The checkpoints are on the
  way to the blue chest and staircase. [C990](../evidence/gow1-athens-opposite-roof-c990.json).
  In C991, both open the blue chest, refill magic and ascend the ramp
  to the bridge's R2 prompt. Dialogue, the crossing and the next save
  remain open. [C991](../evidence/gow1-athens-drawbridge-approach-c991.json).
  In C992, R2 triggers the guard scene and Zeus’s Fury opens the door
  and starts lowering the bridge in both runtimes. The checkpoints sit
  during that sequence, before the crossing. [C992](../evidence/gow1-athens-drawbridge-guard-c992.json).
  In C993, the bridge lowers, both cross and both enter the two-chest
  hall with the same lateral adjustment and double jump. Both cards and
  checkpoints are preserved. [C993](../evidence/gow1-athens-drawbridge-crossing-c993.json).
  In C994, both reach the next corridor. PCSX2 shows attacks and health
  loss. Reloaded reaches the water with unchanged health and no enemies
  in the sampled images. Encounter activation remains under investigation.
  [C994](../evidence/gow1-athens-corridor-encounter-c994.json).
  C995 combines all 1,512 frames from the same hall checkpoints.
  Reloaded repeats the snapshot and three captures. PCSX2 still shows
  combat and ends at 64 health, compared with 55 in the segmented run.
  Activation from before the hall entry remains open.
  [C995](../evidence/gow1-athens-corridor-continuous-c995.json).
  C996 joins 2,760 frames from bridge lowering. With a single restore at
  the bridge, Reloaded repeats the water-room snapshot. PCSX2 shows the
  attacks and ends at 63 health. The cause remains open.
  [C996](../evidence/gow1-athens-bridge-to-corridor-c996.json).
  In C997, the earlier turn takes both into combat. A control removes
  only the initial lateral movement and keeps the encounter in Reloaded.
  Both cast Poseidon’s Rage and retain active-fight checkpoints. The
  difference on the original route still needs investigation.
  [C997](../evidence/gow1-athens-corridor-encounter-route-c997.json).
  In C998, both reach the water after resuming the fight and following the
  same dodge, jump, and advance sequence. In the lateral sequence, Reloaded
  returns to the corridor entrance and PCSX2 stays in the water. Both test
  cards remain intact. The differences in damage and pursuit, encounter
  completion, and the next save remain open.
  [C998](../evidence/gow1-athens-water-room-c998.json).
  In C999, reducing only the rightward hold duration from 277 to 90 frames
  on the C995 route changes each runtime's final state. Stops and cycles
  match C995 within each runtime. Reloaded reaches the water and PCSX2
  ends under attack. [C999](../evidence/gow1-athens-right-turn-duration-c999.json).
  C1001 adds 214 frames of forward input after the short turn and retains
  the encounter difference. Both end at 58 health. Reloaded reaches the
  water and PCSX2 shows pursuit in the corridor. Reloaded stops one EE cycle
  later than in C999. The activation condition remains open.
  [C1001](../evidence/gow1-athens-post-turn-advance-c1001.json).
  C1002 starts the first rightward input in the C1001 schedule at frame
  241, keeps its 90-frame duration and overlaps the initial forward hold
  by 35 frames. Both reach the water at 58 health. PCSX2 captures still show
  pursuit in the corridor. Reloaded stops three EE cycles later than C1001.
  Encounter activation remains open.
  [C1002](../evidence/gow1-athens-turn-onset-c1002.json).
  In C1013 and C1015, both follow the same inputs below the lift and reach
  the curved passage. The first 960-frame section has equal EE cycle
  counts. The turn through the arch differs by four cycles over 630 frames.
  [C1013](../evidence/gow1-athens-lower-corridor-c1013.json) ·
  [C1015](../evidence/gow1-athens-curved-passage-c1015.json).
  C1017 and C1018 reach the bridge and replay the Oracle scene. With the
  same inputs, Reloaded advances 456 fewer EE cycles over the 1,440-frame
  section with the scene and 197 fewer over 540 neutral frames. Both preserve
  the cards and return to the bridge view.
  [C1017](../evidence/gow1-athens-bridge-entrance-c1017.json) ·
  [C1018](../evidence/gow1-athens-oracle-scene-c1018.json).
  In C1030, both step from the beam onto the platform above Athens Town
  Square and open the save list with the same input sequence. In C1031,
  each saves at *Return to Town Square* on its own card copy and loads
  the other runtime's save from the menu in a fresh process. Both return
  to the save point with the source cards intact.
  [C1030](../evidence/gow1-athens-save-platform-c1030.json) ·
  [C1031](../evidence/gow1-athens-return-to-town-square-save-c1031.json).
  In C1039, both resume the same grab on the upper passage. Alternating
  the left stick horizontally releases Kratos in both. The neutral and
  circular controls still show the grab at frame 3,750. Health differences
  at entry and at the stop remain recorded.
  [C1039](../evidence/gow1-athens-upper-stair-grab-c1039.json).
  In C1040, holding left past the torch takes both to the second
  staircase. The same jumps and diagonal ascent take both to the
  Temple of the Oracle entrance at frame 4,792 with their cards intact.
  [C1040](../evidence/gow1-athens-temple-approach-c1040.json).
  C1041 confirms the temple title and checkpoints beside the green chest.
  The R2 approach trials preserve health at 21/28 and leave the chest
  closed. [C1041](../evidence/gow1-athens-temple-entrance-c1041.json).
  In C1043, each aligns with the bridge separately, then follows the
  same inputs to the courtyard. The sampled frames show different
  cinematic phases. Both states at frame 6,497 retain health and the
  cards. [C1043](../evidence/gow1-athens-temple-bridge-c1043.json).
  In C1044, both resume the cinematic and respond to controls in the
  harpy fight. The same sequence starts with magic reserves of 19 and
  85. The PCSX2 samples show the lightning effect. The fight remains
  active at frame 8,747, with magic at 19 in both.
  [C1044](../evidence/gow1-athens-temple-courtyard-c1044.json).
  In C1045, both encounter the Gorgon with equal starting magic. The
  sequence reproduces petrification, death and a return to combat
  through the menu. Each late stick-alternation trial matches its own
  baseline petrified frame and also shows death. Frame-9,827 checkpoints
  retain the battle before the gaze. [C1045](../evidence/gow1-athens-temple-gorgon-c1045.json).
  In C1046, moving the alternation 104 frames earlier restores control
  in both runtimes. Two legs with matching inputs complete the fight
  and trigger the next cinematic, with cards intact.
  [C1046](../evidence/gow1-athens-temple-gaze-timing-c1046.json).
  In C1047, both resume the gravedigger scene and go around the wall
  to the stairs. In C1048, matching inputs reach the save light. R2
  and Cross open the memory card file list.
  [C1047](../evidence/gow1-athens-temple-stair-base-c1047.json) · [C1048](../evidence/gow1-athens-temple-save-menu-c1048.json).
  In C1049, each runtime writes *Temple of the Oracle* on its own
  card copy. Both load the other runtime’s save through the menu
  in fresh processes and return to the temple light. Both source
  cards remain intact. [C1049](../evidence/gow1-athens-temple-save-roundtrip-c1049.json).
  In C1050, both cross-loaded states proceed with matching inputs to
  the Harpy Hall introduction. In C1051, both regain control and cross
  the pool with active harpies. The retained states are by the side
  wall. In C1052, both pass through the pool center and cross the steps
  below the statues. In C1053, both reach the platform and pull the
  right-hand statue forward on the platform. The cards stay intact. In
  C1060, the same 180 frames of input bring Kratos and the right-hand
  statue below the edge in Reloaded. In PCSX2, Kratos descends and the
  statue stays on the platform, including in three retries with different
  R2 press windows. The EE counter advances by 885,621,600 cycles in
  each 180-frame replay from its own checkpoint.
  In C1061, PCSX2 resumes the earlier approach and uses a different
  sequence to bring the right-hand statue below the edge. The state at
  frame 8,030 preserves the card. In C1062, both runtimes return to the
  right-hand statue's lower steps using their own routes. Reloaded displays
  R2 at frame 7,992, and PCSX2 uses two jumps to reach the statue's left
  side. In C1066, Reloaded climbs the side ledge and reaches the wall
  behind the statues, with a checkpoint at frame 8,339. PCSX2 retains a
  checkpoint near the front of the right-hand statue on the steps at
  frame 9,219. At the hall entrance, both open the chest at different
  phases. In 168-frame continuations, green orbs raise Reloaded health
  from 23 to 100 and blue orbs raise PCSX2 magic from 19 to 100. Both
  memory cards remain intact. [C1073](../evidence/gow1-athens-harpy-hall-chest-collection-c1073.json).
  In C1076, the same inputs over 144 frames take Kratos toward the pool
  in both runtimes and leave the right-hand statue on the steps. In
  PCSX2, the R2 prompt returns after a harpy hit during the scripted
  hold. The last attempt shows the death screen. Placing the statues
  and exiting the hall remain open.
  [C1076](../evidence/gow1-athens-harpy-hall-grip-c1076.json).
  C1077 resumes the chest checkpoints. The same input sequence crosses
  the pool, reaches the right-hand opening and climbs to the statue
  platform in both runtimes. Reloaded retains frame 7,136 with 98 health.
  PCSX2 retains frame 7,292 with 22 health and 100 magic. The test cards
  keep their hashes. [C1077](../evidence/gow1-athens-harpy-hall-replenished-crossing-c1077.json).
  In C1078, both runtimes pull the right-hand statue forward on the platform.
  The continuous pulls end with Kratos on the floor and the statue
  above the steps. PCSX2 casts the spell and drops from 100 to 67 magic.
  Reloaded retains 19 magic, and the R2 cue returns during the scripted
  hold. The retained checkpoints are beside the statue.
  [C1078](../evidence/gow1-athens-harpy-hall-right-statue-pull-c1078.json).
  In C1079, the Reloaded kick moves the statue left and exposes the
  chest in the right-hand recess. The blue orbs raise magic from 19 to
  100. The next replay confirms the cast and saves 89 health and 67
  magic. In PCSX2, the checkpoint after two casts saves 31 health and
  34 magic. The statue stays on the platform in both sets of trials.
  [C1079](../evidence/gow1-athens-harpy-hall-right-recess-c1079.json).
  In C1080, Reloaded walks behind the right-hand statue, kicks it to the
  rim and pushes it below the platform. The checkpoint retains 86 health
  and 67 magic. The new PCSX2 attempts leave the statue on the platform
  beside Kratos. The earlier C1061 descent is preserved. Placing both
  statues and leaving the hall remain open.
  [C1080](../evidence/gow1-athens-harpy-hall-rear-kick-c1080.json).
  In C1081, two kicks move the right-hand statue from the curved steps to
  the main floor in Reloaded. The next pull moves it to the right. In
  PCSX2, Kratos reaches the statue's right side while the statue stays
  on the steps after the harpy hits. The cards keep their hashes.
  Placement and the exit still require validation.
  [C1081](../evidence/gow1-athens-harpy-hall-step-kick-c1081.json).
  In C1082, PCSX2 reaches the rear of the right-hand statue on the
  steps and kicks it down a second time. Frame 9,436 shows the pedestal
  on the main floor. In Reloaded, the shield reaches the front of the
  right opening. The seal still requires validation.
  [C1082](../evidence/gow1-athens-harpy-hall-right-opening-c1082.json).
  In C1083, the approach from the opposite side of the statue shows part
  of the right opening exposed in Reloaded. In PCSX2, Kratos returns to
  the recess and opens the chest during its green phase. Collecting the
  orbs raises health from 3 to 100, with the statue already on the floor
  and the card preserved.
  [C1083](../evidence/gow1-athens-harpy-hall-opening-check-c1083.json).
  In C1084, PCSX2 descends from the recess with 98 health and brings
  the statue to the right opening. Reloaded adjusts the alignment and
  pushes closer to the wall. The retained positions differ by 2.66
  units on X and 1.54 on Z. The opening remains visible in both runtimes.
  [C1084](../evidence/gow1-athens-harpy-hall-statue-position-c1084.json).
  In C1085, approaching from the pool side puts the shield over most of
  the right opening in PCSX2, with a narrow dark strip at the edge. The
  pedestal holds its position as Kratos walks away. Reloaded still stops
  39.84 units short on Z. Sealing the opening and clearing the hall remain open.
  [C1085](../evidence/gow1-athens-harpy-hall-statue-depth-c1085.json).
  In C1086, two grips from the pool side move the Reloaded statue from
  Z −1723.29 to −1767.92. Each right-hand statue holds its position while
  the same 633-frame input sequence takes both runtimes across the pool
  and up the steps to the left-hand statue platform. Placing the second
  statue and clearing the hall remain open.
  [C1086](../evidence/gow1-athens-harpy-hall-centered-push-c1086.json).
  In C1087, both pull the left statue and kick it toward the platform rim.
  The post-kick checkpoints place Kratos less than 0.03 game units apart.
  The statue remains on the platform through both follow-up pairs with
  matching inputs.
  [C1087](../evidence/gow1-athens-harpy-hall-left-statue-pull-c1087.json).
  In C1088, both runtimes show the R2 cue. In PCSX2, two kicks take the
  left statue to the steps and then the floor. In Reloaded, magic before
  the approach, adjusted stick input and a kick take the statue to the
  same floor height, Y 736. The right statue stays fixed. Placing the
  second shield and clearing the hall remain open.
  [C1088](../evidence/gow1-athens-harpy-hall-left-statue-grip-c1088.json).
  In C1089, Reloaded takes the left statue to X −3200.33 and Z −1397.65
  and keeps Kratos beside it in the retained checkpoint. PCSX2 approaches
  the opening and adjusts lateral alignment to X −3138.57 and Z −1334.77.
  The opening remains visible and both statues stay at floor height.
  [C1089](../evidence/gow1-athens-harpy-hall-left-statue-floor-route-c1089.json).
  In C1090, Reloaded regains its grip from the opposite side of the
  pedestal and PCSX2 tests both lateral directions. The final diagonal
  input moves the statues along Z by 22.53 and 51.12 game units,
  respectively, from distinct poses. Stopping new harpies from spawning
  and clearing the hall remain open.
  [C1090](../evidence/gow1-athens-harpy-hall-left-opening-c1090.json).
  In C1091, a diagonal input from Z −1358.87 takes the PCSX2 pedestal
  within 0.00055 game unit of the Reloaded stop. The pedestal positions
  match at the start and end of each 1,320-frame combat replay. Harpies
  remain visible in those trials.
  [C1091](../evidence/gow1-athens-harpy-hall-left-contact-c1091.json).
  In C1092, both climb the curved stairs and reach the platform at
  Y 792. A separate route reaches the gate beside the entrance.
  Reloaded stops beside the handle and PCSX2 near the chest. The gate
  stays down in the captures of those trials.
  [C1092](../evidence/gow1-athens-harpy-hall-gate-c1092.json).
  In C1093, both lift the gate with R2 and pass through to the stairs.
  The rafters are visible at the final checkpoints, at Y 992 in Reloaded
  and Y 983.85 in PCSX2. The rafter crossing and harpy spawning behavior
  remain under validation.
  [C1093](../evidence/gow1-athens-harpy-hall-gate-lift-c1093.json).
  In C1094, matching 142-frame inputs take both to the railing gap.
  The guarded approaches and lateral adjustments preserve health
  and leave Kratos balancing on the first rafter at Y 992.006.
  The forward-input control after entry ends on the floor in Reloaded.
  The first junction and route beyond it remain open.
  [C1094](../evidence/gow1-athens-rafters-entry-c1094.json).
  In C1095, movement along the first rafter preserves height and health
  at the retained checkpoints with stick adjustments for each runtime.
  In Reloaded, two Cross presses leave Kratos higher than the neutral
  control, still gripping below the top of the rafter. PCSX2 loses five
  health points on the next attempt near the first junction.
  [C1095](../evidence/gow1-athens-first-rafter-control-c1095.json).
  In C1096, both advance to the junction approach with their health
  intact. Earlier jumps preserve health and end below the transverse beam.
  The checkpoints before the crossing attempts retain a height of 992.006.
  [C1096](../evidence/gow1-athens-junction-approach-c1096.json).
  In C1098, the two opening markers have matching coordinates in the
  Reloaded and PCSX2 states. The left pedestal stops within three units
  of the marker's X coordinate with health preserved in both replays.
  A lateral adjustment in PCSX2 obscures the dark part of the opening
  in a capture. [C1098](../evidence/gow1-athens-shield-markers-c1098.json).
  C1100 repeats the adjustment in Reloaded and leaves the pedestals
  about 2.83 units apart. The combat attempts preserve health and both
  statue positions in each runtime. Harpies remain visible. Functional
  sealing and crossing remain under validation.
  [C1100](../evidence/gow1-athens-harpy-combat-vu-c1100.json).
  In C1102, both resume the approach at Y 992.006. The first advances
  register damage while still at beam height. The captures show the
  strike in both runtimes and the fall in Reloaded. Reloaded ends at
  Y 895.245 and PCSX2 at Y 965.315, both with intact cards. Crossing
  after controlling the harpies and making the next save remain under
  validation.
  [C1102](../evidence/gow1-athens-rafter-strike-c1102.json).
  In C1103, pulling the left pedestal back lets both runtimes move it
  past the protruding wall. PCSX2 returns to within 0.004 game unit of
  its C1098 placement beside the opening. Reloaded retains the state
  after clearing the corner for the next grip attempt.
  [C1103](../evidence/gow1-athens-harpy-hall-left-wall-route-c1103.json).
  In C1104, states from before and after placement confirm the right
  sensor entry in both runtimes. Reloaded regains its grip on the left
  statue and reaches within 0.01 game unit of the PCSX2 wall position.
  The left entry sensors stay unset in the subsequent attempts.
  [C1104](../evidence/gow1-athens-harpy-sensors-c1104.json).
  C1105 measures the same left entry sphere of radius 32 in both
  runtimes. The right-side control moves from outside to inside the
  radius as the event is recorded. Pushes from the opposite face of
  the left pedestal end about 53 to 56 game units from the center,
  with the entry field unset.
  [C1105](../evidence/gow1-athens-harpy-left-volume-c1105.json).
  In C1107, both regain the grip from the inward face and replay the
  frontal push. The pedestals finish 22.12 game units from the left
  sensor center, less than 0.001 game unit apart. Both record the left
  event and preserve the right event. The control kicks finish outside
  the sphere. The checkpoints are before the hall clear.
  [C1107](../evidence/gow1-athens-harpy-frontal-seat-c1107.json).
  From the stair checkpoints past the gate, C1109 preserves both entry
  events and reaches the first junction in both runtimes at Y 992.006.
  Both keep the health from their stair checkpoint. The positions are
  about 0.14 game unit apart. A longer approach and the attempted left
  turn end below beam height in both. The retained checkpoints are at
  the junction before the turn.
  [C1109](../evidence/gow1-athens-rafters-sealed-route-c1109.json).
  C1110 starts at the junction and reproduces the turn onto the
  transverse beam in both runtimes. Both keep Y 992.006 and their
  starting health through the turn. Longer attempts leave them hanging
  or on the floor, with health lost in the centered controls. Elapsed
  EE cycles between saved states differ by at most five across the
  nine pairs. Both cards and entry events are preserved.
  [C1110](../evidence/gow1-athens-rafter-turn-c1110.json).
  C1111 restores height from opposite edges and reaches the second
  junction in both runtimes at Y 992.006. Continuing along the transverse
  beam leaves Reloaded on the beam and PCSX2 on the floor. Continuous
  Reloaded replay matches the segmented C1110 snapshot byte for byte.
  On PCSX2, matching controller records, final frame and final cycle
  coexist with differences in EE RAM and other snapshot members after
  an intermediate resume.
  [C1111](../evidence/gow1-athens-transverse-beam-c1111.json).
  In C1112, PCSX2 starts at the second junction and returns to beam
  height after two jumps, 111.64 game units to the left with health intact.
  The next run leaves a checkpoint on the beam 149.61 units from the
  junction, with 86 health. Reloaded starts farther along and advances
  24.31 units in the shorter run, keeping its height and health.
  The full crossing and the next save remain under validation.
  [C1112](../evidence/gow1-athens-rafter-advances-c1112.json).
  In C1113, PCSX2 advances another 116.45 game units along the beam
  with the same 86 health. Two trials from an intermediate checkpoint
  reach the side platform at Y 800, also with 86 health.
  Reloaded takes three points of damage and drops in height within
  the first 15 frames. Four attempts to advance along the beam finish
  on the floor at Y 736.
  The runtimes start from distinct states.
  [C1113](../evidence/gow1-athens-rafter-west-span-c1113.json).
  C1117 rebuilds the hall profile with GS/Metal at 2×, the v47 state format,
  and PCSX2 SPU2. The same 42-frame jump yields identical snapshots,
  captures, cycles, and card contents in both Reloaded versions. In separate
  replays, Reloaded settles on a lower ledge at Y 816 and PCSX2 returns to
  the side platform at Y 800. The crossing and next save remain open.
  [C1117](../evidence/gow1-athens-harpy-west-c1117.json).
  In C1118 both runtimes resume their own hall checkpoints with both
  openings sealed. A 240-frame neutral control leaves the spawner and
  destruction fields unchanged. The heavy attack sequence changes the
  right destruction field in both runtimes. PCSX2 still shows a harpy
  after the wait and walk back through the hall. A second attack sequence
  in the reference also changes the left destruction field. The captures
  after each runtime's final fight show no visible harpies. Reloaded
  lifts the gate and reaches the upper stairs. PCSX2 climbs the first
  steps in the earlier branch and retains a separate checkpoint in front
  of the gate after the second fight.
  [C1118](../evidence/gow1-athens-harpy-sealed-combat-c1118.json).
  In C1119, PCSX2 lifts the gate after the second fight. Both runtimes
  reach the first junction with their health intact and positions less
  than 0.28 game unit apart. Walking along the crossbeam incurs damage
  in both. The early jump ends with Kratos hanging in both runtimes,
  less than 0.003 game unit apart, with health intact. Reloaded recovers
  to Y 990.94, close to beam height. A jump with different timing
  leaves PCSX2 on the beam at Y 992.006. The following attempts still
  end in falls. [C1119](../evidence/gow1-athens-post-combat-rafters-c1119.json).
  In C1120, two short adjustments and a neutral control leave Reloaded
  supported at Y 992.006 with 71 health. A double jump moves 113.31
  game units west at the same height and health. The next attempt leaves
  a crossbeam checkpoint at X −3159.69 with 70 health. The neutral
  PCSX2 trial at the historical west checkpoint ends hanging with health
  intact. The turn toward the corridor and the next save remain open.
  [C1120](../evidence/gow1-athens-west-rafter-turn-c1120.json).
  In C1121, PCSX2 retains a checkpoint on the side platform at Y 800
  and another on the beam at Y 992.006. The chest and crossing attempts
  leave the next save open. The Reloaded probe in the sandbox stops at
  frame zero during Metal initialization.
  [C1121](../evidence/gow1-athens-rafter-corridor-c1121.json).
  C1133 resumes the retained checkpoints across nine Metal 2× runs and
  three PCSX2 runs. Reloaded advances another 69.11 units west at beam
  height with 70 health. In the following attempts, captures show damage
  before the fall. The jump reaches the fountain edge, and neutral input
  ends on the floor. The balcony and the next save remain open.
  [C1133](../evidence/gow1-athens-west-resume-c1133.json).
  C1138 compares eight replays from the retained points. The three
  westward sequences in Reloaded end below the beam. The three eastward
  sequences end on the floor with unchanged health. PCSX2 reaches the
  side platform again. The balcony and the next save remain open.
  [C1138](../evidence/gow1-athens-junction-controls-c1138.json).
  In C1142, both runtimes land on the west junction from positions
  2.76 units apart with distinct starting states. With diagonal input,
  PCSX2 advances 102.72 units along the beam and retains another
  checkpoint at beam height. The same input ends on the floor in Reloaded.
  The refreshed Metal runner matches the older runner's 86-frame control
  in cycles, the complete state and all four capture hashes. The balcony
  and the next save remain open.
  [C1142](../evidence/gow1-athens-outer-junction-c1142.json).
  In C1143, Reloaded returns to beam height with 70 health after four
  Cross taps at the ledge. The control from the same checkpoint reaches
  the same frame on the floor. In PCSX2, crossing the middle junction
  preserves 85 health, and the next jump reaches the balcony beam
  entrance with 83. Both attempts to continue from there end on the
  floor with unchanged health. The crossing and next save remain open.
  [C1143](../evidence/gow1-athens-far-rafters-c1143.json).
  C1144 reproduces the plank coming loose and falling in PCSX2, with the
  same six captures and final cycle as C1143. Jumping around it and
  recovering from the ledge reach a checkpoint farther east with 83
  health. In Reloaded, two replays from the same ledge differ only in
  the Cross taps. Both retain 70 health and end on the same frame, at
  Y 990.62 with the taps and Y 736 with neutral input. The balcony and
  next save remain open. [C1144](../evidence/gow1-athens-outer-plank-c1144.json).
  In C1147, eight Cross taps recover Y 991.87 from a farther ledge.
  The neutral control ends on the floor on the same frame with the same
  65 health. Reloaded advances along the beam to Z −1572.50 and retains
  that checkpoint. In PCSX2, the west section leading toward the balcony
  disappears with both neutral and diagonal input. On the east crossbeam,
  PCSX2 advances 13.21 units in X with 83 health. The next save remains open.
  [C1147](../evidence/gow1-athens-blue-crossbeam-c1147.json).
  In C1148, eight Cross taps recover beam height in PCSX2. Neutral input
  ends on the floor at the same frame and cycle, with 83 health in both
  replays. PCSX2 crosses the exit beam, writes the balcony save and loads
  the card in a fresh process. Reloaded retains a checkpoint at X −3012.16
  and Y 992.01 at the exit-beam junction. [C1148](../evidence/gow1-athens-harpy-hall-c1148.json).
  In C1149, Reloaded crosses the beam and lands on the balcony with 56
  health in two jump sequences. Each runtime opens the other’s *The Path to the Oracle*
  save from the title menu in a fresh process. Both return to the balcony
  and preserve the loaded card hash. [C1149](../evidence/gow1-athens-balcony-roundtrip-c1149.json).
  In C1153, both runtimes use the balcony card and cross the guarded
  corridor to the stairs. PCSX2 enters the gallery on the shared
  replay. Reloaded reaches it after realigning on the staircase.
  Both continue to the garden entrance and retain checkpoints
  15.42 units apart with the card intact. [C1153](../evidence/gow1-athens-oracle-garden-c1153.json).
  In C1155, the same inputs pass the garden cutscene, move the first
  statue away from its pedestal and take it down the lift in both
  runtimes. The matching stick-only control leaves the statue in place.
  The checkpoints preserve the descent and the input card.
  [C1155](../evidence/gow1-athens-oracle-lift-c1155.json).
  In C1156, a double jump returns Kratos to the terrace while the first
  statue descends. The same approach and R2 move the second statue in
  both runtimes. The checkpoints retain the first statue on the lift at
  the lower landing and the second clear of its base. [C1156](../evidence/gow1-athens-oracle-second-statue-c1156.json).
  In C1157, the same charged kick stacks the two statues in both runtimes.
  Kratos descends and the lift starts rising with both pieces aligned.
  The checkpoints preserve the stack. The timed rescue and the next
  persistent save remain open. [C1157](../evidence/gow1-athens-oracle-statue-stack-c1157.json).
  In C1158, the same inputs take the stack off the lift and move both
  statues together across the courtyard floor in both runtimes. The input
  cards remain intact. [C1158](../evidence/gow1-athens-oracle-garden-floor-c1158.json).
  In C1159, both bring the stack to the fountain and climb to the pavilion
  via the lower roof. The checkpoints preserve the parked stack and Kratos
  on the pavilion roof. The timed crossing remains open.
  [C1159](../evidence/gow1-athens-oracle-pavilion-c1159.json).
  In C1160, the split replays repeat two sampled positions. In the
  uninterrupted 1,428-frame replay, both runtimes reach the roof edge,
  with their final positions 0.192 units apart.
  [C1160](../evidence/gow1-athens-oracle-pavilion-edge-c1160.json).
  In C1161, both runtimes jump onto the stack, reach the ledge below the
  vines and climb until the scene before the rescue starts. The player
  positions are less than 0.29 units apart at all four samples. The
  timed crossing and next save remain open.
  [C1161](../evidence/gow1-athens-oracle-vine-climb-c1161.json).
  In C1162, both runtimes show the tutorial, start the countdown and cross
  the first wheel. Captures show 62, 58 and 54 seconds at the same route
  milestones. Both reach the edge of the second wheel, with a 0.94-unit
  difference in height at the stop. The rescue remains open.
  [C1162](../evidence/gow1-athens-oracle-timed-first-wheel-c1162.json).
  In C1163, the positions at the second wheel's edge are 0.27 units apart.
  With the same inputs, Kratos grabs the next vines in Reloaded and falls
  in PCSX2. A control attempt drops Kratos in both runtimes. Four alternate
  PCSX2 timings also end in falls. The discrepancy remains open.
  [C1163](../evidence/gow1-athens-oracle-second-wheel-c1163.json).
  In C1164, the runtimes are 20.24 units apart laterally at frame 24,
  with a height difference of 0.014. At frame 45, PCSX2 has the same
  lateral position as its earlier sample and loses height. An
  uninterrupted 242-frame replay reproduces the difference at the end
  of the jump sample. [C1164](../evidence/gow1-athens-oracle-wheel-jump-onset-c1164.json).
  In C1165, the game receives the same controller values in the samples
  at frames 8, 12 and 16. The lateral separation grows from 0.11 units
  at frame 12 to 4.22 at frame 16. The PCSX2 EE interpreter and
  recompiler both end on the floor, less than 0.008 units apart.
  [C1165](../evidence/gow1-athens-oracle-wheel-input-ee-c1165.json).
  In C1166, the three approaches use 260 frames and the same jump
  schedule. The descent lowers the position at the edge by about
  40 units. The initial climb leads to the same edge height as the
  neutral route. Both runtimes fall on all three tested routes.
  [C1166](../evidence/gow1-athens-oracle-wheel-height-c1166.json).
  In C1167, PCSX2 crosses the second wheel with waits of 54 and
  60 frames before jumping. Reloaded falls with those waits and had
  already crossed with the C1163 inputs. From their own checkpoints,
  both cross the wide wheel set after a 60-frame wait and climb the
  vines beyond it. [C1167](../evidence/gow1-athens-oracle-wheel-crossings-c1167.json).
  In C1168, both runtimes cross the spike platform, climb the next wall
  and reach the vines opposite the rope. Positions at the last three
  landmarks are less than 0.1 units apart. Both final captures show
  21 seconds. [C1168](../evidence/gow1-athens-oracle-rope-approach-c1168.json).
  In C1169, both runtimes grab the first rope with the same controller
  sequence and land on the stone platform before the beams. Landing
  positions are 0.69 units apart. Both runtimes have checkpoints to
  resume the approach to the beams.
  [C1169](../evidence/gow1-athens-oracle-first-rope-c1169.json).
  In C1170, both runtimes cross to the round platform and advance
  along the second beam. Final captures show Kratos at the edge
  before the stone landing with 1 second left. The distance
  between positions grows to 8.1 units at that point.
  [C1170](../evidence/gow1-athens-oracle-beams-c1170.json).
  In C1171, a shorter climb and adjusted jump onto the second
  beam take both runtimes to the stone landing 108 frames before
  the C1170 stop. Both final captures show 3 seconds left. With
  the earlier steering, both runtimes fall.
  [C1171](../evidence/gow1-athens-oracle-fast-rope-c1171.json).
  In C1172, six input sequences start from the stone landing.
  The single jump ends 0.31 units apart across the runtimes.
  Captures show Kratos near the second rope with 1 second left.
  Rope attachment remains unconfirmed.
  [C1172](../evidence/gow1-athens-oracle-second-rope-c1172.json).
  In C1173, moving farther along the stone landing before jumping
  lets both runtimes grab the second rope. The next jump reaches
  the basin and starts the Oracle cutscene. Checkpoints on the
  rope and during the cutscene support verification of the outcome.
  [C1173](../evidence/gow1-athens-oracle-rope-followup-c1173.json).
  In C1174, the cutscene ends at the failure menu in both
  runtimes. Restarting returns to the vines with 69 seconds in
  both captures. The C1162 inputs cross the first wheel again.
  After the jump, captures show 62 seconds in Reloaded and 63 in
  PCSX2, up from 58 in both C1162 captures.
  [C1174](../evidence/gow1-athens-oracle-timeout-retry-c1174.json).
  In C1175, the immediate jump clears the second wheel in both
  runtimes. Waiting 60 frames leads to a fall. At the wide wheel
  set, both cross using two jumps after a 42-frame wait. Final
  captures show 51 seconds in both runtimes.
  [C1175](../evidence/gow1-athens-oracle-retry-wheels-c1175.json).
  In C1176, both climb the vines in 206 frames, down from 254
  in C1167. Reloaded reaches the second-rope landing with 9
  seconds in the capture. In PCSX2, jumping closer to the wall
  from the floor clears the spikes with 33 seconds.
  [C1176](../evidence/gow1-athens-oracle-retry-vines-c1176.json).
  In C1177, both land in the basin with time remaining. The
  captures show 4 seconds in Reloaded and 5 in PCSX2. Moving
  to the rim triggers the success cutscene, with the Oracle
  safe and talking to Kratos.
  [C1177](../evidence/gow1-athens-oracle-retry-rescue-c1177.json).
  In C1178, both runtimes advance through the flashback and
  passage opening. Gameplay resumes in front of the open door,
  with the Oracle beside it and an R2 prompt on screen.
  [C1178](../evidence/gow1-athens-oracle-after-rescue-c1178.json).
  In C1179, both runtimes go through the door, descend the
  stairs and reach the exit with the next save point visible.
  The retained checkpoints are at the terrace entrance.
  [C1179](../evidence/gow1-athens-oracle-exit-save-c1179.json).
  In C1180, each runtime writes *Suicide Bluff* to the first file
  in slot 1 on its own card copy. Two fresh processes load the
  other runtime’s save from the menu and return to the marker.
  The source cards retain their hashes.
  [C1180](../evidence/gow1-athens-oracle-next-save-c1180.json).
  In C1182, both cross the statue bridge with the same inputs, pass
  through its doorway and descend the spiral staircase. Both reach
  height −24 on the flooded floor and preserve their cards.
  [C1182](../evidence/gow1-suicide-bluff-sewer-entry-c1182.json).
  In C1184, both cross the beginning of the sewers and reach the
  gallery above the gate. The checkpoints retain progress through the
  gallery with different positions and health. The record keeps the initial
  inputs and the approach adjustment used in PCSX2.
  [C1184](../evidence/gow1-sewers-upper-gallery-c1184.json).
  In C1188, both pass through the arch, descend to the channel and reach
  the second sewer platform. Reloaded starts the resume at the top.
  In PCSX2, Kratos starts out hanging and reaches the platform in the
  sequence with Cross. Both checkpoints preserve the cards.
  [C1188](../evidence/gow1-sewers-lower-reach-c1188.json).
  In C1192, three segments with matching inputs have absolute EE cycle
  differences of 0, 1 and 2. Both enter the Cyclops chamber and take
  different damage. PCSX2 climbs beside the waterfall and Reloaded
  uses the far ladder. Both retain their own checkpoints at the top.
  [C1192](../evidence/gow1-sewer-cyclops-ladders-c1192.json).
  Both checkpoints reopen. Across 292 frames with matching inputs,
  the measured EE intervals total 1,436,675,040 cycles in each runtime.
  Both return to the canal floor via separate routes. The Cyclops fight
  and sewer exit remain open. [C1194](../evidence/gow1-sewer-cyclops-floor-c1194.json).
  Matching inputs over 630 frames differ by one EE cycle. Health drops
  from 17 to 1 in Reloaded and from 23 to 21 in PCSX2. In later
  branches, Reloaded retries after dying and PCSX2 reaches the grate.
  The sewer exit still needs validation. [C1195](../evidence/gow1-sewer-cyclops-retry-c1195.json).
  PCSX2 crosses the grate with Cross and climbs into the exit shaft.
  Reloaded resumes in the earlier canal beside the chests. The next
  checkpoints preserve each position and both cards. [C1197](../evidence/gow1-sewer-grate-shaft-c1197.json).
  PCSX2 finishes climbing the ladder and advances up the spiral
  staircase. Reloaded advances beside the closed chest in the lower
  canal. The lever and exterior are the next reference checks. [C1198](../evidence/gow1-sewer-spiral-staircase-c1198.json).
  In the native continuation, the chest restores magic from 1 to 100.
  Reloaded climbs the barrier, passes the waterfall, and preserves a canal
  checkpoint before the second ladder with health 16 and magic 100. [C1205](../evidence/gow1-sewer-magic-upper-canal-c1205.json).
  In separate continuations, Reloaded climbs the second ladder and crosses
  the exit grate. Over 285 frames with matching controls and different
  starting states, the canal positions go from 28.88 to 2.26 units apart.
  At the grate, the sequence with a revised stick approach and jump timing
  reaches the exit ladder corridor. [C1207](../evidence/gow1-sewer-exit-grate-c1207.json).
  Reloaded and PCSX2 climb the shaft, pull the lever with R2 and emerge
  at *The Road to Athens*. The 13 matched segments use the same relative
  controls from the corridor beyond the grate.
  [PCSX2 exit](../evidence/gow1-sewer-exterior-reference-c1200.json). [Reloaded exit](../evidence/gow1-sewer-exterior-native-c1211.json). Both
  runtimes then load the PCSX2-authored *Athens Battleground* save from the
  title menu. Their overlook positions differ by 0.0047 units, with matching
  health and magic.
  [Save and reload](../evidence/gow1-athens-battleground-save-c1202.json).
  Reloaded repeats the climb controls, opens the save point and writes
  *Athens Battleground* to another card copy. Both runtimes load that
  save in fresh processes and return to the overlook.
  [Reloaded-authored save](../evidence/gow1-athens-battleground-native-card-c1213.json).
  Both runtimes replay 2,480 frames from the C1202 `Athens Battleground`
  checkpoints with the same stick inputs. They descend from the
  overlook, cross the open gate and retain a playable checkpoint at
  the Desert of Lost Souls entrance. [C1217](../evidence/gow1-desert-gate-c1217.json).
  C1225 opens the chest just beyond the gate in both runtimes. In the
  green phase, health rises from 15 to 100. In the blue phase, magic rises
  from 1 to 100. The blue-phase checkpoints preserve full magic before
  the Athena scene. [C1225](../evidence/gow1-desert-gate-supply-c1225.json).
  In C1218, both runtimes restore during the Athena cutscene and
  return to gameplay. The same inputs across 12,910 frames lead to
  the first Siren introduction. The checkpoint positions are
  0.38 units apart. Combat validation continues.
  [C1218](../evidence/gow1-desert-siren-c1218.json).
  In C1219, the same inputs open the chest and restore magic from 1 to
  100 in both runtimes. The first cast registers 13 hits in each. At
  frame 19,200, Reloaded records 26 hits and PCSX2 records 19, with
  matching health and magic. Both checkpoints remain in combat.
  [C1219](../evidence/gow1-desert-siren-combat-c1219.json).
  In C1220, both runtimes reopen the fight. The same Zeus attacks land 15
  hits in both. Routes adjusted to the Siren position unlock and trigger
  Circle. Both captures show the first soul release and the checkpoints
  preserve that point. Two Sirens remain.
  [C1220](../evidence/gow1-desert-siren-first-soul-c1220.json).
  In C1221, both resume the scene, see the two remaining Sirens message
  and regain control. Each lands the first hit on the next Siren and
  shows a Minotaur in the ambush. The checkpoints retain the active fight.
  [C1221](../evidence/gow1-desert-second-siren-ambush-c1221.json).
  In C1223 both use the death menu to return to the temple steps and refill
  magic from 1 to 100 with the same chest input. The 2,733-frame return to
  the ruins uses the same controls and leaves the positions 1.13 units
  apart. Returning to the fight remains open.
  [C1223](../evidence/gow1-desert-siren-restart-c1223.json).
  C1227 resumes the Athena scene with magic from the gate chest. Both
  reach the first Siren with 100 magic, release her soul with Circle,
  and leave the temple chest closed. The same lightning inputs register
  15 and 16 hits. Final approaches use each runtime's checkpoints.
  [C1227](../evidence/gow1-desert-siren-sealed-chest-c1227.json).
  In C1228, both resume from the first soul, return to the temple chest
  with zero magic and refill it to 100 in the blue phase. Health remains
  at 9 in Reloaded and 15 in PCSX2. Both retain the state at the open chest.
  [C1228](../evidence/gow1-desert-temple-refill-c1228.json).
  C1229 starts from those states and repeats 2,353 frames of identical
  inputs up to the second ambush. During combat, each runtime follows its
  Siren’s position. Both activate Circle, show the release of the second
  soul and retain the state. The third Siren and temple entry remain open.
  [C1229](../evidence/gow1-desert-second-soul-c1229.json).
  C1230 verifies the final Siren prompt and return to player control in
  both runtimes over 900 frames of identical inputs. The checkpoints
  retain 3 health in Reloaded and 1 in PCSX2.
  [C1230](../evidence/gow1-desert-final-siren-start-c1230.json).
  C1231 reproduces checkpoint restart after defeat in both runtimes.
  The game restores 25 health and 100 magic. After another victory, the
  prompt again says two Sirens remain. On the route that preserves both
  souls, the checkpoints are 59 and 55 units from the final Siren.
  [C1231](../evidence/gow1-desert-restart-counter-c1231.json).
  C1233 groups 55 recorded input segments into six runs. All three Reloaded
  cutpoints keep the recorded state and image hashes. The last PCSX2 block
  diverges during combat. An adjusted approach returns the game to the
  two-Siren prompt with 70 health.
  [C1233](../evidence/gow1-desert-compact-recovery-c1233.json).
  C1234 resumes that route and confirms the second and third souls in
  both runtimes. The same controls across the four entry segments take
  both to the inner temple room with 21 and 19 health. Four Reloaded
  replay blocks group 68 recorded input segments and retain the state and
  image hashes at each block boundary. [C1234](../evidence/gow1-desert-recovered-last-siren-c1234.json).
  In C1237, both save *Desert of Lost Souls* to the first entry on an
  isolated card copy. Each loads the other's save through the menu in
  a fresh process. Both return to the temple save point with the recorded
  health and magic. Loading preserves both card hashes.
  [C1237](../evidence/gow1-desert-temple-card-roundtrip-c1237.json).
  C1241 starts from those two loads. Matching inputs take both runtimes
  down to the conveyor, open the gate with R2, pull the block and escape
  the grab. PCSX2 enters the chest alcove first. In the next segment,
  the two positions by the chest are less than 0.001 units apart, with
  their starting health and magic. The refill remains open.
  [C1241](../evidence/gow1-desert-temple-conveyor-c1241.json).
  C1248 resumes both alcove states and returns to the conveyor with
  matching inputs. The block reaches the conveyor floor in Reloaded
  and stays in the alcove in the PCSX2 samples. The checkpoints preserve
  this stage for the next ledge ascent attempt.
  [C1248](../evidence/gow1-desert-temple-conveyor-return-c1248.json).
  C1254 starts at the temple save and reaches the roller in both runtimes.
  A long attack sequence ends in defeat in both. The sequence with an
  immediate dodge preserves starting health. Over 75 neutral frames, the
  conveyor still moves Kratos by about 9.3 units on the X axis.
  [C1254](../evidence/gow1-desert-temple-roller-control-c1254.json).
  C1266 opens the gate, pulls the block onto the conveyor and repeats a
  210-frame push with matching inputs. The block advances 30.88 units in
  Reloaded and 26.03 in PCSX2. Both checkpoints remain on the conveyor floor.
  [C1266](../evidence/gow1-desert-temple-block-push-c1266.json).
  C1267 takes both runtimes to the foot of the ledge with the same
  380-frame input sequence. The double jump ends on the floor. After the
  aerial attack sequence near the roller, the conveyor still moves Kratos about
  16 units over 75 neutral frames. The ascent using the block remains open.
  [C1267](../evidence/gow1-desert-temple-ledge-control-c1267.json).
  In C1279, both pass behind the block and return while it stays in place.
  Two pulls with matching inputs draw the block back. The checkpoints
  preserve alcove reentry after going around it. In an earlier attempt,
  PCSX2 raises magic from 1 to 100 and Reloaded stays at 1. The two
  attempts in that route start from different positions.
  [C1279](../evidence/gow1-desert-temple-gate-reentry-c1279.json).
  [C1050](../evidence/gow1-athens-temple-interior-c1050.json) · [C1051](../evidence/gow1-athens-harpy-hall-pool-c1051.json) · [C1052](../evidence/gow1-athens-harpy-hall-altar-c1052.json) · [C1053](../evidence/gow1-athens-harpy-hall-statue-c1053.json).
  [C1060](../evidence/gow1-athens-harpy-hall-edge-c1060.json) · [C1061](../evidence/gow1-athens-harpy-hall-reference-drop-c1061.json) · [C1062](../evidence/gow1-athens-harpy-hall-statue-reapproach-c1062.json) · [C1066](../evidence/gow1-athens-harpy-hall-chest-approach-c1066.json).
  Eastern Ramparts reproduces ladder/chain and gate-to-bridge progression.
  Input copy is observed at the same PC with a distinct initial transient;
  memory and LCG state already differ before combat. Five/four Hits,
  1,849/1,848 orbs and PNG phase remain explicit, without state or timing
  equivalence.
  At the neutral frame-320 stop, native GoW II already shows its menu
  while PCSX2 is still on the opening screen. Waiting 120 frames before the
  menu commands changes the generator state in both at the slot-3 altar.
  In six independent boots from the same slot, both baseline guard-room
  runs show 5 Hits mid-fight and 1,849 orbs in the late sample. With 120 extra frames
  before the menu, the late counts are 1,848 in native and 1,837 in the
  reference, where a guard is still visible. Both controls without attacks
  show 1,795. Each pair uses the same relative gameplay schedule.
  [Combat](../evidence/gow2-eastern-behavior.json) ·
  [Boot phase and generator](../evidence/gow2-boot-rng-phase.json) ·
  [Combat wait control](../evidence/gow2-guard-menu-wait.json).
- [ ] Extend arithmetic flags/numerical boundaries beyond the covered finite
  sets, plus VU instructions/flags, retaining the AOT/runtime binding.
  C190 adds 27 published Q-latency sequences on VU0 and their VU1
  projections, with an input control and AOT/interpreter dispatch.
  C191 through C213 validate 192 reads from twelve VU1 EFU instructions.
  Across 208 published results, the vector arctangents reduced mismatches
  from 56 to 25. The scalar form brings the count to 10. The documented
  `EEXP` operation order resolves those ten and brings all 208 results
  into the native suite. Exception flags, broader operands, and global
  timing remain open. [EEXP](../evidence/vu-efu-exp.json).
  [VU Q](../evidence/vu-fdiv-delay.json) · [Scalar EFU](../evidence/vu-efu-scalar.json) ·
  [Vector EFU](../evidence/vu-efu-vector.json) · [ESIN](../evidence/vu-efu-sine.json) ·
  [Vector arctangent](../evidence/vu-efu-vector-atan.json) ·
  [Scalar arctangent](../evidence/vu-efu-scalar-atan.json).
  C234 implements VU1 P visibility in AOT and both interpreters. Seven
  sequences check `ESQRT` latency, `WAITP`, a dynamic jump and `MSCNT`
  against PCSX2. The cache regenerates VU for its own generator revision.
  Physical-console latency and global game timing remain open.
  [C234](../evidence/vu-p-timing.json).
- [x] VIF interrupts/MARK: six console observations, eight differing words
  corrected and 360 ASan/UBSan state/role checks. FIFO, chains and timing
  remain open. [C59](../evidence/vif-interrupts.json).
- [ ] Resolve VIF format/filling differences: a 3,984-stream diagnostic
  retains 2,652 differing observations without promoting candidates.
  C++/JIT cross-check retains every failure and makes oracle limits explicit.
  [Matrix](../evidence/vif-formats.json) · [Cross-check](../evidence/vif-reference-engines.json).
  A minimal V4-32 reproduction isolates selector 0 and reference dependence
  on following-command bytes; physical latch/correction remain open.
  [Oracle boundary](../evidence/vif-fill-selection.json).

- [x] Continue V4_32 UNPACK across TTE-enabled DMA tags on both VIFs.
  C381 reduces 18 differing words across six cases to zero. The fixture
  covers END with zero payload qwords and tag IRQ termination with TIE.
  [C381](../evidence/vif-dma-tag.json).
  C382 compares the previous path and the correction in Metal 2× at the
  Hydra and Prometheus. All 30 samples, PCM, v47 snapshots, cycles and
  cards match. The two v47 builds replay the C374 schedule and register
  zero hits and a meter of 100 at the Hydra. The historical v37 run
  records two and 91. The cause remains open. [C382](../evidence/vif-dma-tag-retail.json).
  C571 rebuilds the VIF and VU1 timing fixtures through the release CLI. Both
  stop at the two-frame limit and all words match the pinned references.
  [C571](../evidence/m5-m7-c571-local-gates.json).
- [ ] Extend unmasked VIF, partial execution beyond the V4_32 subset,
  formats and cycles. Check the remaining DMA chains, IRQ, MFIFO, stalls
  and concurrency, as well as CRT phases, hsync/blanking and timers.
  C574 verifies twelve AOT pairs for V4-16, V4-8 and V4-5 `UNPACK` across
  DMA tags. C575 observes the CNT-tag IRQ stop and resumption via END on
  both VIFs. C576 loads a snapshot with END pending on both channels in
  a fresh process. Cycle counts and the entire final state match.
  [C574](../evidence/vif-tag-packed-c574.json) ·
  [C575](../evidence/vif-tag-irq-resume-c575.json) · [C576](../evidence/vif-tag-state-resume-c576.json).
  C577 runs the original PCSX2 buffering code in isolation. All twelve
  pairs confirm `NUM` and delivery of both fragments together to the decoder.
  [C577](../evidence/vif-tag-pcsx2-component-c577.json).
  In C583, both PCSX2 EE modes match all C574 and C575 mailbox bytes.
  In C584, both confirm the 20 words sampled per VU during the pause
  and after completion. The first reads after `STR` show completion
  on AOT and an active DMA channel on PCSX2. Console completion timing
  remains open.
  [C583](../evidence/vif-tag-full-pcsx2-c583.json) · [C584](../evidence/vif-tag-paused-pcsx2-c584.json).
  C585 waits for `STR=0` before reading the result. The read counts are
  1/1 on AOT and the PCSX2 recompiler and 2/2 on the interpreter. The
  other 312 bytes match.
  [C585](../evidence/vif-tag-str-poll-c585.json).
  C587–C589 make VIF1 wait for unwritten MFIFO ring data. The first
  test goes from 59 differing bytes to zero. The CNT, END and empty
  ring matrix matches 864 bytes in both PCSX2 modes and on AOT.
  Fresh-process restoration with one qword pending preserves the final
  state, mailbox and cycle count. Other chains, concurrency, physical
  timing and retail regressions retain their own checks.
  [C587–C589](../evidence/vif1-mfifo-producer.json).
  C616 covers six EE dispatcher cases, with two cause 14 deliveries,
  masking, acknowledgment and rearming. PCSX2 interrupt delivery and
  hardware timing remain open. [C616](../evidence/vif1-mfifo-irq-c616.json).
  C1115 verifies VIF1 TOP/XTOP and VU0 XITOP. Ten sequences cover buffer
  switching, the address boundary and relative UNPACK. All ten differing
  words match after the correction.
  [C1115](../evidence/vif-buffer-pointers-c1115.json).
  C1116 refreshes the Hydra and Rhodes runners with the correction and
  repeats both scenes on Metal at 2×. Controls and candidates preserve
  cycles, GS, RAM, PCM, captures and final snapshots.
  [C1116](../evidence/gow-retail-vif-regression-c1116.json).
  C1124 makes `FBRST.STP` stop both VIFs between commands and
  `FBRST.STC` release the queue. Fourteen original observations match
  all 800 bytes. Physical FIFO/DMA timing remains open.
  [C1124](../evidence/vif-software-stop-c1124.json).
  C1125 updates both retail profiles and replays Hydra and Rhodes on
  GS/Metal at 2×. The 8,100 frames preserve cycles, images, PCM, RAM,
  final snapshots and cards against C1116.
  [C1125](../evidence/gow-retail-vif-stop-c1125.json).
  C1129 separates reserved `UNPACK` formats and checks `ER1`, `ME1`
  masking and `STC` resume on both VIFs. All 1,600 bytes across 46
  observations match the manual-based expectations. The PCSX2 comparison
  retains 100 differing words. [C1129](../evidence/vif-command-errors-c1129.json).
  After refreshing the runners, C1130 replays 8,100 retail frames on
  Metal at 2×. Cycles, images, PCM, RAM, snapshots and cards match C1125.
  [C1130](../evidence/gow-retail-vif-errors-c1130.json).
  C1215 rejects seven VIF1-only commands when sent to VIF0. With `ME1`
  or after `STC`, the decoder resumes at the next word. Refreshing the
  runtime preserves AOT and resolves all 16 differences across the 74
  observations. The 570-case suite and 427 state controls pass.
  [C1215](../evidence/vif-unit-commands-c1215.json).
  C1216 compares the original and updated VIF during boot and checkpoint
  resume in GoW I and II at 2× on Metal. Cycles, RAM, PCM, final state and
  sampled frames match across 12,304 frames per variant.
  [C1216](../evidence/gow-retail-vif-unit-c1216.json).
  C1139 covers REF, REFS and REFE in VIF1 MFIFO. When the drain catches
  the producer just after the tag, the payload stays pending with MEIS
  clear, as specified by the manual. The test checks all 784 bytes and
  the state after resume. Both PCSX2 modes still read the payload early
  under these conditions. The 8,100 Hydra and Rhodes frames on Metal at
  2× preserve cycles, RAM, PCM, captures and cards.
  [C1139](../evidence/vif1-mfifo-reference-tags-c1139.json).
- [ ] Extend save points/progression and interoperability combinations.
  In GoW I, the native build and original PCSX2 core reach The Hydra Attacks
  in continuous replays from slot 3. The reference replay is assembled
  according to the frame at which each input is applied. Each runtime writes
  slot 4 to its own card copy, and both load both saves from the game menu.
  [Native](../evidence/gow1-the-hydra-attacks.json) · [Reference](../evidence/gow1-pcsx2-continuous-hydra.json).
  In GoW II, continuous replays from slot 3 cross the Eastern Ramparts
  bridge and reach the arena on both runtimes. After defeat, both restart
  on the stairs on the arena side. [Comparison](../evidence/gow2-pcsx2-arena-restart.json).
  The reference re-enters the arena and drains the red orbs in the first
  Blade charge. [First charge](../evidence/gow2-pcsx2-blade-transfer.json).
  A separate continuous replay opens the gate-side chests and reaches the
  arena with health and magic replenished. [Route](../evidence/gow2-pcsx2-refilled-arena.json).
  Restores along this route drain the orbs in PCSX2 with magic left.
  The recomposed boot movie still has the hand in the arena at the same
  frame and cycle. [Comparison](../evidence/gow2-pcsx2-refilled-first-charge.json).
  With the adjusted approach, one process from boot reaches the first
  charge with zero orbs and magic left. [Continuous route](../evidence/gow2-pcsx2-cold-first-charge.json).
  Restores from that state trigger the second charge and deplete magic.
  The continuous replay also reaches the second charge. PNGs and raw
  states diverge after the restore boundary.
  [Checkpoint restores](../evidence/gow2-pcsx2-second-blade-charge.json) · [Continuous run](../evidence/gow2-pcsx2-cold-second-charge.json).
  From the frame-19,380 restore, moving the Blade's R1 input 21 movie rows
  earlier starts `R1 Hold`. The slam interrupts the animation with R1 held.
  A double jump clears the next wave and restores the prompt near the Blade.
  [R1 window](../evidence/gow2-pcsx2-third-charge-window.json).
  Later restores land hits on the Colossus flank and complete the health
  transfer. The reference confirms acquisition of the Blade of Olympus.
  The continuous route to acquisition and victory remain open.
  [Third charge](../evidence/gow2-pcsx2-third-blade-charge.json).
  The composed continuous replay repeats the second charge and reaches
  the same frame and cycle as the restored positive, with the Blade still
  planted. [Comparison](../evidence/gow2-pcsx2-cold-third-charge.json).
  In C186, the pixel and state differences persist with both controllers
  neutral at the initial splice. A direct checkpoint load reproduces all
  four captures from the movie restore.
  [Neutral control](../evidence/gow2-pcsx2-splice-neutral.json).
  After acquisition by restores, the reference reaches the Circle prompt
  and enters the Colossus.
  [Interior entry](../evidence/gow2-pcsx2-colossus-interior.json).
  Adjusting the stick during the second jump lands Kratos on the walkway
  and resumes combat. On the next platform, Cross pulls him up from the
  ledge.
  [Jump and ledge controls](../evidence/gow2-pcsx2-colossus-platforms.json).
  A double jump during the approach clears the blue beam and the final
  state resumes walking on the far side.
  [Blue beam](../evidence/gow2-pcsx2-colossus-blue-beam.json).
  R1 disables the first mechanism. A restore shows the drain message
  and confirms stick response.
  [First mechanism](../evidence/gow2-pcsx2-colossus-first-mechanism.json).
  A double jump reaches the mesh platform. The ascent and lateral
  traversal reach the edge above the upper walkway. R1 completes the
  release.
  [Mesh and walkway](../evidence/gow2-pcsx2-colossus-mesh.json).
  The restores reach the rope, cross the shaft, and use R1 to land on the
  opposite scaffold.
  [Rope crossing](../evidence/gow2-pcsx2-colossus-rope.json).
  The route gets past the guards, crosses the beam junction, and uses R1
  to drain the second mechanism.
  [Second mechanism](../evidence/gow2-pcsx2-colossus-second-mechanism.json).
  The return beam leads to the upper mesh. Kratos hangs below the energized
  beam to pass it, climbs back up, and drains the third mechanism. The
  vertical rope is visible at the end.
  [Third mechanism](../evidence/gow2-pcsx2-colossus-third-mechanism.json).
  The restores climb the rope, pass the pendulum, disable the core, and
  exit through the Colossus's mouth. The reference returns to the Rhodes
  arena and responds to stick input.
  [Escape and return to Rhodes](../evidence/gow2-pcsx2-colossus-escape.json).
  From Rhodes, restores in PCSX2 traverse Hades and write slot 4 at the
  altar. PCSX2 and Reloaded read that card in fresh boots and return to the
  altar. The continuous route from the menu to the altar remains open in
  the reference.
  [Save written by the reference](../evidence/gow2-pcsx2-return-from-hades.json).
  The candidate defeats the Colossus and writes/loads slot 4 at
  Return from Hades. The original core also loads slot 4 from the menu
  and reaches the altar.
  [Return from Hades](../evidence/gow2-return-from-hades.json).
  From slot 4, Reloaded lands in the Titan's cavern in 26,481 continuous
  frames. Both runtimes reach the first climbable wall through restores. Recompiling
  58 VU programs eliminates interpreter calls through landing and preserves
  state, PCM, card and captures. PCSX2 reaches the first aerial encounter
  in a continuous boot and lands through restores. Its continuous landing
  attempt ends in defeat.
  [Flight from Rhodes](../evidence/gow2-rhodes-flight.json).
  Reloaded and PCSX2 traverse the walls and ceilings to The Hand Cavern
  through checkpoint restores. Each runtime writes slot 5 to its card copy.
  Both load both saves from the menu in fresh processes and return to the
  altar. Without confirmation, the copies retain the original hash. Reloaded
  repeats the write from Return from Hades in 48,676 continuous frames,
  with 42 identical shared captures, and loads the new save from the menu.
  [The Hand Cavern](../evidence/gow2-hand-cavern-save.json).
  From slot 5, both runtimes pass the Minotaur and harpies, break the cage,
  and descend the zipline in continuous boots. During the restored
  descent, 460 frames total 2,263,255,200 EE cycles on both runtimes.
  Reloaded's continuous run matches its segmented run in all 99 shared
  captures and the final state. PCSX2 matches 15 of 73 captures and its
  final state differs. This replay stops before the next save.
  [Zipline](../evidence/gow2-hand-cavern-zipline.json).
  From the same slot, both runtimes pass the helmet door and reach the
  snowy yard fight in continuous boots. After the zipline, Reloaded
  retains the final state and 25/25 captures shared with its restored
  route. PCSX2 matches zero of 25 and its final state differs. Both
  return to the yard from the death menu and preserve the card.
  [Snowy yard](../evidence/gow2-snow-yard.json).
  Over 240 neutral-input frames after the zipline, Reloaded retains all
  four sampled captures and the whole state when restored. Two continuous
  boots and two restored PCSX2 runs stop at the same frame and cycle.
  Repeating each mode preserves its captures and EE RAM. Across the two
  modes, all four captures and 61,011 bytes of EE RAM differ. The source
  of the reference restore difference remains under investigation.
  [Neutral control](../evidence/gow2-zipline-neutral-restore.json).
  A new Reloaded route opens the health chest before the zipline and
  returns to the yard. Two slot-5 boots reproduce all 96 captures and
  the final state. The first continuous composition matches 26 of 65
  captures from the restored route. The final state differs and the
  terminal EE count differs by one cycle. The restored route crosses the
  narrow ledge and reaches the top.
  The recovered-health route in PCSX2 remains open.
  [Cliff route](../evidence/gow2-healed-cliff-route.json).
  After the cliff top, Reloaded passes Prometheus and climbs down the wall
  using checkpoint restores. At Fire of Olympus, the original menu writes
  to empty slot 6 on a card copy. Both runtimes load that save in fresh
  processes and return to the altar. Slot 5 remains usable in Reloaded.
  [Fire of Olympus](../evidence/gow2-fire-of-olympus-save.json).
  In the combined replay, Cross starts at the first vblank after the
  restore, 5,561, and retains its release on 5,568. The corrected replay
  matches all 65 shared captures, the whole state, and cycles in the yard.
  Through the Fire of Olympus write, all 215 shared captures and cycles
  match. The writes differ by six card bytes and 26 final-state bytes.
  Both runtimes read the continuous save in fresh processes.
  [Continuous replay](../evidence/gow2-fire-of-olympus-continuous.json).
  PCSX2 also reaches Fire of Olympus using checkpoint restores from slot 5,
  including a restart in the yard through the death menu. After passing
  Prometheus, it writes to empty slot 6. Both runtimes load that save and
  the previous slot 5 from the menu in fresh processes. R1 reopens the
  altar prompt after loading. With neutral input, the sentries defeat
  Kratos. The uninterrupted PCSX2 route remains open.
  [Reference save](../evidence/gow2-pcsx2-fire-of-olympus-save.json).
  From slot 6, both runtimes climb the wall, swing across the first gap
  in Typhon's Cavern, and escape the first petrification using checkpoint
  restores. Both continuous boots also reach the tutorial. Reloaded matches
  all 53 shared captures, the whole state, and cycles against its resumed
  route. The reference matches all 31 initial captures and the final cycle
  count. All 57 captures after the first restore and the final state differ.
  [C208](../evidence/gow2-typhon-gorgon-entry.json). The reference clears the
  room using checkpoint restores, breaks the rock, and writes empty slot 7
  through the game menu. PCSX2 and Reloaded load that card from boot and
  reach the Typhon's Cavernous Prison altar. A Reloaded write on that first
  arrival and a continuous route to the altar remain open.
  [C216](../evidence/gow2-typhon-slot7-reference-save.json).
  The cold composition of all 41 segments reaches the same 25,877 frames
  and cycles as the checkpointed write. It shows the death screen at frame
  24,800 and reaches the limit with an unchanged card. Realigning the replay
  to the cold-run petrification prompt reaches the first Gorgon's finisher cue.
  A control with identical neutral controller bytes from frames 3,400 to
  3,800 repeats images and RAM within each mode. Between continuous and
  restored runs, all nine shared captures and 156,087 bytes of EE RAM differ.
  [Replay and control](../evidence/gow2-typhon-cold-replay-phase.json).
  After loading that slot 7 from boot, both runtimes open the green chest
  and recover health with the same relative input sequence. Reloaded matches
  the final chest-opening restore across all 20 shared captures and the
  final state.
  Both PCSX2 modes open the chest. All 41 shared captures and 82,431 bytes
  of EE RAM differ. Both runtimes resume after the chest and reach the
  Typhon's Cavern caption.
  [C220](../evidence/gow2-typhon-slot7-health-chest.json).
  Continuous replays from the slot-7 menu reproduce the fall in Typhon's
  first gust and the recovery with the left stick up and taps of ✕. For
  each outcome, Reloaded matches all 13 shared captures, the whole snapshot,
  and the cycle count of the restored run. Both PCSX2 modes reach the same
  outcome and cycle count, with differences in all 13 captures and EE RAM.
  A separate Reloaded replay reaches the second shelter and survives the gust.
  [C244](../evidence/gow2-typhon-ledges.json).
  Reloaded crosses the last walkway and reaches the wide platform from the
  slot-7 menu. The 11-segment composition moves eight inputs to the first
  vblank after each cut and preserves their release frames. The continuous
  replay matches 38/38 shared captures, the whole snapshot, and the cycle
  count. The unadjusted control matches 27/38 captures and ends in defeat.
  PCSX2 reaches the third rock and grabs a harpy using checkpoint restores.
  A later Reloaded restore cracks the rock and shows the R1 prompt.
  [C247](../evidence/gow2-typhon-platform.json).
  PCSX2 also reaches the platform using restores, with the same relative
  commands as Reloaded around the corner and on the last walkway. Two
  continuous replays end in defeat and match 10/24 captures from the
  restored route. The first sampled difference precedes the four edited
  movie cuts. In Reloaded, 121 Circle pulses lower the bridge in two runs
  with all 16 shared captures, the whole snapshot, and cycles identical.
  With 31 pulses, the rock stays upright.
  [C250–C251](../evidence/gow2-typhon-platform-bridge.json).
  PCSX2 also lowers the bridge with 121 pulses. Each runtime confirms
  Typhon's Bane in one 2,560-frame process from its bridge snapshot, with
  the same relative controls. Reloaded matches all 24 shared captures, the
  whole snapshot, cycles, and card from the restored route. With the same
  return controls, the firing run reaches the base of the ramp and the
  aiming control stays at the top during the gust.
  [C253–C256](../evidence/gow2-typhon-bane.json).
  PCSX2 also fires the bow and descends the ramp with the composed sequence.
  The same relative inputs trigger the guards in both runtimes. With 1,075
  frames of identical combat controls from their own saved states, Reloaded
  ends in defeat and PCSX2 survives. After their respective defeats, the game
  restarts at the bow tutorial in both runtimes. A separate Reloaded route
  reaches the wooden platform and performs the first swing.
  [C258–C262](../evidence/gow2-typhon-guard-encounter.json).
  From the platform, Reloaded passes all three grapple points in one
  315-frame segment and lands on the far side. Later restores break the
  rocks, reach the altar, and write to empty slot 8. Reloaded and PCSX2 load
  the save from boot and return to the altar with the card intact. The menus
  show the same playtime and a nine-hour difference in the displayed save
  clock. Crossing the gap after acquiring the bow in the reference core
  remains open.
  [C265–C268](../evidence/gow2-typhon-slot8-reloaded-save.json).
  A Reloaded replay writes slot 8 in one 10,107-frame process from the ramp
  snapshot. Aligning 15 axis inputs preserves their releases and matches all
  10 shared captures and cycles from the restored run. Direct composition
  matches 2/10 captures and ends on the wooden platform with an unchanged
  card. The final state and card from the new write differ from the restored
  run's results. [C269](../evidence/gow2-typhon-slot8-continuous.json).
  On the return from slot 8, each runtime crosses on the chain with a
  42-frame diagonal approach and the same Cross and R1 presses. With 65
  frames in the same direction, both show defeat. Replays from the slot-8
  menu reach the two chests with the card intact. Against the restored
  runs, Reloaded matches all 10 shared captures, the whole snapshot, and
  the cycle count. PCSX2 matches cycles and differs in 10/10 shared
  captures and 133,892 bytes of EE RAM. [C270–C275](../evidence/gow2-typhon-slot8-return-chain.json).
  In PCSX2, two repetitions in each mode use neutral controls after frame
  3,400. The pixels from the continuous boot and the restored run differ
  at the first sample, frame 3,420. After 120 frames, 29,950 bytes of EE RAM
  differ, with identical cycle counts. Within each mode, captures and EE
  RAM repeat, with some SPU2 bytes varying. [C278](../evidence/gow2-slot8-reference-neutral-restore.json).
  After the red chest, both runtimes reach the snow, use the bow and
  grapple, and reach Prometheus's cutscene with the same relative inputs.
  Baseline Reloaded stayed on Kratos's close-up with FDEC busy while the
  game restarted normal DMA with `QWC=0`. The input DMA now wraps its
  16-bit counter from zero. The Reloaded replay from the pulley returns to
  gameplay and receives Rage of the Titans, as in PCSX2. Three synthetic
  cases cover channel 4 counter semantics.
  [Stall](../evidence/gow2-prometheus-cutscene-ipu.json) · [Fix](../evidence/ipu-dma-normal-zero.json).
  After the award, Cross opens the tutorial, L3 + R3 activates Rage of
  the Titans, and 18 Square, Square, Triangle trios reach active combat in
  both runtimes. The single-process Reloaded replay matches all nine shared
  captures, the full snapshot, and cycles from the restored chain. In
  PCSX2, both recordings contain the same 1,710 pad rows and cycles match.
  Two of nine captures repeat and 792,218 bytes of EE RAM differ in the
  final snapshot. [C296–C300](../evidence/gow2-post-prometheus-rage.json).
  C475 confirms the tutorial restart after defeat and a Minotaur finisher
  with Circle pulses in both runtimes. The no-input control throws Kratos
  off. The full combat wave retains its own acceptance.
  [C475](../evidence/gow2-prometheus-restart-finisher.json).
  C477 loads the v27 combat checkpoint on the `c4ed8b1` Metal package
  runner. Cutting at v47 matches the final state, stop cycle count and
  corresponding PCM from the continuous replay. With the same inputs,
  the v27 and v47 runners differ in two of four captures and in PCM.
  [C477](../evidence/gow2-prometheus-metal-package-resume.json).
  In C479, both spend 2,500 orbs to reach level 2 of Typhon's Bane, win
  the fight along separate routes, cross the passage and reach the same
  brazier. The memory cards remain byte-identical throughout these replays.
  [C479](../evidence/gow2-prometheus-arena-clear.json).
  In C481, both climb the ledges, open the health chest and reach the
  rope base from their own checkpoints at the Fire of Olympus.
  [C481](../evidence/gow2-prometheus-rope-base.json).
  C484 uses the same relative inputs on both runtimes. After retreating
  to the chest, the replays jump on the move, climb the rope and land
  on the upper stone shelf. The card hashes match the input.
  [C484](../evidence/gow2-prometheus-rope-ascent.json).
  In C485, both climb the steps, go around the scaffold, fight during
  the crossing and descend into the Rage door area.
  [C485](../evidence/gow2-prometheus-rage-door.json).
  In C486, both break the door with Rage, swing across the cavern using
  the same inputs and reach the altar approach. Each runtime has a
  checkpoint.
  [C486](../evidence/gow2-prometheus-hand-cavern.json).
  In C487, Reloaded writes The Hand Cavern to empty slot 9 on a card copy.
  Metal and PCSX2 start from the main menu in fresh processes, read the
  slot and resume gameplay by the altar.
  [C487](../evidence/gow2-hand-cavern-card.json).
  In C512, PCSX2 writes empty slot 10 and both runtimes reopen it from
  the menu in fresh processes. The unconfirmed control and both reads
  retain the card hashes. Campaign acceptance has its own check.
  [C512](../evidence/gow2-hand-cavern-slot-ten.json).
  In C513, matched inputs take both runtimes to the wall and register a
  finishing move during the climb. Both reach the stalactites and return
  to the altar by restarting after defeats at different points. There is
  an upper-wall checkpoint for each runtime.
  [C513](../evidence/gow2-hand-cavern-wall.json).
  The C553 PCSX2 control shows a fall without R1 and a descent to the
  wall with R1. The reference finishes the sentry, crosses the gap and
  lands under the Titan's hand. Each runtime uses its own checkpoints.
  [C553](../evidence/gow2-hand-cavern-crossing.json).
  In C554, Reloaded delivers R1 on the 76 expected reads and tracing
  preserves the earlier replay results. On PCSX2, adding only L3+R3 to
  the same inputs raises two fingers. A later pass raises a third. A
  double jump at the edge and a ledge climb reach the thumb platform.
  [C554](../evidence/gow2-hand-puzzle.json).
  In C555, holding Up takes Reloaded from the ceiling to the wall.
  R1 slides down, and the two Cross pulses from C553 cross the gap.
  Both routes that land under the hand include downward stick input.
  The single-process run from the ceiling matches the stop, final state,
  card, nine captures and the last leg's PCM.
  [C555](../evidence/gow2-hand-cavern-native.json).
  In C556, adding L3+R3 raises two fingers in the paired Reloaded run.
  The continuation raises each remaining finger in separate legs. On
  PCSX2, the thumb lifts in the Cross arm of the matched pair. The first
  two fingers return between frames 16884 and 16964 with neutral input.
  PCSX2 frees Pegasus, resumes player control and reaches the steps below
  the ledge.
  [C556](../evidence/gow2-pegasus-release.json).
  In C563, both neutral replays complete 1,810 frames. The rightmost finger
  is retracted at +1,605 and descending at +1,803 in both. Its neighbor to
  the left lowers earlier in Reloaded. The initial states differ in position
  and Rage phase, and exact timer parity remains open.
  [C563](../evidence/m5-m7-c563-local-resume.json).
  In the `c4ed8b1` Metal 2× runner, C570 resumes from frame 18,143 and
  adds Cross to the same attack sequence. Both earlier captures match
  and all five later ones differ. C582 resumes from frame 18,352 and
  tests L3+R3 with matching movement. The indicator fills further after
  attacks in both arms. The finger remains down in the sampled frames.
  [C570](../evidence/gow2-pegasus-floor-hit.json) · [C582](../evidence/gow2-pegasus-rage-chord.json).
  C586 resumes the frame 22,195 checkpoint in PCSX2. The variants with
  Cross rise above the steps. Continuing returns to the steps with and
  without another Cross press.
  [C586](../evidence/gow2-pegasus-ledge-c586.json).
  In C599, an earlier Cross takes Kratos onto the ledge in two variants.
  With the same approach, R1 triggers mounting and takeoff. Reapplying
  the same 700 input rows in a single process reaches takeoff at the
  same frame and cycle count. The five shared captures and eight snapshot
  sections differ in hash. The flight resume distinguishes the two
  horizontal stick extremes. [C599](../evidence/gow2-pegasus-flight-c599.json).
  In C600, `refresh-runtime` through the C590 ZIP CLI uses an isolated
  copy of the C566 AOT profile. All 161 AOT library members preserve their
  contents. With the C589 MFIFO sources, the replay from frame 15,027 to
  16,837 preserves cycles, final state, PCM, ten captures and card. VU1
  interpreter calls stay at zero. [C600](../evidence/gow2-hand-cavern-metal-refresh-c600.json).
  C603 confirms that L3+R3 stops Rage during the descent and that the
  same chord near the finger retracts the target in a controlled attack.
  The short route reaches the left finger before another finger lowers.
  The left finger stays down in the final C603 pairs.
  All 21 replays preserve the cards. [C603](../evidence/gow2-pegasus-current-route-c603.json).
  C605 charges more Rage with aerial attacks and retracts the left finger.
  Charging sooner gives Kratos time to return to the right and raise the
  last finger. On Metal 2×, the hand withdraws at frame 17,748 and Pegasus
  is free at 17,832. After the cutscene, the jumps take Kratos to the
  platform. R1 triggers mounting and takeoff. The control retains the R1
  prompt. Opposite horizontal stick inputs steer Pegasus in opposite
  directions, with four matching earlier captures and the first difference
  at 19,800. One process from frame 16,614 to the limit at 20,082 repeats
  the route through the right-steered flight with identical final state,
  cycles, card, six common captures and the final PCM segment. All 43
  replays preserve the cards. The aerial encounter and campaigns remain
  open. [C605](../evidence/gow2-pegasus-native-flight-c605.json).
  C607 verifies the forward dash with Cross, the rider cinematic and the
  reduction in the magic gauge after L2 and Square in Reloaded and PCSX2.
  On Metal, a single process from frame 20,081 to 24,096 matches cycles,
  card, two captures and the final 1,153,268 PCM bytes of the segmented
  route. The snapshots differ in one byte of the GS primitive counter and
  eight checksum bytes. Resuming both for 360 frames retains the counter
  gap of 34 with matching captures, PCM and cycles. Enemy defeat and
  cross-runtime timing remain open.
  [C607](../evidence/gow2-pegasus-air-combat-c607.json).
  In C609, both runtimes defeat the first Raven and the rider who jumps
  onto Pegasus. Neutral input ends in a fall, and the wrong button in
  PCSX2 interrupts boarding the Raven. Shots hit the Harpies, while the
  aiming controls stay in the wave. At Metal 2×, the aligned 4,856-frame
  replay matches final state, card, cycles, 17 shared captures and final
  PCM against the resumed route. The remaining Griffins and the save at
  the next altar are still under validation.
  The single PCSX2 movie also reaches the rider's removal. Its stop
  frame, cycle and card match the resumed route. Eight state sections and
  the captures after the Raven differ.
  [C609](../evidence/gow2-pegasus-first-wave-c609.json).
  In C611, lateral dashes bring Pegasus close to the Griffins, and
  the first Circle prompt opens the boarding sequence in both runtimes.
  The finisher awards 25 orbs. Metal accepts Triangle in the main route
  and Circle in an alternate route, following each replay's prompt.
  PCSX2 accepts Cross for the first Griffin and Triangle for the second.
  Reloaded defeats the second Griffin with strikes. Both verified routes
  through the second Raven use Triangle and repeated Circle presses,
  earning 25 orbs and returning to flight.
  The main Metal route through the first Griffin runs for 2,681 frames
  in one process. Its final state, cycles, card, 18 shared captures and
  final 1,153,212 PCM bytes match the segmented route. The single
  2,525-frame PCSX2 movie also earns 25 orbs and returns to Pegasus.
  Cycles, card and three of 16 shared captures match. Ten snapshot
  members differ. Cross-runtime timing remains under validation.
  [C611](../evidence/gow2-pegasus-griffins-c611.json).
  C612 completes the flight in both runtimes. The four Dark Rider
  responses follow each replay's prompts. Cross catches the wall during
  the fall, and the climb reaches the balcony. Each runtime writes
  The Cliffs of Lahkesis to slot 10, previously The Hand Cavern, in a
  private card copy. Confirmation changes 11,256 bytes on Metal and
  11,283 on PCSX2. Selecting Yes and waiting preserves every byte in
  both control copies. Both runtimes load both cards through the menu in
  fresh processes and return to the altar. All four load inputs preserve
  their hashes. [C612](../evidence/gow2-island-flight-c612.json).
  C614 starts from each runtime's own altar load and takes both up the
  ladder and across the ceiling to the broken lip. In each pair, Cross
  takes Kratos onto the guardian balcony and the control stays hanging.
  The six checkpoints cover the lip, the start of the fight, and combat
  still in progress. The cards retain their hashes.
  [C614](../evidence/gow2-lahkesis-walkway-c614.json).
  C615 reaches the foot of the ladder in Reloaded. On PCSX2, the same
  combat sequence ends in defeat, and restarting returns to the altar.
  [C615](../evidence/gow2-lahkesis-guardians-c615.json).
  C627 reaches the hound courtyard on the C610 runner (Metal 2×, PCSX2
  mixer) and the PCSX2 reference. On Metal, the neutral control remains on
  the ladder. On PCSX2, both attempts start at the same lip with identical
  Cross and forward input. At frame 11,837, the attempt with 22 frames of
  leftward movement is in the courtyard and the 12-frame control is on
  the lower balcony.
  The cards retain their hashes. The single-process and segmented Metal
  runs reach the courtyard with the same absolute input schedule. Their
  final state, five common captures and final PCM differ. Both runs stop
  at frame 13,323, with a six-cycle EE difference.
  Resume parity and the remainder of the campaign are open.
  [C627](../evidence/gow2-lahkesis-ladder-c627.json).
  In C628, the `bae1ffe` runner uses Metal 2× and `web-recomp` to load save
  10, written by PCSX2, from the menu for memory card slot 1. The v46 resume
  reaches the guardian balcony. With identical stick input, the control
  without the final Cross stays hanging from the lip. The five captures
  before the button match.
  In separate replays, C610 and PCSX2 continue from the courtyard to the hall
  with hanging bodies. The cards retain their hashes. [C628](../evidence/gow2-lahkesis-release-card-c628.json).
  C629 confirms combat on the same balcony on `bae1ffe` with a no-attack
  control using the same stick inputs. The attempt reaches the side of the
  ladder and the last captured frame, 10,382, shows Kratos on the lower
  balcony.
  [C629](../evidence/gow2-lahkesis-release-guards-c629.json).
  C649 uses the same `bae1ffe` checkpoint in Metal 2× with `web-recomp`.
  The four captures before the first added Cross input match. Kratos
  returns to the lower balcony in the control. The added input pulls him
  onto the platform and up to the ladder. The longer replay reaches the
  hound courtyard and saves a v46 state at frame 10,221. A fresh process
  resumes it through frame 10,656 with the card intact.
  [C649](../evidence/gow2-lahkesis-release-ladder-c649.json).
  C650 resumes from the courtyard on the same runner and reaches the
  gallery with hanging bodies. Two replays of the route match in EE cycles
  and all six captures. A 6.4 MB Zstandard delta reconstructs the v46 state
  at frame 10,964 with the same SHA-256. A separate replay loads the
  reconstructed file and matches the first two captures of the resume,
  which continues through frame 11,331 with the card intact. Carrying the
  body and operating the lift remain open.
  [C650](../evidence/gow2-lahkesis-release-hall-c650.json).
  C652 reconstructs the same gallery state and repeats the approach to
  the body. Four captures match before the added R1 input. The button
  starts the pickup, and the extended replay shows the tutorial. From the
  v46 state at frame 11,953, Cross
  dismisses the message by frame 11,990. The stick moves Kratos with the
  body on his shoulder, while the stick-only control leaves the tutorial
  open. The memory card retains its SHA-256.
  [C652](../evidence/gow2-lahkesis-body-tutorial-c652.json).
  In C654, Kratos carries the body to the steps and then stands on the
  circular platform. Six captures match before the added R1 input.
  The later captures show the lift upstairs with active hounds.
  The body's final position and the descent remain open.
  [C654](../evidence/gow2-lahkesis-lift-platform-c654.json).
  In C655, three grab replays advance the fight and leave linked v46
  checkpoints at frames 13,679, 15,848, and 18,197. Later captures of the
  courtyard, chests, and platform show no hounds. The frame 18,197 delta
  loads in a fresh process with five matching frames before the movement
  adjustment. Frame 19,250 is also preserved. After Kratos moves away,
  the body is visible on the floor in both R1 variants. Pickup and descent
  remain open.
  [C655](../evidence/gow2-lahkesis-hounds-checkpoint-c655.json).
  In C656, R1 picks up the body after the fight. The replay dismisses the
  tutorial with Cross, carries the body up the steps, and places it on the
  platform. With the same movement input, R1 activates the lift and takes
  Kratos and the body to the lower floor. The control stays upstairs.
  Linked v46 deltas reach frame 21,571. Restoring the frame 20,817 delta
  reproduces all six descent captures. The lower-floor sequence and the
  PCSX2 comparison remain open.
  [C656](../evidence/gow2-lahkesis-lift-descent-c656.json).
  In C657, Kratos picks up the body on the lower floor and places it on
  the pressure plate. The first gate stays open after he steps away.
  In the control, the gate closes while Kratos still carries the body.
  Holding R1 and pulling the stick down moves the crank and opens the
  second gate. The R1-only control leaves it closed. Waiting at the
  release checkpoint confirms automatic closure. A stick correction in the corridor takes Kratos through to the courtyard.
  Frame 23,673 reloads in the courtyard.
  PCSX2 shows another wave of hounds at frame 15,762 and saves a
  checkpoint at frame 15,851. The comparison
  of both gates across the runtimes remains open.
  [C657](../evidence/gow2-lahkesis-crank-c657.json).
  In C658, PCSX2 resumes at frame 15,851 and reaches the chests and the
  lift. Later samples along the hall show no hounds. The control with
  the same movement stays upstairs. R1 sends the empty lift down.
  Kratos's weight opens the first gate on the lower floor. It closes
  when he steps off the plate, as in the Reloaded control in C657.
  Frames 24,260 and 24,362 preserve the chests and the lower-floor
  checkpoints.
  [C658](../evidence/gow2-lahkesis-reference-c658.json).
  In C659, PCSX2 picks up the body with R1 and takes it to the lower
  floor. The body on the plate keeps the outer gate open after Kratos
  leaves it. Holding R1 and pulling down operates the crank. The inner
  gate closes while Kratos waits. The C657 movement sequence crosses
  both gates, and frame 29,390 reopens in the courtyard. Campaign
  validation continues from there. [C659](../evidence/gow2-lahkesis-reference-gates-c659.json).
  In C669, R1 lowers the drawbridge in both runtimes. Walking onto it
  triggers the cutscene, which reaches its end across resumes. All six
  cutscene captures match within each runtime with and without stick input.
  In new processes after the scene, Kratos moves back with stick input and
  stays at the tip with neutral input. The card hash holds across 38 runs.
  [C669](../evidence/gow2-lahkesis-bridge-c669.json).
  C670 verifies the side chest, crosses the crumbling walkway with two
  jumps and reaches the Cerberus courtyard. The control with the same
  stick motion ends in a fall. Both processes reopen in the arena and
  respond to the same attack sequence. All 24 recorded runs preserve the
  card. Checkpoints 37,414 and 43,150 remain at the start of the fight.
  [C670](../evidence/gow2-lahkesis-cerberus-c670.json).
  In C673, Circle grabs and throws hounds in both runtimes. After death,
  X restarts from the bridge and the same six replay segments cross the
  passage again and reach the arena. In Reloaded, five raw captures of
  Cerberus's grab match before alternating the left stick. The next capture
  changes. The same approach and R1 input open the green chest in both
  runtimes. Checkpoints 44,217 and 48,628 resume combat with the card
  intact. [C673](../evidence/gow2-cerberus-retry-c673.json).
  In C674, both runtimes open the blue chest and defeat Cerberus with
  the three Circle takedowns. In each runtime, the pair that varies
  only the left stick matches before the input and shows an earlier
  escape from the grab. The post-victory states reopen in fresh
  processes with the card intact. Both runtimes reach the wall of statues.
  [C674](../evidence/gow2-cerberus-takedown-c674.json).
  In C675, the recess next to the decorative statue releases the
  pedestal in Reloaded and PCSX2 after the victory. The Reloaded pair
  that varies one Triangle strike verifies that the decorative statue
  breaks. The pair that varies the second R1 input verifies pedestal
  movement. Checkpoints 52,803 and 55,450 reopen by the pedestal with
  the card intact. The altar save and menu load retain their own
  acceptance criteria.
  [C675](../evidence/gow2-garden-pedestal-c675.json).
  In C676, PCSX2 also moves the pedestal out of its recess. In the pair
  that varies the second R1 input, three captures match before the input
  and the next three differ. The control leaves the block in its recess.
  Reloaded moves the pedestal from the right. Checkpoints 53,239 and
  55,928 reopen by the block and respond to the controller again, with
  the card intact. Reaching the altar remains open.
  [C676](../evidence/gow2-pedestal-movement-c676.json).
  In C678, retrying after dying in the courtyard returns both runtimes to
  the bridge before the arena. From the same checkpoint within each
  runtime, adding ten Circle inputs lets Kratos defeat hounds and continue.
  The runs without those inputs end at the death screen. Checkpoints
  53,947 and 56,639 reopen in the courtyard with controller response and
  the card intact. [C678](../evidence/gow2-lahkesis-hound-control-c678.json).
  In C682, both runtimes clear the courtyard, move the pedestal around the
  chests and stand on it by the Cerberus ledge. The paired control that omits
  two Cross presses keeps Kratos on the ground in each runtime. The mounted
  checkpoints reopen in fresh processes with the card intact.
  [C682](../evidence/gow2-lahkesis-pedestal-route-c682.json).
  In C684, both runtimes reach the Garden of Lahkesis altar. Kratos stays
  hanging in the neutral replay and climbs with one Cross press. Checkpoints
  64,564 and 67,777 reach the altar. The original menu confirms the slot 10
  write on both card copies. Omitting the last Cross leaves confirmation
  open and preserves the card hash. Four boots through the title menu load
  each runtime’s own save and the other runtime’s save back at the altar.
  On the first attempt with the card written by PCSX2, the menu highlights
  slot 9. The corrected replay explicitly selects slot 10.
  [C684](../evidence/gow2-lahkesis-altar-save-c684.json).
  In C685, both runtimes leave the altar along the outer balcony, climb
  down the wall and climb the ladder between the lower walkway chests.
  The paired runs that omit the lateral wall move return to the upper
  balcony. Within each runtime, raw captures match before the first input
  difference. The route preserves the card hash across every resume.
  After nine Square presses against the ceiling sentries, Reloaded remains
  on the ceiling through the neutral resume. PCSX2 reaches the death menu.
  The sequence with earlier grabs keeps Kratos on the ceiling in both
  runtimes, with captures showing hit counters of four and two. In the
  continuation, both record kills, reach a ten-hit counter and resume
  traversal. The cause of the difference in the first sequence remains open.
  At the cracked arch, the control uses the same movement without the six
  Square presses and stays on the initial side. Both variants break the arch
  and cross the opening. Checkpoints 71,138 and 74,367 preserve the new
  position and the next group of sentries.
  Both attempts from the resumed checkpoints end in a fall in each runtime.
  Retrying through the game menu returns to the bridge before the Cerberus
  arena, the same location recorded in C678.
  [C685](../evidence/gow2-lahkesis-wall-ceiling-c685.json).
  In C686, reconstruction up to the arch repeats the stop cycles and all
  177 raw captures from the 30 C685 replays. The 15 Reloaded states retain
  their hashes. The PCSX2 state files have new hashes. Two reference runs
  with the same inputs and checkpoint retain the cycles, six captures and
  14 of the 16 P2S members, including EE RAM. Eight bytes in the internal
  structures, 36 in SPU2 and the ZIP entry dates differ.
  Grabs during the second wave keep combat going. With the same button
  presses, leaving the stick in neutral or moving forward ends in a fall.
  Turning keeps Kratos on the ceiling. The follow-up attacks defeat the
  last sentry in both runtimes. The same movement takes both to the ledge
  via the side wall. One Cross press while climbing lets Kratos reach the
  top of the broken bridge. The checkpoints reopen on the bridge for 97
  frames in fresh processes. The first captures after reloading show the
  hound in different positions, at frame +19 in Reloaded and +2 in PCSX2.
  The next encounter's timing remains open.
  [C686](../evidence/gow2-lahkesis-second-sentries-c686.json).
  In C687, neutral reload repeats the C686 stop cycles within each runtime
  and aligns captures at relative frames +6, +45, and +84. The first pair
  already shows the hound in different positions. The same rolls take
  both runtimes to the end of the bridge. Different approaches reach the
  ledge, then the same stick and Cross inputs take both across to the
  archers' walkway. On reload in a fresh process, Reloaded reaches the
  walkway floor and dies under fire. PCSX2 blocks shots and continues to
  respond to inputs until the end of the replay.
  Adding one upward stick input during the jump puts Reloaded at the end
  of the walkway. The PCSX2 trial with that input falls. The control
  captures match before the input within each runtime. Both successful
  landings reopen in fresh processes for the guard test. L1 keeps Kratos
  standing in the last samples of both 111-frame runs. The following rolls,
  grabs and attacks produce a reward for the first archer takedown in both
  runtimes. The same combat inputs bring Kratos to the rubble, and the
  same jumps climb to the upper terrace. Removing the four Cross presses
  leaves Kratos below the terrace with the same movement. The climb
  checkpoints reopen on the terrace for 103 frames in fresh processes.
  The copied test card retains its hash.
  [C687](../evidence/gow2-lahkesis-broken-bridge-c687.json).
  In C688, the terrace checkpoints reopen from the native delta and P2S
  file. Both runtimes reach the replenisher chest. Walking alone leaves
  the chest shut. Holding R1 releases green orbs in both, and health
  shows as full on entering the sentry corridor. The first rush toward
  the lever ends beside enemies near the wall. Fighting with Rage takes
  Kratos near the mechanism in both runtimes. After the grabs and attacks,
  one R1 press operates the lever in PCSX2. Reloaded operates it after
  repositioning Kratos and pressing R1 four times. Each control keeps
  the same movement without R1 and stays upstairs. Both fresh descents
  reach the chain chamber. The following matched inputs trigger the
  first Siren scene, which continues in fresh processes for 221 frames.
  The test card retains its hash.
  [C688](../evidence/gow2-lahkesis-terrace-c688.json).
  In C689, the same inputs progress from the scene to the first Siren's
  scream, with blur and a stick prompt in both runtimes. Each pair of
  trials resumes from the same checkpoint during the scream and differs
  only in twelve left-stick inputs. Captures within each pair match
  before the first input and diverge afterward. The control with the
  stick at rest also returns to combat. Stun duration remains open.
  Death occurs at different stages of the replays. In each menu,
  Cross returns to the chain chamber entrance. The run without Cross
  stays in the menu. Both fresh processes at the entrance preserve the
  test card hash. Winning the encounter remains open.
  [C689](../evidence/gow2-lahkesis-sirens-c689.json).
  In C690, both entrance checkpoints open the menu with Start. Holding
  Cross spends 2,750 orbs and unlocks level 2 for Athena's Blades. The
  controls keep the orb balance and level 1. Both return to the fight,
  with L1 + Circle strikes and visible hit counters. The first Siren
  falls and releases orbs in both runtimes after separate combat
  sequences. In PCSX2 she falls in both trials from the finisher prompt,
  with and without an additional Circle press. The next fight's
  checkpoints reopen in fresh processes with the test card hash intact.
  Clearing the whole chamber remains open.
  [C690](../evidence/gow2-lahkesis-siren-takedown-c690.json).
  In C691, both runtimes reopen the fight and defeat another Siren.
  Reloaded ends the initial sequence with the defeat and orb drops.
  The defeat and reward appear in the follow-up sequence in PCSX2. After the
  defeat, Reloaded reaches the chest during the gap in the fight.
  The two runs vary only R1 and isolate the chest opening from the
  approach. The green orbs restore health. The next fight shows a
  finisher, the wall-cracking scene, and a return to the arena with two
  Sirens. Fresh processes resume both checkpoints with the test card
  intact. Leaving the chamber still requires validation.
  [C691](../evidence/gow2-lahkesis-chain-chamber-c691.json).
  In C692, both runtimes reach the finisher prompt and trigger the grab
  and wall-cracking scene. Within each runtime, the trials start from the
  same checkpoint and vary only the Circle presses. Runs without Circle
  remain in combat in the arena during the observed windows. In PCSX2,
  another finisher breaks away the stone panel. Kratos crosses the
  corridor and reaches the outdoor save altar. R1 opens the save
  confirmation and the control stays on the platform. Fresh processes
  reopen the checkpoints with the card intact. Opening and crossing the
  exit in Reloaded still require validation.
  [C692](../evidence/gow2-lahkesis-siren-finalizers-c692.json).
  In C693, Reloaded recovers from the scream after alternating left-stick
  movements. The run that only holds L1 is still stunned at the same
  frame. In PCSX2, the outdoor altar completes a save on an isolated
  copy. In a fresh process, slot 10, *Pathway to the Steeds*, returns
  to the same altar. Slot 9 loads the cavern. The run without write
  confirmation preserves its source card. Reloaded ends this trial in
  the arena.
  [C693](../evidence/gow2-lahkesis-pathway-save-c693.json).
  In C694, one Circle press at the Siren prompt breaks the panel in
  Reloaded. The control repeats the approach and stays in the arena.
  Kratos crosses the passage, reaches the altar, and writes slot 10
  to an isolated copy. Both runtimes load both *Pathway to the Steeds*
  saves from the title menu and return to the outdoor altar. In PCSX2, changing
  direction after the camera turns takes Kratos along the chain to
  *The Steeds of Time* platform. The continuous 4,390-frame run reaches the
  same platform and final cycle count as the segmented run. The shared raw
  capture has different hashes. [C694](../evidence/gow2-lahkesis-chain-crossing-c694.json).
  In C696, Reloaded lines up with the first link and changes direction
  after the camera turn. Both runs start from the same checkpoint and
  have an identical raw capture before the input changes. Holding the
  previous direction takes Kratos back. Changing it takes him to *The
  Steeds of Time* platform, where both runtimes resume in fresh processes
  with the cards intact. In Reloaded, the continuous 4,303-frame replay
  matches the segmented replay's final cycles, one raw capture and the
  complete checkpoint. This build records 6,436,599 interpreted VU1 calls
  in the continuous run. [C696](../evidence/gow2-steeds-platform-c696.json).
  In C700, the same relative input takes Reloaded with the C699 revision
  and PCSX2 to the top of the wall, the green chest and the locked door.
  Both lower the rope with R1 and resume in fresh processes at the foot
  of the stairs.
  [C700](../evidence/gow2-steeds-rope-c700.json).
  In C701, both cross with the same jump and enter the Theseus fight. The
  control waits 368 extra frames and applies the same input after the rope
  retracts. The three continuous sections from the wall to the lever
  match the C700 checkpoints in Reloaded. PCSX2 matches the stops and cycle
  counts, with different checkpoint hashes. The victory and full
  campaigns remain open. [C701](../evidence/gow2-steeds-theseus-c701.json).
  In C702, both activate Rage of the Titans and resume in guard with the
  same card hash. The leftward semicircle resolves the grab observed in
  Reloaded. The same input in PCSX2 produces movement during combat.
  [C702](../evidence/gow2-theseus-duel-c702.json).
  In C703, PCSX2 shows the arrow on the right. The corresponding gesture
  throws Theseus down with the other inputs preserved. Both retry from the
  death menu and activate Rage with the same relative inputs. Both register
  hits with Typhon's Bane. The next phase remains open.
  [C703](../evidence/gow2-theseus-ice-c703.json).
  C706 compares three inputs from the same ice-burst checkpoint. In
  Reloaded, Kratos remains in combat at frame 131,208 when the first dodge
  goes right. The neutral and left-first controls show defeat at that
  frame. At a separate Reloaded checkpoint, the prompted rightward
  semicircle triggers the counter. Both runtimes retain active combat
  checkpoints and unchanged cards. [C706](../evidence/gow2-theseus-defense-c706.json).
  In C712, the arrow calls for a leftward semicircle in Reloaded and a
  rightward semicircle in PCSX2. Each gesture resolves the grab from its
  respective state. A second gesture keeps Reloaded in combat, and two
  dodges change the response to ice in PCSX2. Both resume in the arena with
  their cards unchanged. [C712](../evidence/gow2-theseus-counter-flow-c712.json).
  C718 resumes those checkpoints and confirms Theseus on the roof in
  Reloaded. Both independent resumes complete 120 frames with the same
  card hashes. PCSX2 remains in ground combat.
  [C718](../evidence/gow2-theseus-roof-c718.json).
  C719 reaches the first minotaur wave in Reloaded. A shorter replay of
  the same inputs reproduces four raw captures. In PCSX2, restarting
  from the defeat menu restores health and resumes the ground duel.
  Both resumes complete 120 frames and preserve the cards.
  [C719](../evidence/gow2-theseus-minotaurs-c719.json).
  C720 starts from defeat menus reached independently in each runtime.
  Four replays share the controller inputs and cover 3,720 frames per
  runtime. Health returns after the restart. The sampled ground fight
  shows 13 hits in Reloaded and 14 in PCSX2. The final resume preserves
  both cards. [C720](../evidence/gow2-theseus-matched-retry-c720.json).
  In an original fixture, FDEC stays busy in both cores until the next
  qword arrives and then returns the same value. Reloaded reports
  `CTRL.IFC=1` before the wait and after the DMA transfer. PCSX2 reports
  `IFC=0` in both reads. After DMA, `BP` reports `IFC=1/FP=0` in Reloaded
  and `IFC=0/FP=1` in PCSX2. [C285](../evidence/ipu-fdec-fifo-registers.json).
  C377 separates the FIFO and internal buffer and preserves the FDEC skip
  phase while waiting. The public build reduces divergent cases from 13 to
  zero in the 17-case fixture and preserves the DMA regression. Two pending
  IPU section round-trips and a read from the previous format pass. Retail
  validation, other commands and physical timing retain their own gates.
  [C377](../evidence/ipu-fifo-window.json).
  C386 extends the probe to 39 cases. The two PCSX2 EE modes produce
  identical 1,312-byte mailboxes. The `IPU_CMD` candidate retains the
  previous value until 32 bits are ready and updates prefetch on 32-bit
  and 64-bit loads. Replacing the object reduces 13 divergent cases to
  three. `IPU_TOP`, DMA refill and retail replays retain their own checks.
  [C386](../evidence/ipu-command-data-read.json).
  C387 integrates the `IPU_CMD` read. The native build matches 1,024
  bytes across 30 register cases and 208 bytes across three DMA cases.
  A snapshot test restores the held value. The 39-case probe retains
  three differences in `IPU_TOP` and DMA refill. With headless Metal 2×
  and the same AOT per game, the replays preserve all nine GoW I Hydra
  captures and all 21 GoW II Prometheus captures, plus PCM, cycles,
  EE RAM, the final v47 snapshot and the card for each game.
  [C387](../evidence/ipu-command-data-integrated.json).
  The C388 held TOP and demand-driven refill candidates resolve all
  three differences in the earlier 39 cases. In the expanded 72 cases,
  11 reads retain a CHCR direction-bit difference after stopping an
  active transfer. Other IPU commands, state and game regressions retain
  separate acceptance.
  [C388](../evidence/ipu-top-dma-refill.json).
  C389 integrates `CHCR` writes during active DMA. Across 14 cases
  on the IPU input and output channels, seven differing reads fall to
  zero. Clearing `STR` stops the channel, and the other fields persist
  until a write while the channel is stopped. The VIF tag and IPU
  regressions pass. The 2× Hydra and Prometheus replays preserve all 30
  captures, PCM, cycles, EE RAM, v47 snapshots and cards. TOP and DMA
  refill retain their own checks. [C389](../evidence/dmac-chcr-integrated.json).
  In C390, the experimental relink matches PCSX2 across 21 TOP phase
  cases and 72 DMA refill cases. VDEC can decode before all 32 TOP bits
  arrive. BDEC and IDEC can transfer output while TOP is still busy.
  The isolated test restores the VDEC and BDEC waits and the refill
  request. Integration, whole snapshots and game replays have
  their own acceptance checks. [C390](../evidence/ipu-top-command-phases.json).
  The C391 candidate matches all 6,176 bytes across six CLI suites and
  restores the IPU phases in isolation, including partial output saved in
  v44. The Hydra replay matches the HUD and card, and seven of nine images
  and PCM differ from the previous build. At Prometheus, seven of 21 images
  and PCM differ. The replay loads v27, writes v57 and preserves the IPU
  output count. Acceptance requires attributing the differences and
  comparing them with the reference.
  [C391](../evidence/ipu-pipeline-retail-comparison.json).
  C392, C393 and C395 keep AOT, GS and inputs fixed from a cold Hydra boot.
  Input DMA refill alone preserves all 30 captures, PCM and the trace.
  The command phases reproduce the six differing captures and the PCM
  of the full candidate relink in the same replay. Restoring the old
  marker scan or BDEC body leaves picture and audio
  differences. Bounding the EE slice at IPU startup repeats the candidate's
  media and changes the command trace.
  In the C394/C396 owned fixture, both PCSX2 EE modes write to the new DMA
  destination after an immediate retarget and the old destination after a
  wait. Current native code uses the old destination in all four cases.
  Bounding the EE budget at the IPU deadline matches the destinations and
  drains all four DMA counts. Publishing IDEC CBP at the transition
  to the start-code scan matches all 384 reference bytes in C398.
  [C392–C396/C398](../evidence/ipu-bdec-deadline.json).
  C399 saves BDEC and IDEC with the startup event still pending and
  restores its deadline on the EE queue. On the same v57 runner, all
  four owned checkpoints match the final snapshot and output of
  continuous execution. The controls remove just the saved event and
  leave the DMA without output in both pending cases. Reset and a
  replacement BCLR cancel the event. Loading a v47 save taken before
  the first decode reproduces the final output and v57 snapshot.
  [C399](../evidence/ipu-event-restore.json).
  C400 compares retail route landmarks. In Hydra combat, the candidate and
  the product record an enemy meter of 100. The PCSX2 attack arm records 96
  at its own stop. At Prometheus, both runtimes return to gameplay and show
  the Rage of the Titans screen. Four PCSX2 replays reproduce 24 images,
  EE RAM and the stop of each segment. Final PCM and RAM differ across the
  native builds. The generated AOT inputs match by title and the compiled
  archives have different hashes. The headless reference uses null audio.
  Candidate integration awaits retail equivalence.
  [C400](../evidence/ipu-retail-reference-comparison.json).
  In GoW II, C378 replays the route from the pulley through the Rage of the
  Titans award at Metal 2×. The IPU counters and card match across builds.
  The first 14 of 21 captures match and PCM differs. The v47 restore with
  the IPU idle preserves the final snapshot, cycles, seven shared captures
  and PCM suffix. [C378](../evidence/gow2-prometheus-ipu-fifo.json).
  Regional profile and full modern OSD API require their own implementation.
- [ ] Accept full campaigns and extended GoW I/II sessions for the identified
  editions, revalidating progression after EE changes.
- [x] Validate the replacement physical controller. Bluetooth DualShock 4 in
  GoW II on Mac, with the SDL2 panel, SIO2 responses and in-game confirmation.
  [C499](../evidence/macos-dualshock4-physical.json).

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

- [x] Metal at 1×/2×/4× preserves native coverage at fractional edges
  and gaps in one-to-one GS copies. Hades lines disappear in
  the 2×/4× replay. Window, AV/FPS and broader fidelity retain
  separate acceptance. [Evidence](../evidence/gs-sprite-copy-coverage.json).

- [x] C83 Vulkan feedback: retain attachment setup when the frontend removes
  barriers with fetch. Own literal DATE/transparency cases on Metal/Vulkan
  and finite GoW I menu control; wider fidelity, depth, alpha second pass
  and complete Linux acceptance remain open.
  [Scope](../evidence/gs-vulkan-feedback.json).

- [x] C81 GIF boundary: unaligned VIF input receives original SIMD alignment
  without changing bytes or the decoder. 96 cases on Metal/translated Linux
  x86, prior states and both GoW 2× regressions checked; Linux scenes and
  AV/FPS retain separate acceptance. [Scope](../evidence/gs-transfer-alignment.json).

- [x] C78 native state capacity: shared Metal/Vulkan 576 MiB cap, retaining
  sub-bounds. Own 1×/4× cases, whole resave/continuation and refusals checked
  on Mac and software Linux ARM64; GoW 2× regression retained. Large states of the whole machine, Linux games and AV/FPS acceptance
  remain open.
  [Scope](../evidence/native-state-capacity.json).
- [x] GS5 idle history: retain both previous-VSync counters, with separate
  draw/IMAGE controls on Metal and Vulkan. Short both-game 2× restores keep
  whole GS5 state, cycles, two sampled images and WAV/PCM across comparable
  executions. Window, FPS and campaigns remain open.
  [C71](../evidence/gs-idle-frame-history.json).

- [x] Direct readback across eight CT/Z layouts at 1×–4×: 768 rectangles,
  literal RGB5A1/Z, 24-bit mask and entire VRAM exterior. Legacy regression
  retained; actual-input control and Rust builder checked. Growth/dirty/aliases
  and scene fidelity retain separate acceptance.
  [Scope](../evidence/gs-native-readback.json).

- [x] CT24/H8 fields in CT32 targets: 32 additional physical scenarios at
  1×–4× with GPU complements, growth, actual consumer and FIFO. Permanent
  regression extended to 80 scenarios; Rust builder, strict suite and
  checkpoint compatibility checked. Native 16-bit/depth targets and other
  aliases retain separate acceptance.
  [Scope](../evidence/gs-layout-fields.json).
- [x] Nearest on CT16/CT16S targets at 1×–4×: 16 partial/full IMAGE
  scenarios, growth from 64 to 128 rows and a copy into CT32.
  CPU memory, physical pixels, alpha encoding and FIFOs verified.
  [Scope](../evidence/gs-ct16-growth.json).
- [x] Current-C66 restores in fresh processes for both GoWs at 2×: all 61
  post-load images, entire final state, cycles and PCM equal continuous
  execution. Observed PCM boundary and changed-input control checked;
  this adds no save point or independent PS2 comparison.
  [Scope](../evidence/gs-target-coherence.json).
- [x] C66 GS/Metal coherence: conservative coverage, margins synchronized
  before Map, CPU/GPU field preservation and current-write discard permission.
  Payload/growth regression at 1×–4×, strict Flush and 2× GoW replays checked;
  additional formats/interactions retain separate acceptance.
  [Contract and limits](../evidence/gs-target-coherence.json).

- [x] Rust/CMake GS/Metal build with coherent AOT for both games and owner
  teardown; component at 1×/2×/4× and real menu loads at 2×.
  [Build](../evidence/gs-metal-build.json) · [C48](../evidence/video-timing.json).
- [x] Extend VU AOT in the GoW I GS/Metal candidate with the existing compiler:
  408 recordings/507 entries, retaining the prior 500. Short resumptions and
  601 frames at 2× remove observed VU1 fallbacks while retaining entire state,
  audio, cycles and sampled images. [C76](../evidence/vu-aot-gow1.json).
  In Athens, C419 links the 554 entries generated in C418. A continuous
  Metal 2× replay goes from 66,218 interpreted calls to zero with matching
  whole state, cycles, PCM, card and 43 captures. The Hydra regression
  preserves five captures and the original state. The capture-free ABBA
  series measures a 1.68% CPU reduction. The test binary is recoverable
  from a verified delta. C420 qualifies the Athens update through `compile-vu`
  in the ARM64 package. Interactive acceptance remains open.
  [C419](../evidence/gow1-athens-vu-aot.json) ·
  [C420](../evidence/macos-athens-vu-package.json).
- [x] Extend GoW II Palace VU AOT through the existing compiler: 627
  recordings/704 entries, preserving all 700 prior whole functions. Both
  gates, lift, Colossus eye and Eastern Ramparts transition at 2×: four
  intervals, an input control and a cold menu route to snapshot 25,740 retain
  whole state, PCM, cycles and 45 paired captures; interpreted VU1 calls fall
  from 299 to zero. No new save point; campaigns, independent comparison and
  AV/FPS retain their own acceptance. [Scope](../evidence/vu-aot-gow2.json).
  The current EE revision also passes boot/menu to upper-floor combat
  (snapshot 31,620): resuming from 25,740 retains whole state, cycles and six
  captures, with an input control. [Resume](../evidence/gow2-ramparts-traversal.json).
- [x] Extend GoW II VU AOT from Fire of Olympus to the Gorgon tutorial.
  `compile-vu` adds 293 recordings in isolated state. This headless Metal
  2× replay reduces 8,249,318 interpreted calls to zero and preserves whole
  state, PCM, cycles, card, and 89 captures. [C210](../evidence/gow2-typhon-vu-aot.json).
- [ ] Extend VU coverage during progression and measure final-path cost; observed
  AOT acceptance does not close fidelity, campaigns or performance.
  C1035 resumes Hydra and Rhodes offscreen in Metal at 2× and 4× with
  the `5e4574b` ZIP. Cycles, GS counters, memory and PCM match across
  scales. Rhodes processes 37.35 and 35.75 guest frames/s with 2,298,998
  interpreted VU1 calls at each scale. C1037 adds 206 VU1 entries and
  eliminates interpretation in both Rhodes replays. The control uses the
  candidate's SDL and GS inputs. Offscreen throughput rises from 36.10 to
  96.25 guest frames/s at 2× and from 34.63 to 102.12 at 4×, with matching
  cycles, GS counters, memory and PCM. Default-flow adoption and windowed
  acceptance remain open. [C1035](../evidence/metal-delivery-offscreen-c1035.json) · [C1037](../evidence/gow2-rhodes-delivery-vu-c1037.json).
  C1038 applies the same coverage in a fresh extraction of the ARM64 ZIP.
  The registered runner resumes Rhodes offscreen from 1× to 4× with zero
  interpreted VU1 calls and matching cycles, GIF traffic, memory and PCM.
  [C1038](../evidence/macos-rhodes-native-package-c1038.json).
  C1069 uses the ordinary CLI from the `677d06f` ARM64 ZIP to reopen
  both GoWs at 2×, 3× and 4×. For each game, the three headless
  1,500-frame boots retain identical cycles, GS counters, RAM and PCM.
  [C1069](../evidence/macos-retail-default-scales-c1069.json).
  C1075 applies 130 Hydra VU1 entries with the ordinary `compile-vu` flow
  of the same ZIP. The control and updated runner use the same Metal
  component. The 2× and 4× replays preserve cycles, GS counters, RAM,
  PCM and the card, with zero interpreted calls in the updated runner.
  Windowed measurements using these runners remain open.
  [C1075](../evidence/gow1-hydra-native-default-vu-aot-c1075.json).
  In C762, the fight by the Athens switch logs 76 interpreted VU1 calls
  in Metal 2×. Repeating it records one VU1 program and preserves final
  state, cycles, 17 captures and the card.
  [C762](../evidence/gow1-athens-minotaur-lure-c762.json).
  C763 adds that program through `compile-vu --native-gs`. The same
  headless 2× replay goes from 76 interpreted calls to zero. Whole
  state, cycles, GS counters, PCM, card and 17 captures match.
  Windowed frame pacing remains in validation.
  [C763](../evidence/gow1-athens-fight-vu-aot-c763.json).
  C769 adds 28 VU1 entry points observed in the C767 street replays.
  For 14 names with different recordings, the pinned compiler generates
  identical code. In headless Metal 2×, the three sequences go from 408,
  1,324 and 5,131 interpreted calls to zero. Cycles, saved state, GS
  counters, captures, PCM and cards match. The C763 combat replay
  also preserves these results.
  [C769](../evidence/gow1-athens-street-vu-aot-c769.json).
  On the stairs to Athens Town Square, C778 records 695 and 212
  interpreted calls in two routes. Recording preserves state, cycles and
  captures. The pinned compiler generates identical code for both
  variants of each of the 14 entry points. C780 adds those entry points
  through `compile-vu --native-gs` and removes all interpreted calls in
  both routes in headless Metal 2×. Whole state, cycles, GS counters,
  captures, PCM and card match, including the first Cyclops control.
  Windowed measurement of this profile remains open.
  [C778](../evidence/gow1-athens-town-square-c778.json) ·
  [C780](../evidence/gow1-athens-stair-vu-aot-c780.json).
  At the Athens balcony, C788 adds two recorded VU1 entries with the same
  contents. The forward jump goes from one interpreted call to zero, and
  the diagonal jump stays at zero. Both Metal 2× pairs preserve the whole
  snapshot, cycles, GS counters, captures, PCM and test card.
  [C788](../evidence/gow1-athens-balcony-vu-aot-c788.json).
  In the Athens tunnel, C797 records 1,998 interpreted calls on the
  straight approach and 7,178 while passing the second gate in headless
  Metal 2×. C800 adds 14 VU1 entries to the C788 profile. Replaying five
  tunnel segments reduces 43,549 interpreted calls to zero. The six pairs,
  including the control with zero interpreted calls, preserve state, cycles,
  GS counters, captures, PCM, and card. Across three runs per profile with
  captures disabled, median CPU time while opening the second gate drops
  from 4.85 s to 4.31 s. Windowed performance remains open.
  [C797](../evidence/gow1-athens-tunnel-passage-c797.json) · [C800](../evidence/gow1-athens-tunnel-vu-aot-c800.json).
  In Lahkesis, C856 recompiles nine VU1 entries with `compile-vu --native-gs`.
  The 3,600-frame headless Metal 2× replay goes from 201 interpreted calls
  to zero. Cycles, GS counters, whole state, card, PCM, and three captures
  match. Windowed cadence remains open. [C856](../evidence/gow2-lahkesis-vu-aot-c856.json).
  On the rooftops, C799 records 10,767 interpreted calls in the jump
  across the gap using the C788 profile. The checkpoint after dismissing
  the tutorial supports replay with the expanded profile.
  [C799](../evidence/gow1-athens-rooftops-c799.json).
  In C803, the retained C800 runner replays the second wall jump and
  subsequent climb from C802. Interpreted calls across the two segments
  fall from 31,746 to zero. State, cycles, GS counters, captures, PCM,
  and card match in headless Metal 2×. [C803](../evidence/gow1-athens-rooftop-profile-c803.json).
  In C887/C888, the CLI adds two VU1 entries to the local GoW I profile.
  The road goes from 24 interpreted calls to zero in headless Metal 2×.
  The control jump stays at zero. Whole state, cycles, GS counters,
  captures, PCM and memory card match in both replays.
  [C888](../evidence/gow1-athens-east-road-vu-aot-c888.json).
  In the Zeus room, C952 records 21 VU1 entries across three GoW I replays
  in headless Metal 2×. The C888 profile already covers two. Interpreted
  calls go from 32, 19,536 and 9,576 in the C808 baseline to 32, 16,728
  and 8,184 in C888. States, cycles, GS counters, sampled captures, PCM
  and the memory card match.
  [C952](../evidence/gow1-athens-zeus-vu-record-c952.json).
  C953 uses `compile-vu --native-gs` to extend the local profile from
  515 to 534 entries. The 29,144 interpreted calls in the C808 baseline
  fall to zero across all three replays. Whole states, cycles, GS counters,
  26 sampled captures, PCM and the memory card match the baseline.
  Sustained performance and windowed audio remain in validation.
  [C953](../evidence/gow1-athens-zeus-vu-aot-c953.json).
  C1101 expands the C953 profile from 534 to 548 VU1 entries. In the
  940-frame Harpy Hall replay at headless Metal 2×, interpreted calls
  fall from 13,174 to zero. Whole state, cycles, GS counters, sampled
  captures, PCM and the card match.
  [C1101](../evidence/gow1-athens-harpy-hall-vu-aot-c1101.json).
  C681 recompiles 18 Hydra programs with `compile-vu --native-gs` from
  the `7d01324` Metal ZIP CLI. The 5,460-frame C679 replay in headless
  Metal 2× goes from 51,204 interpreted calls to zero. Cycles, six captures,
  whole state, PCM and the card match. Windowed measurement of the expanded
  profile remains open. [C681](../evidence/gow1-hydra-long-route-aot-c681.json).
  C683 repeats the route at internal 4× from the corresponding 2048×1792
  checkpoint. Interpreted VU1 calls fall from 51,204 to zero. Cycles, GS
  counters, whole state, PCM, card and six captures match. Sustained UHD
  presentation and listening still require the windowed run.
  [C683](../evidence/gow1-hydra-4x-aot-c683.json).
  At Lahkesis, `bae1ffe` runs 1,440 headless Metal 2× combat frames with
  2,185,480 interpreted VU1 calls. A repeat records 285 keys and preserves
  final state, seven captures, cycles and the card.
  [C629](../evidence/gow2-lahkesis-release-guards-c629.json).
  C631 recompiles the 285 keys and eliminates interpreted calls in combat
  and the no-attack control. Combat state and captures match C629. The PCM
  matches a fresh run of the original runner. Across four headless 480-frame
  replays, mean CPU time drops from 17.33 s to 4.76 s. Windowed performance
  retains separate acceptance.
  [C631](../evidence/gow2-lahkesis-vu-aot-c631.json).
  In C697, `compile-vu` recompiles 349 Steeds traversal programs in the
  `bae1ffe` profile. The headless Metal 2× replay goes from 1,440,400
  interpreted calls to zero. Cycles, six captures, PCM and the card
  match. The checkpoint differs by two bytes in the VU1 MAC and STATUS
  registers. Forcing the interpreter in the expanded binary reproduces
  the complete baseline state. Equivalence and windowed performance
  remain open. [C697](../evidence/gow2-steeds-vu-aot-c697.json).
  C699 refreshes the runtime to preserve VU1 MAC and STATUS and carry
  the pipeline across internal jumps. Across the 495 Steeds frames, AOT
  records zero interpreted calls and matches the interpreter's complete
  state, cycles, six captures and PCM. The card stays intact. Windowed
  cadence and audio retain separate acceptance for this profile.
  [C699](../evidence/vu1-mac-status-c699.json).
  In C726, `compile-vu` incorporates 26 programs recorded in the first
  Theseus minotaur wave. In two 480-frame headless Metal 2× runs per
  profile, interpreted calls drop from 17,445 to zero and mean CPU time
  drops from 15.94 s to 14.65 s. Full state, cycles, PCM, six captures, GS
  counters and the card match. Windowed acceptance remains open.
  [C726](../evidence/gow2-theseus-vu-aot-c726.json).
  C632 compares the runners across 1,440 combat frames in a Metal 2×
  window. At 1920×1440 output, measured cadence rises from 24.27 to 59.96
  presentations/s. CoreAudio underruns fall from 264 to zero. Attended
  listening and window transitions remain open.
  [C632](../evidence/gow2-lahkesis-metal-window-c632.json).
  At the Titan's hand, C604 adds one program through `compile-vu` in the
  C590 CLI. The six replays go from 923 interpreted calls to zero and
  preserve whole states, 69 captures, cycles, PCM and cards.
  [C604](../evidence/gow2-pegasus-contact-vu-c604.json).
  At the start of the aerial encounter, C608 adds one program to the C604
  profile and eliminates 984 interpreted calls in three 360-frame replays.
  The pairs preserve whole states, 30 captures, cycles, PCM and cards.
  [C608](../evidence/gow2-pegasus-combat-vu-c608.json).
  On the route from the Raven to the rider, C610 recompiles five VU1
  programs. The 4,856-frame run and four control replays go from 6,049
  interpreted calls to zero. Whole state, PCM, cycles, 81 captures and
  cards match before and after within each replay.
  [C610](../evidence/gow2-pegasus-wave-vu-c610.json).
  C611 uses the same runner and records zero interpreted VU1 calls in
  all 29 headless Metal replays, including the routes past the Griffins
  and the second Raven. [C611](../evidence/gow2-pegasus-griffins-c611.json).
  C613 uses `compile-vu` on a copy of C610. During the Dark Rider
  approach, duel and chase, 34 additional recordings eliminate
  137,396 interpreted calls across four replays. State, PCM, cycles,
  91 captures and cards match within each pair. The pinned traversal
  confirms matching reachable addresses and bytes for 30 keys with
  different full VU1 memory images. [C613](../evidence/gow2-dark-rider-vu-c613.json).
  The C210 runner also loads slot 7 in headless Metal 2×. Over the same
  2,700 frames, interpreted calls fall from 1,608,578 to zero and outputs
  match. [C217](../evidence/gow2-typhon-slot7-vu-aot.json).
  For the GoW I Hydra replay, the SDK adds fourteen VU1 recordings. C524
  eliminates 44,880 interpreted calls while preserving whole state, PCM,
  cycles, card and four captures. [C524](../evidence/metal-hydra-vu-window-span.json).
  In the GoW I Fortress, seven VU1 blocks expand the table from 522 to
  529 entries. The headless Metal 2× replays eliminate 172 calls in the
  descent and 6,960 at the statue, preserving state, cycles, GS counters,
  PCM, card and 37 captures. [C546](../evidence/gow1-athens-fortress-statue.json).
  At the entrance to Typhon's Cavern after the chest, 14 new recordings
  bring the C210 set to 307 and eliminate 107 interpreted calls. The 520-frame
  replay and a regression from slot-7 boot preserve whole state, PCM,
  cycles, card, and 62 captures with headless Metal 2×.
  [C221](../evidence/gow2-typhon-cavern-vu-aot.json).
  Revision `3d972fa` reloads the older snapshot after refresh and repeats
  the 520 frames with identical state, PCM, cycles, card, and 26 captures.
  [C242](../evidence/gow2-typhon-cavern-refresh.json).
  Before and after the slot 8 write, `compile-vu` grows the set from 387 to
  410 recordings. The 9,528- and 420-frame Metal 2× replays reduce 7,562 and
  786 interpreted VU1 calls to zero. Whole state, PCM, card, cycles, and all
  33 captures match within the pairs. [C272](../evidence/gow2-typhon-post-bane-vu-aot.json).
  After Prometheus, the extracted C295 CLI uses `compile-vu` to combine
  the same 23 recordings with the DMA-corrected runtime. The recordings
  cover all 19 observed programs by each entry's reachable instructions.
  The 1,708-frame Metal 2× replay reduces 10,808 interpreted calls to zero
  and matches all nine captures, full snapshot, cycles, and card.
  [C300](../evidence/gow2-post-prometheus-rage.json).
  The Eastern Ramparts bridge adds one program through the existing compiler:
  628 recordings/705 functions, preserving all previous 704. Two 2× pairs
  retain state/PCM/cycles/image/card, with VU 59→0 in the positive and a
  no-R1 control. The arena adds three entries, reaching
  631 recordings and 708 functions. Two routes retain whole state, PCM, cycles,
  image and card, reducing interpreted calls from 753 and 853 to zero.
  [Bridge](../evidence/gow2-eastern-behavior.json) · [Arena](../evidence/vu-aot-gow2.json).
  The direct incremental guard-room build adds 24 recordings and grows
  from 597 to 623 VU functions. Three 2× pairs remove 64,892, 35,917 and
  3,136 interpreted VU1 calls while preserving whole state, PCM, cycles,
  captures and cards within each pair. The packaged CLI reopens the cached
  build. [Guard room](../evidence/gow2-guard-vu-aot.json).
  Compiling the 58 Rhodes flight programs also covers the 48,676 frames
  to The Hand Cavern at 2×. Interpreted calls fall from 2,259,945 to zero.
  Cycles, PCM and 202 captures match. The new save loads from the menu.
  Ten timestamp and ECC bytes differ in the card. The same 26 snapshot
  offsets vary in the control using the base build.
  [The Hand Cavern](../evidence/gow2-hand-cavern-vu.json).
  The continuous slot-5 route to the snowy yard adds 24 VU recordings
  to the 590 already captured. The freshly built CLI verifies zero
  interpreted calls over 10,951 frames, down from 53,299. Cycles, final
  state, PCM, card and all 181 captures match. The earlier CLI predating
  the EFU fixes produces differences and is excluded from qualification.
  [Snowy yard](../evidence/gow2-snow-yard.json).
  The GoW I candidate retains 435 recordings and adds 26. Two 2× archer-deck
  replays remove 50,894 and 75,072 interpreted calls while retaining equal
  state, PCM, cycles, captures and card. [GoW I](../evidence/gow1-archer-deck.json).
  Across the longer route through Poseidon, the 514-recording candidate
  reduces interpreted calls from 390,743 to zero before saving at The Hydra
  Attacks. Whole state, PCM, cycles, ten captures and card match. The same
  candidate removes 14,501 interpreted calls in the slot-4 menu load with
  equal whole state, PCM, cycles, 26 captures and card. [VU](../evidence/gow1-vu-poseidon.json).
  In Athens, the CLI adds 27 recordings. The two headless Metal 2× replay
  pairs reduce 64,224 and 25,459 interpreted calls to zero. State, cycles,
  PCM, card and GS counters match within each pair, as do all 13 captures
  taken over both pairs.
  [Athens](../evidence/gow1-athens-vu-aot-c750.json).
  On the Suicide Bluff bridge, the C1150 ZIP CLI adds one VU1
  program. Interpreted calls fall from 26 to zero in the 454-frame
  headless Metal 2× replay. Cycles, state, card, and five captures match.
  [C1183](../evidence/gow1-suicide-bluff-metal-vu-aot-c1183.json).
  On the return to the desert after the first soul, C1221 records 400
  interpreted calls and seven VU1 programs. Recording preserves the
  snapshot and capture hashes. [C1221](../evidence/gow1-desert-second-siren-ambush-c1221.json).
  C1222 recompiles all seven programs through the current CLI. In a
  420-frame headless replay with the corrected VIF in both profiles,
  interpreted calls fall from 400 to zero. State, cycles, EE RAM, PCM,
  card and all three captures match. [C1222](../evidence/gow1-desert-metal-vu-aot-c1222.json).
- [x] Retain the GS/Metal surface during temporary suspension, avoiding
  detach/attach per transition. A parentless-`NSView` test retains the layer,
  draws and VRAM while the main queue waits. The test covers resize and the
  first restored frame at 1×/2×/4×. Interactive acceptance below stays open.
  Short headless 2× GoW continuations retain
  whole state, PCM, cycles and images.
  [Mechanism](../evidence/metal-surface-lifecycle.json) · [Games](../evidence/metal-surface-games.json).
- [ ] Validate the current app at 2× in both games with focus, real audio and
  window transitions; confirm recovery from minimization/fullscreen.
  Measurements for both titles are staged. [Controls](../evidence/metal-attended-preparation.json).
  The combined Metal/SDL dummy test preserves PCM during suspension at
  1×/2×/4×. The pause control requires measuring callback cadence as well
  as underruns. [C224](../evidence/metal-surface-audio-callback.json).
  In GoW II 2×, C520 records CoreAudio callbacks during fullscreen and minimization.
  The window stays in the background during the attempted app switch.
  [C520](../evidence/metal-window-audio-live.json).
  C521 confirms focus loss and return in GoW II at 1× through 4×,
  with zero CoreAudio underruns. Listening remains open. [C521](../evidence/metal-rhodes-live-scales.json).
  C523 checks focus, fullscreen and minimize/restore in GoW I at 2×
  with zero CoreAudio underruns. The test uses a diagnostic app bundle.
  [C523](../evidence/metal-hydra-window-focus.json).
  C534 confirms focus, macOS fullscreen, minimize/restore and F11 with
  runners generated by the `4890034` ZIP. Four runs on the built-in output
  record zero audio queue underruns. [C534](../evidence/metal-package-window-coreaudio.json).
  In C537, both games resume presenting frames after each return and record
  zero CoreAudio underruns. Listening remains open.
  [C537](../evidence/metal-package-presentation.json).
  At Lahkesis, C633 confirms focus, fullscreen and minimization transitions
  with the C631 runner at 2× internal scale. CoreAudio reports zero underruns.
  A separate UHD window run presents 59.95 frames/s over 20.93 s.
  Attended listening remains open.
  [C633](../evidence/gow2-lahkesis-metal-transitions-c633.json).
  At the GoW I Hydra, C634 confirms all six transitions on `bae1ffe`.
  CoreAudio records 67 underruns with continuous focus and 114 in the
  transition run. Each run makes 312,604 interpreted VU1 calls. The headless
  replay records the 112 missing keys for recompilation and a retest.
  [C634](../evidence/gow1-hydra-metal-transitions-c634.json).
  C635 recompiles those keys and replays the same checkpoint at Metal 2×.
  The continuous-focus control presents 59.74 frames/s, and CoreAudio
  reports zero underruns in both that control and the six-transition run.
  Fullscreen at 4480×2520 measures 55.69 frames/s in a 3.02 s sample.
  Sustained acceptance and attended listening remain open.
  [C635](../evidence/gow1-hydra-vu-aot-c635.json).
  C636 covers the same segment at 1×–4× in a window. At 4× with UHD output,
  it measures 59.68 presentations/s and a 16.67 ms p99. At native fullscreen
  4480×2520, it measures 56.62 at 2× and 55.72 at 4×, with a 33.33 ms p99
  in both runs. CoreAudio reports zero underruns across all seven runs.
  [C636](../evidence/gow1-hydra-metal-scale-c636.json).
  C637 replays the same segment at 2× and isolates the fullscreen
  submission route. Both routes keep a 33.33 ms presentation p99.
  `nextDrawable` acquisition p50 rises from 6.99 ms windowed to
  13.96–14.49 ms in fullscreen. The cause of the long presentation intervals
  remains open. [C637](../evidence/gow1-hydra-fullscreen-drawable-c637.json).
  C638 records 242 attempts without a drawable reaching the 8 ms GS wait
  limit in the stable, focused fullscreen intervals. In 213 cases, the worker returns
  within 4 ms of the logged timeout. The earlier `BeginPresent` request
  keeps a 33.33 ms p99 in this test.
  [C638](../evidence/gow1-hydra-fullscreen-prefetch-c638.json).
  C640 checks detach, suspension and resize with 8 ms and 13 ms waits
  in the ARM64 fixture. With the worker scheduled for 12 ms, the first
  `take()` receives 4/12 drawables at 8 ms and 12/12 at 13 ms. The
  elapsed wait can exceed its nominal duration.
  [C640](../evidence/metal-drawable-wait-fixture-c640.json).
  C639 checks the 13 ms wait in the Hydra replay at Metal 2× and
  native fullscreen. The two 13 ms runs measure 59.45–59.70
  presentations/s with a 16.67 ms p99. The two 8 ms runs measure
  57.87–58.66 presentations/s with a 33.33 ms p99. CoreAudio records
  zero underruns across all five runs.
  [C639](../evidence/gow1-hydra-fullscreen-wait-c639.json).
  C641 and C642 confirm the expected states of six window actions per
  run in GoW I/II at 8 and 13 ms. All four Metal 2× runs record zero
  CoreAudio underruns. The scripted action in the 13 ms GoW II run
  finds the game already out of focus.
  [C641/C642](../evidence/metal-drawable-wait-transitions-c642.json).
  C643 repeats GoW II in reverse order with confirmed focus.
  In the stable fullscreen segment, 13 ms measures 60 presentations/s
  and zero timeouts, and 8 ms measures 53.04 presentations/s and 21
  timeouts. The 13 ms session records one CoreAudio underrun. Changing
  the 8 ms default requires timing evidence for the underrun, attended
  listening, and package acceptance.
  [C643](../evidence/gow2-lahkesis-controlled-focus-c643.json).
  C644 captures all 1,127 callbacks in each complete run. Both
  record zero underruns. An unscripted focus loss at 8 ms invalidates
  the matched comparison. Reproducing the C643 underrun in a longer
  timestamped run remains open.
  [C644](../evidence/gow2-lahkesis-audio-timeline-c644.json).
  C645 stops before confirming the scripted transitions and records
  a windowed underrun about 597 ms after the first callback. C646
  reproduces the event in one of two startups at 13 ms. Both 8 ms
  starts record zero underruns. The two timestamped events overlap
  74–76 ms calls to `post_present`. Identifying the operation that
  prolongs the call, qualifying transitions and listening on the
  release package remain open.
  [C645/C646](../evidence/gow2-lahkesis-startup-audio-c646.json).
  C648 measures a 66.67 ms gap between displayed frames in both
  episodes. Each `post_present` call has one successful acquisition
  and zero recorded handoff timeouts.
  [C648](../evidence/gow2-lahkesis-drawable-gap-c648.json).
  C660 measures 4,510 callbacks with zero underruns across six
  starts and two transition runs. In one 13 ms startup, 69.84 ms
  of the 69.93 ms spent in `post_present` falls between posting and
  the consumer's entry. C661 repeats the episode at the same pair
  of tickets. Eight GIF jobs cover 68.57 of the 68.66 ms wait and
  use 1.09 ms of thread CPU.
  [C660/C661](../evidence/gow2-lahkesis-render-queue-c660-c661.json).
  C662 locates 68.60 of the 68.945 ms before the consumer in 16
  synchronous Metal shader specialization and pipeline creation calls.
  Six startups record 2,256 callbacks with zero underruns.
  [C662](../evidence/gow2-lahkesis-metal-compiler-c662.json).
  C664 prebuilds 67 GS pipelines in a 480-frame replay at 2×. The two
  controls create those variants during drawing. With warmup, the
  in-memory cache supplies every instrumented selector. The state at
  frame 5810 is identical across the three runs.
  [C664](../evidence/gow2-lahkesis-metal-warmup-c664.json).
  C665 verifies profile discovery, reuse and recovery through the native
  CLI on Mac. C666 confirms the effect in headless 2× replays of both
  GoWs. Hydra and Lahkesis prebuild 37 and 67 pipelines, matching the
  earlier runner's state, PCM and sampled image. Package integration and
  listening through window transitions remain open.
  [C665/C666](../evidence/gs-metal-launcher-profile-c665-c666.json).
  In C667, two Lahkesis runs at 2× confirm six AppKit transitions per run
  and record 2,254 built-in CoreAudio callbacks with zero underruns. The
  profile prebuilds 67 of the 77 variants used. The remaining ten are
  created during drawing. Supervised listening, sustained profiling and
  final package acceptance remain open.
  [C667](../evidence/gow2-lahkesis-metal-coreaudio-c667.json).
  At C818, the CRT-corrected runners complete all six window transitions
  in both games with Metal at 2×. GoW I records zero underruns. GoW II
  records one in the first run and zero in the fixed-window control and
  repeat, with the same cycles and GS counters. Listening and the timing
  of the underrun remain open.
  [C818](../evidence/metal-crt-coreaudio-transitions-c818.json).
  C819 timestamps GoW II callbacks and sample delivery on the same host
  clock. A precheck records an underrun after unexpected focus loss,
  during a call to `post_present`. A focused control and two runs with all
  six transitions record 3,942 callbacks with zero underruns. The time of
  the C818 underrun and listening on the release revision remain open.
  [C819](../evidence/gow2-crt-coreaudio-callback-timeline-c819.json).
  C824 aligns the recorded C819 precheck timestamps. The shortage of 96
  stereo audio frames falls inside an 87.27 ms gap between successful
  drawable acquisitions and an 83.33 ms gap between displayed frames.
  Both intervals overlap `post_present`. The source of the wait remains open.
  [C824](../evidence/gow2-crt-coreaudio-drawable-c824.json).
  C825 uses the same diagnostic runner for four Metal 2× window-transition
  runs. Both cold controls create 80 pipelines during playback. Both
  profiled runs prepare those pipelines at startup and create none during
  playback. The first cold run records a shortage of 96 PCM frames during
  `post_present`, with no `nextDrawable` call active at the callback.
  The other three runs record zero underruns.
  [C825](../evidence/gow2-metal-pipeline-coreaudio-c825.json).
  C850 reproduces the shortage of 96 PCM frames. In the compiled replay,
  one-block recovery reduces concealed audio from 3,168 to 2,144 frames.
  Across 20 replayed traces, the one- and two-block thresholds increase
  underruns from 85 to 121 and 101, respectively. The comparison rejects
  both policies.
  [C850](../evidence/macos-audio-short-gap-recovery-c850.json).
  C847 instruments nine Metal operations on the runtime clock. The 2×
  control reproduces the same cycles and GS counters over 240 headless
  frames. Window transitions with real audio remain open.
  [C847](../evidence/gow2-metal-phase-instrumentation-c847.json).
  C855 records 2,816 CoreAudio callbacks with zero underruns. The observer
  rejects the test app's identifier and the drawable traces are empty.
  The C858 preflight verifies that the filter accepts the corrected
  identifier. The windowed run requires a visible window and presentation
  callbacks. Transitions and listening remain open.
  [C858](../evidence/macos-metal-window-observer-c858.json).
  C863 checks the six window changes against CoreAudio callbacks and
  displayed frames. The replay confirms the four C825 sessions, retains
  the first cold run's underrun and reports incomplete coverage for C855.
  Delivery-revision listening remains open.
  [C863](../evidence/macos-transition-coverage-c863.json).
  C1135 removes repeated GS waits for a drawable invalidated during
  suspension or resize. The test keeps the previous request blocked and
  checks serial acquisition and discarding the old result. The surface
  fixture matches the 1×, 2× and 4× snapshots. Hydra and Rhodes repeat
  8,100 headless Metal 2× frames with the same final state and PCM as C1130.
  [C1135](../evidence/metal-stale-drawable-wait-c1135.json).
  C1151 verifies focus loss and return, fullscreen and restoration at
  Metal 2× with the runners from the C1150 ARM64 ZIP. Each game records
  2,488 runtime audio callbacks and zero underruns. The longest measured
  CoreAudio queue interval is below 21.63 ms. The first restored frame
  appears 73.9 ms after AppKit confirmation in GoW I and 124.4 ms in GoW II.
  At 4480×2520 fullscreen, the samples reach 53.82 and 60.00
  presentations/s over 6.15 and 5.37 s. Listening and sustained
  fullscreen cadence remain open.
  [C1151](../evidence/macos-metal-window-coreaudio-c1151.json).
  The C1189 reanalysis finds 29 of GoW I's 38 two-period intervals in
  the second half of the settled fullscreen sample. The receipt verifies
  the ZIP, states and cards retained for a new run.
  [C1189](../evidence/macos-fullscreen-trace-recheck-c1189.json).
  C1191 rebuilds both runners through the ZIP and verifies checkpoint
  recovery after the build intermediates leave the test area. Each run
  preserves the card and cycles across 121 frames in headless Metal 2×.
  [C1191](../evidence/macos-package-window-runners-restore-c1191.json).
  C1193 measures 57.26 and 57.64 presentations/s at 2× and 4480×2520
  fullscreen, over 48.23 s per game. Double-refresh intervals persist,
  with a p99 of 33.33 ms. Built-in CoreAudio records zero underruns.
  Sustained 60 FPS and attended listening remain open. [C1193](../evidence/macos-metal-sustained-fullscreen-c1193.json).
  The C1196 diagnostic runners select 8 or 13 ms for the drawable wait.
  Both replay the headless 2× checkpoints with the same cycles and cards.
  The live comparison requires the Windows VM to be stopped. [C1196](../evidence/macos-metal-drawable-wait-preparation-c1196.json).
  C1212 compares both waits in fullscreen at 2× in both games. At 13 ms,
  the rate rises to 59.32–59.52 presentations/s, with zero CoreAudio
  underruns across all trials. An 83.33 ms interval in GoW I keeps
  sustained 60 FPS and production acceptance open.
  [C1212](../evidence/macos-metal-drawable-wait-live-c1212.json).
  C1239 confirms that the next presented drawable was already acquired
  at the first expected 60 Hz refresh in all 114 late intervals with the candidate.
  Submission and completion of that drawable's command buffer remain to be timed.
  [C1239](../evidence/macos-fullscreen-drawable-phase-c1239.json).
  C1242 links the command to the same drawable in 3,591 presentations.
  In the windowed run, the command associated with the next drawable had
  already completed on the GPU for all four long intervals. Focused fullscreen and listening retain
  their own acceptance checks. [C1242](../evidence/macos-metal-present-command-phase-c1242.json).
  C1246 confirms focus and fullscreen in GoW I at 2×. The 48.23 s sample
  measures 59.67 presentations/s with zero CoreAudio underruns. In all
  16 two-period intervals, the next drawable's command had completed
  before the first expected refresh.
  [C1246](../evidence/macos-metal-focused-command-phase-c1246.json).
  In GoW II, C1247 confirms focus and fullscreen at Metal 2×. It measures
  59.42 presentations/s over 48.23 s with zero CoreAudio underruns. The
  next drawable command had finished in all 28 two-period intervals.
  Listening and the cause of the delays remain open.
  [C1247](../evidence/macos-metal-rhodes-focused-command-phase-c1247.json).
  In both traces, C1249 finds a median of about 16.7 ms between drawable
  acquisition and `presentDrawable:` in two-period intervals. The time of
  handoff to the graphics thread and the cause of the wait remain open.
  [C1249](../evidence/macos-metal-drawable-bind-timing-c1249.json).
  In GoW II, C1250 measures a median of 16.856 ms from acquisition to
  `Present` encoder labelling in two-period intervals. From labelling to
  `presentDrawable:`, the median is 0.004 ms in both groups.
  [C1250](../evidence/macos-metal-present-encoder-phase-c1250.json).
  In the 19 long intervals in C1251, the GoW II drawable had been
  acquired for a median of 17.166 ms on entry to `BeginPresent`. The
  `take` call takes at most 0.333 µs in these intervals. Frame submission,
  the GS queue and scheduling before that entry remain under study.
  [C1251](../evidence/macos-metal-drawable-handoff-phase-c1251.json).
  C1252 joins the same frame across the EE → VU → GS queues. In 27 of
  28 longer intervals, `CAMetalLayer.nextDrawable` had returned before the EE posted
  the frame. The 50 ms interval also records 58.186 ms from the EE post
  to the VU relay. [C1252](../evidence/macos-metal-present-queue-phase-c1252.json).
  C1256 compares 1,024- and 512-frame audio callbacks on the same rebuilt
  runner. At 512 frames the presentation rate rises from 59.52 to 59.73 per
  second. Two gaps of five display periods, with a maximum of 83.336 ms,
  and 84 interpreted VU1 calls keep the variant outside acceptance. Both
  audio counters report zero underruns.
  [C1256](../evidence/macos-metal-coreaudio-period-pair-c1256.json).
  C1260 confirms six window transitions per game at Metal 2×, with 2,488
  runtime audio callbacks and zero underruns in each session. After entering
  4480×2520 fullscreen, the approximately five-second samples measure
  60.00 presentations/s in GoW I and 55.46 in GoW II. Listening and
  sustained cadence still require acceptance. [C1260](../evidence/macos-arm64-retail-save-reopens-c1260.json).
  At 2× in Rhodes, C1268 runs two pairs in opposite orders. Presentation
  gaps longer than one refresh fall from 31 and 26 in the control to 3
  in each candidate run. All four reach frame 6,001 with matching cycles
  and GS counters and zero audio underruns. One candidate run still has
  an 83.33 ms gap, with 56.54 ms from the EE post to the VU relay.
  Promotion depends on diagnosing this tail and on package acceptance.
  [C1268](../evidence/macos-metal-coreaudio-pacing-c1268.json).
  Two C1269 repeats of the 2× Rhodes candidate deliver 59.90 and 59.96
  presentations/s, with a maximum interval of 33.33 ms. In the seven
  intervals longer than one refresh, the EE→VU relay takes up to 6.78 ms.
  The transition pair confirms focus loss and return, fullscreen entry and
  exit, minimize and restore with 2,488 runtime callbacks and zero underruns in
  each mode. The cause of the 83.33 ms gap and listening acceptance on the
  delivery package remain open. [C1269](../evidence/macos-metal-vu-relay-trace-c1269.json).
  C1270 integrates the audio pacing clock into the Metal host in the local
  macOS ZIP. The extracted CLI rebuilds the two runtimes and reopens GoW I
  and II at 1× and 2×. Both generated runners confirm selection based on
  the SDL callback on CoreAudio and complete all six AppKit transitions
  with zero underruns. At 2× on Metal with 4480×2520 fullscreen output,
  GoW I delivers 59.96 presentations/s and GoW II delivers 59.94 over
  48.23 s per game. The maximum interval is 33.33 ms and both sessions
  record zero underruns. Listening and delivery-revision acceptance
  remain open. [C1270](../evidence/macos-metal-package-pacing-c1270.json).
  In C1154, at 4× with 3840×2160 window output, the C1150 ZIP
  delivers 59.90 presentations/s over 48.67 s in GoW I and 59.93
  over 40.58 s in GoW II, during the focused intervals. The p99 is
  16.67 ms, and each run records 2,347 CoreAudio callbacks with
  zero underruns and zero interpreted VU1 calls. [C1154](../evidence/macos-metal-current-uhd-c1154.json).
  C679 measures 5,460 GoW I frames from the altar to Hydra combat.
  In a 1920×1440 window, 1× and 3× deliver 59.94 and 59.72
  presentations/s over about 86 seconds in focus. The 2× and 4× window
  samples are shorter after focus loss. The 4× trace at 3840×2160 records
  94 presentations. Focus is lost during warm-up. All five runs
  reach the frame limit and record 21,355 CoreAudio callbacks with zero
  underruns. The 2× scene still reports 51,204 interpreted VU1 calls.
  [C679](../evidence/gow1-hydra-sustained-metal-c679.json).
  C735 repeats the 2× window and 4× at 3840×2160 on Apple M4. Over about
  86 continuous seconds in focus, Metal presents 59.83 and 59.70 frames/s.
  The longest intervals were 33.33 and 83.33 ms. CoreAudio records 4,271
  callbacks with zero underruns per session.
  [C735](../evidence/gow1-hydra-sustained-metal-c735.json).
  C736 uses the runner with the 18 VU1 programs compiled in C681. On the
  same route, it measures 59.92 presentations/s in a 2× window and 59.74
  at 4× with 3840×2160 output, with about 86 continuous seconds in focus
  per run. Both runs have zero interpreted VU1 calls and zero underruns in
  4,271 CoreAudio callbacks per run. The 99th-percentile interval is
  16.67 ms, with peaks of 33.33 ms at 2× and 83.33 ms at 4×. Listening,
  fidelity and performance in the default package flow remain open.
  [C736](../evidence/gow1-hydra-expanded-display-c736.json).
  C738 uses the same runner at 4× in native 4480×2520 fullscreen. Over
  86.43 continuous seconds in focus, it measures 56.91 presentations/s,
  a p99 of 33.33 ms and a maximum of 100.00 ms. It records zero interpreted
  VU1 calls and zero underruns in 4,271 CoreAudio callbacks. Fullscreen at
  this resolution remains below the target of approximately 60.
  [C738](../evidence/gow1-hydra-native-fullscreen-c738.json).
  C742 compares two drawable wait limits in the same diagnostic executable
  and on the same native fullscreen route. The 8 and 13 ms runs measure
  56.03 and 58.76 presentations/s, with 346 and 85 timeouts across the full
  runs. CoreAudio records zero underruns in both. Acceptance requires
  repeated tests in both games and listening during package transitions.
  [C742](../evidence/gow1-hydra-fullscreen-wait-c742.json).
- [x] Opt-in native GS CLI flow: `build-gs`, `verify/run --native-gs`, atomic
  publication and resources independent of build caches; own program at
  1×/2×/4× and refusal controls. [Contract](development.md#experimental-gs-runner-build).
- [ ] Promote the accepted backend into the default CLI build/run flow with
  origin, cache and state verification; preserve previous runners until acceptance.
  The packager can select this flow in an acceptance candidate. The CLI uses
  the same profile for building, verification, execution, and updates.
  The ARM64 and Linux x86_64 candidates pass an owned ISO with Metal and
  Vulkan/Lavapipe. The Windows ZIP from the same revision passes launch
  and repair. Its CLI also passes build, execution, and update with a
  synthetic ISO in Direct3D 12/WARP. Fidelity and performance in the final
  path retain separate acceptance.
  [Package selection](distribution.md#candidate-with-native-gs-as-the-default) · [Mac](../evidence/macos-native-default-cli-c1054.json) · [Linux](../evidence/linux-native-default-cli-c1055.json) · [Windows](../evidence/windows-native-default-package-c1057.json) · [WARP](../evidence/windows-native-default-warm-c1063.json).
- [x] Opt-in GS EE→GS history separates DBP/DBW/DPSM destinations.
  IMAGE/HWREG regression with 94 checks and both-game 2× replays checked;
  broader physical coverage retains separate acceptance; C66 checks strict
  Flush in the qualified suite.
  [C61](../evidence/gs-upload-history.json).
- [x] Order Metal expansion-index initialization with its first GPU consumer.
  Indexed-copy regression with reversion, three production controls and both
  GoW 2× replays checked; general fidelity and interactive acceptance remain
  open. [C62](../evidence/gs-metal-initialization.json).
- [x] Stop at frame zero when Metal is unavailable. The runner returns
  status 2 and the CLI propagates the failure. The own ISO retains state,
  cycles, FIFO pixels and 24 captures at 1×/2×/4× with a GPU available.
  [C170](../evidence/gs-metal-unavailable.json).
- [x] Normalize Metal ColorClip clears with float divisors. Frontend
  regression with modulo256 RGB/masked alpha at 1×–4× and both-game replays;
  other equations, formats and general acceptance remain open.
  [C65](../evidence/gs-metal-colorclip-clear.json).
- [x] Invalidate only pixels actually delivered by admitted partial uploads.
  Own 13-format ledger, physical CT32 RGBA at 1×–4×, reversion and 2× replays;
  remaining coherence contracts retain separate acceptance.
  [C64](../evidence/gs-upload-spans.json).
- [x] Coalesce dirty regions in their original domain, preserving unwritten
  gaps. Own scalar regression, reversion and both GoW 2× replays; aliases,
  filtering and overall coherence retain their own gates.
  [C63](../evidence/gs-dirty-union.json).
- [ ] Correct and validate point, line, triangle and sprite coverage bounds;
  compare physical rendering and VRAM readback at 1×, upscaled and with AA1,
  extending own programs to real scenes.
- [ ] Extend scene/effect fidelity, feedback, alpha/PCRTC and state rebuilds.
  C56/C57 cover measured 2× intervals and unfinished-primitive transport.
  C66 checks Flush invariance in the own suite; interlacing and extended
  scenes remain open.
  [Targets](../evidence/gs-metal-target-state.json) · [Primitives](../evidence/gs-primitive-state.json).
  C1003 repeats strict Flush with the Metal component built by the
  `5e4574b` ZIP. The 18,525 cases include GPU pixel readback in eight formats.
  The test confirms 24 destination-alpha cases with framebuffer fetch and
  byte-identical continuation after restore at 1× and 4×. In extended RTA
  history, the AOT session retains zero differences and raw Freeze repeats
  the 95,876 known differences at 2× and 4×.
  [C1003](../evidence/metal-delivery-component-gates-c1003.json).
  C1146 fixes Z writes in the second Metal alpha-test pass. The `KEEP`,
  `FB_ONLY`, `ZB_ONLY` and `RGB_ONLY` failure modes pass at 1×, 2× and 4×,
  with exact checks of both color and depth in VRAM.
  [C1146](../evidence/metal-alpha-test-depth-c1146.json).
  The component rebuilt from the C1150 ARM64 extraction verifies all 24
  color and Z cases and whole-state continuation at 1× and 4×. [C1150](../evidence/macos-metal-alpha-package-c1150.json).
  In C806, replaying the Athens cinematic with the reference `SMODE1` value
  in a checkpoint copy changes the capture from 1280×960 to 1280×896 and
  removes the lower band in the sample. Both native runs stop at the same
  frame and cycle. The result covers headless capture.
  [C806](../evidence/gow1-athens-rooftop-encounter-c806.json).
  C807 uses the same capture interval in three replays. Setting `SMODE1`
  alone or applying the measured NTSC CRT configuration produces the
  same 1280×896 image, with identical EE cycles and RAM across runs. The
  reference preserves an explicit zero write after `SetGsCrt`.
  [C807](../evidence/gs-crt-register-reference-c807.json).
  C808 programs the register at that call and preserves ordinary guest
  writes. The Metal runner checks 24 selectors and five owned controls.
  The retail replay resumes from an intact checkpoint, executes the
  game's call and reproduces the 1280×896 capture. The resulting state
  reopens with the correct register. [C808](../evidence/gs-native-crt-smode1-c808.json).
  C809 verifies the same register during a headless GoW II boot on Metal
  at 2×. `refresh-runtime` reuses 157 AOT files and 457 discovery files.
  At 1,200 frames, the cycles, EE RAM, PCM, and four captures match. Both
  runners resume the prior state and produce the same state 120 frames
  later, with no new CRT call. On-screen presentation and other GoW II
  scenes still require validation. [C809](../evidence/gow2-native-crt-c809.json).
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
  918 own cases, buffer growth and both-game 2× replays checked. C66
  complements transport with cache coherence and passes the strict Flush
  suite; general fidelity retains separate acceptance.
  [C57](../evidence/gs-primitive-state.json) · [Diagnostic](../evidence/gs-freeze-boundary.json).
- [x] Expose original GS/Metal command timing without new GPU waits;
  own 1×/2×/4× controls and both-game replays preserved.
  [Metric and limits](../evidence/gs-metal-timing.json).
- [x] Stabilize RGBA32/Z32 point-readback phase: 576 own comparisons at
  1×–8× and both-game 2× replays. Other formats/interactions remain open;
  C66 checks strict Flush. [C58](../evidence/gs-readback-center.json).
  Shifting filtered uploads recovers values but worsens physical registration;
  candidate not adopted. [Diagnostic](../evidence/gs-preload-phase.json).
- [x] Measure CPU, GPU, VU and displayed frame intervals on the `4890034`
  package's GS/Metal path. The `MTLDrawable` probe in C537's measurement
  bundles covers Hydra and Rhodes at 1×/2×/3×/4× with 1920×1440 output, and
  both at 4× with 3840×2160 output for 5,280 guest
  frames each. The data records the internal scale, checkpoint resolutions,
  drawable dimensions and CoreAudio counters.
  [C537](../evidence/metal-package-presentation.json) · [Protocol](performance.md).
- [x] Diagnose SPU2 offline with own inputs and an original-source reference:
  strict routing/envelope differences retained, without changing the mixer.
  [Method and failures](../evidence/spu2-routing.json).
- [x] Qualify the original ARM64 DSP candidate on the real IOP: explicit
  Rust/CMake targets, 24 inputs/144 reference-equal files, 136 DMA/IRQ/state
  checks and three fresh-process resumptions. [Routing](../evidence/spu2-core1-routing.json) ·
  [Resumption](../evidence/spu2-core1-restore.json).
- [x] Rust/CLI/CMake SPU2 selection: opt-in candidate, cache/receipt/log
  identity, separate v26/v27 snapshots and retained legacy readers. Own-program CLI, an older receipt
  and both-game loads checked. The C56 v13/GS3 replays retain all 61 post-load
  frames, entire final state and PCM per game. The C56 package reproduces this
  gate with fresh AOT; default adoption and listening/AV sync retain their criteria.
  [C54 build](../evidence/spu2-build-selection.json) · [C56 package](../evidence/macos-gs3-package.json).
- [x] Candidate PCM finalization before EOF: 64 own sample counts, every
  residue modulo 32, WAV and the existing transport against original PCM.
  No new cycles; not listening/AV sync acceptance. [C53](../evidence/spu2-producer-eof.json).
- [ ] Fix and validate SPU2 dry/wet routing, inter-core mixing and reverb,
  reusing original DSP. The ARM64 check covers four core 1 cases varying
  external input, local voice and reverb. Resumption preserves state and the
  IOP clock and checks PCM against the PCSX2 capture. The current ARM64 build
  repeats the component checks and verifies core 1 PCM in a fresh process.
  [C571](../evidence/m5-m7-c571-local-gates.json).
  C573 compares the same 24 inputs with the default mixer and the candidate.
  `web-recomp` matches 1 of 24 final PCM streams. `pcsx2` matches all 24 and
  reproduces silence in the core 1 control with reverb disabled. The test
  also observes the cycle when the last batch is delivered.
  [C573](../evidence/spu2-mixer-comparison-c573.json).
  C580 checks four AutoDMA streams and two fresh-process restores in the
  native SPU2 suite. C581 verifies four GoW states and emulated clock phase
  over two intervals. Broader game coverage, interpolation and envelopes,
  listening and A/V sync at the physical output still need validation.
  [C580](../evidence/spu2-autodma-c580.json) · [C581](../evidence/spu2-retail-clock-state-c581.json).
  C982 verifies SPU2 section serialization at seven checkpoints and clock
  phase over five intervals in both games with the opt-in original SPU2.
  Both GoW II pairs preserve the PCM count with different inputs.
  [C982](../evidence/spu2-treasury-pegasus-clock-c982.json).
- [x] Fix 3× triangle point sampling in PS2 Web Recomp. UV/STQ identity and
  perspective STQ with and without AA1 pass at 2–8× on the M4. The original
  identity control and the perspective test also pass at 1×.
  [Evidence](../evidence/gs-point-triangle.json).
- [x] Bound bin-list counts and allocation in PS2 Web Recomp. The renderer
  rejects over-limit batches before packing and preserves draw order for
  accepted batches. Exact limits, allocation failure and overlapping pixels
  were verified on the M4. [Evidence](../evidence/gs-bin-capacity.json).
- [x] Handle Web Recomp capacity failure. The render worker releases pending
  requests with MTVU on and off. The runtime refuses an incomplete
  snapshot and returns an error. SDL test drivers drain pending PCM and
  commit the synthetic card once. Legacy import into GS/Metal runs at
  1×/2×/4× and keeps the original AOT receipt and executable.
  [C166](../evidence/gs-capacity-stop.json).
- [ ] Retire replaced components after acceptance, keeping the project small
  and its evidence/history recoverable.

Comparable Apple M4 targets: approximately 60 FPS at 2×/4× and near 50 FPS
at 8× in the reference segment. These remain targets without sustained
acceptance. No wgpu API performance limit was established. Widescreen stays
on the radar: proportions, HUD and framing/projection need separate validation;
stretched output does not satisfy the requirement.

### M7 — Distribution

- [x] Extract ARM64 ZIP `1c055c0` outside the checkout, use public bootstrap
  and run an owned ISO at 1×/2× and check whole-state resumes. The included CLI
  test passes frame, scale, discovery and timeout controls. CLI, original
  compilers and inventory preserved. The prior ZIP verifies refusal of
  preexisting adapted caches. Same prepared Mac, ad hoc signature.
  A fresh extraction of ZIP `77ce2b8` repeats the synthetic proof with
  boots at 1×/2× and a whole-state resume at 1×.
  Another extraction checks the live CLI deadline and manual repair preserves
  nine cache and data entries.
  ZIP `82fa7a2` repeats bootstrap and the Metal proof in a fresh extraction,
  runs all eight Web Recomp shutdown controls and confirms the CLI timeout.
  The same CLI reopens both cached GoW builds headlessly at 2×.
  ZIP `aeb6436` passes bootstrap in a fresh extraction, the own ISO build,
  1×/2× boots, 1× resumes and controlled failure when Metal is unavailable.
  The timeout observer uses the host with the same extracted CLI and runner.
  [Earlier bootstrap](../evidence/macos-stock-bootstrap-consumer.json) ·
  [C165 repair](../evidence/macos-c165-consumer.json) ·
  [C166](../evidence/macos-c166-consumer.json) ·
  [C170](../evidence/macos-c170-consumer.json).
  In C180, the shared producer builds the GS/Metal ZIP from `eea833a` and
  retains it after qualifying a fresh extraction. The extracted CLI passes
  1×/2× boots, 1× whole-state resumes, and deadline cleanup.
  [ARM64 candidate](../evidence/macos-metal-producer.json).
  In C189, the producer uses `--gs-input-package` to repeat the proof with
  4,008 verified inputs from an earlier extraction. The producer runs with
  local input paths blocked. The extracted CLI confirms execution and
  process shutdown on the host. Ad hoc signing on the same prepared Mac.
  [Production from package inputs](../evidence/macos-metal-pinned-inputs.json).
  ZIP `5803cab` repeats the proof and checks all 144 EFU reads through
  the extracted CLI in Metal at 1×/2×. [C193 candidate](../evidence/macos-c193-consumer.json).
  ZIP `da975cd` repeats the extraction and checks all 176 C206 reads at
  the same scales. [C207 candidate](../evidence/macos-da975cd-candidate.json).
  The extracted CLI also builds GoW I and II from their ISOs in new state
  directories. `verify` passes and headless Metal 1×/2× runs complete 1,500
  frames per scale. The EE cycle count matches across scales for each title.
  The GoW II card copy retains its hash and modification time.
  [C209 boots](../evidence/macos-da975cd-retail.json).
  ZIP `5526f6f` confirms all 192 EFU reads and repeats the four retail boots in
  new state directories outside the checkout, with the checkout and network
  denied. Same prepared Mac, ad hoc signing. Review found the checkout path
  in the binary, so the artifact stays local. [C214 candidate](../evidence/macos-5526f6f-candidate.json).
  ZIP `e198d62` repeats the checks with the remapped path. The audit finds
  zero occurrences of the private prefixes in the full ZIP and its bundled
  GS archive. Same prepared-Mac execution scope.
  [C215 candidate](../evidence/macos-e198d62-candidate.json).
  ZIP `3d972fa` passes 208 EFU reads and seven P sequences at 1×/2×
  and after a 2× refresh. The extracted candidate repeats the four retail
  boots under the same local acceptance scope and ad hoc signature.
  [C240 candidate](../evidence/macos-3d972fa-candidate.json).
  ARM64 ZIP `433b238` includes the IPU DMA fix. In a new extraction,
  the CLI passes Metal build and run of an original ISO and matches all
  208 DMA bytes at 1×/2× with checkout and network access denied. Inventory
  and ad hoc signature are verified on a prepared Mac. [C295 candidate](../evidence/macos-433b238-candidate.json).
  The same CLI builds a new GoW I runner outside the checkout and verifies
  it before two headless Metal boots at 1×/2×. Each scale reaches 1,500
  frames with 7,383,114,367 EE cycles and zero interpreted VU1 calls.
  [C301 boots](../evidence/macos-433b238-gow1-retail.json).
  The GoW II run passes extraction and offline preparation in RAM. After
  its first exploration, Bash 3.2 fails to create the entry merge temporary
  file. The Python call without a here-document passes the synthetic control.
  The C295 ZIP GoW II build stops at this point. [C306](../evidence/macos-bash-discovery-enospc.json).
  The C310 CLI rebuilt from source completes GoW II build and verification,
  then runs 1,500 frames at Metal 1× and 2× with matching EE cycles.
  The standard suite passes. [C310](../evidence/macos-discovery-portability.json).
  ARM64 ZIP `338dd28` passes extraction, payload audit, and offline bootstrap.
  Its packaged CLI recompiles GoW I and II in fresh state directories, passes
  `verify`, and runs 1,500 headless frames per title and scale at Metal 1×/2×.
  The original IPU DMA fixture matches 208 bytes per scale. This run uses
  the same prepared Mac and ad hoc signing.
  [C311](../evidence/macos-338dd28-candidate.json).
  The exact CLI from that ZIP also verifies and opens the cache created
  by package `433b238` for the owned test ISO at Metal 3×. Both versions
  run eight frames with matching cycles, four FIFO pixels and the
  expected EE/VU results. The cache preserves 287 file and link entries.
  [C356](../evidence/macos-338dd28-candidate.json).
  The standard delivery receipt verifies with the exact same ZIP. A
  fresh extraction repeats offline bootstrap and the owned ISO build
  from the pinned inputs with access to installation C295 blocked.
  IPU DMA passes at Metal 1×/2× with 208 bytes checked per scale.
  [C360](../evidence/macos-338dd28-candidate.json).
  The ARM64 ZIP built from `main` at `311863c` passes a fresh installation
  with pinned inputs on a prepared Mac. GoW I and II rebuild from ISO and
  complete 1,500 headless frames at Metal 1×/2×. Runner origins report
  snapshot v37. All 4,882 files remain intact after the tests, and the
  verifier rejects a payload change. All eleven binaries support ARM64
  and pass strict signature verification. The original IPU DMA fixture
  matches three cases and 208 bytes at each scale. The package uses local
  ad hoc signing. Interactive acceptance, installation on another Mac and
  notarization remain open.
  [C369](../evidence/macos-311863c-candidate.json).
  ARM64 ZIP `1f90a74` includes the IPU FIFO fix. A fresh extraction builds
  both GoWs from ISO and completes 1,500 headless frames at Metal 1×/2×
  with the same EE cycles as C369. Runner origins report v47. The owned
  fixtures match 208 DMA bytes and 608 FIFO bytes per scale. All 4,896
  files stay intact and all eleven binaries pass strict signature
  verification. The Rust tests and the Python suite with the ZIP's launcher
  pass. Installation on another Mac and notarization retain separate criteria.
  [C379](../evidence/macos-1f90a74-candidate.json).
  A manual same-path update from `311863c` to `1f90a74` preserves
  16,251 private entries and reopens the GoW I and II v37 caches. The
  eight Metal 1×/2× boots preserve runners, cycles and memory cards.
  Repair of a simulated mixed payload preserves the installation data.
  The explicit refresh of both runners loads v37 and saves v47 after
  300 frames at Metal 2×, with matching cycles against each title's
  control. [C380](../evidence/macos-1f90a74-update.json).
  ARM64 ZIP `a39a28c` includes the DMA/VIF tag fix. A fresh extraction
  completes offline bootstrap, matches the fixture's 704 bytes at Metal
  1×/2×, and rebuilds both GoWs from ISO. The four 1,500-frame boots
  preserve the cards with zero interpreted VU1 calls. All 4,903 files stay
  intact. Interactive acceptance, installation on another host, and
  notarization retain separate criteria.
  [C383](../evidence/macos-a39a28c-candidate.json).
  ARM64 ZIP `7746dc8` includes the `IPU_CMD` and `CHCR` corrections.
  After fresh extraction and offline bootstrap, the fixtures match 30
  `IPU_CMD` reads and 14 DMA cases at Metal 1×/2×. GoW I and II build from
  their ISOs and complete 1,500 frames per game and scale with their cards
  intact. The extracted CLI passes the standard execution tests. Notarization
  and installation on another Mac retain separate acceptance criteria.
  [C397](../evidence/macos-7746dc8-candidate.json).
  In an isolated extraction of the same ZIP, C420 registers GoW I after
  12,000 discovery frames. `compile-vu` adds the Athens recordings,
  preserves the card and previous bindings, and removes 68,573 interpreted
  VU1 calls in the 2× replay. All 43 captures, whole state, cycles and PCM
  match. `run --native-gs` reopens the cache from 1× through 4×.
  [C420](../evidence/macos-athens-vu-package.json).
  Manual update `311863c` → `a39a28c` preserves all 1,163 inventoried
  GoW I profile entries, including its card. The new CLI verifies the
  v37 cache and explicitly refreshes it to v47. This check covers one
  title on the prepared Mac. [C384](../evidence/gow1-hydra-cold-sample-window.json).
  A manual same-path update from `338dd28` to `311863c` preserves 16,248
  private entries and the cached runners for both GoWs. After overlay,
  both reopen their v27 caches at Metal 1×/2× without rebuilding. Each
  1,500-frame headless run matches the EE cycles and preserves its card.
  Preflight rejects a payload change on either side before copying.
  In-game save loading, interrupted-copy recovery for this pair, and
  installation on another machine retain separate acceptance criteria.
  [C370](../evidence/macos-311863c-update.json).
  The launcher from ZIP `311863c` preserves discovery when refreshing two
  historical profiles with `refresh-runtime`. At Metal 2×, refreshed runners
  load the fourth save for The Hydra Attacks and Return from Hades from their
  menus. Omitting confirmation keeps the same saves highlighted. Card copies
  remain intact and the runners write v37 snapshots. Compared with the v27
  runners, cycles match for GoW I and differ by two for GoW II. Captures and
  PCM differ in both titles. The launcher also makes separate boots of the
  refreshed artifacts. [C371](../evidence/macos-311863c-slot4-menu-load.json).
  The launcher in a fresh extraction of the same ZIP refreshes both profiles.
  The runners write to empty slots on test cards, slot four in Shipwrecked
  Vessel (GoW I) and slot five in Return from Hades (GoW II). Each game
  reports `Save Complete`, loads the new file in a fresh process and returns
  to its altar. Controls without confirmation and the reloads preserve every
  card byte. The tests use headless Metal 2× and dummy audio. GoW I uses the
  VU1 interpreter on this route. Interactive acceptance remains open.
  [C372](../evidence/macos-311863c-card-roundtrip.json).
- [x] Prepare the first build through the Mac package: clean-source ZIP, public
  bootstrap and GoW II→GoW I builds without previous per-title AOT. Each game
  completes 12,000-frame discovery, registration and cached 1×/2× boots with
  checkout/Homebrew/network denied during build; GoW II reopens after building
  GoW I. All 2,879 checked entries stay intact across boots. Existing GoW II
  data and 410 shared binaries are retained; CMake deltas remain explicit.
  No consumer `card.ps2` materialized; original external cards stay intact.
  Earlier refresh and
  library-refusal controls retain their own provenance. Another machine,
  AV/FPS and Apple trust remain open.
  [Scope](../evidence/macos-fresh-install.json).
  C425 repeats the flow from pinned public inputs with the `d2651f4` ZIP.
  Both caches reopen with Homebrew blocked.
  [C425](../evidence/macos-d2651f4-candidate.json).

- [x] Close packaged GS/Metal development inputs: 82 pinned headers, eight
  dylibs and notices. GoW II rebuilds GS/host without Homebrew, `pkg-config`,
  checkout or network access, recompiling EE/VU from prior discovery/generated
  sources; 1×/2× boots preserve cards/AOT sources. Installed compiler/SDK and tools are still required; complete
  clean installation remains open.
  [Scope](../evidence/macos-gs-build-dependencies.json).
- [x] Base CLI candidates on all three hosts: per-target inventory/notices,
  extraction outside checkout, in-place source preparation, doctor/inspect and
  integrity/persistence controls. Package ISO→AOT and clean installation
  retain separate criteria. Mac includes retained ZIP/receipt, external copy,
  native verification and CLI execution. Private upload/download passes for
  the ARM64 macOS baseline CLI candidate `4d7ff89`.
  [Scope](../evidence/framework-packages.json) ·
  [C432 transport](../evidence/macos-hosted-candidate-4d7ff89.json).
- [x] Consume the macOS GS/Metal package from the GoW I ISO: fresh SDL/recompilers
  and AOT in the external copy, without Rust and with consumer checkout access
  denied. Two inputs preserve whole state/PCM/cycles/images; incremental VU,
  refresh and cached 1×/2× boots preserve card/marker. Retained ZIP/receipt and
  received copy verified. Prepared host, no physical or clean-install acceptance.
  [Mac scope](../evidence/macos-native-consumer.json).
- [x] Consume the current macOS package with GoW II: 12,000-frame discovery,
  fresh AOT and three pinned numerical sources, without checkout access. Two
  inputs preserve state/PCM/cycles/images; 18 recorded VUs reduce 283/334
  interpreted calls to zero. Refresh, own v27 restore and cached 1×/2× boots
  preserve cards/artifacts. Prepared host; AV/FPS, clean installation and
  Apple trust remain open. [Scope](../evidence/macos-gow2-consumer.json).
- [x] Consume the Linux x86_64 package outside checkout: fresh dependencies
  through public bootstrap, unregistered owned ISO→EE/VU AOT→Vulkan at
  1×/2×, virtual X11 and whole-state continuation. Five cached files retain
  SHA/mtime; six GS states and guest cycles match the control. Installed tools,
  Lavapipe/dummy audio; games and clean installation retain separate acceptance.
  The `c4ed8b1` TAR.GZ passed CI with same-archive recovery and incremental
  update. The download passed SHA-256, receipt and 935-file inventory checks.
  [Linux package](../evidence/linux-x86-package-c4ed8b1.json).
  The same TAR.GZ in a local VM on the M4 rebuilds GoW I and II offline
  from read-only ISOs and opens each cache on Vulkan/Lavapipe at 1×/2×.
  Debian x86_64 runs through CPU translation.
  [Local proof](../evidence/linux-x86-retail-local-vm.json).
  The `f96a410` TAR.GZ CLI passes the inventory check after a fresh extraction
  and reopens both games at 1×/2×, with 120 frames per scale. Each game's
  runner, ELF, origin and `build-gs.json` retain their SHA-256 and mtime.
  The ARM64 VM uses 4 GiB, Debian x86_64 user space via
  Rosetta, Vulkan/Lavapipe and test audio.
  [Cache proof](../evidence/host-memory-observations.json).

- [x] Qualify the public ISO→EE/VU AOT→GS/D3D12 flow on Windows x86_64/
  WARP: registration/run/verify, both mixers, Win32/dummy audio, whole states
  and nine SIO2/card cases per mixer. Three integrity controls, interrupted
  rebuild and SHA/mtime cache checked; physical hardware and commercial
  games retain separate acceptance. [Scope](../evidence/windows-aot-host.json).

- [x] Consume the Windows x86_64 ZIP outside the checkout on D3D12/WARP.
  The CLI at `c4ed8b1` builds the runner from the owned ISO and packaged sources,
  passes the tested options and resumes whole state with both mixers.
  Incremental update with `pcsx2` retains RAM and cycles. Reapplying the
  same ZIP preserves 13 items. SHA-256, PE32+ AMD64 and the 942-file
  inventory were checked after download. [ZIP and CI](../evidence/windows-x86-package-c4ed8b1.json).

- [x] Qualify `build-gs --iso` with an own ISO on Mac and Linux x86_64/
  Lavapipe CI: EE/VU discovery, direct origin v2, publication, execution,
  VU effect37/control0, FIFO and whole-state continuation. Linux adds 172 GS
  checks and normal/warm virtual X11 windows. Legacy-import GoWs retain 2×
  replays. Both GoWs on Mac add direct/incremental cycles, refresh and
  cached launch with strict segment comparisons against imported AOT;
  GoW I includes two input sequences. Broader coverage and Linux games
  remain open. [Own flow](../evidence/native-iso-build.json) ·
  [GoW I/scope](../evidence/gow1-native-iso-lifecycle.json) ·
  [GoW II/scope](../evidence/gow2-native-iso-lifecycle.json).

- [x] Share the Metal/Vulkan native CMake driver with generated or imported
  AOT. Own Linux ARM64 code exercises GIF/FIFO and GS5 continuation with
  whole-state equality; Mac contracts and ISA/mixer families stay separate.
  The x86_64 Rust pipeline with an own ISO is separately qualified; games
  and distribution retain their own acceptance. [C72](../evidence/native-aot-host.json).

- [x] Build through Rust and execute the isolated original GS/Vulkan in Linux
  x86_64 CI: 64 own drawing/FIFO, plane and state checks at 1×/2×.
  Software Vulkan; the ISO flow above adds EE/VU AOT host coverage. Games
  and physical GPU retain separate acceptance. [C70](../evidence/gs-vulkan-component.json).

- [x] Bound macOS execution payloads per game: a new signed file per launch,
  identity-based bundle reuse and per-log provenance. Six actual launches of
  existing executables, link/concurrency refusal, failures and timeout checked.
  This does not qualify recovery after CLI death. [C69](../evidence/launch-staging.json).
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

- [x] Check manual macOS repair after interrupted copies: two observed
  SIGKILLs and a write failure, with intact input reapplied at the same path.
  Inventory/signature pass; cache, tools and persistence remain intact, with
  GoW II cached 1×/2× boots and no rebuild. Prepared Mac; no atomicity or
  clean-machine acceptance. [Scope](../evidence/macos-update-recovery.json).

- [ ] Bring the accepted backend and its pinned GPU sources/resources into
  dependency preparation and consumer packaging, with verified install/update.
  The three local candidates aligned at `677d06f` have evidence per target.
  The ARM64 ZIP from `b8cb4dd` refreshes and reopens both GoWs from cache
  in headless Metal at 1×, 2× and 4× through the default profile.
  [C1136](../evidence/macos-metal-drawable-package-c1136.json).
  The Linux TAR.GZ from `bfd82b3` repeats the default profile's build,
  resume and virtual window on Vulkan/Lavapipe. [C1134](../evidence/linux-x86-delivery-package-c1134.json).
  C1137 aligns the TAR.GZ to `b8cb4dd`. The existing synthetic profile
  reopens at 1×, 2× and 4× after the upgrade and also runs in virtual X11.
  [C1137](../evidence/linux-x86-metal-aligned-c1137.json).
  The ARM64 ZIP and Linux TAR.GZ from `5726095` package the MFIFO fix.
  In the macOS installation, the updated runtime executes the fixture
  through the default Metal path and matches all 784 bytes. Both GoWs
  reopen at 1×, 2× and 4× and replay 8,100 Hydra and Rhodes frames at 2×.
  Linux rebuilds the synthetic ISO and matches the 784 bytes at 1× and 2×
  with Vulkan/Lavapipe and dummy audio.
  [C1140](../evidence/macos-mfifo-package-c1140.json) ·
  [C1141](../evidence/linux-mfifo-package-c1141.json).
  C1150 produces the ARM64 ZIP from `266d241`, verifies local signatures
  after extraction and tests Metal recipe repair. The default CLI updates
  both GoW profiles, reopens them at 1×, 2× and 4× and preserves their cards.
  At Metal 2×, GoW I loads the balcony save from the title menu and GoW II
  resumes the Rhodes checkpoint. The test uses SDL dummy. [C1150](../evidence/macos-metal-alpha-package-c1150.json).
  C1152 builds the Linux TAR.GZ from the same revision. Debian amd64
  under Rosetta verifies 1,541 files, the upgrade from C1141 and
  repair in a clean guest, preserving the save and cache markers.
  The packaged fixture passes in Vulkan/Lavapipe at 1× and 2×,
  with the expected 784 bytes and dummy audio. [C1152](../evidence/linux-x86-metal-alpha-aligned-c1152.json).
  On Windows, the ordinary synthetic ISO flow passes in Direct3D 12/WARP
  in a prepared VM. [C1063](../evidence/windows-native-default-warm-c1063.json).
  For the `266d241` Windows ZIP, C1181 gathers the D3D12 inputs and
  rebuilds the Rust transport from official components. C1185
  verifies the Windows x64 ISO and UTM hashes and stages the clean
  offline installation recipe.
  [C1185](../evidence/windows-x86-foundation-media-c1185.json).
  The fresh installation confirms Windows Server 2022 x64 build
  20348 with networking disabled. After a normal shutdown, the QCOW2
  base is sealed read-only for the production and validation overlays.
  [C1185 boot](../evidence/windows-x86-fresh-foundation-c1185.json).
  The C1187 offline producer medium combines the derived recipe and
  its inputs. All 11 files match when read back from the ISO.
  [C1187](../evidence/windows-x86-producer-medium-c1187.json).
  The offline x64 producer builds the `266d241` ZIP, repairs the
  extracted CLI and preserves both markers. The stopped guest disk
  supplies the archive verified on the host. [C1187 build](../evidence/windows-x86-offline-producer-c1187.json).
  In a separate clean Windows VM, C1187 passes first launch, repair
  and rollback/upgrade from `677d06f` without elevation. The guest
  keeps both persistence markers. [C1187 clean VM](../evidence/windows-x86-clean-consumer-c1187.json).
  All three `266d241` packages match their inventories, source files and
  license notices. [C1204 inventories](../evidence/native-delivery-archives-c1204.json).
  C1145 wires the MFIFO fixture into Windows ZIP qualification through
  the extracted CLI. The probe already matches all 784 bytes at 1× and
  2× from the extracted Metal and Lavapipe packages. WARP execution on the delivery
  revision remains in validation.
  [C1145](../evidence/native-package-mfifo-gate-c1145.json).
  The `266d241` WARP trial builds Direct3D 12 and reaches its 360 s
  limit while compiling SDL2, before the first frame. Offline inspection
  confirms step 187 of 276 and preserves the disk for resuming.
  [C1187 diagnosis](../evidence/windows-x86-warp-offline-diagnosis-c1187.json).
  The delivery revision needs to rebuild all three packages with the VIF
  fix after `266d241` and rerun their execution checks.
  [C1215](../evidence/vif-unit-commands-c1215.json).
  The local ARM64 ZIP from `7c521bf` includes this fix. The CLI passes
  extraction, recipe repair and all 74 VIF fixture cases. C1236 builds
  a synthetic ISO through the ZIP's default Metal profile and matches all
  784 MFIFO bytes when reopening at 1× and 2×.
  [C1235](../evidence/macos-arm64-vif-package-c1235.json) ·
  [C1236](../evidence/macos-arm64-package-metal-mfifo-c1236.json).
  C1260 uses the extracted CLI to refresh both retail profiles with the
  corrected VIF, preserve the cards and reopen both games in Metal at
  1× and 2×. GoW I loads the balcony save and GoW II reads The Hand Cavern
  slot 10 written by PCSX2.
  [C1260](../evidence/macos-arm64-retail-save-reopens-c1260.json).
  The C1263 Linux TAR.GZ uses revision `e6ae57f` from the ARM64 ZIP. Clean
  extraction verifies all 1,636 files. The CLI passes repair and upgrade
  from C1238. Bootstrap recovers from a fetch failure and the synthetic ISO
  verifies MFIFO in Vulkan/Lavapipe at 1× and 2×.
  [C1263](../evidence/linux-x86-bootstrap-aligned-c1263.json).
  The C1264 Windows ZIP uses the same `e6ae57f` revision as the Mac and
  Linux packages. The offline MSVC producer verifies extraction and repair
  of all 1,643 files and selects Direct3D 12 by default.
  [C1264](../evidence/windows-x86-bootstrap-aligned-c1264.json).
  In the Windows x86_64 TCG guest, the C1244 MFIFO probe entered discovery
  compilation in both attempts, under 360 s and 900 s deadlines. The
  second deadline applied to the diagnostic only. The WARP reopens are
  still open. [C1257–C1259](../evidence/windows-x86-warp-build-deadline-c1259.json).
  C1265 authenticates the current ZIP in a prepared VM. New host swapouts
  stop Direct3D 12 component verification before the MFIFO probe starts.
  [C1265](../evidence/windows-x86-warp-host-memory-c1265.json).
  [Evidence](distribution.md#candidate-with-native-gs-as-the-default).
- [x] Recover from a truncated copy and migrate the prepared installation to
  `c4ed8b1` on all three targets. The owned-ISO migration rejects a mixed
  manifest and retains the memory card, marker and AOT files. Linux and
  Windows use software graphics in VMs. Windows restarts both mixers on WARP.
  [Recovery](../evidence/native-installation-recovery.json) ·
  [Metal](../evidence/macos-metal-package-upgrade-c4ed8b1.json) ·
  [Linux](../evidence/linux-x86-package-upgrade-c4ed8b1.json) ·
  [Windows](../evidence/windows-x86-package-upgrade-c4ed8b1.json).
  C626 qualifies the upgrade from `f96a410` to `bae1ffe` in Linux and
  Windows CI with a synthetic ISO. The caches reopen with matching cycles
  and preserve seven Linux and 13 Windows files by hash and mtime, including
  the cards. Both Windows mixers pass. [C626](../evidence/m7-bae1ffe-hosted-upgrades.json).
- [ ] Qualify clean installation and update recovery on user hosts. The
  current tests cover manual repair and cache migration.
  [GoW upgrade](../evidence/macos-2a10dd4-upgrade.json).
  The C1262 ARM64 ZIP recovers from a bootstrap download failure in a
  fresh extraction on the prepared Mac. The test uses local Git mirrors
  and verifies the three pinned commits. [C1262](../evidence/macos-arm64-bootstrap-retry-c1262.json).
  In a clean Windows VM, the C1264 ZIP opens without elevation and
  verifies 1,643 files. The test restores the truncated CLI. The upgrade
  from C1244 rejects the mixed manifest and reopens the predecessor with
  its previous manifest. The save and cache markers retain their hashes, sizes
  and timestamps.
  [C1264 clean VM](../evidence/windows-x86-bootstrap-aligned-c1264.json).
  In C1127, the ARM64 ZIP of `b644383` upgrades C1122 at the same path.
  Repair after rejecting the mixed installation preserves 1,200 files
  across both profiles. The separate extraction builds and runs the VIF
  fixture through `--legacy-gs` and matches all 800 bytes.
  [C1127](../evidence/macos-vif-stop-package-c1127.json).
  In C1136, the upgrade to `b8cb4dd` verifies all 5,549 files in the ARM64
  ZIP. Repair after rejecting the old Metal header preserves both prepared
  profiles and their cards. [C1136](../evidence/macos-metal-drawable-package-c1136.json).
  C1128 recreates a clean, offline Debian amd64 guest and verifies launch
  and repair of the C1055 control TAR.GZ. C1134 repeats the test with the
  `bfd82b3` package, verifies 1,519 files and qualifies the upgrade from
  `67a9c62`. [C1128](../evidence/linux-diskless-preflight-c1128.json) ·
  [C1134](../evidence/linux-x86-delivery-package-c1134.json).
  C1137 verifies 1,523 files on clean Debian and repairs the truncated
  CLI. Upgrading C1134 preserves the hashes, sizes and timestamps of
  eight synthetic-profile files, including the AOT archive and card.
  [C1137](../evidence/linux-x86-metal-aligned-c1137.json).
  C1140 rejects and repairs the stale MFIFO patch at the same install
  path. C1141 verifies 1,528 files on clean Debian and restores the CLI
  and patch after tampering while preserving the save and cache markers.
  [Mac](../evidence/macos-mfifo-package-c1140.json) ·
  [Linux](../evidence/linux-mfifo-package-c1141.json).
  In C1114, the prepared Mac upgrades `5e4574b` to `677d06f`. The older
  package's explicit option and the new package's ordinary commands reopen
  the same GoW caches and preserve 13 cache and persistence files.
  [C1114](../evidence/macos-native-default-retail-upgrade-c1114.json).
  C1057 passes launch, repair and upgrade from `5e4574b` in a clean,
  offline Windows x86_64 VM and preserves the persistence markers.
  [C1057](../evidence/windows-native-default-package-c1057.json).
  C578 verifies the inventories and licenses of all three fresh
  extractions on the Mac. The verifier rejects a truncated notice and
  accepts the restored copy with its persistent marker. [C578](../evidence/native-package-inventory-c578.json).
  C590 builds the Metal ZIP from the local tree through C589 and passes
  a fresh isolated extraction, owned ISO, incremental update and repair
  in place. C591 checks first launch and repair of `f96a410` on Debian
  amd64 without development tools, in an offline VM with Rosetta. C595
  builds the working-tree Linux TAR.GZ with Rust 1.100.0 and verifies
  1,041 files, CLI launch and repair of the new extraction with a preserved
  save marker. In C596, the user repeats the launch and repair of the current
  package through the VM console. Installation on user hosts remains open.
  [Mac](../evidence/macos-metal-c590-consumer.json) · [Linux `f96a410`](../evidence/linux-x86-clean-first-launch-c591.json) · [Current Linux](../evidence/linux-x86-current-package-c595.json) · [Attended validation](../evidence/linux-x86-interactive-c596.json).
  The `bae1ffe` CI TAR.GZ passes a clean launch and launcher repair on
  Debian amd64 via Rosetta, with all 1,066 files verified on extraction and
  after repair. Both synthetic save and cache markers remain intact.
  [C630](../evidence/linux-x86-ci-bae1ffe-clean-consumer-c630.json).
  C677 repeats the launch and repair using the `7d01324` CI TAR.GZ.
  Debian 12.15 amd64 via Rosetta verifies all 1,106 hashes before and
  after repair of the truncated binary. The guest uses a fresh in-memory
  installation without networking, a persistent disk or build tools.
  The save and cache markers keep their hashes, sizes and modification times.
  [C677](../evidence/linux-x86-ci-7d01324-clean-consumer-c677.json).
  The `5ea5445` Metal ZIP passes extraction into an accented HFS+ path,
  synthetic ISO boot and resume, incremental update and partial copy repair.
  Both GoWs repeat the C592 cycle counts and GS/VU1 counters in headless 1×
  and 2× boots. The `bae1ffe` upgrade on APFS rejects a mixed manifest,
  reopens the cache with matching cycles and preserves the hash and mtime of
  seven items, including the card. [C668](../evidence/macos-metal-delivery-c668.json).
- [x] Build and verify native packages in CI with pinned dependencies.
  macOS ARM64 CI verifies the extracted baseline ZIP. Linux x86_64/Vulkan
  (Lavapipe) and Windows x86_64/D3D12 (WARP) build and run an owned ISO
  through the extracted package. All three workflows retain the package
  and receipt by revision. The Metal package is tested on the prepared Mac.
  The `f96a410` downloads pass SHA-256, receipt and extraction checks. The
  macOS baseline ZIP CLI passes ad hoc signature, version and help checks.
  Linux and Windows pass the owned-ISO build, execution, incremental update
  and recovery through the extracted package CLI.
  [`f96a410` packages](../evidence/native-packages-f96a410.json) ·
  [CI artifacts](../evidence/native-packages-ea78738.json) ·
  [C432 transport](../evidence/macos-hosted-candidate-4d7ff89.json) ·
  [Metal package and GoW boots](../evidence/macos-metal-c4ed8b1-candidate.json).
  The `4890034` Metal ZIP builds GoW I and II in a fresh extraction with
  network and checkout access denied. The extracted CLI reopens both profiles
  headless from cache at 1×/2×. After updating VU1, the Hydra and Rhodes resumes
  record zero interpreted calls and preserve state, PCM, captures, card and
  cycles within each replay. [ARM64 proof](../evidence/macos-metal-4890034-candidate.json).
  The local C590 Metal ZIP builds both GoWs with the C589 VIF1/MFIFO sources
  and reopens them headless at 1×/2×. All four runs complete 1,500 frames
  with zero GS errors and zero interpreted VU1 calls. The original cards and
  the replay copies preserve their hashes. [C592](../evidence/macos-metal-c592-retail.json).
- [x] Qualify `bae1ffe` in native CI on all three targets. The second attempt
  passed all five required jobs after the repository became public. The
  receipts bind the base ARM64 ZIP, Vulkan/Lavapipe TAR.GZ and D3D12/WARP ZIP
  to the revision. All three inventories were checked after download.
  [CI C625](../evidence/m7-bae1ffe-hosted.json) · [Local evidence C624](../evidence/m7-bae1ffe-qualification.json).
- [x] Verify published revision `7d01324` on all three CI targets and the
  Metal ZIP in an APFS extraction. The x86_64 packages pass with a synthetic
  ISO and software GPUs. The Metal ZIP passes synthetic ISO build, resume,
  incremental update, cancellation and repair on the prepared Mac. A paired
  local test confirms a stop at frame zero when the process lacks access to
  the Metal device. [CI C671](../evidence/m7-hosted-main-7d01324.json) ·
  [APFS C672](../evidence/macos-metal-7d01324-apfs.json).
- [x] Verify the `9fcb76b` ARM64 base CLI in CI and the local Metal ZIP
  on a prepared Mac. In a fresh APFS extraction, C695 verifies all 5,156
  packaged files, exercises recovery with a synthetic ISO, and opens
  GoW II with GS/Metal at 2×. Migration rejects a mixed installation and
  preserves two synthetic markers. macOS confirms the second window
  reached the foreground. The owner confirmed startup in an attended
  test. [C695](../evidence/macos-metal-9fcb76b-c695.json) ·
  [Attended session](../evidence/macos-metal-9fcb76b-attended.json).
  C704 repeats the local qualification with the `7b1b50f` ZIP. It rejects
  a partial executable and a mixed installation. Repair and migration
  from `9fcb76b` preserve the synthetic resume with the same cycle count,
  hashes and modification times for seven protected files. The newly
  compiled runner reproduces all five VU1 MAC and STATUS cases. Both
  games build from their ISOs. The four headless 1×/2× boots preserve
  the cards and complete 1,500 frames each.
  [C704](../evidence/macos-metal-vu-package-c704.json).
  C708 verifies all 5,171 files in the `cf6e5a4` ZIP, CLI startup and
  repair of the truncated executable. The 13 paths changed since C704
  are under `docs/`. The signed launcher and Metal inputs have the same
  hashes. [C708](../evidence/macos-metal-matched-revision-c708.json).
- [x] Verify the `9fcb76b` Linux and Windows packages in CI and in clean
  offline VMs. CI runs a synthetic ISO through Vulkan/Lavapipe and
  D3D12/WARP. Debian amd64 and Windows Server 2022 x64 verify 1,130 and
  1,137 files, respectively, before and after repair of a truncated
  executable. Each VM preserves two synthetic save and cache markers.
  The Windows virtual audio output plays a 750 Hz test tone. Both
  upgrades from `7d01324` to `9fcb76b` passed in CI.
  [Packages and VMs](../evidence/m7-x86-clean-vms-9fcb76b.json).
  C705 builds the `ba454f3` Linux TAR.GZ in offline Debian amd64.
  Reapplying the archive repairs the truncated executable and preserves
  the synthetic marker's hash, size and mtime. A separate extraction runs
  the synthetic ISO on Vulkan/Lavapipe, including normal and warmed
  virtual X11 launches and resume with identical state. The rebuilt
  runner matches all 1,504 bytes from the five VU1 MAC and STATUS cases.
  [C705](../evidence/linux-x86-vu-package-c705.json).
  C709 verifies all 1,145 files in the `cf6e5a4` TAR.GZ, CLI startup and
  repair of the truncated executable in offline Debian amd64. The 12
  inventory paths changed since C705 are under `docs/`. The launcher and
  Vulkan inputs have the same hashes.
  [C709](../evidence/linux-vulkan-matched-revision-c709.json).
  C707 builds the `cf6e5a4` Windows x86_64 ZIP with MSVC in an offline VM.
  A clean VM without build tools or the MSVC redistributable verifies all
  1,152 files, starts the CLI and preserves two synthetic markers while
  repairing the truncated executable. The virtual audio output plays a
  750 Hz test tone. [C707](../evidence/windows-d3d12-matched-revision-c707.json).
  C713 verifies Windows system tar selection, extraction of a synthetic
  ZIP and warm source reuse under MSVC. The Windows CI probe includes
  the test from `cb10d9e`.
  [C713](../evidence/windows-system-tar-c713.json).
  C717 passes nine native process supervisor tests, including rejection
  of an unexpected descendant. The launcher test stops during SDL2
  configuration at the `immintrin.h` header check. Running the synthetic
  ISO with this launcher remains open.
  [C717](../evidence/windows-launcher-diagnostics-c717.json).
  C721 measures 281.701 s for cold SDL2 configuration in the x86_64 VM.
  With the 360 s deadline in candidate C723, CMake reports 247.9 s.
  SDL2 installs and passes the probe with dummy drivers. All nine
  supervisor tests pass. The synthetic ISO stops in the subsequent GS
  build, before D3D12 execution.
  [C723](../evidence/windows-sdl-configuration-c723.json).
  C733 reuses the GS cache retained in C729.
  The candidate launcher relinks three executables. The synthetic ISO
  passes five cases in D3D12/WARP and reopens from cache for eight frames.
  All nine supervisor tests pass. [C733](../evidence/windows-gs-warm-relink-c733.json).
  C739 verifies termination of an owned test helper launched through an
  8.3 path on Windows. The root exits with code zero and the Job Object
  drains.
  [C739](../evidence/windows-msvc-short-helper-c739.json).
  In C740, CMake finishes configuration and the supervisor detects a
  surviving `vctip.exe` after the root exits. In C743, the revised launcher
  builds and finds a link in the cache's tool profile before starting CMake.
  [C740/C743](../evidence/windows-gs-cold-diagnostics-c740-c743.json).
  In C746, the launcher isolates the legacy profile outside the GS cache.
  Ninja completes all 191 cold build steps. The focused profile test
  passes on Windows and the owned ISO passes five D3D12/WARP cases, then
  reopens from cache for eight frames.
  [C746](../evidence/windows-gs-cold-profile-c746.json).
  C752 builds the Windows ZIP for `10aa92c` from a clean checkout and
  verifies 1,183 files. C755 repeats first launch and repair without
  elevation in a clean Windows Server 2022 x64 guest. The update from `cf6e5a4`
  restores the old manifest after detecting mixed versions, then reopens
  the new package with the save and cache markers intact.
  [C752/C755](../evidence/windows-x86-package-c752-c755.json).
  C756 and C757 complete the Vulkan and Metal packages at the same
  `10aa92c` revision. All three pass extraction, startup, repair and
  update from `cf6e5a4`. In offline Debian amd64 under Rosetta, the
  package preserves two synthetic save and cache markers. On the
  prepared Mac, the extracted executable passes ad hoc signature
  verification. After the update, an owned synthetic game reopens from
  the GS/Metal cache with seven files preserved.
  [C756/C757](../evidence/native-packages-10aa92c.json).
  C760 uses the same `10aa92c` Metal ZIP with the GoW I and II caches
  built by the `7b1b50f` package. Four headless boots at 1× and 2×
  complete 1,500 frames each and match the C704 cycle counts and
  GS counters, preserving cards and AOT files.
  [C760](../evidence/macos-metal-retail-reopen-c760.json).
  In a fresh extraction of the same ZIP, C761 runs the documented
  bootstrap and builds both ISOs offline with a new cache for each game.
  The launcher registers 125 AOT units in GoW I and 128 in GoW II.
  Verification and all four 1,500-frame starts at 1× and 2× pass
  with the cards preserved and zero interpreted VU1 calls.
  [C761](../evidence/macos-metal-retail-cold-c761.json).
- [ ] Audit and complete [every CLI option](cli-validation.md) through its
  real effect. Mac has owned project, frames/scale, deadline and discovery-bound
  controls. Direct-native continuation has a
  [Mac/both-mixer proof](../evidence/native-incremental.json).
  ARM64 ZIP `7b4de2a` recompiles the same synthetic ISO with the default
  profile and `--legacy-gs`. Both profiles' updates preserve the other
  cache and the memory card by hash and mtime. In a fresh extraction, the
  default CLI verifies and runs both Metal artifacts after updating, with
  RAM and cycles matching the control. [C1122](../evidence/macos-paired-cli-c1122.json) ·
  [C1123](../evidence/macos-metal-updated-replay-c1123.json).
  The `677d06f` ARM64 ZIP distinguishes retail GS/Metal and Web Recomp
  profiles in `verify` and refuses conflicting selectors or a missing receipt.
  [C1097](../evidence/macos-retail-paired-legacy-selector-c1097.json).
  The same ZIP reopens both GoWs through `--legacy-gs run` at 1× and 2×.
  The four headless boots complete 300 frames with WebGPU active and
  preserve each game's card.
  [C1099](../evidence/macos-retail-legacy-reopen-c1099.json).
  C681 verifies the GoW I VU continuation with the `7d01324` Metal ZIP CLI
  on a prepared Mac. `verify --native-gs` accepts the original and expanded
  profiles. [C681](../evidence/gow1-hydra-long-route-aot-c681.json).
  Linux also passes with `pcsx2` selected explicitly. Games and other
  combinations retain separate acceptance.
  The Linux package requires the full option gate. The Windows package driver
  requires project precedence, stops at 1/5/8 frames, refusals of invalid
  bounds and a deadline with observed D3D12 startup and a drained Job.
  In C625, the CLI extracted from the `bae1ffe` Windows ZIP runs the owned
  ISO on D3D12/WARP with dummy audio. Omitting `--spu2` selects
  `web-recomp` in the receipt and runner, and the controls exercise
  both explicit selectors. [C625](../evidence/m7-bae1ffe-hosted.json).
  For a newly produced Linux package, the incremental test uses the CLI default
  and checks `web-recomp` in the receipt and runner after updating VU and the
  runtime. The migration invokes the predecessor script with explicit
  `pcsx2` and accepts receipts that predate the option field. C594 verifies
  omission and incremental updates on the `f96a410` Linux TAR.GZ with
  Lavapipe. C598 repeats the test on the C595 TAR.GZ after migrating the
  `f96a410` installation in place. The previous cache reopens and seven files
  preserve hash and mtime.
  [C579](../evidence/package-incremental-legacy-spu2-c579.json) · [C594](../evidence/linux-x86-default-spu2-c594.json) · [C598](../evidence/linux-x86-current-upgrade-c598.json).
  C601 passes the CLI option gate in a fresh extraction of the C595 TAR.GZ,
  including discovery limits, scales up to 8× and the timeout with the
  process observed. The virtual X11 window also passes with dummy audio.
  [C601](../evidence/linux-x86-current-cli-c601.json).
  C980 confirms the CLI options and `--timeout 3` on the
  `5e4574b` Linux TAR.GZ. The synthetic ISO test cancels and retries the
  incremental build and preserves RAM, cycles, card and inventory. The
  offline Debian guest uses Vulkan/Lavapipe and SDL dummy.
  [C980](../evidence/linux-x86-aligned-cli-c980.json).
  C1032 confirms that ordinary `build ISO` fails on the same package
  because wgpu-native is missing. The `run --native-gs` control reopens
  the same owned ISO from the C980 cache and verifies the literal boot,
  FIFO and VU1 results. The default flow still awaits native GS adoption.
  [C1032](../evidence/linux-x86-cli-routes-c1032.json).
  C1038 verifies `build-gs auto --iso`, `compile-vu --native-gs` and
  `run --native-gs` cached reopens at 1× to 4× for GoW II with the
  `5e4574b` ARM64 ZIP. The installation starts with an empty cache, and
  rejecting a truncated recording preserves the previous profile.
  [C1038](../evidence/macos-rhodes-native-package-c1038.json).
  C1000 upgrades `9160551` to the `5e4574b` Metal ZIP on the prepared Mac.
  The offline upgrade rejects the mixed manifest and preserves seven
  cache and state files. The upgraded CLI confirms project selection,
  frame limits and scales, discovery, six refusals, and `--timeout 3`
  process exit. The incremental build with `pcsx2` resumes after `SIGINT`
  and preserves RAM, cycles, and the card.
  [C1000](../evidence/macos-arm64-aligned-cli-c1000.json).
  At `67a9c62`, fresh extractions of the ARM64 ZIP and x86_64 TAR.GZ repeat
  the option gate with the owned ISO on Metal and Vulkan/Lavapipe. The
  two discovery cases, scales up to 8× and timeout have receipts from the
  shipped CLI. The Mac also repeats the incremental native update.
  [C785](../evidence/macos-arm64-current-cli-c785.json) · [C786](../evidence/linux-x86-current-cli-c786.json).
  In a fresh extraction of the same ARM64 ZIP, C798 prepares the pinned
  dependencies offline and builds both GoW games from their ISOs. Both
  profiles pass `verify --native-gs`. The four headless boots at 1× and 2× each
  complete 1,500 frames on Metal with C761's cycles and GS counters.
  [C798](../evidence/macos-metal-retail-current-c798.json).
  C795 confirms builds from both GoW ISOs through the CLI extracted
  from the same Linux TAR.GZ. Both profiles pass `verify --native-gs`.
  The four cached boots at 1× and 2× repeat the C765 cycles and GS
  counters with Vulkan/Lavapipe and dummy audio.
  [C795](../evidence/linux-x86-retail-package-c795.json).
  Both packages also require an incremental update through the extracted
  CLI, including cancellation and card/cache preservation.
  The Linux TAR.GZ and Windows ZIP passed in CI with an owned ISO. The
  Windows ZIP passed the option proof for both mixers and incremental update
  with `pcsx2`. At `36ea06f`, the extracted Windows CLI runs at an effective
  scale of 3× with both mixers.
  C602 checks the C600 CLI and examples for the Windows x86_64 Rust
  target. C625 confirms MSVC linking and execution of the `bae1ffe` ZIP
  on D3D12/WARP. [C602](../evidence/windows-msvc-cross-check-c602.json) · [C625](../evidence/m7-bae1ffe-hosted.json).
  [Linux integration](../evidence/linux-package-cli-options-gate.json) ·
  [Windows matrix](cli-validation.md#reproduction) ·
  [Windows 3× proof](../evidence/windows-x86-cli-scale-36ea06f.json) ·
  [Incremental continuation](../evidence/native-package-incremental.json) ·
  [Linux package execution](../evidence/linux-x86-package-c4ed8b1.json) ·
  [Windows package execution](../evidence/windows-x86-package-c4ed8b1.json).
- [ ] Qualify Developer ID signing and notarization when applicable to
  the distribution channel. The local ZIP passed strict verification with
  an ad hoc signature. A channel requiring notarization is pending a
  Developer ID identity and package validation after Apple accepts it.
  C578 found zero Developer ID identities in the accessible keychain.
  [C578](../evidence/native-package-inventory-c578.json).
- [x] Launch the extracted `ea78738` CLI on clean, offline Windows Server
  2022 x64. `--version` and `--help` pass without the MSVC redistributable installed.
  [First launch](../evidence/windows-clean-launch-2022.json) ·
  [Artifacts for all three targets](../evidence/native-packages-ea78738.json).
- [x] Register GoW II through the `f96a410` Windows CLI in an offline VM.
  Discovery stops at the 1,800-frame limit and the build publishes a direct
  profile with 128 AOT units. `verify` passes and the same cache completes
  300 frames at each of 1× and 2× with matching cycles. The runner, ELF,
  origin, registration and read-only ISO hashes remain unchanged. D3D12/WARP
  and test audio. [Registered GoW II](../evidence/windows-x86-package-f96a410-retail-gow2-vm.json).
- [x] Reopen GoW II in a Win32 window from the `f96a410` package in the
  offline VM. On D3D12/WARP at 1×, C547W reaches the menu and stops at the
  600-frame limit with zero GS errors. WASAPI delivers PCM to the virtual
  device and the audio queue records 138 underruns. C539 had reached its
  410 s external deadline. [C547W](../evidence/windows-x86-package-f96a410-retail-gow2-wasapi-completion.json) ·
  [C539](../evidence/windows-x86-package-f96a410-retail-gow2-wasapi.json).
- [x] Register GoW I through the `f96a410` Windows CLI in an offline VM.
  Discovery stops at the 1,800-frame limit and the direct profile has 125
  AOT units. `verify` passes and the same cache completes 300 frames at
  each of 1× and 2× with matching cycles. D3D12/WARP and test audio.
  [Registered GoW I](../evidence/windows-x86-package-f96a410-retail-gow1-vm.json).
- [x] Reopen GoW I and II in windows through the `f96a410` Linux CLI in the
  offline VM. C538 verifies extraction and observes content in the 960×720
  X11 window, with 900 frames per game at 1×. ALSA delivers PCM to a virtual
  consumer paced at 48 kHz and the queue records underruns in both games.
  [C538](../evidence/linux-x86-package-f96a410-retail-window.json).
- [x] Build GoW I and II from a fresh extraction of the C595 TAR.GZ in
  the offline Linux VM. `verify` passes and each cache completes 600 frames
  at 1× and 2× in Vulkan/Lavapipe, with matching cycles across scales, zero
  GS errors, zero interpreted VU1 calls and preserved cards.
  [C606](../evidence/linux-x86-current-retail-c606.json).
  On the local C618 TAR.GZ from `bae1ffe`, C623 repeats the offline builds
  and four 600-frame headless boots. Cycles and GS/VU1 counters match C606.
  All five protected files per game, including the card, retain their hash and mtime.
  [C624](../evidence/m7-bae1ffe-qualification.json).
  C765 repeats the flow in a fresh extraction of the `10aa92c` TAR.GZ.
  Bootstrap, direct builds of both ISOs and `verify --native-gs` pass in
  offline Debian amd64 under Rosetta. All four headless boots match the
  C606/C623 cycles and counters with Vulkan/Lavapipe and dummy audio.
  [C765](../evidence/linux-x86-aligned-retail-c765.json).
  In the Windows VM, the same revision stops during a cold zlib configure.
  The supervisor reports CMake exiting with code zero while an MSVC helper
  remains active. The retry stops before CMake when the cache audit finds
  a link in the tool profile. Both runs stop before game AOT.
  [C768](../evidence/windows-x86-aligned-retail-c768.json).
  The C770 MSVC candidate passes nine supervisor tests and installs
  zlib, PNG, JPEG and FreeType from a cold build. The zstd configure
  stops at its 120-second deadline before recompiling game code.
  [C770](../evidence/windows-retail-cmake-helper-c770.json).
  C772 completes cold preparation of dependencies, SDL, generators and
  GS/Direct3D 12 with a separate tool profile. The first GoW I discovery
  reaches 600 frames with zero host errors on WARP. The external deadline
  ends that build before registration.
  [C772](../evidence/windows-retail-first-discovery-c772.json).
  C779 uses the same MSVC launcher and the prepared dependencies. The
  build registers GoW I in a fresh profile, `verify --native-gs` verifies
  hashes and architecture, and the 1× and 2× cached starts each complete
  300 frames with zero GS errors and zero interpreted VU1 calls. The VM
  shuts down normally. The test uses D3D12/WARP and dummy audio.
  [C779](../evidence/windows-retail-warm-reopen-c779.json).
  The `67a9c62` MSVC ZIP aligns all three candidates to the same revision.
  C784 confirms extraction, launch, repair and upgrade from `10aa92c` in a
  clean offline Windows x64 VM and preserves the test save and cache.
  In the prepared VM, the same CLI registers the synthetic ISO, verifies
  the cache and runs eight frames on Direct3D 12/WARP. All 1,504 bytes of
  the VU1 test match the reference.
  [C784 package](../evidence/windows-x86-current-package-c784.json) · [ISO execution](../evidence/windows-x86-current-vu-c784.json).
  In C801, the ZIP's CLI generates 125 AOT units for GoW I from its ISO
  with fresh game state. The profile passes hash and architecture checks.
  Headless cache reopens at 1× and 2× each complete 300 frames on
  Direct3D 12/WARP with dummy audio, zero GS errors and a preserved card.
  GoW II passes inspection and the CLI announces AOT recompilation.
  The monitor stops the VM below 8 GiB free. The GoW II build and cache
  reopens remain pending.
  [C801](../evidence/windows-retail-zip-c801.json).
  In C816, the Metal ZIP from `7eff77c` includes the C808 CRT recipe.
  An external extraction prepares the dependencies offline and registers
  the synthetic ISO with the packaged launcher. All 29 `SMODE1` values
  match. Repairing the truncated launcher reapplies the same ZIP and
  preserves the cached boot cycles, card, and five profile files.
  [C816](../evidence/macos-metal-crt-package-c816.json).
  In C817, the same ZIP builds both ISOs in a fresh extraction. The
  four headless cached boots at 1× and 2× each reach 1,500 frames and
  repeat the C798 cycles and counters, with both test cards preserved.
  [C817](../evidence/macos-metal-crt-retail-c817.json).
  C820 builds the `23fe790` Linux x86_64 TAR.GZ in Debian under Rosetta
  and upgrades `67a9c62`. It rejects a mixed installation and recovers
  the previous manifest. A clean Debian guest with no writable disk
  verifies 1,242 files and reopens the CLI after repairing the truncated
  executable. Save and cache markers retain hashes and modification times.
  [C820](../evidence/linux-x86-clean-current-c820.json).
  C821 builds the synthetic CRT ISO with the extracted C820 TAR.GZ CLI.
  The 24 modes and five controls verify `SMODE1` in the guest and GS
  state on Vulkan/Lavapipe at 2×. The inventory verifier passes before
  and after the run.
  [C821](../evidence/linux-x86-vulkan-crt-c821.json).
  In C822, that package's CLI builds both GoW ISOs, verifies their
  profiles and reopens both headless at 1× and 2×. The 600-frame limit,
  cycles and counters match C795 on Vulkan/Lavapipe with dummy audio
  in all four runs. Test cards and cache files retain their hashes and
  modification times. [C822](../evidence/linux-x86-current-retail-c822.json).
  C826 builds the `274537b` Windows x86_64 ZIP with MSVC offline. On clean
  Windows Server 2022, the CLI opens without elevation or the MSVC
  redistributable. The test verifies all 1,255 files, repairs the truncated
  CLI and upgrades `67a9c62` after rejecting a mixed installation and
  restoring the predecessor. Save and cache markers are preserved.
  [C826](../evidence/windows-x86-clean-package-c826.json).
  C830 builds the ARM64 Metal ZIP from the same revision, `274537b`, with
  ad hoc signing. A fresh extraction verifies 5,274 files and builds the
  synthetic ISO with networking blocked on the prepared Mac. The 1,504 VU1
  bytes match the reference. Repair repeats the cached boot cycles and
  preserves the card and six test files.
  [C830](../evidence/macos-metal-aligned-package-c830.json).
  C851 repeats the CLI option matrix from the same ZIP using a synthetic ISO.
  The discovery, frame, scale, and timeout limits pass.
  [C851](../evidence/macos-metal-aligned-cli-c851.json).
  C838 builds both GoWs through the same ZIP. Cached boots at 1× and 2×
  repeat the C817 cycles and GS counters over 1,500 headless frames with
  dummy audio and zero interpreted VU1 calls. The test cards retain their
  hashes and modification times.
  [C838](../evidence/macos-metal-aligned-retail-c838.json).
  C841 upgrades the prepared `67a9c62` installation with the C830 ZIP.
  Verification rejects the mixed manifest. The synthetic cache reopens
  before and after with the same cycles, preserving the card, marker, and
  five AOT files. [C841](../evidence/macos-metal-aligned-upgrade-c841.json).
  In C861, the `d929ba5` ARM64 ZIP passes offline extraction and repair,
  preserving seven cache and persistent files. The CLI rebuilds both GoWs
  from their ISOs. Four headless boots at 1× and 2× match the C838 cycles
  and counters over 1,500 frames. [C861](../evidence/macos-arm64-delivery-package-c861.json).
  C867 migrates a prepared installation from `274537b` to that ZIP.
  Verification rejects the mixed manifest, and the post-upgrade boot
  preserves cycles, cache and card. The ZIP's CLI passes the option
  matrix and incremental cancellation-and-retry cycle.
  [C867](../evidence/macos-arm64-delivery-consumer-c867.json).
  C890 builds the `9160551` ARM64 ZIP with the same launcher as `d929ba5`.
  Isolated extraction, repair and all four GoW I/II Metal 1× and 2× boots
  pass on the prepared Mac with dummy audio. C892 upgrades the synthetic
  cache from `d929ba5` and repeats the CLI option checks, process group
  termination with `--timeout 3` and the incremental cycle with an actual cancellation.
  [C890](../evidence/macos-arm64-current-delivery-c890.json) ·
  [C892](../evidence/macos-arm64-current-consumer-c892.json).
  C831 builds the Linux x86_64 `274537b` TAR.GZ on Debian under Rosetta.
  The upgrade from `67a9c62` rejects a mixed installation, restores the
  predecessor and preserves the save and cache markers. A clean offline
  Debian amd64 guest with no persistent disk verifies 1,248 files and
  reopens the CLI after reapplying the TAR.GZ.
  [C831](../evidence/linux-x86-aligned-package-c831.json).
  C839 uses that TAR.GZ to check 29 CRT cases and build GoW I and II from
  their ISOs. All four 1× and 2× boots complete 600 frames with
  Vulkan/Lavapipe and dummy audio. Cycles, counters, inventory and profile
  data verify. [C839](../evidence/linux-x86-aligned-retail-c839.json).
  C849 reopens both profiles in X11 windows with stereo PCM at the virtual
  ALSA sink. The boots complete 900 frames and preserve the cards and
  cache. The runtime reports audio queue underruns in the VM.
  [C849](../evidence/linux-x86-aligned-window-alsa-c849.json).
  The `d929ba5` TAR.GZ repeats upgrade, clean extraction and repair in
  Debian amd64. The package has 1,272 verified files. An extraction in the
  prepared guest checks all 29 CRT `SMODE1` cases in the guest and the GS
  on Vulkan/Lavapipe with dummy audio.
  [C864](../evidence/linux-x86-delivery-package-c864.json).
  The same TAR.GZ CLI builds both GoWs in an offline Debian VM. Four
  600-frame boots at 1× and 2× match the C839 cycles, GS counters and
  zero interpreted VU1 calls. All eight process groups exit, and the
  inventory and memory cards verify.
  [C866](../evidence/linux-x86-delivery-retail-c866.json).
  The TAR.GZ CLI also passes option, timeout and incremental
  cancellation-and-retry checks. The inventory stays intact in the
  Debian VM with Vulkan/Lavapipe and dummy audio.
  [C868](../evidence/linux-x86-delivery-cli-c868.json).
  C891 builds the `9160551` Linux x86_64 TAR.GZ in Debian under Rosetta.
  The upgrade from `67a9c62` preserves the markers. A fresh offline
  Debian guest verifies 1,298 files, repairs the launcher and reopens the CLI.
  The package also passes 29 synthetic CRT cases on Vulkan/Lavapipe in the
  prepared guest with dummy audio. [C891](../evidence/linux-x86-current-delivery-c891.json).
  C967 aligns the Linux TAR.GZ with the `5e4574b` macOS ZIP. The package
  verifies 1,362 files, upgrades from `67a9c62`, repairs the CLI in clean
  offline Debian and repeats all 29 C891 CRT states on Vulkan/Lavapipe.
  [C967](../evidence/linux-x86-aligned-delivery-c967.json).
  C972 recompiles both GoWs from their ISOs with the updated TAR.GZ.
  All four cached boots at 1× and 2× complete 600 frames each, match C839
  cycles and GS counters, and preserve the cards and inventory. The test
  uses Vulkan/Lavapipe and SDL dummy. Physical acceptance remains open.
  [C972](../evidence/linux-x86-aligned-retail-c972.json).
  C974 aligns the Windows x86_64 ZIP to `5e4574b`. The clean VM opens the
  CLI, repairs the installation and upgrades from `274537b` with cache and
  save markers intact. The same ZIP passes five VU1 cases in the synthetic
  Direct3D 12/WARP test. The cached run stops at the eight-frame limit with
  1,504 verified mailbox bytes and zero interpreted VU1 calls. The three
  package inventories contain 8,119 verified files.
  [C974](../evidence/windows-x86-aligned-delivery-c974.json) ·
  [Inventory](../evidence/native-delivery-archives-5e4574b.json).
  In C984, the same ZIP registers fresh GoW I and II states and builds
  125 and 127 AOT units respectively. All four boots at 1× and 2×
  complete 300 frames with WARP and SDL dummy. Cards and cache files retain
  hashes and modification times. The collector verifies ten CLI
  operations and the paired receipt after VM shutdown.
  [C984](../evidence/windows-x86-aligned-retail-c984.json).
  C893 recompiles both GoWs with the `9160551` TAR.GZ CLI and repeats all four
  600-frame headless boots at 1× and 2× with Vulkan/Lavapipe and dummy
  audio. Cycles and GS counters match C839. All eight command groups exit
  normally, with the test cards and caches preserved.
  [C893](../evidence/linux-x86-current-retail-c893.json).
  C895 qualifies the CLI options, the three-second timeout and the
  incremental retry for the same TAR.GZ. VU1 goes from one interpreted
  call to zero. RAM, cycles, the test card and the inventory verify.
  [C895](../evidence/linux-x86-current-cli-c895.json).
  C889 builds the `9160551` Windows x86_64 ZIP offline with MSVC. The CLI
  opens without elevation in a clean guest. The test verifies 1,305
  files, repairs the truncated launcher and upgrades from `274537b`
  with both test markers for cache and save preserved. The same launcher
  passes five VU1 cases on D3D12/WARP in a separate offline guest. Cache
  reuse completes eight headless frames with zero interpreted VU1 calls.
  [C889](../evidence/windows-x86-current-delivery-c889.json).
  C894 recompiles GoW I and II from the ISOs into fresh profiles with the
  same ZIP. All four headless cached runs complete 300 frames at 1× and
  2× with D3D12/WARP and SDL dummy audio. Cycles and GS counters match
  C829/C852, with zero GS errors and VU1 interpreted calls. The test
  cards are preserved and the guest shuts down normally.
  [C894](../evidence/windows-x86-current-retail-c894.json).
  C955 rechecks 7,927 members across the three `9160551` packages and
  compares their sources with main at `82ac8a7`. The single change outside
  documentation removes a fixture directory in a Unix Rust test. The whole
  file contributes to the native GS input inventory and the Windows
  generator adapter hash. Both hashes change. CI on the delivery revision
  and the platform acceptance criteria remain open.
  [C955](../evidence/native-delivery-source-scope-c955.json).
  C834 verifies the GS tree extracted by the C833 control and uses the
  `274537b` Windows ZIP's CLI. The VU1 fixture builds and reopens from the
  cache in Direct3D 12/WARP. At the end of eight headless frames, the 1,504
  mailbox bytes match, with dummy audio and zero interpreted VU1 calls.
  [C834](../evidence/windows-x86-prepared-warp-c834.json).
  C837 qualifies cold extraction with the corrected MSVC module. The
  pinned tree passes and the temporary directory is removed. C889 exercises
  the fixture with the correction in the delivery ZIP. [C837](../evidence/windows-gs-source-extraction-c837.json).
  C829 uses the `274537b` ZIP to recompile GoW I and II from read-only ISOs.
  GoW I completes 300 frames at 1×. GoW II completes 300 frames at both 1×
  and 2×, with matching guest cycles and its memory card preserved. All
  three boots use WARP and dummy audio with zero GS errors or interpreted
  VU1 calls. The VM process probe times out before starting GoW I at 2×.
  [C829](../evidence/windows-x86-aligned-retail-c829.json).
  C852 reopens GoW I at 2× from the same Windows ZIP cache. The runner
  completes 300 frames with the same cycles and GS qwords as 1×. The
  guest disk confirms the CLI exit despite the missing exit code in
  the outer PowerShell wrapper. [C852](../evidence/windows-x86-aligned-gow1-scale-c852.json).
- [ ] Qualify the Linux x86_64/Vulkan and Windows x86_64/D3D12 packages with
  a physical GPU and audio device. The builders, installation and recovery
  pass in prepared environments with an owned ISO, software graphics and
  test audio. [Verified packages](../evidence/native-packages-f96a410.json).

### M8 — Generalization

After the preview, extend GoW I/II campaign coverage, EE/FPU/VU/VIF
differential validation, and long-session audio/video sync. Qualify 4× and
4K output in more scenes, the full CLI matrix, and installs with physical
GPU, audio and controllers on Linux and Windows x86_64. Regressions that
block the playable preview flow keep immediate priority.

The target is a framework for PS2 games generally. GoW I/II are the first
validation cases. Manifests should supply names, options and compatibility
knowledge. The generic flow identifies and attempts to build a valid PS2 ISO
without manual title registration, with `build-gs auto` on the native path.
The own Metal proof checks AOT, FIFO/VU, execution and cached launch; the
third retail game retains its gate below. [Scope](../evidence/generic-iso-profile.json).

- [x] Prepare generic identification/configuration, with builds and saves
  separated by identity, preserving existing GoW paths.
  Both adapters also pass the validated ELF selection to extraction, with
  own `BOOT2` variation regression. [Scope](../evidence/generic-boot-binding.json).
- [ ] Select and record a third game/edition before running the test. The
  owner will provide the additional ISO; the gate stays pending meanwhile.
  A failure leaves that title and criterion open.
- [ ] Start from an installation without that title's prior AOT, receipt,
  generated code or save; run the same public release flow from the ISO.
- [ ] Reach menu and gameplay with observable progression, check image,
  audio and controls, and complete a real save/load through the game UI.
- [ ] Exit and launch again from cache, reusing compiled EE/VU and restoring
  the persistent save. Record coverage misses and fallbacks.
- [ ] Record edition/hashes, target/backend, commands and stop reasons with
  independent review. Validate first on Mac/Metal and repeat in Linux/Vulkan
  and Windows/D3D12 packages when those environments are ready.

The [generalization test set](compatibility.md#generalization-test-set)
prioritizes Jak and Daxter, followed by Gran Turismo 4, Metal Gear Solid 3
and Shadow of the Colossus. These are mechanism-based proposals; edition
and scene are recorded before execution according to the available ISO.

Physics, AI and animations belong to each game's recompiled logic.
Validation observes movement, collisions and cadence in integrated execution;
differences must be traced to shared mechanisms before applying a fix,
preserving original behavior.

Fixes address shared mechanisms. Results enter the per-game/edition/platform
matrix; a successful third title expands observed coverage without
implicitly certifying the entire catalog.

Resume from preserved saves and extend per-game scenes. There is no single
campaign-completion percentage. [Decisions](research.md) ·
[Development](development.md).

### M9 — Frontend and automatic setup

After selecting an ISO, the user sees first-build progress and can play with
a safe initial configuration. The frontend reuses the Rust launcher and the
CLI's builds, caches and saves. After calibration it applies the recommended
video profile and offers compatible settings.

- [ ] Detect CPU, RAM, GPU, backend, graphics memory budget when available,
  and display mode. Select an initial profile based on those capabilities.
- [ ] Measure representative scenes after warm-up. Increase internal scale
  and graphics effects while video and audio sustain the original cadence.
  For 60 FPS titles, verify the 60 FPS cadence (59.94 for NTSC) using the
  times of presented frames, including p95 and p99. Measure audio underruns
  and callback intervals. Measure output resolution separately and preserve
  other games' original cadences.
- [ ] Save the recommendation locally per game, hardware, backend, driver and
  display mode. Revalidate when those conditions change. Show the highest
  verified setting, allow manual adjustment, and restore the last stable
  profile if a trial fails.
- [ ] Detect and prioritize the connected controller, apply the mapping for
  its device family, and display matching button labels. Cover connection,
  reconnection, input testing, remapping and system-reserved shortcuts.
- [ ] Qualify the full flow on macOS/Metal, Linux/Vulkan and Windows/D3D12 with
  entry-level hardware and machines with headroom. Use GoW I, GoW II and the
  third title qualified in M8. Check recommendations against manual
  measurements and verify GPU, display and controller changes.
  [Reference hardware](distribution.md#windows-and-linux-reference-hardware)
