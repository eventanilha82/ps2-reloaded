# Master plan

[Português (Brasil)](../master-plan.md) · **English**

| Milestone | Status | Scope |
|---|---|---|
| M0 — Research/architecture | Complete for initial phase | Base/SDK selection, provenance and minimal contracts |
| M1 — Native runtime | Complete on macOS ARM64 | Existing native tools/runner integrated |
| M2 — Rust launcher | Complete for CLI scope | Inspect/build/run/verify, manifests, supervision, integrity, incremental VU and refresh |
| M3 — GoW II | Functional integration delivered; partial acceptance | Gameplay/two save points; complete progression open |
| M4 — GoW I | Complete for initial functional integration | Shared PS2 Web base, ARM64 build, menu/cinematic and ship gameplay |
| M5 — Differential validation | Partial | 52-case EE oracle, 77-case FPU control, 76-case DIV.S and GS/input/save components; game states, behavior and timing to expand |
| M6 — Optimization/quality | Partial | AOT VU/general fixes; sustained profiling, resolution and fidelity gaps to expand |
| M7 — Distribution | Pending | macOS package and separate Linux/Windows validation |

Original M4 requires integration, runtime reuse and gameplay. The owner
selected shared PS2 Web for both titles. Functional integration closure
preserves full acceptance in the [per-game matrix](compatibility.md).

## Next sequence

The active goal is completion through M7. Each milestone requires reproducible
evidence: M5 through the per-game matrix and independent comparisons; M6
through final-path measurements at 1×/2×/3×/4K; M7 through tested packages,
macOS signing/notarization and actual Linux/Windows execution. Missing access,
hardware or credentials keep the corresponding criterion pending.

1. **M5:** extend independent route, scene/audio/AV-sync comparisons in both titles.
   Extend GoW I save points and native writes to other slots; bidirectional
   PCSX2 exchange is covered at Shipwrecked Vessel. Resolve the displayed
   calendar difference; validate a replacement controller when available.
   With FCR31 transfers and the finite DIV.S set covered, extend FPU to SQRT/RSQRT, other arithmetic flags and numerical
   boundaries; compare game EE/FPU/memory states, physics, collisions, AI,
   animation and timing independently.
2. **M6:** profile CPU/GPU/VU/frame time on the final path; optimize the existing
   base without clock changes. Validate 2×/3× in games, progress to 4K and
   address gaps such as SPU2 reverb with dedicated reference/tests.
3. **M7:** macOS ARM64 packaging, signing/notarization and user experience;
   then separate Linux x86_64/Windows x86_64 build/execution support.

Resume GoW II from preserved saves to extend progression/persistence.
Each campaign is a separate acceptance scope; there is no single global
completion percentage. [Decisions](research.md) · [Development](development.md).
