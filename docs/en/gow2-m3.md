# God of War II validation — M3

[Português (Brasil)](../gow2-m3.md) · [Documentation](README.md)

Status on **2026-11-10**. The functional round is consolidated; the acceptance
criteria below remain open. Validation uses the local
SCUS_974.81 edition, the existing ARM64 runner and Metal on Apple M4 at 1×.

## Actual progression and persistence

The first Colossus encounter was completed through normal input: stun,
ballista shot, launch and eye sequence. Kratos reached Rhodes Bathhouse,
swam through the passage, broke its barrier with a dash, climbed the ladder
and activated the first save point. Navigation used private development
snapshots; this validation changed no game instruction, attribute or logic.

After loading that save, traversal covered the grapple, platforms, gate,
following combat, another ladder and the Colossus foot strength sequence.
The next wall climb and second fight completed. A second real save cycle
passed at **Rhodes Palace**, as recorded below.
Scripted navigation difficulty alone does not establish a collision/physics bug.

A control run started in a fresh process and repeated the route from Load
to the wall climb for 21,811 frames, without loading snapshots. Its captured
frame 21,600 matched the snapshot-assisted route exactly, and termination
reported the same 107,208,469,263 internal cycles. This checks that route's
consistency, not independent hardware timing or a complete campaign.

The original game formatted a fresh card, created its save and displayed
**Save Complete**. The host reported two complete 8,650,752-byte commits.
After shutdown, a new process started from ELF/ISO without `--load-state`,
opened **Load**, listed **Rhodes Bathhouse** and resumed gameplay there.
The card hash remained unchanged after loading. Both processes stopped
at the requested `frame limit reached` boundary.

The cycle also passed at the launcher's normal persistent path. Its directory
was empty; the original game created the first card there without replacing
an existing save. A fresh boot loaded the point through the menu. A Rust CLI
run verified the inputs/runner, used that same card and stopped at the
300-frame limit; this CLI run did not select the saved game.

This establishes the first real save → close → reopen → load cycle,
in addition to the eight synthetic storage cases. On an isolated card copy,
the game also confirmed overwriting slot 1, displayed Save Complete and a
fresh process loaded the updated save (0:09:59 → 0:10:07). The copy's hash
changed on save and remained unchanged on load; the normal persistent card
was untouched. The next save point was subsequently validated below.
More than two slots, forced termination during
saving and the campaign are
outside this result. Cards, images, BIOS, ISO and snapshots remain in ignored
`.work/` only. Sanitized evidence:
[gow2-save-cycle.json](../evidence/gow2-save-cycle.json).

## Listening and reference interoperability

In a fresh session using the same C17 runner without frame capture, the user
confirmed clean sound in cinematics and the screen. The window closed normally:
`window closed`, frame 11,772, 57,865,839,089 cycles, exit 0. All 9,414,912
PCM frames were consumed, with zero underruns, concealment, refills or write
stalls; final queue zero. Listening covers those segments, not the entire
campaign or prolonged synchronization.

After the Mac was unlocked, the existing PCSX2 v2.8.2 recognized the native
card copy, listed **Rhodes Bathhouse / Normal / 0:09:59** and resumed gameplay.
The game then wrote a second empty slot on that copy and displayed Save Complete.
Fresh native processes without snapshots loaded slot 2 (0:14:13) and reloaded
slot 1 (0:09:59). Loading preserved the test card hash; the normal persistent
card was not replaced. This validates both directions and two logical slots
at this save point, not the full filesystem or other save points.

Images came from the reference renderer, Software 512×448 at 1×. No other PCSX2
was installed. BIOS/settings/cards/states remained private test copies. The same
first slot's calendar display differed by nine hours between environments;
BIOS/HLE regional settings were not aligned and the cause remains under review.
This is not counted as save corruption or timing equivalence.

## Progression to the second encounter

Starting from the control snapshot at frame 21,810, normal directional/jump
input completed the climb and triggered the second Colossus introduction.
The hook, magic tutorial, Poseidon's Rage and boss attacks also ran. Traversal
attempts include a fall and You Are Dead; this is navigation, not evidence
of a physics/hook defect. This extension used private snapshots and internal
Metal 1× captures, without listening or benchmarking. C17 and game logic
remain unchanged.

An initial retry found no WebGPU adapter, fell back to software and hit its
50-second timeout; it was excluded as validation. With native Metal access,
the same commands completed and stopped at the frame limit. A later process
started at Load and repeated the full extension to the second fight without
restoring snapshots: 25,711 frames, 126,377,764,712 cycles, frame-limit stop,
exit 0. Frame 25,200 matched the assisted route byte for byte, with identical
terminal cycles. This checks same-runtime consistency, not independent timing
or fight completion. The short PCSX2 replay below does not compare this fight.

## Second fight completed and Palace save

The second fight ended through normal attacks, magic, hook crossings in both
directions, both takedown sequences and the alternating L1/R1 escape. The game
played the following movie and loaded the Rhodes Palace entrance. The next
climb required aligning the jump with the opening between railings; earlier
commands did not reach the platform. No physics correction or game patch was
used to overcome navigation. C17 retains the same executable hash.

A fresh process repeated Load, traversal and the entire second fight without
restoring snapshots: **42,681 frames**, **209,788,868,562 cycles**, Metal 1×,
exit 0, `frame limit reached`. The assisted route ended at the same cycles.
Two-frame continuations from each route's final state yielded identical
captures at frames 42,681 and 42,682. This checks consistency within the same
runtime, not independent timing. The 397.49 seconds with capture are not a
performance benchmark.

The game opened the upper Palace door, reached the altar and wrote empty
slot 2 of a private card copy, displaying **Save Complete**. A fresh boot
without a quick state listed **Rhodes Palace / Spartan (Normal) / 0:23:25**
and resumed gameplay at the altar. Another fresh boot loaded the original
Bathhouse slot 1. Both loads left the 8,650,752-byte card unchanged; the
launcher's normal persistent card remained untouched. This
extends persistence to two save points, not later points or the campaign.

Input diagnostics confirmed full `FF` L2 pressure in 80 actual SIO2 reports
plus 41 neutral reports in each of two runs. Explicitly centering the right
stick left the final capture identical. Earlier attempts had mistimed commands:
Circle outside the spell started a grab animation. No mapping or game change
was needed.

A longer 27,451-frame replay was prepared for installed PCSX2 v2.8.2. The
locked Mac prevented opening it; playback **never started**. Its supervisor
received a requested stop after 154.70 seconds, exit 0, without gameplay
validation. Independent comparison and the replacement physical controller
remain pending.

## Palace to Eastern Ramparts — November 10

Normal controls completed both pressure gates, the lift, the Colossus eye,
Zeus cinematic, the upper walkway climb and the broken window up to the beam
entrance. The climb required jumping toward the overlapping ledge on the
right; no physics or game-code change was used. Beam attempts included falls
and lower-room combat. The third save point has not been reached.

A fresh boot repeated Load → Rhodes Palace → beam entrance without snapshots:
**35,421 frames**, **174,104,558,266 cycles**, Metal 1×, exit 0, frame-limit
stop. Final cycles and frame 35,400 matched the assisted route exactly.
The private card remained unchanged. This is same-runtime consistency;
captured runs with dummy audio are not benchmarks or listening validation.

After unlocking, the installed PCSX2 v2.8.2 accepted and processed all 27,451
declared replay frames. Its log recorded the automatic final pause and switch
to recording mode. Captures during playback showed gameplay; no final-frame
capture was taken. The supervisor ended the session at its 900.49-second
deadline, exit 0. The file gained one trailing 36-byte record while retaining
its header and entire original prefix. Initial states were not numerically
aligned; numerical timing and final-destination equivalence did not pass
this comparison.

The user still has no replacement controller. On November 10 they requested
consolidation of M3 and advancement to GoW I. Outstanding acceptance gates
remain recorded; a complete campaign or full M3 acceptance is not claimed.

## Remaining criteria

- Complete physical controller validation: the user does not have a
  replacement yet. SDL/SIO2 and scripted input checks do not replace it.
- Audio: short segments have listener confirmation; the ten-minute Bathhouse
  run consumed all 28,800,800 PCM frames without shortages and drained its
  queue at shutdown, without frame capture. It does not cover sustained combat,
  the full movie or campaign-wide synchronization.
  Visibility of the ten-minute run was not verified; the later cinematic/screen
  listening was confirmed by the user. SPU2 reverb is also absent from the
  pinned base and requires its own investigation.
- Graphics: coverage includes both encounters, water, traversal and the Palace;
  all-scene equivalence and moving-scene deinterlacing remain unverified.
- Timing/behavior: no intentional clock changes is not differential proof
  of physics, collision, AI or animation equivalence.
- The full campaign and subsequent progression remain unverified. Another
  project's campaign report is not local validation.

Next: extend progression from this save, repeat persistence at later points
and compare relevant behavior with the installed reference.
[Master checklist](master-plan.md).

The initial reference attempt reached its 600-second deadline while the
Mac was locked and remains excluded. After another manual unlock, the existing
PCSX2 accepted the format-1 `.p2m2` replay with 361 declared frames. The same
directional/jump/R1 sequence reached the opposite Bathhouse platform in both
runtimes. Playback paused automatically at the end. The final capture came
from a resumed VSYNC after playback; it is not an exact-frame image comparison.
Initial states and clocks were not numerically aligned. This validates the
short traversal qualitatively, not timing, full physics or visual fidelity.
The reference shut down normally through its UI, exit 0, after a 448.08-second
session. [Protocol and scope](differential-testing.md). Game logic and the
runner remain unchanged.
