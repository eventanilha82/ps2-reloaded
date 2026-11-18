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

The plan targets completion through M7. Each milestone requires reproducible
evidence: M5 through the per-game matrix and independent comparisons; M6
through final-path measurements at 1×/2×/3×/4K; M7 through tested packages,
macOS signing/notarization and actual Linux/Windows execution. Missing access,
hardware or credentials keep the corresponding criterion pending.

The M6 priority is stabilizing reused GS/Metal on macOS ARM64, retaining
PS2 Web Recomp EE/VU AOT and its SDL/audio host. Rust selects Metal on macOS,
Vulkan on Linux and Direct3D 12 on Windows; only the macOS ARM64 builder is
implemented. Target selection does not prove build or execution. GS/wgpu
remains experimental until its replacement passes both games and window transitions.

The earlier GS/wgpu proof retains the GS frontend, cache, selectors and shaders.
Presentation borrows targets from the host, and batched uploads retain distinct
vertex, index and constant ranges until submission. Compatible HW passes reuse
the encoder, ending before copies, clears and RT/DS changes. The component
passes its fixtures; the owner's 2× evaluation reports the best version observed,
with stutter/audio failures still present. The current 4,500-frame session
recorded 21 underruns, with focus in all 78 host samples. The proof covers
a GS subset and is not equivalent to the complete Metal backend. Accepting
2×, extending scenes and validating transitions precedes new 4× measurements.
Current product runners remain in place until technical acceptance.
The next diagnosis separates CPU cost, GPU execution, pipeline compilation and
presentation waits; headless profiles do not certify focused FPS/audio.
No wgpu resolution/performance limit has been established. C37 ports Metal's Apple depth
workaround; C38 makes integer texture-load boundaries explicit, and C39
preserves depth regions through valid GPU copies. Own 2× replays retain
GS input digest agreement against the control. C40 retains AA1 expansion
coordinates; the 57-image comparison records maximum delta 2 in GoW I
(previously 35) and 3 in GoW II, whose captures are preserved. Residual
differences, coverage and window/audio acceptance remain open.
[Current evidence](../evidence/gs-wgpu-aa1-coordinates.json).
C41 publishes the GS/AOT session and pinned codec. C42 adds a Rust/CMake
host build importing existing AOT and retains all 57 2× samples.
The runner is separate and experimental; adoption, full state and
window/audio acceptance remain open. [Contract](../evidence/gs-wgpu-aot-build.json).
C44 retains target-size history in new snapshots and eliminates the isolated
GoW I 1× replay difference. The first GoW II frame and upscaled histories
remain open. [Criteria and limits](../evidence/gs-target-history.json).
[Boundary, dependencies and criteria](architecture.md#hardware-graphics-backend--under-assessment).
Apple M4
targets are 60 FPS at 2×/4× and about 50 FPS at 8× in the reference segment;
these are comparison targets, not accepted results. Widescreen remains a
future investigation: correct proportions, HUD and framing require checking
the game's original mode and projection; stretching the output does not qualify.

1. **M5:** extend independent route, scene/audio/AV-sync comparisons in both titles.
   Extend GoW I save points and native writes to other slots; bidirectional
   PCSX2 exchange is covered at Shipwrecked Vessel. Resolve the displayed
   calendar difference; validate a replacement controller when available.
   With FCR31 transfers, finite DIV.S/SQRT.S sets, RSQRT flags and 125 C45
   numerical slots checked, extend other arithmetic flags and numerical
   boundaries; compare game EE/FPU/memory states, physics, collisions, AI,
   animation and timing independently. C46 adds 570 VIF cases and 84 own
   controls. Extend unmasked data filling, partial consumption, DMA chains/IRQs
   and concurrency without inferring complete accuracy from that finite set.
   [VIF and limits](../evidence/vif-differential.json).
   CLIP adds 28 published VU0 reads and VU1 AOT/interpreter projections;
   other VU flags/instructions, complete state and timing remain open.
   [VU scope](../evidence/vu-clip.json).
   Revalidate the GoW I trajectory after EE DIV/SQRT revisions: the current
   control and C45/C46 preserve 117 images, with matching final frame and cycle
   count. The historical script
   ends in a different combat situation. Independent comparison must decide
   fidelity; serialized state and external media are separate inputs.
   [Precision frontier](../evidence/gow1-precision-replay.json).
   The second Hydra and submerged transition are revalidated in C47 and
   the original reference through pad input. Different checkpoints do not
   establish state/timing equality.
   [Progression and limits](../evidence/gow1-hydra-c47.json).
   C48 aligns steady-state cadence in six CRT modes with the original reference
   and prevents accumulated block overshoot. Mode-switch phase, complete
   timers/blanking and game timing/AV sync remain open.
   [Cadence and limits](../evidence/video-timing.json).
   C47 expands the EE numerical gate with 359 cases/380 published console
   values; DIV/SQRT use the already reused integer bodies. Game states,
   timing and progression retain their own acceptance requirements.

2. **M6:** complete the experimental GS/Metal build and acceptance, retaining
   the GS frontend, AOT execution and window/audio host. Prove feedback/shaders, window-transition audio, comparable
   performance and additional scenes/games before adopting the alternative.
   [Integration and open gates](../evidence/gs-aot-proof.json).
   The first component gate passed without starting a guest CPU:
   [pixels and state at 1×/2×/4×](../evidence/gs-hardware-proof.json).
   Profile CPU/GPU/VU/frame time on the final path without clock changes.
   C34 missed 2× 60 FPS in the measured GoW II segment, with audio failures;
   [measurements and control boundaries](performance.md#c34-upscaled-filtering-cost).
   Validate 2×/3× in games, progress to 4K and
   address gaps such as SPU2 reverb with dedicated reference/tests. Selection 1–8×
   and the 4096×3584 raster are checked in real loads of both games; enhanced
   quality acceptance requires reference-scene comparisons for C34, resolving
   the POINT/STQ control at 3× and validating effects. [C26 controls](../evidence/internal-resolution.json),
   [C34 provenance/filter](../evidence/gpu-source-provenance.json).

   Validate bin-reference counts and list capacity before allocation;
   extreme workloads need splitting or explicit refusal while preserving order.

   Preparation uses the release launcher with full integrity checks;
   [measurement method and scope](performance.md). This does not replace
   game profiling or upscaled-resolution acceptance.

3. **M7:** macOS ARM64 packaging, signing/notarization and user experience;
   then separate Linux x86_64/Windows x86_64 build/execution support.
   The [local CLI package](distribution.md) prepares pinned dependencies
   without rebuilding Rust on the consumer installation; distribution requires
   actual Developer ID signing/notarization, still pending.

Resume GoW II from preserved saves to extend progression/persistence.
Each campaign is a separate acceptance scope; there is no single global
completion percentage. [Decisions](research.md) · [Development](development.md).
