# Memory-card persistence

[Português (Brasil)](../memory-cards.md) · **English**

Cards belong to the user and live outside builds under
`.work/ps2recomp/saves/`, indexed by title/ELF SHA-256. Builds, refreshes and
incremental VU updates preserve these files.

## Commit contract

C12 preserves SIO2 commands and game-produced data. The host exclusively
creates a sibling temporary file and renames only after complete writing,
flush, synchronization and close. POSIX retains `fsync`/`rename`. Windows uses
UTF-16 paths, `_commit` and `std::filesystem::rename`; the MSVC STL replaces
an existing file without deleting it first. The temporary stays in the same
directory. This does not qualify power-loss durability. Failure preserves
the prior file and retains pending dirty state for retry. Success callbacks follow commit.
Normal shutdown flushes pending data; failure returns nonzero with
`memory card write failed`.

Accepted format: raw, 16,384 pages × 528 bytes = **8,650,752 bytes**. Other
sizes/incomplete reads are refused as writable cards. A new path represents
an unformatted card; the game formats/saves it. No automatic format conversion.

Implementation: `ps2-web-recomp-card-io.toml`,
`ps2-web-recomp-system.toml` and the runtime filesystem boundary.
Complete-file replacement follows the reused SDK persistence contract.

## CDVD calendar

The game obtains its calendar from the runtime and writes its own metadata.
C21 shifts the full UTC timestamp to GMT+9 before BCD encoding, in both
`cdvdman` and `CDVDFSV` RPC. Midnight therefore carries the day, month and
year, including leap years. Returned format/status are preserved; the fix
does not rewrite existing files.

The internal time basis follows the [PCSX2 CDVD reference](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/CDVD/CDVD.cpp).
Timezone/OSD settings and game-displayed times form a separate layer.
[cdvd_clock.cpp](../../tests/cdvd_clock.cpp) executes both actual callbacks
with a frozen test clock: BCD, status, write boundaries and calendar carries.
[Results and limits](../evidence/cdvd-clock.json).

Local display uses console OSD parameters. The native default advertises
legacy OSD (version 0), interpreted as GMT+9; the reference profile uses
version 1 and zero offset. An isolated GoW I control changes only the OSD
version and reproduces the nine-hour difference with the same untouched card.
Both values were queried through an
[own fixture](../../tests/osd_config_fixture.py); observed conversion follows
[PS2SDK semantics](https://github.com/ps2dev/ps2sdk/blob/master/ee/kernel/src/osd_config.c).
The diagnostic control was not promoted: production keeps its default,
and a regional profile/complete modern OSD API needs its own implementation.
[Settings, captures and limits](../evidence/osd-calendar.json).

## Validation and limits

`tests/memory_card.cpp` exercises actual SIO2/filesystem behavior: debounce,
reopen, retry, partial writes, hard links, shutdown and truncated-file refusal.
The same fixture checks first creation and every byte outside the payload.
The explicit `ps2_reloaded_card_checks` target reuses the selected runtime/AOT;
it is excluded from normal builds. Windows also covers replacement refusal
with a handle lacking `FILE_SHARE_DELETE`, complete old-data preservation,
temporary cleanup and retry after releasing the handle. The POSIX partial-write
limit remains separate. CI requires native execution before qualifying Windows
storage. Fixtures/directories are synthetic; normal user cards never enter tests.

GoW II has real save/close/menu-load cycles at Bathhouse/Palace. Overwrite,
two slots and interoperability used isolated copies. The GS/Metal candidate
wrote Return from Hades to empty slot 4 and loaded it and the prior three
slots through the menu in fresh native processes. The original PCSX2 2.8.2
core loaded slot 4 and returned to the same altar. [Return from Hades](../evidence/gow2-return-from-hades.json).

GoW I covers slot 1 formatting/save/overwrite at Shipwrecked
Vessel. PCSX2 2.8.2 loaded that save and wrote an empty logical slot 2; new
native processes loaded both through original menus without snapshots.
Experimental GS/Metal adds native slot 3 creation and reference-written
slot 2 overwrite. The original PCSX2 core loads all three slots through menus.
It also overwrites slot 3; fresh native and reference boots load that write
and reach gameplay with the same saved game time. Every persistence load uses
original menus without input snapshots. Normal cards and the interchange
baseline stay intact.
[Native writes](../evidence/gow1-save-slots.json) ·
[Independent readback and roundtrip](../evidence/gow1-save-slot-interop.json).

A continuous native replay from slot 3 writes The Hydra Attacks to
empty slot 4. All four slots load in fresh native processes. The original
PCSX2 core also writes slot 4 on a separate card copy in a continuous
replay from the game menu. Both runtimes load each slot 4 save from the
game menu in fresh boots and return to the altar.
[Native write](../evidence/gow1-the-hydra-attacks.json) · [PCSX2 write](../evidence/gow1-pcsx2-continuous-hydra.json).

Original PCSX2 input replay uses a fixed initial RTC of March 4, 2020 when
manual RTC is disabled. This condition explains the roundtrip write's date.
Both runtimes read the same saved game time and retain the nine-hour OSD
display difference; neither clocks nor card bytes are normalized.

Raw comparisons must record hash timing and tool-specific changes while
preserving the complete file. Do not normalize bytes to force equality.
Power loss, forced termination during saving, other formats and Windows
remain outside current validation.

[Storage evidence](../evidence/memory-card-validation.json) ·
[GoW I saves](../evidence/gow1-save-cycle.json) ·
[GoW I interoperability](../evidence/gow1-save-interop.json) ·
[GoW II saves](../evidence/gow2-save-cycle.json) · [Compatibility](compatibility.md).
