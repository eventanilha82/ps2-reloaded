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
| Game replay | Behavior with equivalent input/scene | Requires state/timing alignment |
| Actual save | Persistence/menu-load in a fresh process | Snapshots do not replace this cycle |

`tests/synthetic.py` holds the original fixture. Its EE checkpoint begins at
`0x00100000`; `PS2_PEEK=102000,40` reads outputs around Exit. Record
GPR/FPR/HI/LO/memory and separate internal unwind bits.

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
