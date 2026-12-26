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
| DMA branch condition | Six published condition bits, eight own BC0 delay/annul contracts, 352 bytes; 196,914 MMIO/state checks | Own ELF not run on console; DMA timing and game behavior remain separate [gates](../evidence/dma-condition.json) |
| FPU control against hardware observations | 77 original CFC1/CTC1 cases and 1,296 bytes compared with published ps2autotests results | Third-party data; our ELF was not run on a physical console |
| EE arithmetic/ACC | 380 published rows in 430 contexts/13,888 bytes; separate histories and persistence | Finite sets and own contracts; arithmetic flags, VU and timing remain open |
| EE division | 76 cases/1,280 bytes: 36 published DIV.S results, two initial flag states and destination aliases | Contract-derived flags; original variants not run on a physical console |
| EE square root | 46 cases/800 bytes: all 21 published SQRT.S results, seeded flags and destination aliases | Contract-derived flags; original ELF not run on a physical console |
| EE RSQRT result | 125 slots/2,064 bytes against 39 published observations; original alias/delay/loop variants | Finite coverage; no new console capture |
| EE RSQRT flags | 47 cases/816 bytes of FCR31 and canaries; two seeds, aliases and I→D→normal sequence | Contract projections; numeric result is not checked |
| DMA/VIF against published observations | 570 cases/164,224 bytes, formats, ROW/modes and cycles; 84 original contract/state controls | Normal DMA; no chain, IRQ, partial consumption, real threads or timing coverage |
| VU CLIP | 16 programs/28 published VU0 FCGET reads; separate VU1 AOT/fast/exact projections, 9,280 bytes | Only 12 observable bits; no new physical capture or global timing |
| VU Q register | 27 DIV/SQRT/RSQRT/WAITQ sequences, 321 published VU0 vectors, VU1 projections and one own control per unit | Latency observed through vectors. Exception flags, numerical corners and global timing remain open |
| VU1 EFU | 192 published reads for twelve instructions across 16 operands, with AOT/fast/exact dispatch controls | P result after WAITP. `EEXP` and P latency remain open |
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
After a pass, it keeps `result.json`, native logs and origin receipts
under `.work/ee-differential/` and cleans the generated synthetic project.
Use `--keep-project` to inspect the build.

```sh
python3 scripts/ee_reference_smoke.py
python3 scripts/capture_ee_reference.py --pcsx2 '<installed executable>' --bios '<existing BIOS>'
```

Capture briefly opens reference windows and shuts down its processes after
reading; it uses a private BIOS copy and outputs to `.work/`. It does not
update the frozen oracle. Fixture/reference changes require recapture and
independent review. This path was validated on macOS ARM64.

Arithmetic exceptions, inexact division, rounding/overflow/underflow boundaries,
VU, DMA/VIF/IOP, game states and timing need separate coverage.
[Results and limits](../evidence/ee-differential.json).

### Headless reference

The private comparator reuses the original PCSX2 2.8.2 core and adapts only
its GSRunner frontend: VM entry, isolated profile, Software renderer,
Null output and a frame limit. The core, clocks and input playback remain
original. PINE reads use a private socket; PINE commands depending on
`Host::RunOnCPUThread` are not qualified in this frontend.

Comparator identity covers the compiled sources, headers, libraries and
frontend alongside the upstream revision. The local executable is x86_64
under Rosetta; it does not represent ARM64 product performance. Collection
requires an explicit stop reason and a reaped process. Asynchronous captures
and internal repeatability prepare comparison, but do not establish AOT
alignment, state equivalence or PS2 timing. The public collector above retains
its windowed behavior. [Qualification and limits](../evidence/pcsx2-headless-reference.json).

### Input and capture phase in game replays

A frame recipe must identify control assignment, EE RAM visibility and
capture time. Loading the same in-game save does not align whole memory,
animation/AI history or clocks across two boots. Absolute counters, stops
and differences remain recorded.

C1111 uses the same initial state, card and 211 input frames in PCSX2
2.8.2, with and without opening a fresh process at relative frame 111.
The 211 controller records, final frame and final EE cycle match.
Seven of the 16 snapshot members differ, including 102,877 bytes of
EE RAM. The continuous Reloaded snapshot matches the segmented C1110
result byte for byte. State comparisons record the reference run's
resume history as part of its identity.
[Continuity control](../evidence/gow1-athens-transverse-beam-c1111.json).

The first calibration holds four distinct analog values and reads the full
32 MiB of EE RAM at three phases, with a pattern switch as a control. Copies
appear at identical addresses; complete 128-byte windows retain differences
at offsets 124/125. Guest code selects between two areas separated by
`0x80`, comparing the counters at `+0x7c`.

A second measurement observes the packet-copy return to the game caller at
`0x002B7B68`. A private native diagnostic object uses the existing hook;
the original core uses its breakpoints. Across 38 native observations and
nine original full-RAM captures, the 18 source/destination bytes match.
The reference observes the new pattern at occurrences 2, 3 and 7 and release
at 8 and 9; 4–6 were not sampled. This does not identify the first movement/AI
decision or qualify combat buttons/pressure timing.

The first read remains different: native snapshots restore the axes;
the reference controller starts at 127 before the replay poll. The original
format does not serialize these analog values. State in a numeric generator
identified in the game already differs before combat too. These observations
do not establish the cause of five/four Hits or the later 1,849/1,848 orbs
after passing the gate.

In C609, resuming the frame-28,351 snapshot without axis events preserves
the leftward position. Explicitly holding the same position reproduces
state, 12 captures, cycles and PCM. Centering the stick changes all 12
captures. The saved frame's VBlank consumed its input before the snapshot.
An L2 input scheduled at that frame in a fresh process first takes effect
on the next VBlank. The combined replay retains each release, aligns the
effective L2 presses and extends the position preserved in the snapshot.
The 4,856-frame single process reproduces the resumed route's final
snapshot, cycles, 17 captures and final segment PCM.
In the reference, the single movie and the resumed route stop at frame
32,915 with the same cycle and card. Eight state members differ, including
EE RAM, GS and SPU2. The first shared capture after the Raven already
differs. The cause of these differences remains open.
[C609](../evidence/gow2-pegasus-first-wave-c609.json).

In C611, the Metal control resumes frame 30,800 and approaches the
first wounded Griffin. Adding a Circle press at frame 30,911 starts
boarding. The control keeps Pegasus in flight with the icon above the
Griffin. This route then prompts for Circle. Circle earns 25 orbs, and
Triangle lets the prompt expire. Another Metal route prompts for
Triangle and awards the bonus when that button is pressed.
The single 2,681-frame replay back to Pegasus matches state, cycles,
card, 18 captures and the final 1,153,212 PCM bytes.
The PCSX2 composition preserves the controller records of all five
stages. The single 2,525-frame run also displays the 25-orb bonus and
matches cycles, card and three of 16 shared captures. Ten snapshot
members differ, including EE RAM, GS and SPU2.
[C611](../evidence/gow2-pegasus-griffins-c611.json).

C612 verifies the Lahkesis altar save along two independent routes.
Each runtime confirms the replacement of slot 10 in its own copy and
shows Save Complete. The control highlights Yes and waits, preserving
the card hash. On reload, the card written by Metal opens with slot 10
selected. The card written by PCSX2 opens at slot 9 and takes a Right
press. The four boots start from frame zero, show The Cliffs of Lahkesis
in slot 10, and return to the altar through the menu. All four mounted
cards retain their hashes before and after loading.
[C612](../evidence/gow2-island-flight-c612.json).

C614 uses the title-menu load snapshots and each runtime's own card.
The lateral control varies only the stick's horizontal value. The left
input takes Kratos from the ceiling onto the broken wall. The right input
leaves him under the ceiling in the control captures. The next pair uses
the same lip snapshot and varies only a six-frame Cross press at relative
frame 14. The final images show Kratos hanging in the control and facing
the guardians when the game receives Cross. All 32 process groups close
at the frame limit, the card hashes are preserved, and six checkpoints are
available. Cross-runtime timing and the end of the fight remain open.
[C614](../evidence/gow2-lahkesis-walkway-c614.json).

In C700, each runtime restores the same checkpoint for the control and the
run that adds R1. Stick input and replay duration match. Within each
runtime, the raw capture hash before the first pulse matches between runs.
R1 operates the lever and the camera shows the lowered rope. The 24 paired
stages use the same relative input and start from runtime-specific
checkpoints. The proof compares gameplay progression. State and timing
equivalence retain separate criteria. [C700](../evidence/gow2-steeds-rope-c700.json).

In C701, both runs in each runtime start from the same landing checkpoint
and capture every 110 frames. The control adds 368 neutral frames before
applying the same movement and Cross pulses. In the run without the
delay, Kratos grabs the rope and reaches the opposite platform. In the
control, the rope retracts and the jump ends on the original landing.
Both runtimes continue to the start of the Theseus fight.
[C701](../evidence/gow2-steeds-theseus-c701.json).

In C702, two replays per runtime use the same checkpoint and button inputs.
One sends a left-stick semicircle and one keeps the stick neutral. In
Reloaded, the three captures before the gesture match byte for byte, and
the first capture afterward shows the grab prompt clearing after the
gesture. The PCSX2 input movie confirms the expected axis samples.
Kratos moves differently in that excerpt.
[C702](../evidence/gow2-theseus-duel-c702.json).

In C703, the PCSX2 replays share a checkpoint, button inputs and dodges.
The input movie confirms that only the rightward semicircle samples differ.
The four captures before the gesture match. Afterward, Kratos is free and
Theseus is falling. In the control, Theseus is still spinning Kratos on
the spear at the same frame. [C703](../evidence/gow2-theseus-ice-c703.json).

In C706, the three dodge runs share the same Reloaded checkpoint and
button inputs. The three captures before the first right-stick input
match. The right-first sequence stays in combat at frame 131,208. The
other two show defeat. In the spear test, all three runs match through
capture 135,674, which shows the arrow. At frame 135,718, the rightward
gesture triggers the counter. The opposite gesture and neutral stick
break the prompt. [C706](../evidence/gow2-theseus-defense-c706.json).

In GoW II, the generator starts at `1` in the ELF. Both runtimes reach the
same word at the 120-frame stop with no menu commands. At the 320-frame stop,
Reloaded is at the title menu while PCSX2 still shows the opening screen.
The move from 4 to 82 steps falls between stops 136 and 137 in Reloaded and
between 337 and 338 in PCSX2. Three of four later pairs with the same
201-frame difference still have different words.
The native observer counted 7,715 calls at the 320-frame stop and 207,297 at
the slot-3 altar. Both observer/control pairs retain identical cycles and
36 MiB of EE, IOP and SPU2 RAM. PCSX2 sequence distances are derived from
the words sampled in RAM.

The wait control shifts the menu sequence and the stop by 120 frames in each
runtime. All four runs reach the same altar, with the same number of frames
after the last command within each pair. The delay moves the sequence
position by 18,448 steps in the native run and 18,600 in the reference. The
cause of the boot phase difference and the different hit and orb counts
remains open. [Boot phase evidence](../evidence/gow2-boot-rng-phase.json).

The six slot-3 guard-room boots include a baseline showing 5 Hits and
1,809 orbs mid-fight and 1,849 in the late sample in both engines. Adding
120 frames before menu input preserves the relative gameplay schedule and
the first sampled score. The last captures show 1,848 in Reloaded and
1,837 in PCSX2, where a guard is still visible. The control that omits
only the 27 Square and Triangle commands shows 1,795 and guards in both.
Before the first scheduled attack, baseline and control captures match
within each engine, 43 in Reloaded and 72 in PCSX2. The wait changes boot
history. Captures retain their raw tags and the schedule records the inputs
sent for replay. The phase in which the game consumes them and the cause
of the difference remain open.
[Combat with and without a wait](../evidence/gow2-guard-menu-wait.json).

For the third Blade interaction, five PCSX2 replays restore the same
frame-19,380 state. The baseline reproduces the historical hashes for
captures 21,360 and 21,420. Moving the R1 attempt from movie row 1,981
to 1,960 starts `R1 Hold` in capture 21,348. The control removes R1
only during the Blade window and preserves earlier holds. With R1 held
through the stop, capture 21,552 shows the slam interrupting the action.
Another replay clears the next wave by double jumping and shows R1 again
in capture 21,822. These trials use restores.
[R1 window and controls](../evidence/gow2-pcsx2-third-charge-window.json).

In C172, adding Square and Triangle to the flank approach registers two
hits and staggers the Colossus. The matched movement control leaves it
standing. From frame 23,066, Kratos reaches the Blade earlier, transfers
health and acquires the Blade of Olympus. The control with the same
restore and movement leaves the Blade planted. Both stop at frame 24,374
with equal EE cycle counts. Victory and the route without restores have
separate criteria.
[Third charge and controls](../evidence/gow2-pcsx2-third-blade-charge.json).

The frame-zero composition uses Eastern Ramparts slot 3. All 290 captures
in common with the second-charge movie match. Starting at the first sample
after the splice, frame 17,640, all 99 paired captures differ from the
restored runs. The continuous run stops at the same frame and cycle as the
positive, with the Blade planted and ten of 16 final state members different.
[Continuous test](../evidence/gow2-pcsx2-cold-third-charge.json).

C186 holds both controllers neutral around frame 17,610. The continuous
boot and restore stop at frame 17,850 on the same EE cycle. The four
captures after the splice differ in pixels, and nine of 16 final state
members differ. Loading the checkpoint during boot without a movie
reproduces all four restored captures. Across five offsets from −2 to +2
movie rows, each restored run matches 0/4 captures from the active continuous
movie. Comparisons with C153 use its retained SHA-256 catalogs. The state
fields responsible for the difference remain open.
[Neutral control and replay phase](../evidence/gow2-pcsx2-splice-neutral.json).

In C187, PCSX2 rewinds to frame 17,610 within the same process. All four
captures after the load match the C186 direct restore. The recorder
switches from playback to recording and zeros 240 rows for the second
controller in the private movie copy. That change limits the test to a
diagnostic observation.
[Same-process rewind](../evidence/gow2-pcsx2-rewind-recording.json).

In C173, the frame-26,526 restore preserves the flank approach and varies
only the Circle bit and pressure. The nine initial captures match.
The positive enters the Colossus and the control stays in the arena
through frame 27,006. Escape and victory have separate criteria.
[Interior entry control](../evidence/gow2-pcsx2-colossus-interior.json).

In C174, the main second-jump pair restores frame 28,032. Changing the
horizontal left-stick axis from 0 to 127 in 37 movie rows reaches the
landing and resumes combat. The control falls. A later restore reaches
another ledge. Cross pulls Kratos up. With the same vertical axis input,
the control remains hanging.
[Jump and ledge controls](../evidence/gow2-pcsx2-colossus-platforms.json).

In C175, the matched movement from frame 29,112 differs only in the
Cross bit and pressure across 23 movie rows. The first three captures
match. The double jump reaches the floor beyond the blue beam and
the control stays on the starting side. A fresh process continues on
the far side through 29,964.
[Blue beam control](../evidence/gow2-pcsx2-colossus-blue-beam.json).

In C176, R1 follows the first mechanism's prompt. The axes match and
the control keeps the beams active. The positive disables the structure
and subsequent restores show the drain confirmation. Changing only
42 horizontal-axis rows confirms the return of movement through 31,260.
[Mechanism controls](../evidence/gow2-pcsx2-colossus-first-mechanism.json).

In C177, the jump to the mesh starts from frame 32,052. Only the Cross bit
and pressure change across 23 movie rows, and the first five captures
match. The replay with Cross reaches the mesh platform. The control stays below.
Climbing and lateral traversal reach the edge above the walkway.
From frame 33,204, R1 in 12 movie rows releases Kratos. The neutral
control remains attached. Both stop at frame 33,420.
[Mesh controls](../evidence/gow2-pcsx2-colossus-mesh.json).

In C178, two Cross pulses across 56 movie rows distinguish the jump that
reaches the rope from the control that stays on the departure scaffold.
After the crossing, R1 in 18 rows drops Kratos onto the opposite scaffold.
The control stays attached. The pairs stop at frames 33,864 and 34,836,
respectively, with equal cycle counts within each pair.
[Rope controls](../evidence/gow2-pcsx2-colossus-rope.json).

In C179, the same route brings both replays to the second mechanism. The
pair retains the axes and the earlier R1 press used at the chest. The
positive uses R1 in 378 more rows and drains the structure. The beams
stay energized in the control. Both stop at frame 38,692 and the same
EE cycle.
[Second mechanism controls](../evidence/gow2-pcsx2-colossus-second-mechanism.json).

In C181, R1 in nine rows puts Kratos below the energized beam. With the
same axes, the control stays in contact with the beam and takes damage.
After the crossing and a jump to the upper platform, two R1 intervals
across 852 rows drain the third structure. The beams stay energized in
the control. The pairs stop at 43,003 and 46,467, with matching cycles
within each pair.
[Third mechanism controls](../evidence/gow2-pcsx2-colossus-third-mechanism.json).

In C182, the replay to the vertical rope starts from the same state as the
third mechanism replay and matches the first 1,342 input rows and 19 common
captures. At the core, R1 in 275 rows separates the drain from the control
that keeps the structure energized. Both stop at frame 55,640. In Rhodes,
a new pair varies only 145 vertical-axis rows. The positive moves forward
and the control stays in the starting area through the same frame, 62,125.
[Escape and Rhodes controls](../evidence/gow2-pcsx2-colossus-escape.json).

In C184, the replays select empty slot 4 at the altar. Cross in ten rows
is the only input change in the write pair. The game confirms `Save Complete`
and writes to the card copy. The control retains its initial digest. In two
PCSX2 boots with the same movie, the written card loads `Return from Hades`
and the baseline stays in the menu with `Empty`. The native runtime loads
the same file. Both menus display `1:02:17` of play time, while the displayed
save timestamp differs by nine hours.
[Writing and loading in fresh processes](../evidence/gow2-pcsx2-return-from-hades.json).

In the private reference frontend, PNG names use a counter sent to the GS
queue after VSync. In ordinary continuous execution, `PNG_F` corresponds to
the VSync enqueued when the CPU counter was `F+1`. Startup, restore and
additional presentations have separate conditions: no universal shift is
applied and captures are not renamed to obtain equality.

The native observer is compared with the normal executable through whole
state, audio, cycles and pixels. The VU extension uses the same checks, from
one initial snapshot and omitting only R1 in the negative control. Keep audio
intervals explicit: a full-continuation file is not comparable to its final
segment's file. [Inputs, artifacts and limits](../evidence/gow2-eastern-behavior.json).

Two Colossus arena routes record the same three VU keys with 567 differing
bytes per 16 KiB capture. The compiler emits the same three functions from
the separate input sets. Matched replays also retain whole state, audio,
cycles, image and card. The full-recording collision check remains in force.
[Scope](../evidence/vu-aot-gow2.json).

### Capturing at an instruction boundary

The AOT compiler's existing `probe()` hook and the original debugger's
breakpoints observe state before a guest instruction. The same own serializer,
`tests/ee_pc_capture.hpp`, writes 171 GPR/FPR/HI/LO/SA/FACC/FCR31 words and
32 MiB of RAM. Semantic PC, raw context PC, frame, EE cycle and occurrence
remain separate in the little-endian `EEPCAP1` packet. The context PC can
represent dispatch bookkeeping; AOT cycles may be batched until block end.
None of these fields is rewritten during analysis to force equality.

`tests/ee_pc_fixture.py` generates an own ELF with points before/after one
store. Native AOT and the original EE recompiler agree on all 171 words and
16,384 ELF-owned RAM bytes at both points. Crossing the two points detects
four different RAM bytes. Whole RAM differs because initialization differs;
the original interpreter did not hit the breakpoint and is not qualified
for this capture path. Own expectations live in
`tests/fixtures/ee-pc-reference.json`.

```sh
python3 scripts/ee_pc_capture.py .work/<native> .work/<reference> --ram-range 0x100000:0x4000
```

The reader requires complete packets/RAM, checks every lane and returns an
error for differences in semantic PC, registers or selected RAM. Without
`--ram-range`, it compares all 32 MiB. Reports preserve raw metadata;
equality in this scope does not accept timing or whole-game state.

The first GoW I observation covers eight consecutive post-vblank TIMER0
read returns per runtime, with verified mode/divisor and a 16-bit wrap.
Both streams have seven vblank advances and alternating buffers. They use
each engine's own checkpoints: reaching the same PC does not make the states
equivalent. Registers/RAM differ and raw intervals remain distinct. Game
behavior is not patched; diagnostic AOT adds only one existing probe-hook
call. [Data, hashes and limits](../evidence/ee-pc-alignment.json).

#### Functions with the same input

To isolate AOT translation, capture a leaf function's entry and return in
the same original process. Supply the complete entry registers/RAM to the
function already compiled in the normal archive. This removes scene/save
differences from the local comparison without replacing game instructions.
Check registers, all RAM and changed bytes outside the declared destinations.
Final-state comparison does not detect idempotent stores.

Two GoW I math functions have this comparison. One agrees on all 171 words
and 32 MiB; changing one parameter in a private copy changes six fields and
12 output bytes. The other retains differences in 13 words and eight bytes.
Operand breakpoints isolate two SQRT operations: PCSX2 2.8.2's SSE path uses
IEEE rounding; AOT uses the integer PS2Float model integrated in C47. These
results differ by one ULP and propagate. Published console expectations have
finite coverage and do not resolve these new operands; the difference stays
recorded, without changing the runtime to force agreement.

GoW II has two functions measured with the same method, reusing its own
normal archive. The first agrees on all 171 words and 32 MiB; the second
differs in nine words and six bytes. One breakpoint confirms the SQRT
operand; another confirms a DIV with identical numerator/denominator in
both models. Both results differ by one ULP between PS2Float and the
observed IEEE path. Each input control changes 12 output bytes. No RAM
changes occur outside the declared destinations. The reference runs
PCSX2 2.8.2 x86_64/Rosetta with software GS and no physical audio.
[Results and bounded attempts](../evidence/gow2-leaf-state.json).

The isolated call does not initialize scheduling/GS. Output frame/cycle
are explicitly unavailable, represented by zero. Additional reference
breakpoints can also change the recompiler's cycle counter while retaining
identical registers/RAM. This proof covers local functional results;
timing, the full system and game behavior keep separate gates.
[Inputs, identities and limits](../evidence/gow1-leaf-state.json).

## FPU control registers

`tests/fpu_control_fixture.py` executes CFC1/CTC1 transfers and stores reads,
FCR31 and canaries. Expectations are separate from the generator and come
from [PS2 results published by ps2autotests](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/fcr.expected),
with pinned revision/hashes and the [ISC notice](../../licenses/ps2autotests-ISC.txt).
Our ELF rearranges these transfers; it is not our own hardware capture.

C22 adapts only staged `cop.cpp`: CFC1 selects ID `0x2E30` at 0–15 and
FCR31 at 16–31; FCR31 retains fixed bits `0x01000001` and writable bits
`0x0083C078`. Reads also normalize older values without changing the snapshot
layout. CTC1 still writes only selector 31; other write aliases have not
been validated. FPU arithmetic is unchanged.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-control
python3 scripts/capture_ee_reference.py --suite fpu-control --pcsx2 '<installed executable>' --bios '<existing BIOS>'
```

PCSX2 2.8.2's EE recompiler matched all 77 cases; its interpreter differed
in all 77. The collector preserves both and returns an error when modes
disagree. This additional capture does not replace the published oracle.
The native regression requires every byte and runs in `scripts/check.sh --native`.
[C22 evidence](../evidence/fpu-control.json).

## EE arithmetic flags

The existing PS2Float integer result carries overflow and underflow separately
from its raw numerical encoding. One EE destination adapter replaces O/U
causes and accumulates SO/SU in FCR31, preserving I/D, SI/SD and the condition.
ABS/NEG/MIN/MAX clear O/U while retaining numerical selection. Only ACC writes
update its hidden overflow history; CTC1 cannot erase it. There is no new
state or ABI/format change. VU and the division unit retain their prior paths.

Seven FCR31 values come from pinned `fcr.expected`. The same own ELF with a
176-byte mailbox exposes two baseline O/SO omissions in ADD/MUL and matches
all seven after the correction. This set observes no numerical results and
does not qualify arithmetic U/SU. Both original PCSX2 EE modes also diverge;
their raw outputs remain diagnostics rather than replacements for published
observations.

The 19 additional AOT controls and status in all 430 ACC contexts are own
model and authored literal contracts. The ACC table was authored with the original model
before editing the adapter; the 380 published numerical columns, ELF and
layout remain identical. No words are masked during comparison. CFC1 reads
add fixed bits; snapshots retain raw FCR31 backing storage, including before
the first CTC1.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-flags
python3 scripts/ee_reference_smoke.py --suite fpu-status
```

The content revision keeps regenerated EE/AOT and runtime coherent on refresh.
Broader physical coverage, complete flags and timing remain open.
[Provenance, regressions and limits](../evidence/ee-arithmetic-flags.json).

## EE logical MIN/MAX selection

`MIN.S`/`MAX.S` return the selected encoding without input flushing or host
IEEE comparison. C67 maps bits to an unsigned key: `~bits` in the negative
domain and `bits ^ 0x80000000` in the non-negative domain. This orders `-0`
before `+0`, preserves payloads and avoids host rounding dependence. Only
these two EE generator cases use `ee_min`/`ee_max`; the relational key and
VU path remain unchanged.

The oracle contains 72 published lines from pinned ps2autotests, including
repeated inputs. The original fixture expands each line to three destinations
and two FCR31 seeds: 432 AOT contexts and 13,952 complete bytes. The baseline
retains 18 differing results associated with two operand pairs; the candidate
matches the same literal expectation. The earlier 36 differing words include
duplicate destination readbacks.

Seeded flags, aliases and canaries are own contracts. C123 retains the
pre-instruction read and clears only O/U in the subsequent read, without
new physical MIN/MAX flag measurements. The general rule for operands outside
the sample retains finite acceptance; this fixture was not run on console.
VU and mixer are unchanged; no game visual effect is attributed to this fix.

The C24 generator revision regenerates EE; AOT/header binding requires
coherent inputs. The GS CMake recipe tracks this fingerprint with reaudited
preimage/result hashes. The authored program also passes GS/Metal build,
registration, verification and execution with original SPU2, retaining the
whole mailbox. The public regression and prior 52 EE cases pass. Previous
GoW profiles were preserved; fresh AOT/GS and short restores have the finite
scope described under [replays](#replays-and-arithmetic-revisions).
[Data, controls and limits](../evidence/fpu-minmax.json).

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-minmax
```

## EE multiplication product

All six EE `MUL/MULA/MADD/MADDA/MSUB/MSUBA` opcodes share the product from
the pinned `PS2Float::Mul`. Fs/Ft order matters: `3f800000 × 3fffffff`
produces `3ffffffe`, while reversed operands produce `3fffffff` in published
observations. [Source and license](../../native/ee_fpu/README.en.md).

The MUL/MULA gate checks 72 published lines in 148 contexts/4,864 bytes,
including aliases and four own cancellations. In C112 the product reduced
differences from 34 to 16 in the 308-line diagnostic. C113 resolves those
16 by reusing the original Add/Sub/MAC composition as well.
[C112 evidence](../evidence/fpu-mul.json) preserves the earlier diagnostic.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-mul
```

## EE arithmetic and ACC history

`ADD/ADDA/SUB/SUBA/MUL/MULA/MADD/MADDA/MSUB/MSUBA` use one pinned numerical
unit. MAC composition preserves hidden ACC overflow; only ACC destinations
update it. Identical raw ACC values may carry different histories and yield
different later results. EE flags use the adapter described above; VU stays separate.

The gate transports 236 literal MAC results and 144 Add/Sub results from
pinned ps2autotests. Eight aliases and 42 own history contracts total **430
contexts/13,888 bytes**, including FPRs, ACC readback, FCR31 status and
canaries. Status/history are own contracts, separate from third-party
observations. The current candidate matches every mailbox byte with C123
status. Linked C113 evidence retains the earlier numerical-contract measurements.

The same gate builds actual CPU/kernel codecs with ASan/UBSan and runs 856
semantic checks covering formats v24 through v53. It also writes and reads
current and legacy records in fresh processes and runs two controls that
drop just one valid history. Both fail by the expected numerical
consequence. These are component records. Separately, own program
`ee_accumulator_snapshot.py` checks complete continuous/resumed machine state
across seven processes, including a literal FCR31 control; dropping only
history changes the MIPS result while retaining cycles and stop reason.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-accumulator
```

Numerical expectations come from published columns without the model under
test. Our ELF and history contracts were not executed on a physical console.
This does not exhaustively qualify flags, timing, VU or games.
[Identities, commands and limits](../evidence/ee-accumulator.json).

## EE division

C23 adapts staged headers, validating their hashes and detaching both symlink
levels used by older builds. `DIV.S` replaces I/D causes, accumulates SI/SD
and preserves the condition and O/U. Zero divided by zero signals invalid
operation; nonzero divided by zero signals division by zero. Numerical
results use the reused integer unit in C47, described below; conventional
rounding does not reproduce every console case. VU retains its previous
helper. CPU and snapshot layouts remain unchanged.

The oracle pins **all 36 DIV.S results** from the
[published muldiv.expected](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/muldiv.expected),
with [provenance and license](credits.md). Seeded-state flags are expectations
derived from the contract and confirmed by the PCSX2 recompiler; they are
not our direct hardware observations. The original program includes four
cases where the destination aliases an operand.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-div
```

The gate requires the complete block and also checks 15 mathematical
conversions of the legacy helper, with ties/sign/carry/saturation and the VU
default preserved. Current EE numerical precision has a separate C47 gate. Before C23, 50 cells
differed: 49 in flags and two in value, with overlap. In the additional
PCSX2 2.8.2 capture, the recompiler matched flags but differed in 52 values;
the interpreter differed in 76 flags and 30 values. Complete dumps and
the collector's error were retained.

The finite fixture does not certify exhaustive divider accuracy, SQRT/RSQRT
or other arithmetic flags. Conversion ties are mathematical helper tests,
not additional console results. Header changes recompile dependent objects
once; subsequent executions reuse the binary.
[C23 evidence](../evidence/fpu-div.json).

## EE square root and AOT cache

C24 makes the existing recompiler emit `fpu_sqrt`, which updates I/D causes,
accumulates SI and uses C47 numerical results. The raw operand sign
determines I, including −0, following the reference contract. VU retains its
previous path. The oracle pins all 21 SQRT results in the
[published sqrt.expected](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/sqrt.expected);
seeded flags and aliases are original projections checked against the PCSX2
recompiler, not new hardware captures performed by us.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-sqrt
```

The test also builds/runs a differing legacy cache. It injects failure after
the real link, requires runner/receipt restoration and gives the restored
executable a fresh timestamp. Retry must produce all 46 correct results;
the next refresh preserves sources/objects. This checks executable behavior
in addition to the generator marker. Separate guards reject wrong/dirty
revisions before preparation and a symlink staging root, preserving the
synthetic source.

Before C24, 34 cells differed: 12 in value and 31 in flags. In the additional
PCSX2 2.8.2 capture, the recompiler differed in 14 values and matched flags;
the interpreter differed in 24 values and 46 flags. Complete dumps and the
collector's mode-disagreement error remain preserved.

Exhaustive accuracy remains open. Earlier RSQRT characterization found two
differing numerical rows; the C45 gate below covers that finite set without
extending the scope of the SQRT gate.
[C24 evidence](../evidence/fpu-sqrt.json).

## EE divide-unit results

`DIV.S` and `SQRT.S` call the integer `PS2Float::Div` and `Sqrt` bodies already
reused by RSQRT in C45. Mathematical bodies remain intact; the new C entries
return only result bits. Flags and VU retain separate contracts. The content
revision participates in compilation and AOT/header binding, including the
experimental GS host.

C47 uses 87 published rows and 35 individual witnesses from yaps2, distributed
in the pinned ARMSX2 revision. It selects console columns and excludes IEEE
or model expectations: **359 cases, 380 values and 5,808 bytes**. Twenty-one
SQRT→DIV sequences also read the intermediate root. The baseline differs
in 77 cases/81 values; the candidate retains every expected byte.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-divunit
python3 scripts/emit_fpu_divunit.py --source-dir .work/divunit-sources
```

The second command checks extraction byte for byte against two hash-pinned
sources; it neither downloads nor executes remote programs. These are
third-party SCPH-90000 observations under GPL; the authors' raw capture archive
was not reaudited. This finite coverage does not prove exhaustive precision,
FCR31, timing or the cause of a game's progression divergence.
[C47 provenance, results and limits](../evidence/ee-divunit-results.json).

## EE RSQRT flags

C25 changes only FCR31 in `fpu_rsqrt`. A raw negative Ft sets I; a divisor
that flushes to zero sets I if Fs is also zero, otherwise D. The causes
are independent: Ft=−0 with nonzero Fs sets both I and D. Replace prior
I/D causes, accumulate SI/SD and preserve all other bits.
The [90K hardware report](https://github.com/PCSX2/pcsx2/pull/12001#issuecomment-5074203305)
supports the simultaneous case; seeds, aliases and the sequence are original
contract projections, not new physical measurements.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-rsqrt-flags
```

The fixture writes only FCR31 and retains canaries; it neither masks nor
approves numeric values. All 47 cells match the PCSX2 2.8.2 recompiler;
its interpreter differs in every cell. Before the fix, 37 cells differed.
C25 preserves `fp::rsqrt`, VU, codegen and generator revision. Its flag
validation is independent of the numerical result integrated in C45. [C25 scope and evidence](../evidence/fpu-rsqrt-flags.json).

Earlier AOT characterization found 14/125 differing slots from Fs/Ft
`3F800000/41C80000` and `3F800000/7F800001`. The C45 numerical gate reproduces
this negative control; original data remain in the
[C25 evidence](../evidence/fpu-rsqrt-flags.json).

## EE RSQRT numerical result

C45 integrates the integer `PS2Float` model from [PCSX2 PR #12001](https://github.com/PCSX2/pcsx2/pull/12001),
at the GPL revision pinned in `third_party/pins.toml`. Rust verifies three files
and derives one C++ unit with the original mathematical bodies. A numerical
C entry feeds `fpu_rsqrt`; C25 still owns FCR31 and VU retains its existing
path. [Source and license](../../native/ee_fpu/README.en.md).

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-rsqrt
```

The original fixture executes 39 published results, with 34 unique raw pairs:
distinct/aliased destinations, branch delay and two loops produce 125 slots.
All 2,064 bytes check values, counters and canaries; this mailbox does not
store FCR31. The frozen oracle derives from published observations, without
computing expectations with the model under test. The previous control differs
in 14 values; the integration passes all, retaining the 47 flag cases.

A content revision forces consistent runtime/AOT recompilation. Only successful
builds bind the archive to 13 headers in the receipt; GS import requires that
binding. The cache control verifies the private header against the current
recipe and reverts only the RSQRT value, preserving I/D calculation.
Pre-compilation failures, post-link failures and late header edits
are refused, with previous-runner recovery, retry and warm-cache behavior
checked. A synthetic card containing nonempty data remains intact.

ASan/UBSan crosscheck the actual derived source with a related C port:
1,069,312 pairs without differences. This compares models and adds no physical
observations. Exhaustive accuracy, game states/timing and FPS/audio have separate
criteria. [C45 evidence](../evidence/fpu-rsqrt-runtime.json).
Across private 2× replays, 57 captures and GS inputs match the reference.
GoW I/II snapshots change in 51/77 bytes, including 40/64 real EE RAM bytes.
Differences remain preserved; the comparison does not certify complete states.

The [earlier private proof](../evidence/fpu-rsqrt-model.json) retains its results
and inconclusive cost measurement; it does not measure this integration.

## DMA/VIF transfers

C46 retains the existing VIF decoder and corrects three shared contracts:
WL=0 is interpreted as a write-cycle length of 256 when computing consumption
and destination layout; MODE=3 writes data back to ROW
for lanes without mask substitution; UNPACK without payload exposes waiting
CODE/NUM/VPS. VIF0 retains NUM=0 for the raw zero field, while VIF1 exposes
256. V4_5 ignores MODE; the EE shadow keeps ROW consistent with the VU
consumer role. CYCLE and MODE retain their raw register values.

```sh
python3 scripts/ee_reference_smoke.py --suite vif
```

An original 87-word EE fixture sends normal DMA packets to VIF0 and VIF1.
All 570 cases cover formats, ROW/modes and normal/truncated cycles from pinned
ps2autotests: 164,224 bytes include observed reads, bounded DMA polling and
canaries. Published STCYCL signatures cover the first lane of 64 vectors;
they do not certify every lane for those cycles. Raw-data fill values without
ROW/COL selection, including WL=0, remain open; C46 retains that preexisting
lane policy. Compact JSON keeps observations
separate from the program. Layout identity uses UTF-8 JSON with sorted keys,
`,`/`:` separators and no trailing newline. The tested model never computes
expected results.

Another 84 original controls check V4_5 mode invariance, pending-UNPACK
snapshot roundtrips and deterministic EE/VU role dispatch, using the real
decoder, queue and serializer. ASan/UBSan instrument VIF and the fixture;
the remaining runtime is linked normally. These controls spawn no real
threads and provide no new console observations.

The [hash-verified recipe](../../patches/ps2-web-recomp-vif.toml) uses atomic
replacement in staging. The gate requires a private file and unchanged upstream.
DMA chains, IRQ/stalls, partial-payload consumption, concurrency and timing
need additional coverage. Snapshot layout is retained; this fixture does
not accept complete game states. [C46 results and controls](../evidence/vif-differential.json).

The isolated characterization of the reference C decoder uses bounded synthetic
lookahead and retains observed differences. Telemetry across both replays
records 31,189,204 UNPACKs without filling-write transfers, retaining 57 images
and GS inputs. This delimits the exercised path; raw-data fill accuracy
remains open.

## NUM during partial UNPACK

C49 corrects counter readback while the decoder waits for the remaining
payload. Accounting uses received bits and existing format/CL/WL fields;
buffering, complete-command execution and snapshot layouts are retained.

An own fixture reads STAT/VPS, NUM and CODE after normal DMA. Both EE modes
of the original PCSX2 2.8.2 core produced the same 23,104 bytes. The oracle
freezes 80 V4_32 cases: two VIFs, four modes, masked/unmasked and five payload
prefixes. Prior AOT: 48 differing NUM reads; C49: zero. Expectations come
from independent execution, without the project's numerical model.

    python3 scripts/ee_reference_smoke.py --suite vif-partial

The previous gate retains all 570 cases. Own controls increase from 84 to
156, including snapshots with one through three buffered payload qwords.
ASan/UBSan instrument VIF and the fixture; real concurrency is not exercised.

The C49 oracle observes registers. Memory/ROW and reset-history characterization
is covered by the [continuation gate](#unpack-continuation-over-dma). Earlier
differences remain preserved, without normalization. Other formats/cycles, partial write visibility,
DMA chains/IRQs and timing remain open. Finite boots of both games do not
certify gameplay or AV sync.
[Oracle](../../tests/fixtures/vif-partial-reference.json) ·
[Results and limits](../evidence/vif-partial-num.json).

## IPU input DMA

Normal IPU input DMA with `QWC=0` traverses the 16-bit counter's 65,536
qwords, progressing as FIFO space becomes available. The EE fixture
compares normal zero, normal one, and a chain with an empty `END` tag. It
checks the FDEC value and busy state, `QWC`, `MADR`, `STR`, and IRQ.

    python3 scripts/ee_reference_smoke.py --suite ipu-dma

All 208 mailbox bytes match PCSX2, including the canaries. The previous
baseline differs in six words of the normal-zero case. The GoW II replay
passes the Prometheus cutscene at Metal 2×. Fine timing, FIFO registers, and
other DMA channels have separate coverage.
[Fixture](../../tests/fixtures/ipu-dma-reference.json) · [Evidence](../evidence/ipu-dma-normal-zero.json).

## IOP DICR/DICR2

Word reads derive bit 31 from force, master and enabled pending requests;
second-bank SIF0/SIF1 requests bypass channel masking. Writes retain controls
and W1C flags and recheck the latched I_STAT request. This general adaptation
records completion flags/requests only for enabled channels or SIF bypass.
DMA deadlines, clocks, HLE dispatch and snapshot format remain unchanged.

The oracle uses 792 own pending-flag, mask, master, force and acknowledgement
states, plus 5,148 completion/ack/late-enable sequences. Original pinned PCSX2
handlers produce eight complete input, readback and I_STAT files. The fixture
freezes their sizes and hashes, without a result model. The explicit target
includes the real IOP body with test-only access to internal flags; that seed
access never enters games. Completion must also clear CHCR when IRQ is masked.

With a recent GS/Metal build, the shared component gate runs the check:

~~~sh
python3 scripts/spu2_native_smoke.py --build-dir <native-gs-cmake-directory>
~~~

The six-channel word-write recheck and SIF bypass are pinned-software
behaviour, not acceptance of every channel on hardware. The completion matrix
covers flags and IRQ for channels 0–12; DMA data/deadlines are checked separately
in 24 SPU2 cases. HLE dispatch, byte/halfword access and additional combinations
remain outside this gate.
[Fixture](../../tests/fixtures/iop-dma-irq-reference.json) ·
[Integration and evidence](../evidence/iop-dma-irq.json).

## Checkpoint consistency

Before using snapshots in a comparison, check a continuous run against a
resumed replay with identical input, seed and card. In the normal C47/v7
runtime, GoW I and II retain every final snapshot byte over 1,200-frame
intervals split after 600: 46,233,178 and 46,233,206 bytes, respectively.
Final cycle counts and ten post-split images per game also match.

GoW II crosses the split with a direction held. A control that releases it
after loading changes state and all ten images, confirming input sensitivity.
Cards remain equal. GoW I uses the existing interpreter for 13 VU programs
missing from AOT; this is not a performance measurement.

Equality covers what the v7 serializer writes in these intervals. It does
not prove that every required state is serialized, independent PS2 accuracy,
global timing, audio or experimental GS v11 state.
[Identities, controls and limits](../evidence/game-state-roundtrip.json).

Native state format v6 writes some C++ structures as raw blocks. Their
alignment padding can vary between processes. Preserve whole-file hashes
and classify field differences; do not modify dumps to force equality.
The [historical GoW I control](../evidence/gow1-state-replay.json) checked
EE CPU, RAM, scratchpad and seven captures after frame 7000.

### Snapshot requests and shutdown

VBlank signals a request; the CPU writes at the existing safe point before
the next dispatch. C77 also services a pending request when the loop exits,
before audio EOF and GS teardown, without executing additional guest cycles.
Enqueue and closure share the same mutex. Serialization and completion run
outside that lock; later requests are refused. A pending terminal load is
explicitly canceled. A failed load closes enqueue before its callback and
prevents saving the partially loaded machine.

CLI and terminal-drain writer failures affect the actual return status;
the UI receives results through its callback. The contract is one machine
session per process, using the existing serializer and state format.
Atomic replacement of arbitrary files and fatal termination require separate
contracts.

`scripts/gs_iso_smoke.py` uses the original host and an own API caller:
early/terminal save, load cancellation, I/O failures, concurrent producers,
reentry and post-close refusal. All 18 cases pass on Mac. In both GoWs at
2×, the exact-halt checkpoint equals the ordinary checkpoint and its fresh
continuation retains the entire final state, WAV/PCM, cycles and sampled
images. Linux CI also requires terminal saves in normal/warm virtual X11,
confirming Vulkan attachment in each process. These controls do not qualify
campaigns, physical input, AV sync or performance.
[Evidence and limits](../evidence/state-request-lifecycle.json).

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

## VU CLIP and flag reads

```sh
python3 scripts/ee_reference_smoke.py --suite vu-clip
python3 scripts/emit_vu_clip.py --source '<pinned ps2autotests source tree>'
```

The gate reuses 16 programs from the
[ps2autotests CLIP test](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/vu/upper/clip.cpp)
and its 28 published VU0 FCGET/VI reads. The original assembler and runner
setup/exit ranges emit the inputs; our EE/DMA transport is shared with VIF.
Programs and expectations live in separate files. The emitter verifies ten
sources by SHA-256, replaces MMIO with local arrays, and never runs a remote
ELF or updates the frozen oracle.

There are 14 basic programs and two history/read sequences, including CLIP
and FCGET in the same instruction pair and the four-cycle read delay.
`RunnerExit` stays in the program. Original setup overwrites `C_MIN` at
`0x100` with `CCCCCCCC`; the fixture preserves this alias without inferring
a negative-NaN observation. An FCSET(0) prelude plus four NOP pairs establishes
cleared CLIP, without claiming whole-pipeline equivalence to original CTC2
initialization.

The same programs on VU1 are ISA-contract projections, **not another 28
physical observations**. VU0 uses the base's exact interpreter. For VU1,
the gate compares AOT, fast and exact interpreters, with all 9,280 bytes
matching on each run. A test object reads the existing fast-interpreter
call counter. Without AOT registration, the control produces 16 calls and
16 missing programs; with registration, both are zero. The exact override
on the unregistered control also produces zero/zero, confirming its bypass.
This counter does not measure the exact loop. Original link inputs are
verified before/after; the test object is not part of the product.

FCGET exposes only the lower 12 bits. This set does not certify the entire
24-bit history, other flags/instructions, complete states, global timing,
or game fidelity/performance. No runtime fix was needed: the base already
passes this domain. [Identities, results and limits](../evidence/vu-clip.json).

## VU1 MAC and STATUS persistence

Generated AOT code and the interpreters share the helper that updates MAC
and sticky STATUS. The generated code retains the register values across
entries. A register jump resumes the originating block's pipeline, including
when the destination uses the interpreter. The flag read delay therefore
survives the jump. An instruction that overwrites MAC preserves accumulated
STATUS bits until another operation changes them.
[VU manual, section 3.3](https://docs.alexrp.com/mips/ee_vu.pdf#page=39).

```sh
python3 scripts/ee_reference_smoke.py --suite vu-flags
```

The suite covers local reads, two microcode loading orders, accumulation
after overwriting MAC, and the read window across a `JR` jump. Across the
jump, the third pair reads the previous MAC and the fourth reads the new
STATUS. All six native modes match the 1,504 bytes from the PCSX2 2.8.2 VU1
interpreter with the flag shortcut disabled. The cases cover zero and sign.
General flag timing and arithmetic exceptions retain separate acceptance
criteria. [C699](../evidence/vu1-mac-status-c699.json).

## VU Q register

```sh
python3 scripts/ee_reference_smoke.py --suite vu-fdiv
```

The 27 ps2autotests sequences observe when `DIV`, `SQRT` and `RSQRT`
make their result visible in Q. `MULq` copies it into a vector before and
after `WAITQ`, including overlapping operations, instruction dependencies
and a branch. The original assembler emits the instruction pairs. The
fixture uses our EE/DMA driver to send two `MPG` commands, `MSCAL` and
`FLUSHE`. In this test, `MSCAL` runs inline and the driver checks DMA
completion before reading. The reference comes from running the original
program on VU0. [Source](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/vu/lower/fdivdelay.cpp) ·
[Published vectors](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/vu/lower/fdivdelay.expected).

VU0 uses the base interpreter. On VU1, the same 321 vectors are ISA
projections. The test compares AOT and both the fast and exact interpreters
with those vectors. Each unit also gets an own input control that changes
the divisor from 4 to 16 in one instruction and checks `0.25 → 0.0625` in
the next two reads. All 56 cases and 16,192 mailbox bytes matched.
Without AOT registration, 28 fast-interpreter calls record the same 28
programs as cold discovery. The exact override passes the unregistered
control through its own path.

The existing runtime passes. These results cover the Q latency observed
in the sequences. Exception flags, other numerical limits, physical VU1
execution of the fixture, whole-program synchronization and gameplay
retain their own validation. [C190 receipt](../evidence/vu-fdiv-delay.json).

## VU1 scalar EFU

```sh
python3 scripts/ee_reference_smoke.py --suite vu-efu
```

The EFU computes VU1 elementary functions and publishes results in P.
`ERCPR`, `ESQRT` and `ERSQRT` now share the PS2Float unit already linked
into the runtime. AOT code and interpreters call the same function
and pass P to the existing `WAITP` and `MFP` flow.

The test sends the ps2autotests sequences to VU1 and compares `VF02.X`
after `WAITP` and `MFP`. It includes 16 operands per operation, including
signed zeros, extreme exponents and fractional values. In the 208-case
diagnostic, mismatches fell from 125 to 103. All 48 values for the three
instructions now match hardware and the other 160 results retain their
baseline bytes. The original regression compared the 48 hardware values and
all guard bytes in every mode.
The direct GS/Metal build from the synthetic ISO also passed in 1× and 2×
headless.
[Test source](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/vu/lower/efu.cpp) ·
[Published values](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/vu/lower/efu.expected) ·
[C191 receipt](../evidence/vu-efu-scalar.json).

Builds bind the AOT archive to the new VU header. Update ordinary runners
with `refresh-runtime` or a new build. GS import uses the updated ordinary
archive. For the direct GS flow, repeat `build-gs --iso`.

## VU1 vector EFU

`ESADD`, `ERSADD`, `ELENG` and `ERLENG` reuse PS2Float multiplication
and addition for the XYZ sum of squares. The derived forms apply a square
root, reciprocal, or both in instruction order. `ESUM` accumulates X, Y,
Z and W sequentially. A paired-sum control matches 12 of the 16 published
vectors, and sequential addition matches 16.

In C192, the `vu-efu` test compares 128 results and 36,928 bytes,
including the 48 scalar cases. The 208-read matrix passes all 80 cases
for the five instructions and corrects 37 results. The remaining 66
differences occur in the three `EATAN` variants, `EEXP` and `ESIN`.
The test reads P after `WAITP`. Result availability latency has its own
validation. [C192 receipt](../evidence/vu-efu-vector.json).

Both GoW slot-4 replays at Metal 2× retain cycles, PCM and memory cards.
In GoW I, seven of 26 captures change by one level per affected channel
and at most 464 pixels per capture. All four GoW II captures match.
Complete snapshots differ in both games. Reverting only `ERLENG`
reproduces the C191 snapshots and captures. [Replay comparison](../evidence/vu-efu-vector.json).

## VU1 ESIN

`ESIN` starts from the selected scalar component, Z in the fixture.
It accumulates that value and four microVU polynomial terms and writes
the result to P. The multiplications and additions use PS2Float.
Operation order affects rounding. In an isolated test, multiplying each
power by its coefficient passes all 16 published vectors. Swapping the
operands of that multiplication produces 13 matches.

The `vu-efu` test covers 144 results and compares the full 41,536-byte
mailbox. In the larger diagnostic matrix, all ten corrections are for
`ESIN`. The other 192 words are unchanged. The remaining 56 differences
are in `EATAN`, `EATANxy`, `EATANxz`, and `EEXP`. Results are read
after `WAITP`. P latency still needs validation. [C193](../evidence/vu-efu-sine.json).

## VU1 vector arctangent

`EATANxy` and `EATANxz` select Y or Z and use X as the second
component. PS2Float computes the ratio of their difference to their
sum and evaluates the eight microVU coefficients. Multiplication takes
the coefficient before the power. The last term is `0x3f490fda`, the
hardware result for equal normal components in the PS2 format.

The `vu-efu` test compares 176 results and 50,752 bytes across the three
dispatch modes. Both vector instructions match all 32 added P reads
after `WAITP`. The 208-result diagnostic matrix retains 25 differences
in scalar `EATAN` and `EEXP`.
[Method and limits](../evidence/vu-efu-vector-atan.json).

## VU1 scalar arctangent

`EATAN` shares the eight-term evaluation of `EATANxy` and `EATANxz`.
It selects the `fsf` component and uses 1 as the base in `(x − 1)/(x + 1)`.
[VU user manual, p. 130](https://docs.alexrp.com/mips/ee_vu.pdf#page=130).

Signed zeros and flushed subnormals return the observed console residual
`0x33e60000` on the scalar path. The `vu-efu` suite compares 16 additional
P reads after `WAITP` and 55,360 bytes in total. The 208-result diagnostic
retains ten `EEXP` differences. The dispatch, cards, and GoW I/II slot-4
Metal 2× replays were checked within the test scope.
[C213 receipt](../evidence/vu-efu-scalar-atan.json).

## VU1 P register visibility

`MFP` reads the previous value while the EFU calculates the next one.
`WAITP` synchronizes the read. A second EFU instruction waits for the
resource, leaving the first result available before the second.
[VU user manual, pp. 48–49](https://docs.alexrp.com/mips/ee_vu.pdf#page=48).

With `ESQRT`, the current runtime reads three of 16 words early across
four own programs. PCSX2 produces the same output in two EE modes that
share microVU1. A private candidate carries the pending value and its
remaining cycles through a dynamic jump between AOT blocks. All five
cases match the reference mailbox, and a 208-case numerical matrix
preserves all 59,968 C213 bytes. Linking the new runtime to the old AOT
reproduces the early read. The cache update must regenerate VU before
the fix can ship. [Diagnosis and control](../evidence/vu-efu-p-visibility.json).

## Replays and arithmetic revisions

Pin the executable, ELF, checkpoint, per-frame controls and external media.
The SIO2 codec keeps the card address/terminator; persistent data stays in the
external file. The same snapshot with another card therefore does not define
the same input. A serialized-state hash does not replace media identification.
Different format versions require proven stable regions; do not compare
entire v6/v7 files as though their layouts were identical.

The 14,100-frame GoW I replay preserves 117 images between that experiment's runner
and the coherent C45/C46 build; the final frame and cycle count match. There are 33 differing bytes:
one in FPR7 and 32 in EE RAM; this is not whole-state equivalence. The retained
historical executable reproduces its old state/images, while the current
control ends in a different combat situation. At the 121-frame endpoint,
the first tested differing stage is C23, the EE division change. This locates
an investigation boundary, without deciding numerical correctness or the
complete cause of the QTE outcome.

New/formatted media did not change the historical executable or current
control on this route. C45/C46 was tested with formatted media. The trajectory
requires independent comparison before
fidelity/timing acceptance or reclassification. Do not normalize images,
clocks or game logic to make an old controller script pass.
[Conditions, controls and limits](../evidence/gow1-precision-replay.json).

C67 recompiles the same EE sources for both GoWs: only MIN/MAX helper names
change, with identical VU sources and binding of all 13 headers. The 2× gate
checks a 3,001-frame boot, two images and complete WAV digests. Replay starts
from the same C66 frame 3,000 state and stops at 3,061; it compares the state
saved at 3,060, cycles, PCM digests/counts and three images. A separate one-frame
execution also checks the first image, 3,001. This is neither a C67→C67
roundtrip nor 61 captures. Existing user profiles remain preserved.
[C67 scope](../evidence/fpu-minmax.json).

## EE-thread state representation

The current serializer writes `Thread` as a POD, including compiler padding.
The measured ARM64 layout is 768 bytes with gaps at `[60,64)`/`[72,80)`. C66/C67
boots differ by 10/12 bytes, all within those gaps; kernel code is identical.
Raw files remain different and completely recoverable.

The correction requires explicit fields, a version and legacy reading.
Classifying padding does not alter the oracle or close general determinism
or PS2 fidelity. [Layout, differences and limits](../evidence/kernel-thread-state.json).

## Video cadence by CRT mode

C48 uses an own `SetGsCrt` fixture, completion mailbox and idle loop.
The original PCSX2 core executes each mode for 120 and 240 vblanks; parameters
are checked in checkpoint EE RAM. Subtracting cycle counts removes program
startup cost and measures the steady period without assuming phase alignment.
This is not a physical-console measurement.

| Mode | Reference EE cycles per vblank |
|---|---:|
| Before SetGsCrt, NTSC selected | 4,915,200 |
| Interlaced NTSC | 4,920,120 |
| Non-interlaced NTSC | 4,929,166 |
| Interlaced PAL | 5,898,240 |
| Non-interlaced PAL | 5,926,688 |
| 480p | 4,920,120 |

`python3 scripts/video_timing_smoke.py` builds one own AOT fixture through the
launcher and executes six inputs with identical code bytes. These are own
data variants checked before each direct run; no game receipt is changed.
The test compares intervals of 120 and 1,200 vblanks, with an absolute
tolerance of two EE cycles for the branch/delay-slot loop. It detects both
wrong cadence and accumulated event overshoot. Partial samples, fallback or
an unexpected stop reason are rejected.

Two additional cycles save at frame 1,200, resume, and compare frame 2,400
against continuous execution. Frames, cycles and mailbox must match. The suite
compares whole files in scratch and records their hashes and equality. C48
measured the steady period. Initial phase, complete hsync/blanking, direct GS
register changes, AV sync and game states/timing require separate gates.
[Frozen oracle](../../tests/fixtures/video-timing-reference.json) ·
[Results and limits](../evidence/video-timing.json).

### Programming the CRT registers

C807 reads the reference's raw GS registers after 30 runs of owned
programs. It covers 17 initial configurations, six EE interpreter repeats,
and seven mode-switch or write controls. Switching to NTSC, PAL or 480p
reproduces the destination configuration. The `0x01` selector can leave
the core mode at PAL while the GS registers use NTSC. Calling `0x53`
after PAL preserves the raw PAL configuration on this BIOS. A direct
`SMODE1` write persists in the saved state, including an explicit zero.
[Measurements, commands, and scope](../evidence/gs-crt-register-reference-c807.json).

C808 uses the privileged GS write in `SetGsCrt` to program `SMODE1`.
The rebuilt Metal runner checks 24 selectors and five controls, including
direct writes of zero and a 720p value. In GoW I, `refresh-runtime --native-gs`
preserves the discovery and AOT inputs. The game's call
reproduces the corrected capture from the intact checkpoint. The next
resume preserves the register, frame limit and cycles.
[Implementation and validation](../evidence/gs-native-crt-smode1-c808.json).

## Guest-visible VBlank phases

C365 measures INTC VBlank start, GS CSR.VSINT/FIELD, and INTC VBlank end
with an own ELF. The fixture calls `SetGsCrt`, disables maskable EE
interrupts, and measures intervals with Timer0 at 512 EE cycles per tick.
After a warm-up field, the comparison uses four fields per mode. Both
PCSX2 EE engines measured the same intervals in each mode.

| Mode | Start to VSINT (ticks) | Start to end (ticks) |
|---|---:|---:|
| Interlaced NTSC | 128–129 | 823–824 |
| Non-interlaced NTSC | 146–147 | 841–842 |
| Interlaced PAL | 111 | 904 |
| Non-interlaced PAL | 166 | 958–959 |
| 480p | 128–129 | 823–824 |

Frame transport occurs at start. The scheduler computes VSINT and blank end
from the nominal start deadline and half-scanline offsets. The GS event
toggles FIELD in interlaced modes, sets FIELD in the measured progressive
modes, and signals the IRQ when VSINT is clear. EE and IOP share the blank
end deadline.

`python3 scripts/video_phase_smoke.py` checks the order, relevant bits, and
both intervals within one tick. A fresh process restores the frame-3 state
with VSINT still pending. Build and state files use disposable scratch.
Receipts stay in `--work`. The gate covers steady modes in the headless
runtime. Absolute interlaced FIELD parity, mode changes, direct register
writes, physical-console behavior, and game timing have separate acceptance
criteria.
[Oracle](../../tests/fixtures/video-phase-reference.json) ·
[Evidence](../evidence/video-phase.json).

## UNPACK continuation over DMA

The oracle keeps the same command across prefix and continuation: both VIFs,
four modes, data/ROW/COL/preserve mask selectors and zero through four payload
qwords. Each stream completes before the next scenario. There are 80 streams
and 160 observations of VPS/NUM/CODE, ROW and sixteen VU memory words. All
46,144 bytes, including guards, match AOT and both original-core EE modes.
The product decoder is unchanged.

    python3 scripts/ee_reference_smoke.py --suite vif-stream

These software paths update VU memory/ROW only after the complete payload.
This does not establish physical-console write visibility. Changing one bit
in the own payload produces a detected difference with the same native binary
and instructions, retaining every other observed byte.

A separate diagnostic aborts UNPACK by reset. The reference reuses three prior
qwords in the next transfer; AOT retains the new data. An intervention in the
aborted fragment changes only the corresponding reference word. Pinned source
keeps the partial buffer outside the reset-cleared structure; this explains
the history as an experiment-supported inference. Physical reset behaviour
stays open and both implementations remain intact. Other formats/cycles,
chains/IRQs, concurrency and timing retain separate gates.
[Expectations](../../tests/fixtures/vif-stream-reference.json) ·
[Results, diagnostic and limits](../evidence/vif-stream.json).

## VIF formats and filling

The own generator crosses 21 format/extension combinations, both VIFs, four
modes, masking and five cycles, including CL=0 and WL=0. Prefix and
continuation retain the command. The matrix contains 3,984 streams in 50
batches; sixteen padding inputs in the final batch are excluded from counts.

VPS/NUM/CODE, ROW and 64 VU words are compared without dropping lanes. Both
original-core EE modes agree on all 7,968 observations; they share the VIF
engine and therefore are not two independent VIF oracles. Current AOT differs
in 2,652 observations/31,367 words, concentrated in filling and V3 W.

    python3 scripts/ee_reference_smoke.py --suite vif-formats

This reproduces the first batch, selected by SHA-256(name) order before
capture: 80 streams, all 21 formats and 160 observations. **It is a failing
diagnostic:** exit 1 with 54 differing observations. It is excluded from the
passing regression gate in `scripts/check.sh --native`. The complete result
is retained under `.work/ee-differential/`.

The manual leaves some V2/V3 components indeterminate. The reference applies
V3 alignment rules and may observe data beyond the logical payload during
filling. Unconditional next-element lookahead introduces regressions. Four
private variants separate read bounds, V3 lookahead and filling; none passed
or was adopted. Console behaviour, buffer history, further alignments,
chains/IRQs, concurrency and timing remain open.
[First-batch expectations](../../tests/fixtures/vif-formats-reference.json) ·
[Method, sources and complete matrix](../evidence/vif-formats.json).

### Oracle paths

The cross-check compares `dVifUnpack` (`Vif_Dynarec.cpp`) with the original
C++ functions from the same pinned version, retaining the real MODE. A relink control
preserves every earlier mailbox. Across 570 published cases, C++ and JIT
are byte-identical to each other and retain the original core's NUM
discrepancy; the SSE fallback selected in the private probe has additional
failures and is rejected.

Across the full matrix, C++/JIT differ in 384 observations/2,219 words:
V3 W and ROW_W derived from that indeterminate component. AOT still differs
in 30,951 words where both agree. All values and the original gate's 2,652
failing observations remain preserved.

Parser and partial buffer remain shared. Across DMA-partition variants
with the same UNPACK/payload and a verified following prefix, ROW/VU differ
in 277 JIT alternatives and 326 C++ alternatives. The entire control-command
sequence was not equated; this characterization does not isolate partitioning
as the sole cause or establish physical FIFO behavior. These are distinct paths in the same core, not two hardware
oracles.

A separate control uses the identical entire VIF sequence: 176 bytes,
V4_32, CL2/WL4 and MODE0 on both VIFs. Splitting only the header preserves
all 71 post-transfer values. Splitting after one vector changes two X words per
repetition in JIT/C++, including the first stream in a fresh process.
This is consistent with the shared partial buffer not retaining following
bytes seen by direct input; the cause is inferred from source and controlled
output. Native invariance does not qualify its values as hardware-accurate.
[Qualification and limits](../evidence/vif-reference-engines.json).

### Input selector during filling

A V4-32, CL2/WL4, MODE0 reproduction uses masked UNPACK (`m=1`).
Selector X varies; Y=ROW, Z=COL and W=preserve remain fixed. Each program has 16 streams and 32 observations: complete first
packet and a tail with no new payload. The current native runtime and three
PCSX2 paths retain all 72 words per observation; reference paths share a parser.

| Selector X | ROW_X bit0: native/reference | Following command bit0: native/reference |
|---|---|---|
| 0 — input | 5/1 | 0/2 |
| 1 — ROW | 9/9 | 0/0 |
| 2 — COL | 1/1 | 0/0 |
| 3 — preserve | 1/1 | 0/0 |

Counts are changed words per observation, including register ROW_X. The
second control retains ROW/payload and changes only the following FLUSHE
immediate. The reference changes VU6.X/VU7.X from `0x10000000` to
`0x10000001`; other fields stay equal. This proves dependence on the next
word in this software path, without determining the physical latch.

The manual distinguishes selectors and suspends input reads during fill;
that description does not resolve which data selector 0 presents while
suspended. This retains separate physical acceptance, distinct from the
explicitly indeterminate V2/V3 components. The decoder and earlier strict
diagnostic remain unchanged. [Proof and limits](../evidence/vif-fill-selection.json).

## VIF and VU data pointers

C1115 limits the VIF1 transfer from TOPS to TOP to ten bits when a
microprogram starts. The interpreter and AOT share the `XTOP` and
`XITOP` accessors. VU0 reads eight bits through `XITOP`. The manual
specifies ten bits for the ITOP and ITOPS registers visible to the EE.
The accessors also bound stored values from earlier runtime snapshots.
[EE manual, pp. 130–135](https://manuals.plus/m/55bdc71d3aebc33752a7dad6526b78248b6c258294fcf8a3ebed1f010da22365.pdf#page=130)

    python3 scripts/ee_reference_smoke.py --suite vif-pointer

The fixture exercises `MSCAL`, `MSCALF` and `MSCNT` across the
1,024-address VU1 boundary. It reads the EE registers, records `XTOP`
and `XITOP` from the running microprogram, and checks absolute and relative
UNPACK destinations. All ten pointer mismatches are corrected. The AOT
and four VU dispatch controls agree across all 2,944 bytes, including the
canaries. The earlier 570 observations and 370 state and execution checks pass.
The runner produced by `build-gs` reproduces the same mailbox on GS/Metal
at 2×, with thirteen interpreted VU1 invocations.

The receipt retains both original PCSX2 mailboxes. The reference
narrows VIF0 ITOP and ITOPS in the two overflow sequences. The gate uses
the documented values for those EE-visible fields. TOPS overflow, the fill
latch and hardware queue timing retain separate acceptance.
[C1115](../evidence/vif-buffer-pointers-c1115.json)

After `refresh-runtime`, both games resume the v46 checkpoints on Metal
at 2× and replay 5,460 frames in Hydra and 2,640 in Rhodes. The paired
runs match cycles, GS counters, six captures, RAM, PCM, final snapshots
and cards. Both profiles have zero interpreted VU1 calls. C1035 also
matches cycles, GS, RAM and PCM with different AOT coverage.
[C1116](../evidence/gow-retail-vif-regression-c1116.json)

## VIF software stop

`FBRST.STP` lets the active command finish and holds the following
command. `STAT.VSS` reports the effective stop and `FBRST.STC` lets the
queue resume. The decoder retains the request during a partial transfer.
Existing state distinguishes a pending request from an effective stop
and preserves both through save and restore.
[Emotion Engine manual, pp. 140–145](https://manuals.plus/m/55bdc71d3aebc33752a7dad6526b78248b6c258294fcf8a3ebed1f010da22365.pdf#page=140)

    python3 scripts/ee_reference_smoke.py --suite vif-stop
    python3 scripts/ee_reference_smoke.py --suite vif

The original fixture uses expectations from the manual. It observes
seven sequences per VIF, including `MARK`, two `UNPACK V4_32` vectors
and stop, hold and cancel cases. Ten words differ before the fix. The
candidate matches all 800 bytes. State checks also exercise partial
`STROW`, restore, cancel and reset in the EE and VU1 consumer roles.
Console latency and FIFO occupancy retain separate checks.
[C1124](../evidence/vif-software-stop-c1124.json)

C1125 updates both C1116 retail profiles with `refresh-runtime` and
resumes the same v46 states on GS/Metal at 2×. Hydra (5,460 frames) and
Rhodes (2,640) match the controls for cycles, GS counters, six captures,
RAM, PCM, final snapshots and cards. Discovery files, generated AOT
sources and runtime headers match by hash. The replay runs Metal
headless and captures PCM with SDL dummy.
[C1125](../evidence/gow-retail-vif-stop-c1125.json)

## Reserved VIF commands

Payload sizing and decoding use the same list of `UNPACK` formats.
The five-bit encoding is valid for `V4_5` with or without a component
mask. A reserved command occupies one word. With `ERR.ME1` clear,
the decoder raises `STAT.ER1` and holds later commands until `FBRST.STC`.
With `ERR.ME1` set, the decoder treats the command as a `NOP`.
Snapshots preserve the error and the queue in the existing fields.
[Emotion Engine manual, pp. 89 and 140–146](https://manuals.plus/m/55bdc71d3aebc33752a7dad6526b78248b6c258294fcf8a3ebed1f010da22365.pdf#page=89).

    python3 scripts/ee_reference_smoke.py --suite vif-error
    python3 scripts/ee_reference_smoke.py --suite vif

On both VIFs, the `I=0` fixture observes `ER1`, the following `MARK`
and four VU words. The candidate resolves 184 differing words across
38 observations and matches all 1,600 bytes in the 46 observations.
All 427 state and role checks in `vif` pass with ASan/UBSan. They also
check preservation of the runtime's existing `I=1` and `ERR.MII` handling.

The pinned PCSX2 EE modes produce identical results to each other and
differ by 100 words from the manual-based expectations. In the capture
after the transfer, `ER1` is already clear and `MARK` has executed. The
transfer loop at this revision clears `ER1` on each invocation.
The interaction between the error and the `I` bit retains a separate
console check.
[PCSX2 source](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2/Vif_Transfer.cpp) ·
[C1129](../evidence/vif-command-errors-c1129.json).

C1130 refreshes both C1125 retail profiles through the CLI. The Hydra and
Rhodes replays cover 8,100 frames on headless GS/Metal at 2×. Cycles, GS
counters, six captures, RAM, PCM, final snapshots and cards match the
controls. Both runners use VU1 AOT throughout the replays.
[C1130](../evidence/gow-retail-vif-errors-c1130.json).

### VIF1-only commands

C1215 rejects `OFFSET`, `BASE`, `MSKPATH3`, `FLUSH`, `FLUSHA`, `DIRECT`
and `DIRECTHL` on VIF0. Both payload sizing and opcode dispatch check
the unit. On VIF0, `DIRECT` and `DIRECTHL` reach the `ER1` and `ME1`
handling without waiting for a GIF packet. `FBRST.STC` allows processing
to resume at the `MARK` in the next word.

The `vif-error` fixture now checks 74 observations and 2,496 bytes.
On the same AOT build, `refresh-runtime` reduces differing words from
16 to zero and preserves all seven VIF1 controls. The 570 `vif` cases
and 427 state and role controls under ASan/UBSan pass. Both PCSX2 EE
modes differ from the expectations by 116 words, with six bytes differing
between the two modes. The captures leave VIF1 `MARK` timing for hardware
validation. The manual's summary and detailed tables disagree about
`MSCALF` on VIF0. [EE manual, pp. 87 and 116](https://manuals.plus/m/55bdc71d3aebc33752a7dad6526b78248b6c258294fcf8a3ebed1f010da22365.pdf#page=87) · [C1215](../evidence/vif-unit-commands-c1215.json).

C1216 reuses the C1190 Metal build with only the VIF object replaced.
GoW I and II repeat boot and checkpoint resume at 2× with neutral input.
Across 12,304 frames per variant, cycles, VIF counters, RAM, PCM audio,
final state and one image per pair match. The original cards and ISOs
match their hashes. The test uses Web Recomp SPU2 and SDL dummy output.
Live audio testing and rebuilding the delivery packages remain open.
[C1216](../evidence/gow-retail-vif-unit-c1216.json).

## DMA tags in the VIF queue

With `CHCR.TTE` enabled in source-chain mode, the DMAC gives VIF the tag's
two data words. The previous zero padding could fill slots in an open
UNPACK. The EE/VU queue now carries the word count to the same decoder.
An ordinary DMA qword contributes four words.

    python3 scripts/ee_reference_smoke.py --suite vif-tag

The original fixture covers VIF0 and VIF1, three V4_32 split positions,
END with zero qwords, and TTE and TIE controls. The prior AOT differs in
18 VU memory words across six of the twelve cases. The corrected AOT
matches all 704 bytes captured with the PCSX2 EE recompiler and
interpreter. ASan/UBSan role checks exercise delivery of a two-word tag
and restore from a serialized partial payload. MFIFO, stalls, physical
timing and campaign regression have their own acceptance criteria.
[Evidence](../evidence/vif-dma-tag.json).

C574 extends the test to unmasked V4-16, V4-8 and V4-5 on VIF0 and VIF1.
Each pair delivers the same eight words in the same order. One variant
fits the `UNPACK` in the END payload. The other splits the data between
the CNT payload and TTE words from a zero-qword END. All 2,816 bytes across
24 observations match, including registers and STCYCL skip canaries. A
control changes one TTE bit and changes only the expected Z component.

    python3 scripts/ee_reference_smoke.py --suite vif-tag-packed

The first vector for each format uses published console values. The remaining
values are literal expectations fixed before the test. The C574 recapture
control stopped at `shm_open` before running the fixture.
[C574](../evidence/vif-tag-packed-c574.json).

C575 sets the IRQ on the CNT tag for those formats. With `CHCR.TIE`
enabled, the initial stop leaves the VIF waiting for one or two vectors
and `TADR` points to the END tag. The test acknowledges the IRQ and
restarts through `STR`. With `TIE` disabled, the command completes on
the first start. All twelve pairs match on final reads on VIF0 and VIF1.
[C575](../evidence/vif-tag-irq-resume-c575.json).

In C576, VIF0 receives unsigned V4-16 and VIF1 receives four V4-5 vectors.
The program waits for three VBlank starts before acknowledging the IRQs.
The frame 1 snapshot contains both partial queues, both IRQs and the END
tag pointers. The 20 sampled words of each VU's RAM still hold the initial
value. After loading the snapshot in a fresh process, the complete frame 4
state, guest reads and cycles at the end of frame 5 match the continuous
run. Changing one byte in the saved queue changes only the expected VIF0
X component. [C576](../evidence/vif-tag-state-resume-c576.json).

C577 runs the pinned PCSX2 setup and buffering functions with the same
data on VIF0 and VIF1. In all 12 pairs, the first fragment preserves the
`NUM` observed in C575 and the decoder remains idle. Dispatch after the
second fragment delivers the same two words as the contiguous case.
[C577](../evidence/vif-tag-pcsx2-component-c577.json).

C583 runs C574 and C575 on the full PCSX2 core in both EE modes.
Both match all 2,816 bytes of the first mailbox and 3,200 of the second.
[C583](../evidence/vif-tag-full-pcsx2-c583.json).

C584 extends C576 from 3 to 120 VBlanks to capture VU RAM with both
transfers paused. Both PCSX2 modes preserve all 20 sampled words per VU.
In the program with 3 VBlanks, all 14 observations before acknowledging
the IRQ match. The reads immediately after `STR` still show an active
channel and the initial VU RAM values on both PCSX2 modes, while AOT
already shows completion. This accounts for 28 words and 90 differing
bytes. All 20 final words of each VU match in the PCSX2 snapshot.
Fill cycles and physical latency retain their own checks.
[C584](../evidence/vif-tag-paused-pcsx2-c584.json).

C585 polls `CHCR.STR` until the channel stops, then reads the same
fields. AOT and the PCSX2 recompiler see `STR=0` on the first poll
of VIF0 and VIF1. The interpreter sees `STR=1` once on each channel.
All 312 bytes outside the two counters match across the three runners.
The additional instructions change when the registers are read.
[C585](../evidence/vif-tag-str-poll-c585.json).

C587 reproduces an early read from the VIF1 MFIFO ring. AOT consumes
the canary before `fromSPR` completes the write. C588 limits delivery
to produced qwords, signals an empty ring and preserves the cursor
while waiting. C589 checks ten CNT, END and empty-ring phases against
both PCSX2 modes. The frame 1 snapshot contains one pending qword.
Fresh-process restoration reproduces the complete frame 4 state,
the mailbox and the frame 5 stop.
[C587–C589](../evidence/vif1-mfifo-producer.json).

When the MFIFO becomes empty, the MEIS bit in `D_STAT` latches the event
until acknowledgment. C616 includes MEIS and the MEIM mask in EE DMAC
dispatch. The synthetic fixture records two cause 14 deliveries, including
an event already pending when the mask is enabled. It also checks write
acknowledgment and rearming. Neither PCSX2 mode calls the handler in this
fixture. Reference BIOS delivery and hardware timing remain under
investigation. The 864-byte polling matrix still passes.
[C616](../evidence/vif1-mfifo-irq-c616.json).

    python3 scripts/ee_reference_smoke.py --suite vif-mfifo-irq

C1139 covers the indirect REF, REFS and REFE tags with payload outside
the ring. When the tag is last in the `fromSPR` batch, `TADR` catches
`D8_MADR`. The runtime keeps DMA active with two pending quadwords,
preserves VU1 RAM and resumes after the producer adds the following
tags. The manual specifies clear MEIS for this type of wait.
[Emotion Engine manual, section 5.5](https://studylib.net/doc/25813272/emotion-engine-user-s-manual)

The previous AOT and both PCSX2 EE modes produce identical bytes to each
other and read the payload early. The fix checks all nine observations.
The three transfers submitted in a single batch still match the control.
A fresh process resumes with identical 784-byte observations, cycles and
complete final state. Physical console observation, REFS stalls with
`STD` enabled and interrupt delivery in this case remain open.
[C1139](../evidence/vif1-mfifo-reference-tags-c1139.json).

    python3 scripts/ee_reference_smoke.py --suite vif-mfifo-indirect

## VIF interrupts and MARK

C59 keeps the shared decoder and separates interrupt detection from stalling.
With ERR.MII=0, `MARK(I)` signals INT and continues; NOP/STMASK with I block
the following command. A blocked command exposes decoding VPS. `MARK` also sets MRK; an EE
write to the MARK register clears only that detection flag. ABI, clocks and
state layout stay unchanged.

    python3 scripts/ee_reference_smoke.py --suite vif-irq

Expectations copy twelve complete MASK/STAT values from six pinned
ps2autotests console observations. The own transport cancels the previous
DMA and waits for a finite interval; it does not assert DMA completion or
physical timing. C59 resolves the eight differing baseline words without
dropping any STAT bit. Header, reset-before VPS and guards are own contracts,
separate from published observations.

The reference core retains FQC and post-reset MRK differences. Both EE modes
share its VIF engine and produce the same capture; agreement does not replace
console data. Raw values and discrepancies are retained. A shorter settling
interval and a one-bit input change after MARK check stability and transport
sensitivity.

GoW I/II complete replays through frame 3,001 at 2× with GS/Metal and
original SPU2, with a snapshot at frame 3,000: ten sampled images and the complete WAV match per game. Whole states
differ in 13/15 bytes: one corrected MRK byte and 12/14 Thread-padding
bytes identified by the actual compiler layout. All remaining bytes match;
unequal files and hashes are retained. This does not establish independent
timing or campaign acceptance.

The VIF gate adds ERR.MII, MRK, STC, INTC, pending-state and EE/VU-role
controls: 360 checks with ASan/UBSan, without actual concurrency. Packet
boundaries, MARK passing a prior stall, FIFO/backpressure and complete timing
remain open. [Frozen observations](../../tests/fixtures/vif-irq-reference.json) ·
[Proofs and limits](../evidence/vif-interrupts.json).

## DMA branch condition

C60 derives CPCOND0 from existing DMA state: D_PCR bits 0–9 select the
D_STAT completion flags that must all be set. An empty selection is true;
channel priority and interrupt masks are unrelated. The EE branch generator
already calls this shared helper for BC0F/T/FL/TL, so it needs no change.
The old helper returned a constant. FCR control behavior in the same source,
DMA scheduling, clocks, ABI and state layout remain unchanged.

    python3 scripts/ee_reference_smoke.py --suite cpcond

The own 228-instruction ELF performs a finite 16 KiB channel-9 transfer.
Six condition bits use pinned ps2autotests observations; controlled initial
state, PCR/CIS reads, completion timeout and guards are own contracts.
Eight further cases exercise taken/untaken ordinary and likely branches,
including delay-slot execution and annulment. The baseline differs in two published condition words and four own branch
words; the corrected AOT and both original EE modes match all 352 bytes.
This is not a physical-console run of our ELF or a DMA timing comparison.

The native gate additionally covers all 1,024 channel selections against
24 completion patterns, with priority/IRQ masks varied. Existing HW/DMAC
serializers roundtrip byte exactly in versions 7/12/13, including W1C and
owner acknowledge. The 196,914 checks instrument the helper and harness with
ASan/UBSan; the linked runtime archive is not fully instrumented.

GoW I/II regressions compare C59/C60 in 2× GS/Metal with original SPU2,
stopping at frame 3,001 and snapshotting frame 3,000. Ten sampled images and
the complete nonzero PCM/WAV match per game. Raw states differ by eleven
bytes per title, confined to existing native Thread padding; every other
byte matches. Unequal files/hashes are retained without normalization.
This checks finite integration, with no independent PS2 timing, listening,
window or focused-FPS acceptance. C60 consumer packaging has a separate [qualification](../evidence/macos-c60-update.json).

[Sources and frozen data](../../tests/fixtures/cpcond-reference.json) ·
[Evidence and limits](../evidence/dma-condition.json).
