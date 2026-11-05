# Progress and next steps

[Português: full chronological log](../progress.md) · [Documentation](README.md)

Updated November 5, 2026. This English page summarizes the current milestones;
the linked Portuguese page retains the full dated investigation history.

| Milestone | Observed status |
|---|---|
| M0 — audit | 22 initial sources, then six additional sources; decisions and revisions recorded |
| M1 — native toolchain | eerecomp, vurecomp, runtime, SDL2 and runner built for ARM64; synthetic fixture ran with Metal |
| M2 — Rust adapter | CLI, pinned SDK, manifests, inspect/build/run/verify/compile-vu/refresh-runtime/doctor, receipts, locks and save paths |
| M3 — first functional game | GoW II SCUS_974.81 reached menus, introduction and short first-arena combat; user confirmed responses and 60 FPS after VU expansion |
| M4 — GoW I investigation | SCUS_973.99 identified; KIexster/Waffle audited; separate adapter pending |
| M5–M7 | Not complete |

## Implemented and checked

- Private staging with exact hashes; clean upstream checkouts and pinned inputs.
- Bash 3.2 portability, CMake shader quoting and syscall Exit unwind regressions.
- Fresh signed development copies of local tools/runners after Taskgated failures.
- Incremental VU compilation: 590 AOT entries; at least 152,100 sampled calls
  matched the upstream interpreter in the checked scene.
- General AA1, independent synthetic geometry, constant interpolation/fog fixes,
  SPU2 wide multiplication and bounded SDL callback transport.
- GS queue address-based wakeups, keyboard right stick/L3/R3 and SIO2 tests.
- Independent GS/Metal consumer on macOS, coalesced atomic resize/progress,
  ordered stats, scoped Objective-C pools and transient surface recovery.
- Complete-file card commit with retry, validated raw input and forced shutdown
  commit/error reporting. Six reproduced base regressions, eight real-SIO2
  cases; [details and limits](memory-cards.md).

Normal checks passed: formatting, ten Rust tests, Clippy and thirteen Python tests.
Native synthetic integration with Metal also passed, including preservation
of generated sources/objects and a save marker, tamper refusal and VU updates.

Latest runner:
`1c7d632f388c29f4d5305f741e8f34295cf67f328009d2a6b6b99892b32223a1`.
Runtime refresh retained size/mtime for 157 game C++ sources and 157 objects,
with a previous-runner backup. There was no real persistent card to compare.
A full content-hash inventory blocked reading one source and was interrupted;
the synthetic integration separately verifies source contents. The host I/O
cause has not been established.

The C13 update uses smooth bilinear presentation at native internal scale,
matching the reference default on the observed 2× HiDPI display. Seven
real-GPU cases pass against fixed-function linear sampling; same-scene PCSX2
SW replay and actual HiDPI readback are documented in
[font presentation](font-presentation.md). The internal tutorial hash stays
unchanged. The user confirmed clean audio in the earlier two short combat
clips and okay sound in the free session. Full synthetic Metal integration
passed after C13; the free session still uses its separate previous-runner copy.

Previous runner `08a9bc7b…` combat: 900 frames, 720,000 stereo PCM frames
consumed, no shortage. Cinematic: frames 6,000→7,800, 1,440,032 stereo frames
consumed, no shortage.
Both had a 59.9/s median GS counter. Short runs do not certify full audio,
unique image FPS, timing or campaign. Tutorial frame 9,902 stayed identical
at 512×448. A private resize/SDL_QUIT probe exited normally and drained audio.

Two clean, reverse-order minimize/restore comparisons recorded two shortages
per UI-path control and zero per worker run. Diagnostic warnings remain in
other process threads; they were absent from the host's three instrumented
threads. Diagnostic runs are excluded from performance results.

The SDK cleanup removed 39 duplicate test binaries/objects, about 799.4 MiB,
after a dry run. The warm game build, tools, Cargo cache, previous runner,
evidence and saves were retained.

## Next steps

1. Validate controls interactively and the real save → close → reopen → load cycle.
2. Extend combat/movie coverage and listening; check long-term audio sync.
3. Compare text, effects and equivalent gameplay states against an independent reference.
4. Implement GoW I through its separate ABI/runtime adapter.
5. Optimize the existing GS/backend and validate higher internal resolutions,
   including the 4K target, with cadence and audio measurements.

The quality bar is to match or exceed reference projects by demonstrated
capability, through general fixes, comparable measurements and reproduced
regressions. Boot success or an FPS title alone does not establish superiority.

## Repository organization

The initial history is grouped by dependency base, integration, regressions,
documentation and CI, without fabricated past dates. PT/EN indexes, nine CLI
snapshots using the SDK helper, seven publication-hygiene regressions and
issue/PR templates were added. Sixteen evidence files had local paths replaced
by placeholders; raw originals remain ignored. Upstream MIT notice is retained.
Hosted checks validate Rust/CLI, source-only hygiene, fixture hashes and secret
scanning; they do not certify Linux game execution or a packaged release.
The generic SDK Win32/GUI/release template audit is not this native CLI's
platform validation; no waivers were added. Its Reloaded-name DRM match is a
text false positive, not identification of a modified executable.
