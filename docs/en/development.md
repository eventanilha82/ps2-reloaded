# Development and organization

[Português (Brasil)](../development.md) · **English**

The project keeps a small Rust CLI over the pinned SDK and PS2 Web Recomp
runtime. GoW I and II share the integration; recompiled code, receipts and
saves remain separate per game. Consult the [master plan](master-plan.md)
and [compatibility matrix](compatibility.md) before extending support claims.

## Code map

| Path | Responsibility |
|---|---|
| `crates/launcher/` | Commands, result presentation and CLI contracts |
| `crates/game-manifest/` | Game manifests and configuration validation |
| `crates/runtime-bridge/` | Staging, audited patches, builds, supervised execution and integrity |
| `crates/runtime-bridge/src/ee_fpu.rs`, `native/ee_fpu/` | Offline staging of pinned PS2Float, scalar EE/ACC arithmetic and DIV/SQRT/RSQRT; reused original GPL mathematics |
| `crates/runtime-bridge/src/native_inputs.rs` | Header inventory and successful-build AOT/runtime binding |
| `crates/runtime-bridge/src/native_tools.rs` | Recompiler cache and regeneration by EE/VU revision |
| `crates/runtime-bridge/src/native_tools_status.rs` | Read-only inspection of the same caches; distinguishes bootstrap, absent tools, current receipt and older revision |
| `crates/runtime-bridge/src/native_tools_windows.rs` | Native Windows build of the same EE/VU generators, owned cache and PE/SDK verification |
| `crates/runtime-bridge/src/gs_windows.rs` | Installed toolchain profile, supervised CMake, CRT options and original Windows GS dependencies |
| `crates/runtime-bridge/src/sdl_windows.rs`, `native/sdl/windows/` | Original static SDL2 on Windows, private prefix and event/virtual joystick/dummy audio contracts |
| `crates/runtime-bridge/src/windows_host.rs` | Connects the original pipeline to the Windows toolchain/GS/SDL; installed Git Bash, verified paths and dependencies |
| `crates/runtime-bridge/src/gs_wgpu.rs` | Audited preparation of four GS shaders and an embeddable C++ header; [usage](../../native/gs_wgpu/README.en.md) |
| `crates/runtime-bridge/src/gs_source.rs`, `gs_component.rs` | Verified original GS source, helper extraction and supervised per-target component builds |
| `crates/runtime-bridge/src/macos_libraries.rs` | Transitive closure, copying and relocation of pinned macOS dylibs/notices |
| `crates/runtime-bridge/src/gs_runtime.rs` | Atomic native GS registration and runtime artifact/resource verification |
| `crates/runtime-bridge/src/gs_runner.rs`, `native/gs_wgpu/runtime/` | Experimental GS/AOT build, bootstrap and host ownership; imports existing AOT without regenerating game code |
| `scripts/disc_bridge.py` | Bridge to disc inspection/preparation and existing tools |
| `games/` | Experimental title configuration; recognition does not certify compatibility |
| `patches/` | Reproducible general runtime adaptations with exact preimages |
| `native/` | Runtime/host C++ helpers and Objective-C++ AppKit bridge, copied through staging |
| `native/gs_wgpu/` | Experimental GS component and synthetic fixtures; opt-in CMake library outside the current bootstrap |
| `tests/` | Original fixtures, regressions and checks of actual reused behavior |
| `third_party/pins.toml`, `Cargo.lock` | Pinned dependency revisions/artifacts |
| `docs/`, `docs/en/`, `docs/evidence/` | PT/EN contracts and shared numerical evidence |

MIPS/VU translation and rendering belong to the reused runtime staged under
`.work/`; Rust coordinates this pipeline. This repository does not create
another compiler or renderer. General fixes belong to the existing runtime
and need a regression reproducing the earlier failure. The aggregate
`ps2-web-recomp-aa1.toml` also covers sampling, surface recovery and VSync:
its `gpu.cpp` edits have a single audited preimage.


On GitHub, `third_party/` contains only `pins.toml`. Bootstrap fetches the
PS2 Web Recomp, SDL2 and SDK checkouts; Cargo resolves the SDK by Git revision.
SDL2 and wgpu-native are made available to builds under `.tools/`. Our
adaptations are versioned in `patches/`, without vendoring checkouts.

## Applicable checks

`scripts/check.sh` runs formatting, Rust tests, Clippy, builds and Python CLI
tests. `scripts/repo_check.py` checks publishable sources, PT/EN links,
fixtures and pins; native changes also require the affected component's gates.
Independent review, raw results and real stop reasons form part of the evidence.
The pinned scanner remains in the publication flow.

The `runtime-bridge` suite uses its own Cargo invocation with one test
thread; other members keep default parallelism. This isolates process
creation from lock-release assertions: inherited descriptors may
[retain a lock until closed](https://doc.rust-lang.org/std/fs/struct.File.html#method.try_lock).
Explicit contention and timeout scenarios remain mandatory, with the same
assertions and deadlines and no approval retries.

The SDK supplies reused libraries and tools. Its Win32/GUI launcher template
does not define this framework's policies or block commits through name
heuristics and layout conventions. The CLI uses terminal output, PT/EN docs
and an exact Git revision, retaining verifiable messages, content and integrity.
Native build/package CI and tests of each option's actual effect remain on
the M7 checklist. The [CLI matrix](cli-validation.md) maps options to checked
effects and gaps, including incremental direct-native profiles.
An alternative convention does not demonstrate those results.
Third-party requirements without a clear technical benefit must be presented
to the owner before adoption.

## Tool diagnostics

`doctor` reports the host GS target, runtime revision and EE/VU generators.
Inspection reuses builder paths. Exit code 0 means inspection completed;
the states and dependency information determine the next step.

| State | Meaning |
|---|---|
| `pending` | Generators are prepared by the first native build; expected after Linux bootstrap |
| `bootstrap` | Original Mac bootstrap generators are present with matching native architecture |
| `unrecorded` | Adapted binaries have matching architecture but their receipt is missing |
| `adapted-verified` | Current revisions, executable hashes and architecture match the local receipt |
| `adapted-outdated` | On Unix, binaries match a receipt from an earlier revision; the next build must update them |

Malformed receipts, missing/corrupt binaries or wrong architecture fail, including
old caches. Inspection reads files and preserves caches, receipts and state.
Windows also checks the recorded source fingerprint; its directory key contains
the revision, so conflicting metadata within that key is an error. The Unix
receipt does not record the whole source tree.

SDL reporting is target-specific; Windows private prefixes are selected by the
build. An inactive MSVC environment indicates preparation is required. Cached
game execution uses the receipt and resources of its own artifact. Presence of
SDL configuration, wgpu libraries or tools does not establish overall build
readiness, GPU availability, performance or game compatibility.

The public inspector passed on all three targets with cache/state controls.
[Scope](../evidence/native-tool-diagnostics.json).

## Private state and cache

### Workspace transfer

Copy the whole folder, including `.git`, `.work`, `.tools`, `.cache` and
`third_party`. A remote clone omits private saves, commercial inputs and
references. External ISOs stay at their original location. Stop games and
builds before copying.

With authored changes committed, `python3 scripts/workspace_transfer.py snapshot`
writes `.work/workspace-transfer.json`: hashes of source and critical artifacts,
plus metadata for retained private files and dependencies. It neither moves
files nor downloads placeholders. Exit code 2 reports iCloud-only entries;
this does not certify offline availability or a complete copy.

In the destination, before changing receipts or rebuilding caches:

```sh
git status --short
git log -1 --oneline
git fsck --full
python3 scripts/workspace_transfer.py verify
```

Inspect errors, hashes and cloud entries. Metadata does not establish content
identity. Preserve the source until saves and the destination environment pass.

| Absolute path | Treatment after transfer |
|---|---|
| Active normal/C47 `games/*/build.json` receipts | Explicitly rebase `runner`, `elf`, `save_dir` and `build_log`; retain hashes and external ISO paths |
| Private M5 recipes and oracle plan | Update paths for the next execution; preserve historical records |
| Temporary PCSX2 bundles | Recreate with `stage_reference.py` |
| CMake/Ninja, GS exports, Cargo and rpaths | Reconfigure/rebuild at the new location; no global text replacement |
| Cards, snapshots, AOT and generated code | Preserve bytes and respect ABI/state versions |

A GO to begin transfer does not certify completed migration or M6. The next
GS build must import coherent C47 state with `build_gs_runner`'s
`STATE_DIRECTORY` argument. New Metal integration still requires a complete
build, execution and separate acceptance.

Bootstrap and `script/build_and_run.sh` use release for the launcher;
`--debug` in the script selects development profile and LLDB. Local checks
retain debug, and CI also runs synthetic CLI tests against release.
`PS2_RELOADED_TEST_CLI=target/release/ps2-reloaded python3 -m unittest discover -s tests -p test_cli.py -v`
repeats that check with an already built release binary.
[Preparation and performance measurement](performance.md).

| Ignored directory | Purpose and maintenance rule |
|---|---|
| `third_party/*/` | Dependency/reference checkouts; never edit to hide adaptations |
| `.tools/`, `.cache/`, `target/` | Local tools and caches; preserve warm execution |
| `.work/ps2recomp/builds/` | Private builds, generated EE/VU sources and reusable AOT objects |
| `.work/native-tools/adapted*` | Audited tool/source staging; original bootstrap tools preserved |
| `.work/gs-wgpu/resources/` | Adapted GS shaders, header and receipt per manifest hash; outside the current runner |
| `.work/gs-wgpu/source/`, `component/` | Verified source, objects, libraries and GS fixture; pinned developer prerequisites |
| `.work/gs/` | Windows GS objects and libraries, with short slots bound to the full SHA-256 |
| `.work/gs-tools/` | Temporary Windows profiles for CMake, the generators and the GS/SDL probes. Legacy profiles move to `.previous` outside the verified artifact trees. |
| `.work/gs-wgpu/runners/` | Experimental GS/AOT staging and executables per game/revision; do not replace normal receipts |
| `<state-dir>/native-gs/artifacts/` | Verified native GS copies by origin hash; independent of mutable AOT build objects |
| `<state-dir>/metal-pipelines/` | Disposable GS/Metal selector profiles scoped to the game, scale and runner origin |
| `.work/ps2recomp/games/` | Active receipts identifying builds and hashes |
| `.work/ps2recomp/saves/` | Persistent saves; rebuilds/cleanup never remove or rewrite cards |
| Other `.work/` areas | Private logs, comparisons, snapshots and evidence |

Without `--native-gs`, `refresh-runtime` updates the runtime and regenerates EE when the generator
revision changes, using the original ELF and discovered entries. VU sources
are preserved; the generator rewrites only changed content. Preparation
validates the checkout before configuring tools and refuses symlink cache
roots. Linking is forced with a backup so a freshly timestamped restored
binary cannot hide current objects after failure.
Incremental builds may recompile invalidated objects; record
actual reuse. Size/mtime checks are not content-hash checks. Commercial
inputs remain read-only.

## Incremental VU coverage

The existing runtime records missing VU1 programs in the directory selected
by `PS2_VU_RECORD`. `compile-vu GAME RECORDINGS` adds these files to the
ordinary build's collection and invokes the original `vurecomp`. The accumulated
collection must accompany imported sources: the compiler regenerates every
`vu1_*` unit and its table from it, including jump targets.

Rust relinks and updates the archive/header binding. EE sources are preserved
while their generator revision remains valid. Run `build-gs` again to import
the updated AOT into native GS; the previous profile remains a control until
acceptance. Recordings and game-derived code stay private. Acceptance compares
entire state, PCM, cycles and images; FPS, progression and window transitions
have separate measurements. [GoW I qualification](../evidence/vu-aot-gow1.json).

### Continuing a direct native profile

```sh
target/release/ps2-reloaded compile-vu GAME RECORDINGS --native-gs --source-archive "$PCSX2_ARCHIVE"
target/release/ps2-reloaded refresh-runtime GAME --native-gs --source-archive "$PCSX2_ARCHIVE"
```

These commands use the profile created by `build-gs --iso`; legacy imports
continue through the ordinary build. On Windows, add `--dependency-archives`
with the same pinned GS/SDL sources used for the initial build.

`gs_incremental.rs` checks the previous archive/headers, generated sources,
entries, modules, overlays and VUs. It copies discovery inputs to a new stage,
incorporates 16 KiB recordings and invokes original `port.sh --no-explore`.
This flow rebuilds EE/VU and links, including original special-executable
handling; ordinary refresh retains regeneration by revision. Subsequent cached
execution still performs no translation.

Origin v3 retains initial discovery once and separately records current AOT,
operation, recordings and the previous origin hash. Formats v1/v2 remain
readable. Conflicting recordings, changed inputs and cancellation refuse
publication; the prior runner, receipt and saves remain selected until the
new verification. Initial discovery is not reported as a new execution.

The Mac ARM64 proof uses both mixers: interpreted VU calls 1→0, equal complete
36 MiB EE/IOP/SPU2 dumps and cycles; corruption refusal, actual cancellation
and retry. Games, physical window/audio, performance and Linux/Windows
repetition retain their own acceptance. [Executable contract](../../scripts/gs_incremental_smoke.py) ·
[Scope](../evidence/native-incremental.json).

Both GoWs complete direct ISO → incremental VU → refresh on Mac.
GoW II reduces interpreted VU calls from 283 to zero in its qualified segment;
GoW I checks two input sequences, extends coverage again through the same
command and reaches zero in both. Whole state, PCM, cycles and sampled images
retain their control results; CLI launches preserve the cache. These are
finite 2× continuations, with separate AV/FPS and campaign acceptance.
[GoW I](../evidence/gow1-native-iso-lifecycle.json) ·
[GoW II](../evidence/gow2-native-iso-lifecycle.json).

## EE numerical and AOT consistency

Bootstrap prepares pinned `PS2Float.cpp/.h` and `common/BitUtils.h` in `.cache/ee-fpu/<revision>`.
Build, refresh and execution never download them. Rust checks whole-file
hashes and the mathematical/helper recipe ranges, then derives one C++ unit for `ps2runtime`,
with a numerical interface and internal linkage. EE flags and VU retain
their own contracts. [Source and license](../../native/ee_fpu/README.en.md).

A content revision propagated through the CMake target invalidates runtime/AOT
objects together, including when restored cache timestamps are newer. Successful
receipts record the archive and every effective header hash. GS import refuses
missing or mismatched bindings before compilation. Older runners remain runnable;
use explicit `refresh-runtime` to update arithmetic or prepare AOT for GS import.
Failures retain the previous runner and require a valid retry.
[C45 gate](../evidence/fpu-rsqrt-runtime.json).

EE and VU have individual cache revisions. After a VU generator update,
`refresh-runtime` rebuilds the microprogram recordings and checks that
the registry still contains every previous program. Build the CLI and run
`scripts/ee_reference_smoke.py --suite vu-p-timing` to check AOT dispatch
and P visibility in both interpreters. [C234 test](../evidence/vu-p-timing.json).

## CRT cadence

`ps2-web-recomp-video-timing.toml` derives the period from CRT fields already
serialized by the runtime. The `system.cpp` recipe preserves the vblank
deadline in its callback and reconstructs it from the existing timestamp
when loading a snapshot. Frequency conversion retains observed reference
precision; EE/IOP clocks and public headers stay unchanged. `refresh-runtime`
updates runtime objects while preserving the coherent AOT archive. The same
staging serves normal and experimental GS runners, with separate GS-seam hashes.
[Reproducible gate and scope](differential-testing.md#video-cadence-by-crt-mode).

## VIF transfers

`ps2-web-recomp-vif.toml` adapts the existing decoder in private staging.
WL=0 counts, MODE3 ROW, V4_5 and waiting registers have a published oracle
and separate state controls. The native gate checks 164,224 bytes and
refuses upstream source changes or linked staging. The interrupt gate compares
six complete MASK/STAT console observations; 360 controls separate state,
MRK/MII/STC/INTC and EE/VU roles. Unmasked filling, broader partial execution,
DMA chains and timing remain open.
[Method](differential-testing.md#dmavif-transfers) ·
[Interrupts](differential-testing.md#vif-interrupts-and-mark).

## Experimental GS runner build

The CLI has two modes: import ordinary AOT on macOS ARM64, or discover and
recompile an ISO directly on macOS/Metal and Linux/Vulkan. Both require pinned
GS prerequisites. The archive is local; this command never downloads sources:

```sh
target/debug/ps2-reloaded build-gs gow2 "$PCSX2_ARCHIVE"
target/debug/ps2-reloaded verify gow2 --native-gs
target/debug/ps2-reloaded run gow2 --native-gs --scale 2
```

`PCSX2_ARCHIVE` identifies the source archive pinned in `pins.toml`.
Use `gow1` for the other title and the same `--state-dir` for every command.
Without `--iso`, `build-gs` returns a JSON receipt and builds without running the game. `run`
reuses supervision, cancellation, limits, local signing and the SDL/audio host.
Use `--headless --frames N --timeout S` for a bounded probe without a window.
The backend remains opt-in; focus, audio and transitions need separate acceptance.

### macOS launch staging

Each game uses `<state-dir>/runs/<game>/current/` for one execution copy.
Every launch creates a new temporary file, signs and verifies it with codesign,
checks architecture and publishes through the SDK's `put_in_place`. The path
is reused; the vnode is renewed. The build artifact remains intact. Normal
publication uses rename; it does not promise transactional recovery against
every interruption of the filesystem fallback.

The per-game lock covers preparation and waiting for the process. Relative
libraries stay keyed by identity: a valid bundle is verified and reused,
rather than multiplied per session. Older bundles remain available; abrupt
CLI death and its process/card consequences retain separate acceptance.
Historical timestamp directories are not swept automatically.

Each log has an `.origin.json` sidecar with `prepared` state, artifact and
signed-copy paths/hashes, device/inode and library identity. It records
preparation; the log and process termination establish execution. The process
fixture does not emulate PS2. Regression: `tests/test_launch_staging.py`;
[native scope and limits](../evidence/launch-staging.json).

To try the original SPU2 DSP, add --spu2 pcsx2 to build-gs. The default
--spu2 web-recomp retains the current mixer. Selection enters the cache,
origin and receipt without regenerating coherent EE/VU AOT. Run requires a
mixer confirmation in new artifacts' logs.

Machine formats identify renderer/mixer and retain the legacy readers in
the [snapshot contract](architecture.md#snapshots-and-ee-threads). Switching
mixers requires a memory-card load; another family is rejected at the header.
Legacy reading does not qualify fidelity for every older private state.
Memory-card format stays unchanged.

`build-gs.json` registers independent copies of runner, ELF, origin, resources
and owned libraries under `<state-dir>/native-gs/artifacts/<origin-hash>/`.
Metal uses three original GPU libraries; Vulkan retains its GLSL inventory.
The receipt is published atomically under the build's game lock: failure
leaves the previous selected artifact available. A later AOT refresh cannot
change already linked code. Repeat `build-gs` to incorporate its changes.

The artifact retains the original ELF filename under `disc/<name>`.
`boot_elf_name` enters the hash-verified origin: the runtime derives `argv[0]`
from this name, as in an ordinary boot. Older origins without this field
retain their `boot.elf` layout; repeat `build-gs` with the new CLI to correct
the boot identity. Name, directory and file are checked before access.
[C55 contract and regression](../evidence/native-gs-boot-identity.json).

Before launch, Rust verifies ISO/ELF/runner, origin, the pinned shader inventory
and the GS dynamic-library closure. The host receives the verified resource
directory; execution does not depend on the compiler's shader cache. Links in
private artifacts, changed hashes and incompatible backends are refused.
The log must confirm effective scale, normal stop and GS destruction on its
owner thread. Audio shortages and FPS have separate gates. New builds retain eight dylibs and notices in `libraries/<hash>/`, with
source identities and bytes pinned in `pins.toml`. The closure includes
Brotli and SharpYUV. Load paths are relative; copies receive ad hoc signatures
and travel with every launch copy. Older receipts retain their external-library
contract; `build-gs` produces the independent version. GS/Metal packages
can provide pinned headers/libraries in `share/gs-macos`; Rust verifies the
inventory before/after building and CMake imports it without `pkg-config`.
Without the prefix, checkouts use installed development packages. The
command installs no tools.
[Distribution and scope](distribution.md#gsmetal-libraries).

`python3 scripts/gs_native_smoke.py --source-archive "$PCSX2_ARCHIVE"` checks
the real flow in an isolated project with an own ELF/ISO, 1×/2×/4× scales,
resources outside their original cache and negative controls. A test policy
denies Homebrew/GS caches; a probe confirms denial. It uses dummy
audio and opens no window; its result does not qualify the game experience.

In import mode, Rust verifies the normal build, checks the headers used by AOT, and stages
the original runtime/host with exact adaptations at the GS consumer. CMake
imports AOT and exported component targets, compiling the runtime and host
bridge. It neither regenerates EE/VU nor uses the component's test services.

The ownership fixture services the [macOS main queue](https://developer.apple.com/documentation/dispatch/dispatch_get_main_queue)
while worker threads create and close the original Metal device. These
operations dispatch synchronously to AppKit even without a window; blocking
the main thread in `join` would prevent completion. This is a host contract;
the renderer remains original. [Validation](../evidence/gs-metal-build.json).

Identity includes sources, adaptations, SDL, AOT and component receipt.
GS sources/headers, libraries and inputs are checked before/after building;
changes during compilation prevent installation. Locks cover game, component
and runner. Incomplete staging cannot become a valid cache; the previous
experimental executable survives compilation/signing. Warm builds reuse
compatible objects. This entry does not rewrite normal receipts, runner,
AOT or cards.

The internal GS/Metal format-5 envelope retains physical targets, epochs,
transfers, GIF cursors, unfinished primitives and both previous-VSync
counters. It reads 1/2/3/4 with their earlier limitations.
[Idle history](rendering.md#idle-frame-history-in-snapshots).
GS/wgpu retains format 2. Rust binds the envelope version to artifact origin.
Full visual parity, focused performance/audio and other platforms retain
separate acceptance.
[State and limits](rendering.md#physical-gsmetal-target-state).

The component prepares a complete active tree addressed by its recipes, with
eight adapted files: renderer coverage/growth and RTA clear, cache history
and field protection, vertex/cursor access in `GSState.h`, upload history in
`GSState.cpp`, Metal device initialization/clear, and previous-VSync counter
access in `GSRenderer.h`, and Vulkan feedback selection. All other files retain
their hashes. Sources, relative includes, PCH and consumers use the same tree, avoiding inconsistent class
declarations. Its complete inventory is checked before/after build. A changed
header, extra file or link is refused; inconsistent caches are not silently
repaired. Receipts record all eight adaptations while preserving the 2,934 files in
the original source tree.
The internal `--upload-spans-only` argument checks partial pixel delivery:
a 13-format logical ledger and physical CT32 RGBA images at 1×–4×.
The internal `--dirty-union-only` argument checks exact dirty-record unions
against a scalar oracle, without guest CPU or a window.
`--partial-growth-only` checks 96 growth scenarios at 1×–4×. It includes
80 CT32/CT24/H8/H4 uploads into CT32 and 16 CT16/CT16S uploads into targets
of the same format. It checks CPU VRAM, physical samples, the sprite
consumer and FIFO. For CT16/CT16S, it also checks CT32 consumer readback
and GPU alpha conversion.
[CT32 coverage](../evidence/gs-layout-fields.json) · [CT16/CT16S coverage](../evidence/gs-ct16-growth.json).
The native suite adds 768 direct-read rectangles across eight CT/Z layouts
at 1×–4×: verified GPU input, literal conversion and whole VRAM. Normal
execution writes no captures. [Scope](../evidence/gs-native-readback.json).
In the Metal fixture, `--strict-flush-invariance` compares saving with running
without saving; C66 passes the qualified suite. GS4 transport and cache
coherence are checked separately. The `--strict-upscaled-rta-history`
diagnostic still fails, with 95,876 differences in the raw Metal reference
upscaled RTA history. [Mechanism and limits](rendering.md#rta-clear-alpha-in-the-experimental-gs).

## Package and bootstrap

[Distribution](distribution.md) covers the candidate ZIP and installation
without Rust/Cargo. `bootstrap.sh --dependencies-only` requires and retains
`bin/ps2-reloaded`; the prebuilt CLI prepares both EE sources through an internal
command without invoking Cargo. Full bootstrap builds the CLI first.
The `SDL2-native.toml` recipe checks preimages and adds `VERBATIM` to header
copies and both Wayland generation commands in `.work/sdl2-source`. This
preserves spaces, Unicode and apostrophes in arguments. Only the two adapted
CMake files are copied; the checkout stays intact. `.work/sdl2-native` is a
separate cache, preserving the old `.work/sdl2`. Preflight rejects links in
known writable namespaces; the source audit is bounded to 120 s.

## Change lifecycle

1. Read `AGENTS.md`, research, progress and compatibility; consult dependency
   APIs relevant to the changed code.
2. Work on current `main`. Make the smallest general fix for measured
   behavior, with a relevant synthetic regression.
3. Keep preimages, pins, PT/EN docs and sanitized evidence together. Preserve
   failures and stop reasons; exit 0 alone does not establish success.
4. Run `scripts/check.sh` and `python3 scripts/repo_check.py`. Native changes
   also require `scripts/check.sh --native`; graphics require
   `PS2_GS=off python3 scripts/native_smoke.py --gpu` on real Metal.
   The smoke test prints the path to its run report in `.work/`.
5. Obtain independent review, resolve findings and run the pinned scanner
   in [CONTRIBUTING](../../CONTRIBUTING.md). Make focused Conventional
   Commits on `main` and check CI after an authorized push.
6. Preserve published history, saves and evidence; keep only `main`.
   Never publish game-derived code.

The native check includes the [frozen EE oracle](differential-testing.md).
Start with the [adaptation record](CONTRIBUTIONS.md) to locate a fix. Linux CI
checks the CLI and publication candidates; Metal execution and per-game
acceptance have separate evidence. None of these checks certify a campaign.

## Recoverable cleanup

Reuse the verified build on repeated runs and limit captures and snapshots
to the segment under test. Finish the run with its commands, hashes, results
and required resume points. Triage `.work` and TMPDIR before the next batch.
The local 13 GB target covers the entire workspace.
The synthetic GS staging tests remove their own directories on success and
retain diagnostic files on failure.

Check active receipts, processes, worktrees and local changes before retiring
anything. Preserve saves, installed tools, warm builds and original evidence.
Inventory old synthetic builds/discarded copies before moving them to Trash;
record restoration paths. Trash does not free disk space until the user
empties it.

Preserve retired refs in a private bundle and verify it. Keep exact SHAs
and restoration inventories outside publication candidates. Recovery example:

```sh
git bundle verify .work/maintenance/retired-branches.bundle
git fetch .work/maintenance/retired-branches.bundle \
  refs/heads/codex/topic
git show --stat FETCH_HEAD
```

Recheck remote SHAs before deletion: squash does not preserve branch
ancestry. Close superseded PRs after verifying incorporated or explicitly
withdrawn functionality.

## Linux GS/Vulkan component

The isolated builder reuses original PCSX2 `GSDeviceVK`, frontend, cache and
GLSL. CMake selects Linux and ARM64/x86_64 emitter sources; Rust checks source
trees, dependencies, linked files and resources before/after building.
The development profile is Debian 12, with versions in `pins.toml`.
It does not incorporate PCSX2 EE/VU/IOP execution.

```sh
python3 scripts/prepare_gs_vulkan.py --archive "$SHADERC_ARCHIVE"
python3 scripts/gs_vulkan_smoke.py --source-archive "$PCSX2_ARCHIVE"
```

The first command also accepts `--download` to obtain only pinned Shaderc
source. It installs no compiler or package. The original C API is compiled
as a shared library with matching installed static archives; it does not
use the distribution's incomplete shared library. Full GLSL→SPIR-V compilation
checks that boundary before GS creation.

The smoke explicitly selects Lavapipe; `--icd` selects another ICD.
Device, driver, API, capabilities, hashes and terminated processes are recorded
under `.work/gs-vulkan-smoke/`. It exercises drawing/FIFO, physical planes,
target continuation and incompatible-state rejection at 1×/2×.
The Rust builder and 64 checks passed in the dedicated x86_64/Lavapipe job,
separate from CLI checks. [Evidence](../evidence/gs-vulkan-component.json).
This component test does not qualify presentation, audio, EE/VU AOT or Linux games.
The experimental complete flow uses `build-gs --iso`, described below; importing
an ordinary archive without `--iso` remains restricted to macOS.

## Shared native AOT host

`native/gs_wgpu/runtime/CMakeLists.txt` links the PS2 Web EE/VU runtime,
original GS and the same SDL/audio host. The driver accepts exactly one input:

| CMake input | Artifacts |
|---|---|
| `PS2_RELOADED_GAME_AOT` | Verified archive; retains `ps2run_gs` |
| `PS2_RELOADED_GAME_GENERATED` | Existing recompiler's EE/VU sources; produces `libps2game.a` and `ps2run` |

Generated mode tracks new `.cpp` files between builds with `CONFIGURE_DEPENDS`.
The content revision invalidates AOT/runtime/host objects; imported mode keeps
its archive immutable. `build-gs --iso` uses generated mode; legacy import
stays separate and never repurposes an ordinary receipt as another origin.

For Vulkan, the host supplies the SDL descriptor before the first GS creation.
The original device selects WSI extensions, swapchain and presentation queues
using that `WindowInfo`; warm startup follows the same order. An already
headless device refuses later attachment before changing its state.

Completion reports the same real result and VU counter after owner-thread
GS shutdown. The headless path returns to its wrapper; the window host
reports before its existing `std::_Exit`, after joining its emulation/render
threads and closing SDL. The verifier requires the canonical completion
marker; the VU counter is a separate diagnostic.

The bridge forwards the full `WindowTarget`: NSView on Metal, display/XID on
X11 and display/surface on Wayland. Existing events, queues, clocks and surface
policy are retained. This does not itself fix audio after minimizing.
Objective-C and Apple flags stay on macOS; Linux uses original Vulkan.
Command digests reuse SHA-256 from LZMA already linked to GS, preserving the
domain and byte order without another dependency.

Vulkan has distinct snapshot families: 18/19 on x86_64 and 20/21 on ARM64,
respectively PS2 Web/original mixer. Other ISA/mixer states are refused;
Metal policy and its legacy readers remain unchanged. The inner GS5 envelope
and outer machine format are separately versioned.

On Linux, the driver copies pinned Shaderc into `libraries/` beside the
executable and uses only `$ORIGIN/libraries` as its own RUNPATH. System
libraries, loader and ICD remain declared environment prerequisites.
This does not qualify clean installation or complete packaging.
[Evidence and limits](../evidence/native-aot-host.json).

The macOS `ps2_reloaded_gs_surface_checks` target, excluded from normal
builds, tests the lifecycle with the real GS and a parentless `NSView`. Use
a recent GS/Metal build directory and a new path for the own state:

```sh
cmake --build "$BUILD_DIR" --target ps2_reloaded_gs_surface_checks
"$BUILD_DIR/ps2_reloaded_gs_surface_checks" "$METAL_RESOURCES" "$OWN_STATE"
```

`BUILD_DIR` contains the runner's `build.ninja`; `METAL_RESOURCES` is the
verified artifact origin's `resource_directory`. The test creates no window
and opens no audio device. It does not qualify interactive transitions or
game FPS. [Contract](audio-timing.md#metal-surface-suspension).

## Direct native ISO build

```sh
./scripts/bootstrap.sh
target/release/ps2-reloaded build-gs gow2 "$PCSX2_ARCHIVE" --iso "$GAME_ISO" --frames 3000 --rounds 8
target/release/ps2-reloaded verify gow2 --native-gs
target/release/ps2-reloaded run gow2 --native-gs --scale 2
```

`--iso` skips the ordinary build and reuses prepared PS2 Web `port.sh`: extract
the original ELF, discover entries/overlays, record VU microprograms and invoke
the existing EE/VU recompilers. CMake links generated sources to native GS and
the shared SDL/audio host. Discovery executes game segments; `--frames` bounds
each round and `--rounds` bounds iterations (1–32). No misses in observed
rounds do not demonstrate complete game coverage.

Origin v2 records `direct-iso`, bounds, stops, tools, generated sources and the
AOT/header binding. It neither creates nor requires an ordinary `build.json`.
Origin v1 retains import by ordinary receipt SHA; v3 records
[incremental continuation](#continuing-a-direct-native-profile). Mixing origin
contracts is refused. A game lock protects publication, selecting the new profile only
after all artifacts verify. Failure preserves the prior profile and cards.

On Linux, `bootstrap.sh` requires installed tools and prepares pinned sources,
static SDL2 and Shaderc within the workspace. The Debian 12 profile uses
Clang 19/libc++ only for translators needing `std::format`; runtime, AOT and
GS use the GS profile's Clang/libstdc++. Flags never leak between toolchains.
SDL retains X11/Wayland/Vulkan and ALSA/Pulse audio. Prerequisites are listed
in the Linux CI job; bootstrap installs no system compiler or package.

The owned Shaderc library travels by hash with each artifact. `verify/run`
checks resolution of declared system SONAMEs without pinning host libc bytes.
The loader and Vulkan ICD remain system prerequisites; `LD_LIBRARY_PATH`,
`LD_PRELOAD` and `LD_AUDIT` do not affect diagnosis or launch. GLSL resources retain confined paths and
hashes. This is not yet a clean-machine installation package.

`python3 scripts/gs_iso_smoke.py --source-archive "$PCSX2_ARCHIVE"` exercises the
real flow with an own MIPS ISO: indirect entry, literal VU effect with a
no-MSCAL control, drawing/FIFO, registration, refusals and whole resumed state.
On Linux, `--component-checks --virtual-window` adds GS checks and a virtual
SDL X11 window with dummy audio. The server is a direct supervisor child with
`-displayfd`, bounded readiness, `wait` and verified process-group absence;
the CLI process is supervised separately. Failures expose bounded log tails
without skipping graphics or cleanup checks. The own-ISO flow passed on Mac
and Linux x86_64/Lavapipe CI, with 172 GS checks and normal/warm X11 windows.
Linux games, physical GPU/audio, FPS, Wayland and campaigns retain separate
acceptance. [Evidence and limits](../evidence/native-iso-build.json).

## Generic identification and builds

`inspect` resolves known metadata by boot ELF or creates an experimental
profile: a sanitized identity with an ELF-hash prefix, 1× scale and original
timing. The full ELF hash still separates saves. Known IDs/settings are
preserved; automatic profiles do not write new manifests into Git.
The ID is a persistence key: metadata added later must retain the ID assigned
on the first build.

Current input is an ISO9660 image with 2048-byte sectors, `SYSTEM.CNF` and a
root little-endian MIPS ELF32. Inspection accepts case, whitespace and slash
variations in `BOOT2`; the build uses the validated name without reinterpreting
it through `sed`. Both ordinary and native GS adapters pass that selection;
ISO sources/files remain intact. [Regression](../evidence/generic-boot-binding.json).
Subdirectory boot, other image formats and coverage of loaders, secondary ELFs
or code loaded during gameplay require their own development and tests.
Generic identification does not establish that these paths work.

`build` accepts that profile directly. For the native GS:

```sh
./ps2-reloaded build-gs auto share/gs-source/pcsx2-source.tar.gz --iso "/path/game.iso"
./ps2-reloaded run <game_id> --native-gs
```

The build returns `game_id`; supplying an explicit ID retains the ISO match
check. `run` uses known settings or defaults to 1× without a profile, reusing
the existing receipt/AOT. Missing code and stop reasons stay observable.
The own proof checks the Mac/Metal path and AOT reuse; the shared smoke requires
an empty catalog. Actual compatibility depends on game/edition/target.
[Evidence](../evidence/generic-iso-profile.json).

## Windows preflight

The `windows-native` workflow uses the tools already installed on the
Windows x86_64 runner using the `windows-2022`/VS2022 profile with compatible
LLVM/STL. `scripts/windows_probe.ps1` records compiler/SDK,
versions and hashes; builds `tests/windows_device.cpp`, checks PE32+ AMD64
and runs an explicit D3D12 WARP queue/fence test. It installs no tools.
Source uses LF through `.gitattributes`, preserving fingerprints across checkouts.
The same run builds the release Rust CLI with `Cargo.lock`, using the same
cache directories as `scripts/cargo.sh`. It checks PE32+ AMD64 and runs the
shared CLI snapshots and tests: synthetic ISO reading, Unicode/space paths,
malformed metadata and absent builds. The ISO reader comes from the pinned
runtime. Reports bind the `.exe`, lockfile and reader revision; read-only
fixtures are preserved during the checks.
The preflight exercises extraction and cache reuse for a ZIP dependency
with an incompatible `tar.exe` on the tool path.
Help displays the canonical `ps2-reloaded` command on all three systems; the
compiled Windows file has the `.exe` extension. The Rust verifier uses the SDK
PE parser to check PE32+ and CPU architecture with bounded header reads. Mach-O
and ELF retain their existing readers; recognizing an architecture does not
certify execution or game compatibility.

The tool supervisor uses a private Windows Job Object. The process starts
suspended, joins the job, then its main thread resumes. Children such as Ninja
and Clang therefore belong to the same tree from the first instruction.
Cancellation and deadlines terminate the job, reap the root and check for zero
active processes. After a successful root exit in a GS or native AOT build,
the supervisor can stop `vctip.exe` if it is the job's sole active process.
The canonical image path must match the installed executable beside the
selected linker in an installation registered with Visual Studio Installer.
Path resolution recognizes 8.3 short names. The Windows GS component build
has a 1,200 s deadline. The build continues once the telemetry helper exits and
the job is empty. Other surviving processes fail the command and trigger job
cleanup. RAII owns the handles.
Closing the last job handle also terminates its processes as a final backstop.
Unix process groups retain their existing contract.

GS source extraction on Windows has a 180-second deadline. The extractor
was still running at the reported 75-second mark in the C833 VM. Each
attempt tries to remove its temporary directory after success, failure or
cancellation. The cache retains `extract.log` and publishes the source tree
after inventory verification. [C833 measurement](../evidence/windows-gs-source-extraction-c833.json).

Rust 1.100 is the minimum for stable `ChildExt::main_thread_handle`. Windows CI
uses its existing installation; Linux pins the same version. Native tests cover
normal completion, error status, cancellation, deadline and a root abandoning
a grandchild. They also cover the selected helper, a process with the same name
at a different path, an additional survivor and cancellation during drain.
Handles acquired while the processes are alive prove that each has exited when
the supervisor returns.
C739 uses `PS2_RELOADED_TEST_SHORT_HELPER_PATH=1` to require an 8.3 path in
the test process image before verifying termination.
[C739](../evidence/windows-msvc-short-helper-c739.json).

Component preparation uses the same Rust API as the build:

```sh
scripts/cargo.sh run --locked -p ps2-reloaded --example prepare_gs_source -- . path/pcsx2-source.tar.gz
```

On Windows, run the compiled example `.exe` with the same two arguments.
This stage fetches the source archive pinned in `native/gs_wgpu/source.json`.
The API verifies the archive SHA-256, the entire original inventory and the
derived active tree; differences are rejected rather than overwritten. Two
runs check cold preparation, reuse and source preservation. Cache writes use
the Win32 handle link count; a native test checks hardlink rejection and
handle closure. External tools receive an explicit environment with private
temporary paths and the required Windows/MSVC/SDK variables, including the
native architecture queried by CMake. The preparer does not compile or
initialize the GS.

Windows GS libraries are built by the same Rust adapter:

```sh
scripts/cargo.sh run --locked -p ps2-reloaded --example prepare_gs_windows -- --pins
# In the installed x64 MSVC prompt, after obtaining the seven pinned archives:
prepare_gs_windows.exe . path/archives
```

`gs_windows` in `third_party/pins.toml` pins versions, archives, inventories and
options for the seven original sources. CMake/Ninja builds outside the source,
using installed clang-cl/SDK, static libraries and the `/MD` C runtime. The
recipe disables project utilities, tests and optional downloads. JPEG uses
installed NASM when available; the selected SIMD mode is explicit in the receipt.
Hashes bind sources, native architecture, selected tools/SDK headers, options, probe inputs and the
installed prefix. The prefix includes the original notices. Reuse verifies its
entire inventory; changed files are rejected.

The probe calls actual zlib, PNG, JPEG, FreeType, zstd, WebP and DirectX-Headers
APIs. It checks own roundtrips, layouts/ABI and nine static imports within the
prefix. Generated C/C++ commands are checked for `/MD`. CI requires cold/warm
runs, cache preservation and same-size corruption refusal before tools start.
This gate prepares dependencies; it does not build or initialize the GS/D3D12
frontend.

The graphics component can be prepared separately in the same prompt:

```text
prepare_gs_windows.exe --component . path/pcsx2-source.tar.gz path/archives
```

Rust reuses the verified prefix and selects the original Windows GS units,
WIL, D3D12MemAlloc and `FastJmp.asm` with installed MASM. The receipt binds
eleven original HLSL resources, objects/exports, AMD64 architecture and the
`/MD` C runtime. No guest CPU participates in this component.

The test host provides no CPU scheduler or optional original-application
services; unexpected requests stop the fixture. This layer is not linked
into the full game host.

On Windows, the active tree uses a shorter private path with one full
SHA-256 binding the original archive and adaptations. Complete inventory
verification stays unchanged.

WARP selection in tests matches `EnumWarpAdapter` by LUID against both
the active adapter and device, using the original GS deduplicated names.
The display name alone does not distinguish duplicate adapters.

CI additionally requires the original device on explicitly identified WARP:
literal GIF/draw/FIFO, physical depth/stencil planes, alignment, destination
alpha and 1×/4× states resumed in fresh processes. Warm builds preserve static
archives. Host VRAM uses four aliases of the same 4 MiB mapping; an own
executable checks every byte, handle/reservation release and rollback after
failure at each map position. These tests do not qualify games, physical GPU,
audio or FPS on Windows.

The source/dependency preparation checks start no GS or guest CPU. The CLI `.exe`
is the orchestrator; the original GS/D3D12 component has its own native gate.
The full AOT game host, game executable and Rust unit suite still need Windows
qualification. The workflow does not yet produce a Windows game package.

### Windows EE/VU generators

In the same x64 MSVC prompt, with installed Clang and SDK:

```text
prepare_gs_windows.exe --recompilers .
```

The PS2 Web checkout preserves LF with `core.autocrlf=false` on the Git
command; CI scopes this setting to the checkout step. Preimage hashes remain
exact, without source conversion during adaptation.

The builder compiles the original `eerecomp` and `vurecomp` targets. Sources
use an owned copy; the existing EE adaptation retains preimage/result checks.
The cache is `.work/native-tools/windows-x86_64/<generator-revision>/`, with
`.exe` outputs, AMD64 architecture and configured `/MD` commands. Tools/SDK,
recipe, staged sources and executables are bound in the receipt. Linked
trees are refused before CMake starts.

Reuse checks the inputs and binaries; matching identity skips CMake/Ninja.
Same-size source or executable changes are refused before any rebuild.
Mac and Linux retain their paths.

CI prepares cold/warm caches, tests executable/CMakeCache aliases and runs
the generators on owned inputs. It compares three complete EE and two VU
files against the [reference](../../tests/fixtures/recompiler-contract.json).
EE writes in binary mode; original VU text-mode output uses CRLF on Windows,
with separate raw hashes and no normalization of observed output. A wrong
VU key must emit zero programs. Usage and invalid ELF retain their exit
statuses. This checks preparation and code emission; the complete AOT host,
execution of emitted code and Windows games retain separate acceptance.

### Windows host SDL2

```sh
prepare_gs_windows.exe --sdl-pins
prepare_gs_windows.exe --sdl . path/to/archives
```

The second command uses the same x64 MSVC/Clang environment above. The
`sdl_windows` recipe pins the same SDL2 2.32.10 commit as the Mac/Linux host.
It reuses the Windows GS extractor, inventory, compilers and process
supervisor, builds `/MD` and installs only into a private prefix. The
inventory retains the original bytes of 1,757 files; two Android project
links are explicitly excluded. Sources live at `<full SHA-256>/src`, avoiding
the repeated long archive root in compiler dependency paths. No SDL code is
adapted.

CI requires cold/warm builds, reuse without CMake, preserved artifacts
and refusal of corruption/aliases before external tools. The own executable
links `SDL2::SDL2-static` from that prefix. It checks dummy window/events,
16 buttons, six axes and nine virtual hat positions, plus two real cycles
of dummy audio open, stereo PCM callbacks, pause/resume and close. The
receipt binds sources, headers, library, toolchain and executable. This
prepares the host dependency; the full AOT game host, native window and
physical AV/controller keep their own gates.

### Windows AOT host proof

```sh
windows_iso_proof.exe PROJECT GS_ARCHIVE DEPENDENCY_ARCHIVES OWN_ISO NO_VU_ISO STATE_DIRECTORY CLI [SPU2]
```

Developer example for owned ISOs, used by CI. The same `gs_direct` core retains
the original discovery of EE entries, modules, overlays and VU programs; the
existing compiler and runtime remain responsible for execution. Git Bash is
located in the installed Git for Windows tree; CMake/Ninja/Python come from the
verified x64 MSVC environment. Run preparation/build from an x64 Developer
Command Prompt with LLVM/Windows SDK and Git, Python, CMake and Ninja available.
The build uses verified static GS and SDL libraries. Sources are private copies, with patch composition checked before
writes. Mac/Linux retain their staging. Public Windows mode uses
`build-gs auto GS_ARCHIVE --iso ISO --dependency-archives ARCHIVES`, followed
by `verify/run GAME_ID --native-gs`; the archives are the pinned GS and SDL
dependencies. Without the option, the command refuses before inspecting the
ISO or creating staging. Legacy AOT import remains Mac-only. The Windows build uses
`<full SHA-256 stage>/b`, without repeating the game ID in object paths.
CMake's 240-character budget leaves room for hashed names and keeps library
archiving within the native tools' limit; guest names, EE/VU sources and
persistent files are unchanged.

Windows adaptations handle `.exe/.lib`, native paths, Python CRLF metadata
consumed by Bash, process telemetry and HWND. The ISO retains its Windows path for the native Python and runner calls. A process manifest selects UTF-8;
the fixture includes spaces, apostrophes and accents in paths. Explicit
`PS2_GS_ADAPTER=warp` selection resolves `EnumWarpAdapter`'s LUID through the
original GS names and checks the created device. Normal selection remains in
the original backend. Windows snapshots use mixer-specific families 22/23;
foreign ABI states are refused. The host retains the full ELF loading path
and passes its filename to guest boot, preventing `D:\...` from being mistaken
for a PS2 device. Original `cdrom0:` canonicalization remains in the runtime;
the proof compares the `argv[0]` actually observed by MIPS.

The proof requires both mixers, observed EE/VU generation, literal FIFO reads,
a no-MSCAL control, 1×/2× execution without VU fallback, whole continuous/resumed
states and normal/warmed native Win32 windows with dummy audio. The example
calls the actual CLI, publishes the receipt and uses the registered runner and
resources. It requires executable/origin/HLSL corruption refusal, retention of
the selected profile after interrupting a rebuild Job during native preparation,
SHA/mtime cache checks and a default scale independent of inherited settings.
Snapshots use the registered runner's original arguments. The public flow passed
native Windows CI with both mixers; commercial games, physical devices, FPS
and packaging retain separate gates. [Direct incremental updates](#continuing-a-direct-native-profile)
use `--native-gs`; current proof is Mac, with Windows execution still open.
Target-aware
diagnostics have a [separate contract](#tool-diagnostics); Windows/Linux
qualification follows the native gates.
[Evidence and limits](../evidence/windows-aot-host.json).
Raw memory, states and emitted code observations are not normalized.

In the owned Windows proof, `PS2_RELOADED_NATIVE_TRACE=1` enables Bash tracing in the private build log. Normal builds do not enable this diagnostic; failures retain the actual process status.

On Windows, the supervisor opens logs with write access and seeks to the end before passing handles to the owned process. This preserves earlier content without an append-only handle. CI compares both modes on the same installed Bash and requires inline/script stdout/stderr and the original nonzero status.
