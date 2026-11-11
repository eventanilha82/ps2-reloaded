# Differential validation

[Português (Brasil)](../differential-testing.md) · **English**

Compare equivalent states with an identified reference. Fix revision, initial
state, difficulty, save and per-frame input. Startup time, window FPS and host
cycles do not directly measure PS2 timing.

## Layers

| Layer | Verification | Limit |
|---|---|---|
| Original MIPS fixture | Delay slots, 64/128-bit values, FPU and Exit through explicit RAM stores | Finite instruction coverage |
| AOT versus VU interpreter | Same state/input within reused runtime | May share base errors |
| Independent GS | Geometry, alpha/Z, sampling and synthetic composition | Does not certify the full pipeline |
| Continuous versus resumed native replay | Checkpoint consistency with identical input | Not an independent PS2 reference |
| Game replay | Behavior with equivalent input/scene | Requires state/timing alignment |
| Actual save | Persistence/menu-load in a fresh process | Snapshots do not replace this cycle |

`tests/synthetic.py` holds the original fixture. Its EE checkpoint begins at
`0x00100000`; `PS2_PEEK=102000,40` reads outputs around Exit. Record
GPR/FPR/HI/LO/memory and separate internal unwind bits.

## Checkpoint consistency

Before using snapshots in a comparison, check a continuous run against a
resumed replay with identical input. GoW I reproduced the EE CPU, RAM,
scratchpad and seven captures after resuming at frame 7000. This validates
that checkpoint in the measured runner, not accuracy against the console.

Native state format v6 writes some C++ structures as raw blocks. Their
alignment padding can vary between processes. Preserve whole-file hashes
and classify field differences; do not modify dumps to force equality.
[Evidence and limits](../evidence/gow1-state-replay.json).

## M5 expansion

Prioritize measured needs: indirect calls, alignment/MMI; FPU rounding and
special values; VU flags/Q/CLIP; DMA/VIF/IOP; physics, collisions, AI,
animation and synchronization. Campaign acceptance needs a complete route.

Identify fixture/hash, runner/revision, checkpoint, input and differences.
Project-calculated expectations are not labeled as reference executions.
Native-produced GS dumps compare GS/PCRTC, not EE or IPU decoding independently.

Current replays include qualitative comparisons; complete numerical
behavior/timing equivalence remains open. [Compatibility](compatibility.md).
Evidence: [VU](../evidence/gow2-vu-check.json),
[GS](../evidence/gs-texture-filter.json), [VSync](../evidence/gs-vsync.json).
