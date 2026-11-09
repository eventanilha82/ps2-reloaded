# God of War II validation — M3

[Português (Brasil)](../gow2-m3.md) · [Documentation](README.md)

Status on **2026-11-09**. M3 remains open. Validation uses the local
SCUS_974.81 edition, the existing ARM64 runner and Metal on Apple M4 at 1×.

## Actual progression and persistence

The first Colossus encounter was completed through normal input: stun,
ballista shot, launch and eye sequence. Kratos reached Rhodes Bathhouse,
swam through the passage, broke its barrier with a dash, climbed the ladder
and activated the first save point. Navigation used private development
snapshots; this validation changed no game instruction, attribute or logic.

After loading that save, traversal covered the grapple, platforms, gate,
following combat, another ladder and the Colossus foot strength sequence.
The next wall climb was started; reaching the second fight remains pending.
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
was untouched. Other save points, multiple slots, forced termination during
saving and the campaign are
outside this result. Cards, images, BIOS, ISO and snapshots remain in ignored
`.work/` only. Sanitized evidence:
[gow2-save-cycle.json](../evidence/gow2-save-cycle.json).

## Remaining criteria

- Complete physical controller validation: the user does not have a
  replacement yet. SDL/SIO2 and scripted input checks do not replace it.
- Audio: short segments have listener confirmation; the ten-minute Bathhouse
  run consumed all 28,800,800 PCM frames without shortages and drained its
  queue at shutdown, without frame capture. It does not cover sustained combat,
  the full movie or campaign-wide synchronization.
  Window visibility was not verified: the Mac was found locked during the
  subsequent reference UI attempt. SPU2 reverb is also absent from the pinned
  base and requires its own investigation.
- Graphics: coverage now includes the first boss, water and traversal;
  all-scene equivalence and moving-scene deinterlacing remain unverified.
- Timing/behavior: no intentional clock changes is not differential proof
  of physics, collision, AI or animation equivalence.
- The full campaign and subsequent progression remain unverified. Another
  project's campaign report is not local validation.

Next: extend progression from this save, repeat persistence at later points
and compare relevant behavior with the installed reference.
[Master checklist](master-plan.md).

Card comparison in the existing PCSX2 v2.8.2 was prepared with private copies
of BIOS, settings and the card. Its UI was inaccessible while the Mac was
locked; the supervisor ended the process at 600 seconds. This does not
validate interoperability, graphics or timing. No other PCSX2 version was
installed and the original files were not modified.
