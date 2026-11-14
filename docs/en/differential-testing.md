# Differential validation

[Português (Brasil)](../differential-testing.md) · **English**

Compare equivalent states with an identified reference. Fix revision, initial
state, difficulty, save and per-frame input. Startup time, window FPS and host
cycles do not directly measure PS2 timing.

## Layers

| Layer | Verification | Limit |
|---|---|---|
| Original MIPS fixture | Delay slots, 64/128-bit values, FPU and Exit through explicit RAM stores | Finite instruction coverage |
| EE against PCSX2 | Same original ELF, 52 cases and 896 identical bytes in both reference EE modes and native AOT | Finite values; full states and timing remain open |
| AOT versus VU interpreter | Same state/input within reused runtime | May share base errors |
| Independent GS | Geometry, alpha/Z, sampling and synthetic composition | Does not certify the full pipeline |
| Continuous versus resumed native replay | Checkpoint consistency with identical input | Not an independent PS2 reference |
| Game replay | Behavior with equivalent input/scene | Requires state/timing alignment |
| Actual save | Persistence/menu-load in a fresh process | Snapshots do not replace this cycle |

`tests/synthetic.py` holds the original fixture. Its EE checkpoint begins at
`0x00100000`; `PS2_PEEK=102000,40` reads outputs around Exit. Record
GPR/FPR/HI/LO/memory and separate internal unwind bits.

## Reproducible EE oracle

`tests/ee_fixture.py` produces an original ELF with explicit inputs and stores
of observed GPR/FPR/HI/LO and memory values. Coverage includes integers,
branches/JALR, aligned and combined unaligned loads/stores, MMI and finite FPU
values. The program publishes completion at `0x00102000` and enters a stable
loop. PCSX2 2.8.2 and native recompilation execute the identical ELF.

The collector uses the [reference's PINE interface](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/PINE.cpp):
local `Read64` requests after completion, confirmed by two identical reads.
Isolated profiles disable cards, patches and game fixes. The EE recompiler
and interpreter agreed on all bytes. Both modes belong to one emulator;
this remains a software reference.

`tests/fixtures/ee-reference.json` pins the ELF hash, layout and captured
words. `scripts/ee_reference_smoke.py` builds/runs through the native launcher,
checks the stop reason, requires a complete block and compares every byte,
including control fields and canaries. Mismatches fail with private details.
This gate is part of `scripts/check.sh --native`.

```sh
python3 scripts/ee_reference_smoke.py
python3 scripts/capture_ee_reference.py --pcsx2 '<installed executable>' --bios '<existing BIOS>'
```

Capture briefly opens reference windows and shuts down its processes after
reading; it uses a private BIOS copy and outputs to `.work/`. It does not
update the frozen oracle. Fixture/reference changes require recapture and
independent review. This path was validated on macOS ARM64.

FCR31/exceptions, inexact division, rounding/overflow/underflow boundaries,
VU, DMA/VIF/IOP, game states and timing need separate coverage.
[Results and limits](../evidence/ee-differential.json).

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
