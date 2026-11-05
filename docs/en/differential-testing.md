# Differential testing

[Português (Brasil)](../differential-testing.md) · [Documentation](README.md)

Compare equivalent states, not test counts. `tests/synthetic.py` is original
project code and can run on a reference console/PCSX2 without sharing a game.
The ELF enters at `0x00100000` and writes these little-endian results before
Exit; native output uses `PS2_PEEK=102000,40`.

| EE address | Expected hexadecimal words | Contract |
|---|---|---|
| 00102000 | 0000000C | Taken BEQ executes its delay slot once |
| 00102008 | 00000000 FFFFFFFF | DADDIU/DSLL32/SD preserve 64 bits |
| 00102010 | 40400000 | ADD.S: 1 + 2 = 3 |
| 00102014 | 00000000 | Untaken BNEL annuls its delay slot |
| 00102018 | 00000000 | Store after Exit is not executed |
| 00102030 | 01234567 89ABCDEF 13579BDF 2468ACE0 | LQ/SQ preserve 128 bits |

Pause the reference before the syscall and capture GPR/FPR/HI/LO and these
addresses. Separately check that Exit never returns. The runtime's internal
unwind bit is not an architectural register value. Host startup/cycles and
initial frame counters are not direct timing equivalence measures.

Expand cases when a concrete divergence requires them: translation-unit and
indirect jumps, overflow/sign extension, alignment and partial loads, saturated
MMI, FPU bit patterns, VU flags/Q/CLIP, DMA/VIF synchronization, IOP interrupts
and memory cards. Reuse the ten existing upstream VU cases.

Record source, ELF hash, runner revisions, checkpoint, initial state, per-frame
input and observed differences. Do not label hand-written expectations as
PCSX2 output. Full PCSX2 state replay remains **pending**.

For GoW II, align revision/region, difficulty, boot/menu path, initial save,
scene and programmed inputs. Compare gameplay state before image/audio.
Timing needs EE/VU/DMA/vblank events; snapshots are runtime-specific and do
not replace real game saves. Campaign validation requires a complete route.

## VU comparison actually performed

`PS2_VU_CHECK=1` ran 300 frames from the private first-arena checkpoint at
frame 12,000. Every 64th compiled call was compared with the upstream
interpreter from equivalent VU registers/memory. The last periodic report
covered 152,100 sampled calls with no differences; the process stopped at
12,300 by the requested limit. The actual total may exceed the last report.

This compares AOT with the same runtime's interpreter, which may share bugs.
It does not certify other scenes or replace PS2/PCSX2. Results:
[gow2-vu-check.json](../evidence/gow2-vu-check.json). Memory, snapshots and
game-derived code stay under ignored `.work/`.
