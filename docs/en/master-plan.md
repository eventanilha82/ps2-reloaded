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

The active goal is completion through M7. Each milestone requires reproducible
evidence: M5 through the per-game matrix and independent comparisons; M6
through final-path measurements at 1×/2×/3×/4K; M7 through tested packages,
macOS signing/notarization and actual Linux/Windows execution. Missing access,
hardware or credentials keep the corresponding criterion pending.

The current priority is M6 GPU rendering: measure and reduce rasterization
cost in the existing base while preserving game logic and clocks. Apple M4
targets are 60 FPS at 2×/4× and about 50 FPS at 8× in the reference segment;
these are comparison targets, not accepted results. Widescreen remains a
future investigation: correct proportions, HUD and framing require checking
the game's original mode and projection; stretching the output does not qualify.

1. **M5:** extend independent route, scene/audio/AV-sync comparisons in both titles.
   Extend GoW I save points and native writes to other slots; bidirectional
   PCSX2 exchange is covered at Shipwrecked Vessel. Resolve the displayed
   calendar difference; validate a replacement controller when available.
   With FCR31 transfers, finite DIV.S/SQRT.S sets and RSQRT flags checked,
   extend RSQRT accuracy, other arithmetic flags and numerical
   boundaries; compare game EE/FPU/memory states, physics, collisions, AI,
   animation and timing independently.
2. **M6:** profile CPU/GPU/VU/frame time on the final path; optimize the existing
   base without clock changes. Validate 2×/3× in games, progress to 4K and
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
