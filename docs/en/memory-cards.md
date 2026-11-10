# Memory-card persistence

[Português (Brasil)](../memory-cards.md) · [Documentation](README.md)

The launcher keeps cards outside builds, indexed by game and ELF SHA-256.
Runtime/VU rebuilds do not recreate them. Storage checks below use original
synthetic data and private directories; game save-point validation is separate.

## Reproduced base failures

The runtime cleared dirty state before writing and truncated the destination
in place. Pending writes were not forced at shutdown. Real SIO2/filesystem
tests demonstrated lost retry, truncation of the previous card to 4,096 bytes
after a partial write, modification through a hard link, lost writes inside
the debounce interval, successful shutdown despite persistence failure and
acceptance of truncated files as writable cards.

## General fix C12

Card commands and game-produced data are preserved. Only host loading/commit
changes, following the pinned
[SDK fsx swap contract](https://github.com/akitaonrails/rea-launcher-sdk/blob/ff00ab96b04789c6b92a2a54c75ad58315da1f2c/crates/rea-launcher/src/fsx.rs).
A narrow C++ helper exclusively creates a new file beside the destination,
checks write/flush/POSIX sync/close, then renames it over the old card.
Failure preserves the destination and pending data for retry. Success is
reported only after commit. Normal shutdown forces pending data; failure
returns nonzero with terminal reason `memory card write failed`.

The supported raw format contains 16,384 pages × 528 bytes: **8,650,752 bytes**.
An existing wrong-size or incompletely read file is not exposed as writable.
No format conversion occurs. A missing path remains a new unformatted card;
the original game handles formatting and saving.

Exact-preimage specifications are `ps2-web-recomp-card-io.toml` and
`ps2-web-recomp-card-shutdown.toml`. Upstream stays unchanged; private staging
is shared by build, runtime refresh and incremental VU compilation.

## Evidence and limitations

Eight cases cover real SIO2 write/read/debounce, fresh-process reopening,
directory recovery, partial write, hard links, shutdown, failed shutdown and
truncated input. Six regression cases fail on the base and pass with the fix;
ordinary persistence/reopening pass on both. The disposable test process
alone changes its file-size limit/SIGXFSZ handling. No user card is involved.
Results: [memory-card-validation.json](../evidence/memory-card-validation.json).

Synthetic Metal integration, runtime refresh and incremental VU passed.
Updated local runner:
`0043705b1faacbfa422b9f45fe78e545cb7b3256d93d8a7ea7a9a1f12a785ba4`.
157 source/object pairs retained size/mtime; persistent saves were empty and
unchanged during this refresh.

This validates storage on macOS ARM64, not Windows, other formats, power loss,
forced exit mid-save or complete game-filesystem semantics.

On November 9, the original GoW II formatted and saved its first save point
with runner C17. A new process, without a runtime snapshot, opened Load and
resumed Rhodes Bathhouse; the card hash remained unchanged. This first real
cycle passed. Overwriting slot 1 and fresh-menu loading also passed on an
isolated copy; the normal card was untouched. The native copy also loaded in
the existing PCSX2 v2.8.2. The game wrote slot 2 there; fresh native processes
loaded it and reloaded slot 1. Two logical slots at the same save point passed
in both directions without replacing the normal card. Other save points,
additional slots and full filesystem semantics remain unverified.
[Method and evidence](gow2-m3.md).

Record when each hash was measured when comparing reference files. PCSX2
v2.8.2 stores its 64-bit checksum at `0x210` when closing a PS2 card; see the
[installed version's source](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/SIO/Memcard/MemoryCardFile.cpp#L353).
After shutdowns, only these eight bytes differed from the test copy captured
during the session; every other byte matched. The raw hash changed and must
be recorded without masking or rewriting the file to manufacture equality.
The normal persistent card remains separate.

The complete post-shutdown file, without normalization, also loaded slot 2
through the menu in a fresh native process. Gameplay resumed and its final
capture matched the earlier-copy load byte for byte. Native loading preserved
the raw hash. This covers that slot/point and revision, not arbitrary formats
or the full campaign.

The second save point, Rhodes Palace, also passed on November 9: the game
wrote empty slot 2 of a private copy and showed Save Complete. A fresh boot
loaded Palace / Normal / 0:23:25; another resumed original Bathhouse slot 1,
0:09:59. Both loads retained the copy's hash and the normal card stayed
intact. PCSX2 interoperability above still covers only the Bathhouse; the
reference did not load the new Palace save in this run.
[Results and limits](gow2-m3.md).
