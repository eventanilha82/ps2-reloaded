# Distribution

[Português (Brasil)](../distribution.md) · **English**

M7 prepares native candidates for macOS ARM64, Linux x86_64 and Windows x86_64.
Each candidate contains the
release CLI, publishable project sources, manifests and notices for crates
resolved for the target. It contains no ISOs, BIOS, game-generated code,
game executables, cards or developer caches.

## Install the technical preview

[v0.1.0-preview.1 downloads and SHA256SUMS](https://github.com/eventanilha82/ps2-reloaded/releases/tag/v0.1.0-preview.1)

| Platform | Package | Profile |
|---|---|---|
| macOS ARM64 | ZIP | Metal. Reference platform for GoW I and II. Locally signed ad hoc, with no Developer ID or notarization. |
| Linux x86_64 | TAR.GZ | Vulkan. Experimental, with VM validation tracked by revision. |
| Windows x86_64 | ZIP | Direct3D 12. Experimental, with VM validation tracked by revision. |

The three local preview packages use revision `70de457`. The macOS ZIP
passed isolated extraction, ad hoc signature verification and CLI launch.
The Linux TAR.GZ passed clean extraction, repair and the synthetic fixture
at 1× and 2× in Vulkan/Lavapipe. The Windows ZIP passed extraction, CLI
launch and repair in an x86_64 VM. Physical GPU and audio acceptance
for both experimental platforms follows in M8.
[Files, checksums and tests](../evidence/technical-preview-packages.json).

The same ZIP uses `run` to reopen both game caches in Metal at 1× and 2×.
Each run completes 120 headless frames with dummy audio and intact test
cards.
[C1278](../evidence/macos-metal-preview-scales-c1278.json).

You must own the game and supply your own ISO copy. The first build uses
the host's native tools and stores the result locally. The package includes
the CLI. Check the [platform requirements](#cpu-gpu-and-system-requirements)
and extract the package to a writable folder.

1. Compare the archive SHA-256 with the preview's `SHA256SUMS`. Use
   `shasum -a 256 FILE` on Mac, `sha256sum FILE` on Linux, or
   `Get-FileHash FILE -Algorithm SHA256` in PowerShell. Extract the package
   and run the commands below from the extracted folder.
2. Prepare the pinned dependencies, run `build` with your ISO, and use the
   returned `build.game_id` with `verify` and `run`. The reference profiles
   return `gow1` and `gow2`.
3. Use `run` in later sessions to reuse the build and saves. Start at 1×.
   On Mac, add `--scale 2` if the system maintains smooth play.
4. Keep your memory cards before updating or repairing the installation.
   [Installed verification](#verification-after-bootstrap) checks packaged
   files separately from first-run data. [Find your memory cards](memory-cards.md).

**macOS** — Git, Python 3.11+ and Xcode Command Line Tools.

```sh
python3 scripts/package_macos.py --verify .
bash scripts/bootstrap.sh --dependencies-only
./ps2-reloaded doctor
./ps2-reloaded build "/path/to/your-game.iso"
./ps2-reloaded verify GAME_ID
./ps2-reloaded run GAME_ID
```

**Linux** — Git, Python 3.11+ and the [native Vulkan environment](#cpu-gpu-and-system-requirements).

```sh
python3 scripts/package_framework.py --verify .
bash scripts/bootstrap.sh --dependencies-only
./ps2-reloaded doctor
./ps2-reloaded build "/path/to/your-game.iso"
./ps2-reloaded verify GAME_ID
./ps2-reloaded run GAME_ID
```

**Windows** — PowerShell with the MSVC x64 environment, `clang-cl`, CMake,
Ninja, Python 3.11+ and Git for Windows with Bash.

```powershell
python scripts/package_framework.py --verify .
python scripts/fetch_upstreams.py --sources-only
.\bin\ps2-reloaded.exe --project . prepare-runtime-sources
.\bin\ps2-reloaded.exe --project . doctor
.\bin\ps2-reloaded.exe --project . build "C:\Games\your-game.iso"
.\bin\ps2-reloaded.exe --project . verify GAME_ID
.\bin\ps2-reloaded.exe --project . run GAME_ID
```

Local tests verified the Mac ZIP's ad hoc signature. Opening the downloaded
ZIP under Gatekeeper still needs verification. If macOS blocks it because
it lacks notarization, confirm the source and SHA-256 and follow Apple's
guidance. You can also [build from a checkout](../../README.en.md#development-checkout-setup).
[Apple Support](https://support.apple.com/en-us/102445).

Developer ID and notarization apply to channels that require them.
[Preview checklist](master-plan.md#approved-technical-preview-scope).

## Packaging and release history

Pushing to `main` triggers general CI and macOS packaging. The Windows
workflow also runs when the batch changes paths covered by its filter.
Linux and Windows can build candidates with native GS as the default
profile through a manual run. Each run keeps its artifacts under the commit
SHA. Release acceptance requires a verified delivery revision and the M6
and M7 criteria. [GitHub runs](https://github.com/eventanilha82/ps2-reloaded/actions).

| Package | Initial architecture | Native GS backend | Local candidate | Earlier CI artifact |
|---|---|---|---|---|
| macOS | ARM64 / Apple Silicon | Metal | [`e6ae57f` ZIP](../evidence/macos-arm64-bootstrap-retry-c1262.json) | [`9fcb76b` base CLI ZIP](https://github.com/eventanilha82/ps2-reloaded/actions/runs/49416265700) |
| Windows | x86_64 | Direct3D 12 | [`e6ae57f` ZIP](../evidence/windows-x86-bootstrap-aligned-c1264.json) | [`9fcb76b` ZIP](https://github.com/eventanilha82/ps2-reloaded/actions/runs/49416265516) |
| Linux | x86_64 | Vulkan | [`e6ae57f` TAR.GZ](../evidence/linux-x86-bootstrap-aligned-c1263.json) | [`9fcb76b` TAR.GZ](https://github.com/eventanilha82/ps2-reloaded/actions/runs/49416265382) |

All three local packages from `e6ae57f` contain the same 1,535 tracked files
and pinned GS source, with resources for each backend and license notices for
each Rust target.
[Inventory of all three candidates](../evidence/windows-x86-bootstrap-aligned-c1264.json).

C1235 rebuilds the ARM64 ZIP with the VIF fix from `039a439`. Isolated
extraction verifies all 5,641 files, the ad hoc signature and VIF recipe
repair. The extracted CLI passes 74 fixture cases and matches all 2,496
bytes. With the pinned dependencies prepared, the extraction also passes
the synthetic MFIFO test in Metal at 1× and 2×, matching all 784 expected
bytes at each scale. The MFIFO verifier compares filesystem identities to
accept equivalent Unicode spellings of the ISO name.
[C1235](../evidence/macos-arm64-vif-package-c1235.json) ·
[C1236](../evidence/macos-arm64-package-metal-mfifo-c1236.json).

C1260 uses the CLI from the same ZIP to refresh both retail profiles with
the corrected VIF. Each game repeats its cycle count in Metal at 1× and 2×.
In fresh processes, GoW I loads the Athens balcony save and GoW II loads
The Hand Cavern slot 10, written by PCSX2. The test cards stay intact.
[C1260](../evidence/macos-arm64-retail-save-reopens-c1260.json).

C1270 uses the standard producer and an isolated extraction to check the
Metal host's audio pacing clock. Both CLI-built runtimes reopen cached
profiles at 1×/2× and load the test saves. The window tests use the runners
built by this engineering ZIP, identified by its base revision and source
diff digest. [C1270](../evidence/macos-metal-package-pacing-c1270.json).

The `e6ae57f` ARM64 ZIP completes bootstrap after a dependency download
failure. The test uses a fresh extraction on the prepared Mac and local Git
mirrors with external networking blocked. The retry prepares all three pinned
commits and reuses the first checkout. The launcher and GS/Metal inputs match
C1235. After bootstrap, the CLI builds the synthetic
MFIFO ISO and matches all 784 expected bytes in Metal at 1× and 2×, with
the cache and card preserved. [C1262](../evidence/macos-arm64-bootstrap-retry-c1262.json).

The C1263 Linux TAR.GZ uses the same 1,535 tracked files as the `e6ae57f`
ARM64 ZIP. A diskless Debian amd64 installation verifies all 1,636 files and
repairs the CLI. Upgrading from C1238 preserves the save and cache markers.
Bootstrap recovers from a failure at the second local Git mirror and verifies
all three pinned commits. On Debian amd64 under Rosetta, the synthetic MFIFO
ISO matches all 784 expected bytes in Vulkan/Lavapipe at 1× and 2× with
dummy audio.
[C1263](../evidence/linux-x86-bootstrap-aligned-c1263.json).

C1264 builds the Windows x86_64 ZIP from `e6ae57f` with MSVC in an offline
VM. The incremental build reuses the C1244 launcher with the same SHA-256.
In a clean VM, the CLI opens without elevation, and extraction and repair
verify all 1,643 files. Upgrading from C1244 rejects the mixed manifest,
reopens the predecessor after restoring its manifest, and preserves the
save and cache markers. The package selects Direct3D 12 by default.
[C1264](../evidence/windows-x86-bootstrap-aligned-c1264.json).

On Windows x86_64 under QEMU TCG, the MFIFO probe from the earlier C1244 ZIP hit
the 360 s build deadline in C1257 and the 900 s diagnostic deadline in
C1259. The first attempt linked the discovery executable and left an empty
log. The second stopped before linking. Direct3D 12/WARP acceptance at
1× and 2× remains open for the current package.
[C1257–C1259](../evidence/windows-x86-warp-build-deadline-c1259.json).

C1265 authenticates the current ZIP and upgrades an installation in the
prepared VM. The monitor stops the VM during Direct3D 12 component
verification after new host swapouts, before the MFIFO probe starts.
[C1265](../evidence/windows-x86-warp-host-memory-c1265.json).

C955 rechecks all three candidates and compares their sources with main
through `82ac8a7`. The changes cover documentation and one cleanup line
in a Unix Rust test. Native GS records the hash of the whole file. The
Windows generator also includes that file in its adapter hash. Both hashes
change and affect build identity. C955 used the `9160551` packages.
[Source comparison and receipts](../evidence/native-delivery-source-scope-c955.json).

C960 rebuilds the `5e4574b` macOS ARM64 ZIP and verifies the 5,388 files
in its manifest. The isolated offline installation passes repair and
five VU1 cases with a synthetic ISO. GoW I and II build from their ISOs
and complete four 1,500-frame cached reopens at Metal 1× and 2×, headless
with test audio. EE cycles and GS counters match C838. The three builds
record the source hash identified in C955. The test uses a prepared Mac
and ad hoc signing.
[C960 package and validation](../evidence/macos-arm64-delivery-package-c960.json).
In C1000, an offline upgrade from `9160551` to the same ZIP rejects a
mixed-manifest installation and preserves seven cache and state files by
SHA-256 and modification time. The synthetic profile reopens at
47,185,922 cycles before and after the upgrade. The current CLI passes
the timeout and incremental build controls on Metal.
[C1000](../evidence/macos-arm64-aligned-cli-c1000.json).
In C1016, a fresh extraction of the same ZIP exercises the ordinary CLI
offline with a synthetic ISO. `build`, `verify`, `run`, `refresh-runtime`
and `compile-vu` pass headless with GS disabled and test audio. A new
process verifies the expected EE RAM values after the incremental build.
The cache, executable and save marker retain their hashes and modification
times during reopening. The VU fixture was compiled separately after the
bundled smoke stopped. [C1016](../evidence/macos-arm64-ordinary-cli-c1016.json).

C967 builds the Linux x86_64 TAR.GZ from the same `5e4574b` revision.
Debian amd64 under Rosetta verifies 1,362 files, repairs the CLI in a
clean offline installation, and upgrades from `67a9c62` with the markers
intact. All 29 synthetic CRT cases match the C891 stops, registers, and
states on Vulkan/Lavapipe with test audio.
[C967](../evidence/linux-x86-aligned-delivery-c967.json).

C972 extracts that TAR.GZ in offline Debian and builds GoW I and II from
their ISOs. Each game reopens from cache at 1× and 2× and completes 600
headless frames per run on Vulkan/Lavapipe with SDL dummy. Cycles and GS
counters match C839, and the test cards and inventory stay intact.
[C972](../evidence/linux-x86-aligned-retail-c972.json).

C974 builds the `5e4574b` Windows x86_64 ZIP with MSVC in an offline VM.
A separate clean VM opens the CLI without elevation, verifies 1,369 files,
repairs the truncated launcher and upgrades an installation of `274537b`.
Both cache and save markers retain their hash, size, and modification time.
In a prepared VM, the same ZIP builds and runs the VU1 fixture on
Direct3D 12/WARP. The cached run stops at the eight-frame limit at 1×,
matches all 1,504 mailbox bytes and records zero interpreted VU1 calls.
The test uses dummy audio.
[C974](../evidence/windows-x86-aligned-delivery-c974.json).

In C984, the ZIP builds GoW I and II from the read-only ISOs. All four
headless runs complete 300 frames at 1× and 2× with Direct3D 12/WARP and
SDL dummy. Each title preserves cycles and GS qword counts across both
scales, with zero GS errors and zero interpreted VU1 calls. The receipt
collected after shutdown verifies process cleanup, cards, and cache
files. [C984](../evidence/windows-x86-aligned-retail-c984.json).

All three `10aa92c` candidates pass extraction, CLI startup, repair and update
from `cf6e5a4`. On the prepared Mac, the ZIP passes dependency bootstrap
and builds GoW I and II from the ISOs with a new cache for each game.
The four headless starts from cache at 1× and 2× complete 1,500
frames with zero GS errors and preserve both cards. The same launcher
also reopens the `7b1b50f` caches.
[Receipts for all three packages](../evidence/native-packages-10aa92c.json) ·
[GoW ISO builds on Mac](../evidence/macos-metal-retail-cold-c761.json) ·
[Earlier cache reuse](../evidence/macos-metal-retail-reopen-c760.json).

The Linux TAR.GZ from `10aa92c` prepares dependencies and builds both
GoWs from their ISOs in offline Debian amd64 under Rosetta. Each profile
passes `verify --native-gs` and reopens from cache at 1× and 2× for 600
headless frames with Lavapipe and dummy audio.
[C765 evidence](../evidence/linux-x86-aligned-retail-c765.json).

In the offline Windows x64 VM, a rebuilt MSVC launcher uses the extracted
`10aa92c` ZIP inputs. The build registers GoW I from the ISO, passes
`verify --native-gs`, and reopens from cache at 1× and 2× for 300 headless
frames with D3D12/WARP and dummy audio.
[C779 evidence](../evidence/windows-retail-warm-reopen-c779.json).

The `67a9c62` ARM64 ZIP and Linux x86_64 TAR.GZ pass extraction, repair
and update from earlier revisions. The packaged CLI builds and runs the
synthetic ISO on Metal and Vulkan/Lavapipe. The ARM64 ZIP includes a
launcher signed ad hoc. The TAR.GZ was tested in offline Debian amd64
under Rosetta.
[Mac C785](../evidence/macos-arm64-current-cli-c785.json) · [Linux C786](../evidence/linux-x86-current-cli-c786.json).

The same ARM64 ZIP from `67a9c62` builds GoW I and GoW II from their ISOs
in a fresh extraction on the prepared Mac. The offline bootstrap reuses
the pinned dependencies. The CLI verifies both profiles and reopens each
game from cache at 1× and 2×. The four 1,500-frame runs repeat C761's
cycles and GS counters with Metal and dummy audio. The test cards are
preserved. [C798 evidence](../evidence/macos-metal-retail-current-c798.json).

The ARM64 ZIP from `7eff77c` includes the C808 CRT correction. In a
fresh extraction on a prepared Mac, offline bootstrap prepares the
dependencies and the CLI builds the synthetic CRT ISO. All 24 modes
and five controls reproduce the `SMODE1` values in Metal 2×. The
verifier rejects the truncated launcher. Reapplying the ZIP restores
the cached boot with the same cycles and preserves five profile
files, the card, and the marker.
[C816 evidence](../evidence/macos-metal-crt-package-c816.json).
In C817, the same ZIP builds GoW I and II from their ISOs in a fresh
extraction on the prepared Mac. The four headless cached boots at 1×
and 2× each complete 1,500 frames. Cycles, GS counters, and interpreted
VU1 calls repeat C798. Both test cards are preserved.
[C817 evidence](../evidence/macos-metal-crt-retail-c817.json).

The same Linux TAR.GZ from `67a9c62` builds GoW I and II from their ISOs
in an offline Debian amd64 VM. The CLI verifies both profiles and
reopens each game from cache at 1× and 2×. The four 600-frame runs
repeat the C765 cycles and GS counters on Vulkan/Lavapipe with dummy
audio. The test cards are preserved.
[C795 evidence](../evidence/linux-x86-retail-package-c795.json).

C820 builds the `23fe790` Linux x86_64 TAR.GZ with the `SetGsCrt`
recipe in a Debian VM under Rosetta. Upgrading from `67a9c62` rejects
the mixed installation and preserves the save and cache markers.
A second clean Debian amd64 guest, with no writable disk or network,
verifies 1,242 files, opens the CLI, and repeats the truncated launcher
repair. [C820 evidence](../evidence/linux-x86-clean-current-c820.json).
In C821, the extracted CLI builds the synthetic CRT ISO. Vulkan/Lavapipe
at 2× confirms `SMODE1` in the guest and GS state across 24 modes and five
controls. The installed inventory passes verification after the run.
[C821 evidence](../evidence/linux-x86-vulkan-crt-c821.json).
In C822, that installation builds GoW I and II from their ISOs and
verifies both profiles. The four 600-frame headless boots at 1× and 2×
repeat the C795 cycles and counters with Vulkan/Lavapipe and dummy audio.
Both test cards and game caches remain intact.
[C822 evidence](../evidence/linux-x86-current-retail-c822.json).

The Windows x86_64 ZIP from `67a9c62` builds with MSVC and has 1,212
verified files. Its CLI passes first launch, repair of a truncated
executable and upgrade from `10aa92c` in a clean offline Windows Server
2022 VM. The test rejects a mixed installation, restores the predecessor,
and preserves the save and cache markers. The same ZIP's CLI registers a
synthetic ISO in a prepared VM and reopens its cache for eight frames with
Direct3D 12/WARP and dummy audio.
[C784 package](../evidence/windows-x86-current-package-c784.json) · [ISO execution](../evidence/windows-x86-current-vu-c784.json).

In C801, the `67a9c62` ZIP's CLI builds GoW I from its ISO with fresh
game state and prepared native dependencies. After verifying the
profile, it reopens the cache at 1× and 2×. Both headless runs complete
300 frames on Direct3D 12/WARP with dummy audio, zero GS errors and a
preserved test card. GoW II passes inspection. After the CLI announces
AOT recompilation, the monitor stops the VM when free space on the Mac
falls below 8 GiB. The GoW II build, final CI and physical acceptance
remain open.
[C801 evidence](../evidence/windows-retail-zip-c801.json).

C826 builds the `274537b` Windows x86_64 ZIP with MSVC offline. On clean
Windows Server 2022, the CLI opens without elevation or the MSVC
redistributable. All 1,255 managed files pass inventory verification after
repairing the truncated executable. The update from `67a9c62` rejects a
mixed installation, restores the predecessor, then applies the new ZIP
with the save and cache markers preserved.
[C826 evidence](../evidence/windows-x86-clean-package-c826.json).

In C834, the same ZIP's CLI builds and verifies the VU1 fixture in a
VM with prepared dependencies and a verified GS source tree. The cached
profile reopens in Direct3D 12/WARP with dummy audio. It reaches the
eight-frame limit and reproduces the 1,504 reference bytes with zero
interpreted VU1 calls. The GS reports zero qwords and primitives.
[C834 evidence](../evidence/windows-x86-prepared-warp-c834.json).

C837 builds the `7c5a694` extraction module with MSVC. Cold preparation
validates the 2,934-file tree from the C826 source archive and removes
the temporary extraction directory. The proof uses the corrected
preparation example. The distributed CLI still needs this revision.
[C837](../evidence/windows-gs-source-extraction-c837.json).

C829 uses the same ZIP to recompile GoW I and II from read-only ISOs.
GoW I completes 300 frames at 1×. GoW II completes 300 frames at both 1×
and 2×, with matching guest cycles and its memory card preserved. All
three boots use WARP and dummy audio with zero GS errors or interpreted
VU1 calls. The VM process probe times out before starting GoW I at 2×.
[C829](../evidence/windows-x86-aligned-retail-c829.json).

C852 reopens GoW I at 2× from the same Windows ZIP cache. The runner
completes 300 frames with the same cycles and GS qwords as 1×. The
guest disk confirms the CLI exit despite the missing exit code in
the outer PowerShell wrapper. [C852](../evidence/windows-x86-aligned-gow1-scale-c852.json).

C830 builds the `274537b` ARM64 Metal ZIP from the same revision as the
C826 Windows ZIP. The rebuilt launcher matches the C816 bytes. A fresh
extraction on the prepared Mac verifies 5,274 files and builds a synthetic
ISO with pinned dependencies and networking blocked. The AOT run reproduces
the 1,504 VU1 reference bytes with GS/Metal active. Repairing the truncated
launcher preserves the cached boot cycles, five AOT files, a test marker
and the card.
[C830 evidence](../evidence/macos-metal-aligned-package-c830.json).

C851 checks project selection, discovery limits, frame counts, and
scale on the same ZIP. With process observation enabled, the repeated
matrix confirms native process exit at the 3 s timeout.
[C851](../evidence/macos-metal-aligned-cli-c851.json).

In C838, the same ZIP's CLI builds GoW I and II from their ISOs in a fresh
offline extraction. Four cached boots at 1× and 2× complete 1,500 frames
each in Metal with dummy audio. They reproduce the C817 cycles and
counters with zero GS errors and zero interpreted VU1 calls. Both test
cards and the cache files retain their hashes and modification times.
[C838 evidence](../evidence/macos-metal-aligned-retail-c838.json).

C841 upgrades the prepared `67a9c62` installation with the C830 ZIP.
The verifier rejects the mixed manifest. After applying the upgrade, the
synthetic profile reopens in Metal with the same 47,185,922 cycles. The
five AOT files, test card, and marker retain their hashes and modification
times. [C841 evidence](../evidence/macos-metal-aligned-upgrade-c841.json).

C831 builds the Linux x86_64 `274537b` TAR.GZ from the same revision as
both local ZIPs. The rebuilt ELF matches the C820 bytes. The update from
`67a9c62` rejects a mixed installation and preserves the save and cache
markers. A second clean Debian amd64 guest with no persistent disk verifies
1,248 files and reopens the CLI after repairing the truncated executable.
Both guests run under Rosetta with networking blocked.
[C831 evidence](../evidence/linux-x86-aligned-package-c831.json).

C839 uses the C831 TAR.GZ CLI to pass all 29 CRT cases and build GoW I
and II from their ISOs in offline Debian amd64. All four cached boots at
1× and 2× reach the 600-frame limit with Vulkan/Lavapipe and dummy
audio. Cycles and GS counters match C822. The package inventory, test
cards, and each game's cache verify after execution.
[C839 evidence](../evidence/linux-x86-aligned-retail-c839.json).

C849 reopens both C839 profiles in X11 windows and confirms stereo PCM
at the virtual ALSA sink. Both boots reach the 900-frame limit, close
their windows, and preserve profiles and cards. The runtime audio queue
reports 160 and 165 underruns during this test under VM load.
[C849 evidence](../evidence/linux-x86-aligned-window-alsa-c849.json).

All three `9fcb76b` CI packages passed inventory verification after download.
CI runs a synthetic ISO on Vulkan/Lavapipe on Linux and D3D12/WARP on Windows.
First launch and repair passed in clean offline VMs running Debian amd64
and Windows Server 2022 x64. Each VM preserved its synthetic save and cache
markers. The Windows virtual audio device played a test tone. Both
package upgrades from `7d01324` to `9fcb76b` passed in CI.
[Package and VM receipts](../evidence/m7-x86-clean-vms-9fcb76b.json).

The local Metal ZIP from `7b1b50f` has 5,168 files and passes in a
fresh APFS extraction on a prepared Mac. The synthetic ISO covers build,
resume, incremental update with cancellation, and repair of the partial
executable. The upgrade from `9fcb76b` to `7b1b50f` rejects the mixed
installation and resumes the synthetic cache with the same cycle count,
hashes and modification times for the seven protected files. The GS/Metal
runner built by the ZIP reproduces all 1,504 bytes across five VU1 MAC and
STATUS cases through AOT. GoW I and GoW II build from their ISOs and reopen
from cache at 1× and 2×. Each headless boot completes 1,500 frames with
zero GS errors and zero interpreted VU1 calls. The test cards are preserved.
All 11 Mach-O binaries pass strict signature verification.
The package is ad hoc signed. The attended GoW II session at 2× used
the `9fcb76b` ZIP. Clean Mac installation and Apple trust remain open.
[Metal ZIP evidence](../evidence/macos-metal-vu-package-c704.json) ·
[Attended session](../evidence/macos-metal-9fcb76b-attended.json).

The `cf6e5a4` Metal ZIP passes APFS extraction, CLI startup and executable
repair by reapplying the archive. Verification covers 5,171 files, and
repair preserves the synthetic save and cache. The 13 inventory changes
since the `7b1b50f` ZIP are documentation changes. The signed ARM64
launcher and pinned Metal inputs have the same hashes.
[C708 receipt](../evidence/macos-metal-matched-revision-c708.json).

The local `ba454f3` Vulkan TAR.GZ contains 1,143 verified files. Executable
repair preserves the bytes and modification time of the synthetic save
marker. In a fresh extraction on Debian amd64 via Rosetta, the synthetic
ISO passes build, resume, CLI options and virtual X11 windows, using
Lavapipe and dummy audio. The runner matches the 1,504 bytes from the five
VU1 cases. GoW tests on this TAR.GZ and validation with physical GPU and
audio remain open. [Vulkan TAR.GZ evidence](../evidence/linux-x86-vu-package-c705.json).

The `cf6e5a4` Vulkan TAR.GZ passes extraction, CLI startup and executable
repair in offline Debian amd64. Verification covers 1,145 files, and
repair preserves the synthetic save marker. The 12 inventory changes
since `ba454f3` are documentation changes. The ELF launcher and pinned
Vulkan inputs have the same hashes.
[C709 receipt](../evidence/linux-vulkan-matched-revision-c709.json).

The `cf6e5a4` Windows x86_64 ZIP was built with MSVC on offline Windows
Server 2022. Verification covers 1,152 files and the PE32+ AMD64
launcher. A clean Windows VM without build tools or the MSVC
redistributable confirmed CLI startup and repair while preserving two
synthetic save and cache markers. A separate test confirmed a 750 Hz
tone on the virtual audio output. Game execution with this ZIP and
physical hardware acceptance remain open. [C707 receipt](../evidence/windows-d3d12-matched-revision-c707.json).

Each package delivers the framework. The user points it at their ISO;
preparation identifies format/edition, reports known coverage and builds
EE/VU AOT with the target runtime/GS. The ISO stays accessible for game data.
Initial preparation needs a C++ compiler and dependencies; later launches
reuse the build, with persistent saves kept separately.

The current interface is CLI. Graphical ISO selection and automatic dependency
preparation are product work still to deliver. The generic flow uses automatic
profiles for unregistered titles; known profiles add metadata/options.
[M8](master-plan.md#m8--generalization) applies this same flow to a
third retail game.
A CLI existing on a target does not qualify its game, GS or package.

## CPU, GPU and system requirements

| Target | GS candidate requirements | Tested environment |
|---|---|---|
| macOS | Apple Silicon (ARM64) with Metal. The GS/Metal package dylibs require macOS 27.0 or later. | Apple M4 with 24 GB of unified memory, macOS 27.2.1. [Metal package](../evidence/macos-metal-c4ed8b1-candidate.json) · [Dylib minimum](../evidence/macos-metal-pinned-inputs.json) |
| Linux | x86-64 CPU with SSE4.1, glibc 2.34 or later for the CLI. Vulkan 1.1 GPU and driver with swapchain support for windowed output. | Debian 12 x86-64 in CI. In the ARM64 VM, Debian x86-64 user space ran through Rosetta. Both used Vulkan/Lavapipe. [GoW I/II in the VM](../evidence/linux-x86-retail-local-vm.json) |
| Windows | x86-64 CPU with SSE4.1. Direct3D 12 GPU and driver, feature level 11_0 (12_0 for Intel GPUs in release builds). | Windows Server 2022 x64 in CI and in a VM, with D3D12/WARP. [GoW I](../evidence/windows-x86-gow1-local-vm.json) · [GoW II](../evidence/windows-x86-gow2-local-vm.json) |

The first build from an ISO uses the target's native C/C++ tools and caches
the game binaries. The [build guide](development.md#generic-identification-and-builds)
lists the tools. Later launches reuse the cache.

### Windows and Linux reference hardware

- To validate 1× and 2× after compiling the game, start with **8 GB of RAM**,
  a **Core i5-10400** and a **4 GB GeForce GTX 1650**. Use Direct3D 12 on
  Windows and Vulkan on Linux with the NVIDIA driver. This configuration is
  a starting point for validation. Minimum RAM and frame rates still need
  measurement on a physical PC. [Intel CPU](https://www.intel.com/content/www/us/en/products/sku/199271/intel-core-i510400-processor-12m-cache-up-to-4-30-ghz/specifications.html) · [GeForce GPUs](https://www.nvidia.com/en-au/geforce/graphics-cards/compare/) · [Vulkan driver](https://developer.nvidia.com/vulkan-driver)
- Use an **8 GB GeForce RTX 5060** as the reference for measuring 4× internal
  scale and 4K output (3840 × 2160). Measure the two options separately and
  record FPS and frame times for each game.
  [NVIDIA specifications](https://www.nvidia.com/en-us/geforce/graphics-cards/50-series/rtx-5060-family/)

During GoW II gameplay in Rhodes at 2×, `vmmap` reported a physical footprint
of about 441 MiB for the game process on Mac, with a 661 MiB peak. In a
4 GiB Linux VM, the `f96a410` CLI reopened GoW I and II at
1×/2× from cache with Lavapipe and test audio. First-build memory use, total
system memory and physical GPU performance still need separate measurements.
[Measurements and scope](../evidence/host-memory-observations.json)

## Scratch space for local VM validation

On macOS, reserve the working directory before generating the VM disks.
Use the returned path for the writable overlay, temporary media and raw
output. Repeating the same command reuses the directory and checks the
remaining budget. Keep the base disk, ISOs and persistent saves in their
original locations.

```sh
case_dir=.work/m7-closeout/local-windows-current
mkdir -p "$case_dir"
scratch=$(python3 -B scripts/validation_scratch.py reserve "$case_dir/scratch.json" \
  --budget-mib 12288 --reserve-mib 18432)
```

Write the proof ZIP to the case directory when collecting the result.
After the VM shuts down, `retire` checks the ZIP and open handles, moves
the directory to the Trash on the same volume, and records the bytes moved.
Wait for that receipt before reopening the case.

```sh
python3 -B scripts/validation_scratch.py retire "$case_dir/scratch.json" "$case_dir/proof.zip"
```

### Recreate the validation VMs

- **Windows x86_64.** Use the Windows Server 2022 Standard Evaluation
  media (build 20348) and x86_64 QEMU from UTM 5.0.8. The C826 recipe checks
  the media by SHA-256, installs offline in a 40 GiB virtual disk,
  and creates disposable overlays for build and consumption. The recorded
  replays use four vCPUs and 6 GiB of RAM.
  Run the CLI without elevation in the clean guest. To repeat game
  recompilation, prepare MSVC and the pinned archives in the build
  guest and use the C829 replay with the source ISOs and test cards.
  [Build and clean guest](../evidence/windows-x86-clean-package-c826.json) ·
  [GoW recompilation](../evidence/windows-x86-aligned-retail-c829.json).
- **Linux x86_64.** Use Debian amd64 through Rosetta in the ARM64 Linux
  guest. C831 points to `workbench.py prepare` to recreate the environment
  from pinned inputs. The candidate TAR.GZ opens and repairs in a second
  clean guest. For window and test audio observation, use X11, Lavapipe,
  and C849's virtual ALSA output.
  [Debian recipe](../evidence/linux-x86-aligned-package-c831.json) ·
  [Window and virtual ALSA](../evidence/linux-x86-aligned-window-alsa-c849.json).

Keep the packages, receipts, source ISOs, and saves. Move disposable
overlays to the Trash once the VM has exited and its proof is verified.

## Shared candidate contract

`scripts/check.sh` runs the same source validator used by package builders:
local references, synthetic identities, CI pins and exclusion of private
data are checked before building. Versioned reports use relative paths;
actual logs and artifacts remain private.
[Scope and regression](../evidence/package-source-validation.json).

C578 verifies files and license notices in the three candidates after
extraction to temporary directories on the Mac. The installed verifier
accepts a persistent marker, rejects an incomplete notice and passes
the installation again after the notice is restored. End-user host
qualification remains pending. [Candidate inventories](../evidence/native-package-inventory-c578.json).

`python3 scripts/package_framework.py` builds a candidate for the current host;
it does not cross-compile. Cargo receives an explicit target and the packager
selects the executable from that same directory. `package_common.py` shares
publishable payload copies, target-resolved notices, SHA-256 and verification.
`package_macos.py` retains schema1 and ad hoc signing.
The CLI build remaps the checkout path in Rust diagnostics. The packager
checks the newly built executable bytes before archiving it.

Linux produces TAR.GZ and a shell wrapper; Windows produces ZIP and uses
`bin/ps2-reloaded.exe --project .` from the extracted installation. Schema2
binds ELF64/PE32+ x86_64 to the target backend. The Linux inventory checks
POSIX modes; Windows checks the read-only attribute without certifying ACLs.
Linux `readelf` records libraries/interpreter/ABI versions; Windows
`llvm-readobj` records PE imports. These reports do not certify a complete
library closure on a clean machine.

The Windows producer requests static linkage of the MSVC C runtime into the CLI
and checks PE imports. The `ea78738` ZIP passes `--version` and `--help` in an
offline Windows Server 2022 x64 VM without installing the redistributable.
[Windows first launch](../evidence/windows-clean-launch-2022.json) ·
[Artifacts for all three targets](../evidence/native-packages-ea78738.json).

In the prepared, offline VM, the CLI from the `f96a410` ZIP registers GoW I
and II from their ISOs and verifies the profiles. Each game reopens from its
cache and stops at the 300-frame limit at both 1× and 2×, headless on
D3D12/WARP with dummy audio.
[GoW I](../evidence/windows-x86-package-f96a410-retail-gow1-vm.json) ·
[GoW II](../evidence/windows-x86-package-f96a410-retail-gow2-vm.json).

A separate test uses the same GoW I cache in the CLI's default window mode.
The log confirms Win32, 120 frames at 1×, D3D12/WARP and dummy audio.
[Win32 test](../evidence/windows-x86-package-f96a410-retail-gow1-win32.json).

GoW II reaches its Win32 menu from the `f96a410` cache and stops normally
at 600 frames at 1×. In the offline Windows VM, the runner opens 48 kHz
WASAPI on a virtual device. QEMU's WAV contains a signal in the observed
foreground interval, and the audio queue records 138 underruns.
[Window and virtual audio](../evidence/windows-x86-package-f96a410-retail-gow2-wasapi-completion.json).

In the offline Linux VM, verification checks 960 files extracted from the
`f96a410` TAR.GZ. The CLI verifies and reopens both GoW caches in its
default windowed mode. Each game completes 900 frames at 1× with
Vulkan/Lavapipe and presents image
content in a 960×720 X11 window. ALSA delivers PCM to a virtual consumer
paced at 48 kHz. The queue records 156 underruns in GoW I and 155 in GoW II
in this environment. [Video, audio and reproduction](../evidence/linux-x86-package-f96a410-retail-window.json).

Check the extraction before preparing dependencies:

```sh
python3 scripts/package_framework.py --verify .
python3 scripts/fetch_upstreams.py --sources-only
python3 scripts/package_framework.py --verify-installed .
```

On Windows use the installed Python. `--sources-only` fetches the three pinned
open-source checkouts; it does not prepare compilers, SDL or GS dependencies.
The initial build still needs the documented native tools and dependencies.
The base candidate remains available. On Linux and Windows, producers can
build a native GS package with `package_framework.py --gs-source-archive
PCSX2_ARCHIVE --dependency-archives DIRECTORY`. The inventory binds the
shipped archives to the pins and shader revision. Installed verification
rejects leftover archives in the GS source directory after package or inventory
changes. Use the SHA-256 obtained from the distribution channel to confirm
package authenticity. The Metal package retains
its [separate flow](#packaged-gsmetal-inputs).

Use the `build.game_id` returned by `build-gs` in place of `GAME_ID` to
verify the profile and open the game in a window at 2×.
On Linux, run these commands from the extraction with native tools installed.
In packages with the previous selection, `build ISO` requires the
wgpu-native static library. The Linux bootstrap prepares the inputs for
`build-gs` below. The [candidate with native GS as the default](#candidate-with-native-gs-as-the-default)
uses those inputs for `build ISO`. [C1032](../evidence/linux-x86-cli-routes-c1032.json).

```sh
python3 scripts/package_framework.py --verify .
./scripts/bootstrap.sh --dependencies-only
./ps2-reloaded build-gs auto share/gs-source/pcsx2-source.tar.gz --iso /path/to/game.iso
./ps2-reloaded verify GAME_ID --native-gs
./ps2-reloaded run GAME_ID --native-gs --scale 2
```

On Windows, run these commands from the extraction in a PowerShell session
with the x64 MSVC environment. The build uses `clang-cl`, CMake, Ninja, Python
and Git for Windows with Bash.
The launcher uses `tar.exe` from the Windows system directory to extract
the pinned GS and dependency archives, including ZIPs.

```powershell
python scripts/package_framework.py --verify .
python scripts/fetch_upstreams.py --sources-only
.\bin\ps2-reloaded.exe --project . prepare-runtime-sources
python scripts/package_framework.py --verify-installed .
.\bin\ps2-reloaded.exe --project . build-gs auto share/gs-source/pcsx2-source.tar.gz --iso C:\Games\game.iso --dependency-archives share/gs-source/dependencies
.\bin\ps2-reloaded.exe --project . verify GAME_ID --native-gs
.\bin\ps2-reloaded.exe --project . run GAME_ID --native-gs --scale 2
```

CI generates and extracts the candidate outside the checkout under a path
with spaces and Unicode, verifies the inventory and executes the extracted
CLI. The proof covers help, version, inspection of an owned ISO, public source
preparation and doctor, tamper/extra-file refusal and preservation of an owned
card marker. Generation and basic CLI consumption passed on all three hosts.
On Linux, the owned-ISO gate also passed: fresh in-package dependencies,
preserved CLI without a Rust build, EE/VU AOT, Vulkan at 1×/2×, virtual X11 and
whole-state continuation. Five cached files retained SHA/mtime; six GS states
and measured guest cycles matched the source-checkout control. This profile
uses installed development tools, Lavapipe and dummy audio. On Mac, the
GS/Metal package also completes GoW I ISO→AOT→run,
incremental VU, refresh and cache with consumer processes denied checkout
access. SDL/recompilers are prepared in the external installation; CMake and
Ninja reuse copies of installed versions without a Rust build. Whole state,
PCM, cycles and images from two input sequences match retained references.
Card/marker persist through updates and cached 1×/2× boots; ZIP/receipt and
received copy are verified. [Mac proof and limits](../evidence/macos-native-consumer.json).
Retail games on Linux and Windows, clean-host installation and physical
hardware retain separate criteria.
[Artifacts, revisions and limits](../evidence/framework-packages.json).

The Windows gate takes `--source-archive` and `--dependency-archives` to
produce the ZIP. The extraction provides the GS, pinned GS/SDL archives,
CLI and scripts to the consumer. `--windows-proof-driver`, `--vcvars` and
the Job supervisor remain CI instruments. The public build prepares
GS/SDL/recompilers with installed x64 MSVC. Both mixers
follow the same flow, with Win32/dummy audio and WARP. New dependency
checkouts retain LF bytes through command-local Git options; global
configuration and existing checkouts remain intact. For Windows tools,
Rust uses native short directory aliases when provided by the volume;
executable basenames and original files remain the same. Outputs that do
not yet exist retain their names below the corresponding existing directory.
This does not enable 8.3 names on the volume or remove limits in tools without
long-path support: without aliases, a shorter installation path may be
needed. The CI profile uses a local disk; UNC paths and clean installation
retain separate acceptance.

Windows GS/SDL sources extract under `sources/<16 hex>/src`. The preparation
lock protects the full archive SHA-256, which is checked before extraction.
The extracted tree passes the same full verification on reuse. The longest
FreeType header path in the `2a10dd4` log drops from 265 to 205 UTF-16 units
under this layout at the same install location.
[Failure and path control](../evidence/windows-dependency-source-paths.json).

The Windows ZIP at `3983c6a` passed that stage and stopped in SDL. Ninja
reported `path too long` again when compiling two Direct3D objects with
`/showIncludes`. The shared Windows configuration makes `clang-cl` write
dependency files, following upstream CMake. The local control compiled C
and C++ COFF objects, recorded a header with a 327-byte path in Ninja, and
rebuilt both objects after changing the header.
[Evidence](../evidence/windows-clang-depfiles.json) ·
[Upstream CMake rule](https://github.com/Kitware/CMake/commit/ed0f48e79bd7cffe1fcc18cc6b8539219f14f6d6).

The `909d48d` ZIP cleared SDL. The `lib.exe` tool could not open a GS
static library object. The reconstructed absolute path has 261 UTF-16 units,
including CMake's `build` directory. The Windows component now uses
`.work/gs/<slot>/build`, giving the same path 246 units at the test
location. The slot remains bound to the full SHA-256 and locked during the
build. CI at `552ad17` cleared the GS library step.
[CI evidence](../evidence/windows-gs-component-path.json) ·
[Win32 path limits](https://learn.microsoft.com/en-us/windows/win32/fileio/maximum-file-path-limitation).

The first AOT build from the `552ad17` ZIP reached CMake's compiler test,
where `rc.exe` reported `RC1109` while writing `manifest.res`. The
Windows stage now uses `.work/win-aot/<slot>`, with 16 SHA-256 digits
in the directory name and the full identity recorded inside. Exclusive
creation refuses a collision before touching the existing stage. At
the test location, the output drops from 267 to 219 UTF-16 units. CI
at `8fa50bb` cleared the stage and qualified the ZIP.
[AOT stage evidence](../evidence/windows-aot-stage-path.json).

The Windows ZIP at `c4ed8b1` passed on Direct3D 12/WARP with an owned ISO
and the `web-recomp` and `pcsx2` mixers. The extracted CLI passed project,
scale, frame and deadline options. With `pcsx2`, `compile-vu` and
`refresh-runtime` retained RAM and cycles and cut interpreted VU1 calls
from 1 to 0. The test closed the process tree after cancelling the rebuild.
The received pair passed SHA-256, receipt, PE32+ AMD64 and 942-file
inventory checks. [Verified Windows package](../evidence/windows-x86-package-c4ed8b1.json).

The Linux native-consumer gate uses `scripts/package_smoke.py --work NEW_DIRECTORY
--source-archive PCSX2_ARCHIVE --dependency-archives DIRECTORY`. The producer
reads `shaderc-source.tar.gz` from that directory. The extraction provides both
pinned archives. `bootstrap.sh --dependencies-only` verifies and prepares the
packaged Shaderc and prepares the other pinned open dependencies. An owned ISO without a title
profile goes through EE/VU discovery, AOT, registration, execution at 1×/2×
and virtual X11. Runner, ELF, origin, receipt and AOT archive must retain
SHA/mtime across cached openings. Snapshots use the registered runner and its
resources; they do not demonstrate gameplay saves, campaigns or physical
audio/GPU behavior. The immutable inventory and persistent marker are checked
again at the end. Actual results of this gate are recorded separately from
base package generation.

Linux CI uses independent checkout and extracted-package jobs with the same
pins and 40 minutes each. The package job prepares inputs in its own consumer
and logs each step's start, time limit and duration. The supervisor supplies
the exit code when available. At `c4ed8b1`, the package job passed in
26 min 47 s with Lavapipe, virtual X11 and dummy audio. `compile-vu`
and `refresh-runtime` preserved RAM and cycles and cut interpreted VU1
calls from 1 to 0. The received pair passed SHA-256, receipt and
935-file inventory checks.
[Linux CI time budget](../evidence/linux-package-ci-budget.json) ·
[Verified Linux package](../evidence/linux-x86-package-c4ed8b1.json).

CI uses disposable x86_64 VMs. The Linux job installs dependencies and
Rust in a Debian container on the Ubuntu VM. The Windows job uses MSVC,
LLVM and the other tools in the Windows Server 2022 image. Each job starts
with a fresh extraction and builds the runner from the synthetic ISO.
Linux uses Vulkan/Lavapipe and virtual X11. Windows uses Direct3D 12/WARP
and Win32. Both use dummy audio. This
acceptance covers these environments. Installation on user machines,
retail games and physical GPU/audio retain separate proofs.
[GitHub-hosted runners](https://docs.github.com/en/actions/concepts/runners/github-hosted-runners).

The `c4ed8b1` TAR.GZ passed with GoW I and II in a local VM on the M4.
The Linux kernel is ARM64 and Debian x86_64 runs through CPU translation.
After setup, the offline VM rebuilt both games from the read-only retail
ISOs. The CLI reopened each game from cache at 1× and 2× on Vulkan/Lavapipe
with headless output and dummy audio.
[Local proof](../evidence/linux-x86-retail-local-vm.json).

The recovery test uses the same archive as an already prepared installation.
A short copy leaves a partial launcher, and the verifier in the clean
extraction confirms the rejection. Reapplying to the parent directory
restores the managed package. Before and after, the CLI verifies and opens
the same runner for eight frames. The mounted card, a persistent marker and
the five AOT cache files retain their SHA-256 and mtime.

To reapply the same package, close the game processes, check the archive
against the distribution SHA-256 and verify a separate extraction. The
installation folder must have the same name as the root inside the archive.
Extract over the installation's parent directory using `tar -xzf ARCHIVE -C PARENT
--no-same-owner` on Linux or `python -m zipfile -e ARCHIVE PARENT` on Windows. Check
the installation with `package_framework.py --verify-installed` from the
clean extraction. The procedure passed on a prepared Mac and on CI with
the Linux TAR.GZ at `3983c6a`. With the Windows ZIP at `c4ed8b1`, the test
reopened both mixers on WARP and kept 13 profile, card and marker files.
[C422 recovery](../evidence/native-installation-recovery.json) ·
[Linux CI recovery](../evidence/linux-x86-package-3983c6a.json) ·
[Windows CI recovery](../evidence/windows-x86-package-c4ed8b1.json).

To qualify a cross-revision migration, prepare a disposable installation
of the old revision with an owned ISO, an existing memory card and a
registered native profile. Use both delivery pairs, archive and receipt,
on the same platform:

```sh
python3 scripts/package_recovery_smoke.py --previous OLD_PAIR --candidate NEW_PAIR \
  --project TEST_INSTALLATION --receipt BUILD_GS_JSON --marker MARKER \
  --work NEW_DIRECTORY
```

On Windows, also pass `--supervisor` with the x86_64 build of the
`supervised_command.exe` example. The test confirms the revisions of both
pairs, refuses a new managed file that collides with existing content and
checks refusal of a mixed manifest. It applies the inventory changes,
reopens the previous runner and compares cycles, card, marker and AOT cache.
Keep the profile and marker inside the disposable installation. Place the
marker outside the game's state directory and the logs outside both
delivery pairs.
On ARM64, `a39a28c` → `7746dc8` added 13 managed files and replaced 16.
The same Metal runner stopped at eight frames with identical cycles
before and after. Portable controls exercise file collisions and retirement
with Linux TAR.GZ and Windows ZIP.
[C424 migration](../evidence/native-package-upgrade.json).

To prepare a disposable predecessor profile from its delivery pair, use
`scripts/package_smoke.py --upgrade OLD_PAIR NEW_PAIR --work NEW_DIRECTORY`.
The CLI shipped in the predecessor builds the owned ISO. The check uses the
same runner and memory card before and after applying the second package.
On Windows, also pass the x64 `--vcvars`, `--windows-proof-driver` and
`--supervisor` inputs. The `ci` workflow accepts a manual upgrade test
when `upgrade_platform` selects `linux-x86_64` or `windows-x86_64`.
Enter two space-separated `RUN/ARTIFACT/ARCHIVE_SHA256` references in
`upgrade`, starting with the predecessor. The Windows job prepares the
supervisor and exercises both mixers on D3D12/WARP.

The Linux TAR.GZ migrates from `552ad17` to `c4ed8b1` in an x86_64 VM
with Vulkan/Lavapipe. The test rejects a mixed manifest and observes eight
frames and 40,402,403 cycles when reopening the cached runner headless at
1×. Seven items retain their SHA-256 and mtime, including the card and cache.
[Linux migration](../evidence/linux-x86-package-upgrade-c4ed8b1.json).

The Windows ZIP migrates from `8fa50bb` to `c4ed8b1` in an x86_64 VM with
Direct3D 12/WARP. The test rejects a mixed manifest and restarts both mixers
headless at 1×, with eight frames and 40,402,403 cycles per run. Thirteen
items retain their SHA-256 and mtime, including both cards, both caches and
the marker. All four runs confirm the same WARP adapter used during setup.
[Windows migration](../evidence/windows-x86-package-upgrade-c4ed8b1.json).

The VM migrations use an owned ISO and dummy audio. User-host installation,
the two GoW games, and physical GPU and audio retain separate acceptance.
[Delivery criteria](#delivery-criteria).

### Candidate with native GS as the default

Add `--default-native-gs` when packaging with the pinned GS inputs. On
macOS, use `scripts/package_macos.py` with `--gs-source-archive` or
`--gs-input-package`. On Linux and Windows, use `scripts/package_framework.py`
with `--gs-source-archive` and `--dependency-archives`.

The `scripts/package_smoke.py --default-native-gs` test exercises incremental
updates and repair through the ordinary CLI. On Mac, pass `--gs-input-package`
with the Metal inputs from a verified extraction. In Linux and Windows CI,
select `native_default` on a manual run. The receipt identifies the selected
profile. Hosted execution of the final candidate is pending.

After package setup, `build ISO` identifies the game and uses the target
system's GS with the bundled inputs. `verify GAME`, `run GAME`,
`compile-vu GAME RECORDINGS`, and `refresh-runtime GAME` use the same native
profile. The game ID is returned in `build.game_id`. `doctor` reports the
selected profile. On macOS, this candidate's bootstrap prepares the sources
without downloading wgpu-native.

`--legacy-gs` selects the previous Web Recomp profile. To rebuild it on
macOS, also prepare the pinned library with `python3 scripts/fetch_upstreams.py`.
The legacy profile retains its own receipt and uses the same ELF-based card
identity. An artifact imported from Web Recomp can still be reopened. To
update it, use `--legacy-gs` for the update and import it again with
`build-gs`, or build the ISO directly in the candidate. Packages built
without `--default-native-gs` and source checkouts retain their previous
selection. Release adoption depends on M6 and M7 acceptance.

The ARM64 ZIP `677d06f` passes extraction, offline bootstrap, and repair
with ad hoc local signing. On an owned ISO, `build`, `verify`, `run`,
`compile-vu`, and `refresh-runtime` use the Metal profile. Reopens run
headless at 1× with test audio. The verifier rejects a truncated launcher.
Reapplying the ZIP restores the executable and preserves seven cache and
persistence files by SHA-256 and mtime.
[C1054](../evidence/macos-native-default-cli-c1054.json).
C1059 runs ordinary `verify` and `run` before and after reapplying the same
ZIP in the repair test. Both replays with Metal and `web-recomp` complete
eight frames and 40,402,403 cycles, with the cache and card intact.
[C1059](../evidence/macos-package-default-recovery-c1059.json).

C1114 replaces package `5e4574b` with `677d06f` in the same prepared
offline macOS ARM64 installation. The verifier rejects a mixed manifest.
The manual upgrade preserves both test cards, five cache files per game,
and one marker by SHA-256 and mtime. Both GoWs reopen in Metal at 2× with
matching cycles and GS counters after 1,500 frames.
[C1114](../evidence/macos-native-default-retail-upgrade-c1114.json).

C1122 produces an ARM64 ZIP from clean `main` at `7b4de2a`, reuses the
pinned C1054 Metal inputs and includes the VIF pointer fix. The 5,533-file
inventory, ad-hoc signature and setup in a fresh extraction pass. Both
profiles recompile the same synthetic ISO and run eight frames using
Metal and the legacy software renderer.
[C1122](../evidence/macos-paired-cli-c1122.json).

C1123 reopens the GS/Metal artifacts from both updates in a fresh
extraction of the same ZIP with its runtime dependencies. The default
`verify` and `run` select the relocated receipts, preserving executable
hashes, card data and the installation inventory. The six synthetic
replays complete eight frames at 1×, 2× and 4×, headless with dummy audio.
[C1123](../evidence/macos-metal-updated-replay-c1123.json).

C1127 verifies the upgrade from C1122 to the ARM64 ZIP of `b644383` at
the same installation path. The verifier rejects an overlay that leaves
the previous VIF patch in place. Reapplying the intact ZIP preserves
1,200 files across the two Metal profiles, including AOT and cards.
In a separate extraction on the same prepared Mac, the CLI builds and
runs the VIF stop fixture through `--legacy-gs`. All 800 bytes match
across 14 observations, with `PS2_GS=off` and SDL dummy.
[C1127](../evidence/macos-vif-stop-package-c1127.json).

C1132 builds the ARM64 ZIP from a clean `bfd82b3` checkout. In a separate
extraction, all 5,545 managed files match and the CLI passes ad hoc
signature verification. Upgrading and repairing from C1127 preserves
1,200 files and verifies both GS/Metal caches. The extracted CLI runs
the VIF error fixture through `--legacy-gs` and matches all 1,600 bytes.
[C1132](../evidence/macos-vif-error-package-c1132.json).

C1136 packages the Metal wait fix in the ARM64 ZIP from `b8cb4dd`.
Extraction verifies all 5,549 files and the ad hoc signature. Upgrading
C1132 at the same path preserves 1,200 private files across both GoWs.
The verifier rejects an overlay with the old Metal header and accepts
the repair from the intact ZIP. The installed CLI refreshes both runners
through the default `refresh-runtime` path using the registered AOT inputs
and the package sources. Six headless Metal boots at 1×, 2× and 4× each
complete 600 frames and preserve the cards. The surface fixture built in
the installed copy reproduces all three C1135 snapshots.
[C1136](../evidence/macos-metal-drawable-package-c1136.json).

The Linux x86_64 TAR.GZ of `677d06f` opens and passes repair on a clean,
in-memory Debian amd64 guest. Upgrading from `67a9c62` preserves the save
and cache markers. In a separate test on prepared Debian under Rosetta,
the ordinary commands build, verify and run the owned ISO with Vulkan/Lavapipe.
SIGINT preserves the profile and retrying compiles the recorded VU program.
The repaired package reopens from cache and runs in a virtual X11 window.
[C1055](../evidence/linux-native-default-cli-c1055.json).

C1128 restores the Linux test environment with Debian 12.15 amd64 under
Rosetta, offline and with the test system in RAM. The C1055 control TAR.GZ
matches all 1,446 files, refuses the truncated CLI and reopens after repair,
preserving both save and cache markers.
[C1128](../evidence/linux-diskless-preflight-c1128.json).

C1134 builds the Linux x86_64 TAR.GZ from `bfd82b3`, the same revision as
the C1132 ARM64 ZIP. Clean offline Debian verifies all 1,519 files, rejects
the truncated CLI and reopens after repair, preserving both save and cache
markers. Upgrading from `67a9c62` preserves two synthetic markers on the
prepared Debian guest. There, the packaged CLI builds the synthetic ISO,
retries `compile-vu` after cancellation and refreshes the runtime on
Vulkan/Lavapipe. Reapplying the archive preserves seven cache and
persistence files, and the fixture runs in virtual X11 with SDL dummy.
[C1134](../evidence/linux-x86-delivery-package-c1134.json).

C1137 builds the Linux x86_64 TAR.GZ from `b8cb4dd`, the same tree as the
C1136 ARM64 ZIP. Clean Debian verifies 1,523 files and repairs the
truncated CLI. On prepared Debian, upgrading C1134 at the same path
rejects the old Metal header and accepts repair from the intact TAR.GZ.
The Linux executable has the same SHA-256 as in C1134. The synthetic ISO
matches cycles and the RAM hash at 1×, reopens at 2× and 4×, and runs in a
virtual X11 window. The test uses Vulkan/Lavapipe and SDL dummy and
preserves eight profile files, including the AOT archive and card.
[C1137](../evidence/linux-x86-metal-aligned-c1137.json).

The macOS ARM64 ZIP and Linux x86_64 TAR.GZ from `5726095` carry the same
VIF1 MFIFO patch. The ZIP test upgrades the previous installation,
rejects the stale patch, reapplies the ZIP and rebuilds the runtime
from the packaged sources. The Metal result goes from 110 divergent
bytes to all 784 matching. Both GoWs reopen at 1×, 2× and 4×. At 2×,
the Hydra and Rhodes replays cover 8,100 frames and match the C1139
captures, PCM and final states. On clean Debian, extraction verifies
1,528 files. Reapplying the package restores the truncated CLI and altered
patch and preserves the save and cache markers. On prepared Debian,
the TAR.GZ builds the synthetic ISO and matches the same 784 bytes in
headless Vulkan/Lavapipe at 1× and 2× with dummy audio.
[ARM64 ZIP](../evidence/macos-mfifo-package-c1140.json) ·
[Linux TAR.GZ](../evidence/linux-mfifo-package-c1141.json).

The ARM64 ZIP from `266d241` carries the depth fix into the Metal
component built by the extracted installation. Strict verification
passes for the launcher and signed package dependencies. The test
detects a changed Metal recipe and restores it by reapplying the ZIP
while preserving the save marker. The default CLI updates both GoWs
and verifies their cards. GoW I loads *The Path to the Oracle* from
the menu and GoW II resumes Rhodes. Updating the cache through the same
CLI with `compile-vu` cuts interpreted calls from 2,608 to zero when
loading the balcony save. The replay preserves cycles, the whole state,
18 captures and the card. The test uses ad hoc signing and dummy audio.
[C1150](../evidence/macos-metal-alpha-package-c1150.json).

C1056 uses an extraction of the TAR.GZ from `677d06f` to verify and reopen the
GoW I and GoW II caches built by `5e4574b`. The CLI preserves six cache
and persistence files per game and repeats the cycles and counters in
four headless reopens at 1× and 2×.
[C1056](../evidence/linux-retail-default-cache-c1056.json).

C1057 builds the Windows x86_64 Direct3D 12 ZIP from `677d06f`.
On clean, offline Windows Server 2022 x64, the test verifies all 1,453
files and reopens the CLI after repairing the truncated executable. The
upgrade from `5e4574b` rejects a mixed manifest, restores the previous
manifest and reopens the earlier installation before applying the new ZIP.
The test preserves the save and cache markers. In the first WARP trial
under QEMU TCG, the initial build reaches the 900 s test deadline.
[C1057](../evidence/windows-native-default-package-c1057.json).

C1063 repeats the test from the same ZIP in a prepared offline VM with a
fresh state directory. The ordinary CLI builds the synthetic ISO and
verifies its Direct3D 12/WARP profile. `compile-vu` resumes after cancellation
and `refresh-runtime` registers another runner. The three eight-frame
runs retain identical cycles and RAM. Interpreted VU1 calls drop from
one to zero. The memory card and save marker are preserved. The test
uses dummy audio. [C1063](../evidence/windows-native-default-warm-c1063.json).

C1187 builds the new Windows x86_64 ZIP on an offline Windows Server
2022 x64 guest from `266d241`, the same source revision as the ARM64
ZIP and Linux TAR.GZ. The producer reopens the PE32+ AMD64 CLI after
repair and preserves its two persistence markers. After the guest
shuts down, the host verifies the ZIP and all 1,548 inventory entries.
Clean consumer and D3D12/WARP execution are separate checks. [C1187 build](../evidence/windows-x86-offline-producer-c1187.json).

A separate Windows x64 VM boots from the clean foundation. An offline
account without elevation opens the CLI and reopens it after repairing
a 128-byte truncated launcher. During the upgrade from `677d06f`, the
previous CLI reopens with its restored manifest. The new CLI opens after
applying the changed and added files and the new manifest. Both persistence
markers keep their hashes, sizes and timestamps. The VM presents the Microsoft Basic Display
Adapter. WARP execution and physical audio have separate checks. [C1187 clean VM](../evidence/windows-x86-clean-consumer-c1187.json).

In the D3D12/WARP trial of ZIP `266d241`, the Direct3D 12 component builds.
The 360 s limit stops SDL2 compilation at step 187 of 276, before AOT
generation and the first frame. Offline inspection preserves the trial disk
and records a resume path using the same ZIP and probe. The disk space
requirement still prevents that resume.
[C1187 diagnosis](../evidence/windows-x86-warp-offline-diagnosis-c1187.json).

Windows ZIP qualification now requires the MFIFO fixture in D3D12/WARP
through the extracted CLI. The probe builds the owned ISO and checks all
784 bytes, the stop reason and the effective scale at 1× and 2×. CI keeps
the probe receipts and logs in a separate artifact from the ZIP. The same
probe passed in Metal and Vulkan/Lavapipe on the `5726095` packages.
Windows execution remains pending in CI for the delivery revision.
[C1145](../evidence/native-package-mfifo-gate-c1145.json).

## Local macOS candidate

In a development checkout, `python3 scripts/package_macos.py` builds the CLI,
checks ARM64 and system dependencies, applies an ad hoc signature and writes
a ZIP to `dist/`. The `package.json` inventory records every file's SHA-256
and permissions, source revision, local modifications and licenses.
Verification checks integrity against that inventory; authenticity requires
obtaining the ZIP digest through a trusted channel.

The GS/Metal ZIP from `aeb6436` passed after a fresh extraction on an ARM64
Mac. The own ISO completed discovery, EE/VU AOT, 1×/2× boots, whole-state
resumes at 1× and controlled failure when Metal is unavailable. Build and
boots ran with network and checkout reads denied. The timeout test observed
processes on the host using the same extracted CLI and runner. All 4,783
files passed verification before and after use. The package is ad hoc signed.
Installation on another Mac, physical window and audio behavior and hosted
distribution retain separate acceptance.
[C170 isolation](../evidence/macos-c170-consumer.json) ·
[Adapted cache controls](../evidence/macos-stock-bootstrap-consumer.json).

The local PS2 Reloaded 0.1.0 candidate runs on macOS ARM64. The GS/Metal ZIP
and receipt at `c4ed8b1` pass `scripts/package_candidate.py --verify`.
A fresh extraction builds the owned ISO, reopens it at 1×/2×, exercises
`compile-vu` and `refresh-runtime`, and recovers from a partial launcher
copy while preserving the card, marker and five AOT files. The proof uses
native Metal headless with dummy audio. The ZIP uses ad hoc signing.

The same CLI builds GoW I and II with fresh state. Each title completes
1,500 frames at Metal 1× and 2× with identical cycles across scales.
Builds and boots use the extraction with checkout and network access
denied. Original ISOs and cards are intact. Campaigns, physical audio and
sustained performance keep separate criteria.
[Package and GoW runs](../evidence/macos-metal-c4ed8b1-candidate.json).

A fresh extraction of the `4890034` Metal ZIP uses pinned inputs on a prepared
Mac and builds GoW I and II with network and checkout access denied. Each game
reopens from cache for 1,500 frames per scale at 1× and 2×. In the 2,640-frame
Metal 2× replays, `compile-vu --native-gs` reduces interpreted VU1 calls to
zero at the Hydra (572,905) and Rhodes (29,686). Whole state, captures, PCM,
card and cycles match within each replay. The runs use headless Metal and
dummy audio. The ZIP uses ad hoc signing.
[Builds, updates and records](../evidence/macos-metal-4890034-candidate.json).

A disposable copy of `d2651f4` rejected a mixed inventory. Reapplying
the payload with `ditto` at the
same path restored the managed files. GoW I and II reopened with the same
AOT runners at Metal 1×/2×, retaining identical cycles and memory cards.
The automated migration test also verified the same move from `d2651f4` to
`2a10dd4` with an owned ISO and the same runner.
[C431 GoW upgrade](../evidence/macos-2a10dd4-upgrade.json) ·
[C440 migration control](../evidence/macos-metal-552ad17-candidate.json).

In the migration from `552ad17` to `c4ed8b1`, the prepared Metal installation
rejected a mixed manifest, replaced ten managed files and added four.
The same cached runner stopped at eight frames and 40,402,403 cycles in
headless 1× boots before and after. The card, marker and five AOT files
retained their SHA-256 and mtime.
[Current package migration](../evidence/macos-metal-package-upgrade-c4ed8b1.json).

A fresh installation of `d2651f4` acquired the pinned public inputs,
built GoW I and II with network access denied and ran
1,500 headless frames per scale at Metal 1×/2× with dummy audio. Both loaded
from cache with Homebrew and `/usr/local` blocked. The test Mac had Git,
Python and Apple's command line tools. Both ZIPs use ad hoc signing.
Installation on another Mac and Apple trust retain separate acceptance.
[C425 fresh installation](../evidence/macos-d2651f4-candidate.json) ·
[CHCR and IPU_CMD proofs](../evidence/macos-7746dc8-candidate.json).

After extracting into a writable folder:

```sh
python3 scripts/package_macos.py --verify .
bash scripts/bootstrap.sh --dependencies-only
./ps2-reloaded doctor
./ps2-reloaded inspect "/path/to/your-game.iso"
```

Bootstrap obtains only pinned open-source dependencies and prepares tools in
`.tools/`, `.cache/` and `.work/`. `--dependencies-only` preserves the prebuilt
CLI and requires no Rust/Cargo on the consumer installation. Git, Python 3.11+
and Xcode Command Line Tools must be available on the Mac. Local builds still
require storage, a compiler and the player's own game copy.

Bootstrap places each source checkout in its final folder after verifying
the pinned commit. If a download fails, restore the connection and rerun
the same command. If an older version left an incomplete checkout, the
error identifies the folder to move aside before retrying.

Repeat the proof in a fresh GS/Metal package extraction just after bootstrap.

```sh
python3 scripts/gs_iso_smoke.py --consumer-project . --cli bin/ps2-reloaded \
  --source-archive share/gs-source/pcsx2-source.tar.gz
```

The test generates its own ISO and verifies the original bootstrap compilers
while the build prepares the adapted pair.

Check the inventory before preparation: tools, builds and tests create
additional files. Do not relocate already built caches/receipts; they contain
absolute paths. Cards are persistent and must be preserved when updating.
[Persistence](memory-cards.md).

macOS keeps one execution copy per game, renewed and signed on each launch;
valid libraries are reused by identity. Logs/origins remain separate per
session. [Staging contract](development.md#macos-launch-staging).


The macOS candidate was also consumed with GoW II in an external installation
without prior AOT and with checkout access denied. Bootstrap prepared all
three pinned numerical sources; ISO→EE/VU AOT→GS/Metal, incremental VU, refresh,
format 27 snapshots and cached 1×/2× launches preserve results in matched
segments. The test uses installed tools; clean installation, listening/window
and FPS remain open. [GoW II scope](../evidence/macos-gow2-consumer.json).

## Verification after bootstrap

`--verify` requires an untouched extraction. After bootstrap, use:

```sh
python3 scripts/package_macos.py --verify-installed .
```

This mode checks hashes, modes and paths of the files declared in the
inventory. It rejects file and parent-directory links and retains the GS
source/shader checks. It does not traverse builds, caches, additional settings
or saves. Extra files are not certified; the inventory still does not replace
authenticating the ZIP through its distribution channel.

To overlay a version, extract it into a separate folder and retain the
existing installation path. With its processes stopped and the paths set
in `PS2_NEW_PACKAGE` and `PS2_INSTALLED_PACKAGE`, use:

```sh
python3 "$PS2_NEW_PACKAGE/scripts/package_macos.py" --verify "$PS2_NEW_PACKAGE" &&
python3 "$PS2_NEW_PACKAGE/scripts/package_macos.py" --verify-installed "$PS2_INSTALLED_PACKAGE" &&
ditto "$PS2_NEW_PACKAGE" "$PS2_INSTALLED_PACKAGE" &&
python3 "$PS2_INSTALLED_PACKAGE/scripts/package_macos.py" --verify-installed "$PS2_INSTALLED_PACKAGE"
```

The preflight stops this sequence if managed payload files have changed.
The overlay uses macOS `ditto`; `.work/`, `.cache/` and `.tools/` stay at the
same paths. The manual same-path procedure over intact payload is qualified; it is not
an automatic updater. [Scope](../evidence/macos-gs4-update.json).

The `338dd28` → `311863c` pair follows this procedure on the prepared
ARM64 Mac. The overlay preserves 16,248 private entries, including the
v27 AOT caches and both GoWs’ memory cards. Both CLIs use the same runners
at Metal 1×/2×. EE cycles match by title across eight headless boots with
1,500-frame limits. [C370](../evidence/macos-311863c-update.json).

The same-path update from `311863c` to `1f90a74` preserves 16,251
private entries, the v37 caches and memory card copies for both GoWs.
The eight boots use the same runners and match cycles by title and scale.
In a separate step, `refresh-runtime` builds runners that load the v37
checkpoints, complete the 300-frame test at Metal 2× and save in v47.
Repair also restores the intact payload after a test substitutes one
managed file from the previous version.
[C380](../evidence/macos-1f90a74-update.json).

An interrupted copy can leave files from two versions and fail the initial
installed check. To repair it, retain the intact incoming package in a
separate extraction, stop the installation's processes and reapply it at
the same path:

```sh
python3 "$PS2_NEW_PACKAGE/scripts/package_macos.py" --verify "$PS2_NEW_PACKAGE" &&
ditto "$PS2_NEW_PACKAGE" "$PS2_INSTALLED_PACKAGE" &&
python3 "$PS2_NEW_PACKAGE/scripts/package_macos.py" --verify-installed "$PS2_INSTALLED_PACKAGE"
```

Repair verifies the input and restores managed payload without requiring
the partial installation to pass its former preflight. Saves, tools and
AOT retain their existing paths. Actual interrupted copies and a write
failure were checked on the prepared Mac; GoW II opened from cache at
1×/2× after repair. Atomicity, automatic rollback, clean-machine and other
hosts retain their own acceptance. [Scope](../evidence/macos-update-recovery.json).

## Packaged GS/Metal inputs

To include the pinned GS source archive and the installed version's three
Metal shader libraries:

```sh
python3 scripts/package_macos.py --gs-source-archive "/path/pcsx2-original-source.tar.gz"
```

The packager checks revision/SHA-256 before compiling the CLI. Open sources
go to `share/gs-source/pcsx2-source.tar.gz`; the three `.metallib` files go to
`share/gs-metal/v2.8.2`. Headers, eight original dylibs and the six libraries'
notices go to `share/gs-macos`. Versions come from `pins.toml`;
`native/gs_wgpu/dependencies/macos/headers.json` pins the headers.
`package.json.native_gs` binds these files by SHA-256. The ZIP retains
adapter sources/licenses; each game's runner is built locally.

Use this command on an ARM64 Mac to build and qualify a candidate from a clean checkout.

```sh
python3 scripts/package_smoke.py --retain --work .work/m7-metal-proof \
  --source-archive "/path/pcsx2-original-source.tar.gz"
```

The producer extracts the ZIP outside the checkout, bootstraps the open-source
dependencies, and runs a synthetic ISO with the extracted CLI and GS archive.
The test checks whole-state resumes at 1×, actual CLI options, and process shutdown.
The local `--retain` receipt binds these results to the ZIP.
[ARM64 Mac package and consumption](../evidence/macos-metal-producer.json).

An extracted Metal package can also supply the producer's inputs:

```sh
python3 scripts/package_smoke.py --retain --work .work/m7-metal-repack \
  --gs-input-package "/path/to/ps2-reloaded-macos-arm64"
```

The producer checks the supplied installation's inventory and the current
checkout's pins. It reuses that package's GS archive, shaders, headers,
dylibs, notices, and CMake/Ninja. The CLI and source files come from the
current checkout. The same option works in `scripts/package_macos.py` to
build the ZIP. The inputs are available independently of Homebrew, a local
PCSX2 installation, and the Python environment used to prepare CMake/Ninja.
The producer still uses installed Rust, Python, and macOS development tools.

Five dylibs in the current set declare a macOS 27.0 minimum in their Mach-O
headers. That is the deployment floor of the producer's current GS/Metal inputs.
C189 blocks local input paths during production and checks all 4,008 files
by hash in the retained ZIP. A fresh extraction passes bootstrap, build,
1×/2× boots, and 1× whole-state resumes.
[Package proof and scope](../evidence/macos-metal-pinned-inputs.json).

The `e198d62` ARM64 ZIP passed in a fresh extraction on the prepared Mac.
The CLI uses the 4,008 pinned inputs to build a runner from a synthetic
ISO. The package passes full 1× restores and timeout cleanup. A second
synthetic ISO verifies all 192 EFU reads at Metal 1× and 2× in the
same extraction. The CLI is signed ad hoc.
Review of the ZIP and its bundled GS archive confirms zero occurrences of
the private checkout and local account paths.
[ZIP receipt](../evidence/macos-e198d62-candidate.json) ·
[Previous candidate, local evidence](../evidence/macos-5526f6f-candidate.json).

In new state directories outside the checkout, the same CLI recompiles the
GoW I and II ISOs and runs each title headless for 1,500 frames at Metal
1×/2×. The retail processes use the tools from the prepared extraction, with
the checkout and network denied. Installation on another Mac, physical audio,
and sustained performance have their own gates. [C215 runs](../evidence/macos-e198d62-candidate.json).

After checking the inventory and running bootstrap, opt-in consumption uses
the same CLI actions:

```sh
./ps2-reloaded build-gs auto share/gs-source/pcsx2-source.tar.gz --iso "/path/to/your-game.iso"
./ps2-reloaded verify GAME_ID --native-gs
./ps2-reloaded run GAME_ID --native-gs --scale 2
```

Replace `GAME_ID` with the `game_id` reported by inspect/build.

In new GS/Metal packages, Rust verifies the complete prefix before/after
building and CMake imports explicit paths without `pkg-config` or Homebrew
searches. Before linking the component/host, it prepares private signed
library copies with relative install names. CMake uses these copies during
discovery rounds too; their identity and directory bind the component cache.
Finalization audits the actual closure and reuses the same set beside the
runner with a relative rpath. The original prefix and input hashes remain
intact. Older packages and checkouts without this prefix retain their
installed-dependency path.

A present incomplete, altered or linked prefix is refused; a valid developer
installation cannot conceal the damage. Native packages also include
CMake 4.1.3 and Ninja 1.13.0, copied from installed distributions and pinned
by inventory. `bootstrap.sh --dependencies-only` verifies
`share/macos-build-tools` and stages private `.tools` copies without
fetching CMake/Ninja. The CMake binary, resources and notices travel with
the package; Git, Python 3.11+ and the Apple compiler/SDK remain prerequisites.
SDL and recompilers are built locally. Cached execution does not need
these build tools. Clean-source ZIP `28e176fc` completes both GoWs' first
builds in one extraction without previous per-title AOT, followed by
2,400-frame 1×/2× boots. Building GoW I preserves GoW II data and its cached
reopen; CMake work files have explicit deltas. Another Mac, broader
save/load, window/audio and performance retain separate acceptance.
[Build, cache and limits](../evidence/macos-fresh-install.json) · [GS inputs](../evidence/macos-gs-build-dependencies.json).

## Current qualification

Base candidates were built on their native hosts and extracted outside the
checkout. The extracted CLI runs version/help, prepares pinned sources,
reports tool availability and inspects an owned ISO. The proof preserves
inventory, permissions, a card marker and process ownership.
[Revisions, hashes and scope](../evidence/framework-packages.json).

| Target | Format | Current trust |
|---|---|---|
| macOS ARM64 | ZIP | Ad hoc signing |
| Linux x86_64 | TAR.GZ | Unsigned; libraries and ABI versions recorded |
| Windows x86_64 | ZIP | Unsigned; PE imports recorded |

The `ea78738` Windows CLI launched in the clean VM without the MSVC
redistributable. The build and runner retain their own dependency checks on
user machines. CI archives are delivery candidates.
[Windows first launch](../evidence/windows-clean-launch-2022.json).

The package smoke test removes its temporary installation on exit and keeps
validation logs and reports under `--work`. Use `--keep-consumer` when a
follow-up needs the same installation or cache. The result records its path
in `consumer_directory`.

`package_smoke.py --retain` keeps the archive and its producer receipt in a
fresh `dist/ci/` directory after the checks, requiring clean source. The
receipt binds revision, target, size, SHA-256 and proof scope. The macOS,
Linux and Windows workflows are configured to retain these two files for
seven days in GitHub Actions. Caches, states and cards stay outside the upload.
The inner archive preserves package permissions.

Use `python3 scripts/package_candidate.py --verify RECEIVED_DIRECTORY` from
a trusted source to check the two files. This verifies transport integrity;
after extraction, `package_framework.py --verify` checks inventory, permissions
and the native executable. Use the authenticated channel to bind SHA-256 to
the source revision.

C432 downloaded the macOS ARM64 artifact for `4d7ff89` from private CI,
matched GitHub's SHA-256 and verified the inner ZIP, receipt and 941 managed
files. The received CLI passed `--version`, `--help`, `doctor` and `inspect`
outside the checkout. `inspect` passed offline after acquiring the three
pinned public sources. This ZIP contains the baseline CLI. The GS/Metal
package retains its separate local qualification.
[C432 transport](../evidence/macos-hosted-candidate-4d7ff89.json).

For published revision `1c37c26`, the downloaded macOS and Linux artifacts
matched their respective SHA-256 values and passed extraction verification.
The macOS ZIP preserves all 1,508 files and the base CLI launches on ARM64.
The Linux TAR.GZ preserves all 1,490 files. CI builds and runs a synthetic
ISO with GS/Vulkan on Mesa software. It also repairs the installation
and reopens the preserved cache. Native GS remains opt-in in this package.
The Windows job for the same revision stopped at the CLI suite check.
[Hashes and scope](../evidence/hosted-native-packages-1c37c26.json) · [Linux CI](https://github.com/eventanilha82/ps2-reloaded/actions/runs/50953605530) · [macOS CI](https://github.com/eventanilha82/ps2-reloaded/actions/runs/50953605547).

The ARM64 ZIP `77ce2b8` passes bootstrap and a first build from a synthetic ISO
in a fresh extraction, with the checkout unavailable and networking disabled
after bootstrap. Cached runs reach eight frames at 1× and 2×. Resuming at 1×
preserves whole state. In a second extraction of the same ZIP, the CLI test
confirms that the child process stops at its deadline, and a manual repair
preserves the cache and test data.
[Hashes and scope](../evidence/macos-c165-consumer.json).

Same-path updates with AOT from both GoW games and persistent data have
their own qualification. Installation on another machine, broader updates,
games on other hosts and physical devices remain open.
[Earlier update](../evidence/macos-c60-update.json).

A fresh isolated extraction of the local Metal ZIP through C589 verifies
5,064 files, prepares the pinned public dependencies and runs an owned
ISO through the CLI. The incremental update preserves the RAM and cycles
covered by the test. Reapplying the ZIP repairs a truncated launcher and
preserves hashes and mtimes for seven cached and persistent files.
[C590](../evidence/macos-metal-c590-consumer.json).

The `f96a410` Linux TAR.GZ opens in a fresh offline Debian 12 amd64
userland via Rosetta. The 960-file check passes on extraction, detects a
truncated file and passes again after reapplying the same archive. The
two owned cache and save markers preserve their hashes.
[C591](../evidence/linux-x86-clean-first-launch-c591.json).

The C590 Metal ZIP also builds both GoW games from read-only ISOs with the
checkout and network blocked. The staged VIF1/MFIFO sources match the C589
hashes. Omitting `--spu2` records and runs `web-recomp` for both games. The
caches complete 1,500 headless frames at 1× and 2× with zero GS errors, zero
interpreted VU1 calls and preserved cards. Physical audio, window transitions
and campaign progress have separate acceptance criteria.
[C592](../evidence/macos-metal-c592-retail.json).

In offline Debian amd64 via Rosetta, the extracted `f96a410` CLI selects
`web-recomp` without `--spu2`. With an owned ISO on Lavapipe, the incremental
update passes after cancellation and all three eight-frame runs preserve
RAM, cycles and the test card. [C594](../evidence/linux-x86-default-spu2-c594.json).

The current-tree Linux TAR.GZ is built with Rust 1.100.0 in Debian amd64 via
Rosetta, offline throughout build and verification. The extraction verifies
all 1,041 files, opens version/help and diagnoses the missing runtime without
creating state. Reapplying the archive repairs the truncated README, reopens
the CLI and preserves the save marker. [C595](../evidence/linux-x86-current-package-c595.json).
The user confirms opening and repair from the console of an offline VM with
the same TAR.GZ. [C596](../evidence/linux-x86-interactive-c596.json).

The `bae1ffe` Linux CI TAR.GZ opens from a clean in-memory installation on
Debian 12.15 amd64 via Rosetta, with neither networking nor build tools.
C630 checks 1,066 file hashes, version, help and the missing-runtime
diagnostic. Truncating the binary to 128 bytes prevents launch and produces
a hash mismatch. Reapplying the same TAR.GZ in place restores the launcher
hash and launch while preserving the hash, size and mtime in seconds of the
synthetic save and cache markers. Installation on user machines retains its
own acceptance.
[C630](../evidence/linux-x86-ci-bae1ffe-clean-consumer-c630.json).

With the `7d01324` CI TAR.GZ, C677 repeats the first launch and repair in
the offline guest. All 1,106 files pass verification before and after
repair. Both CLI entry points reopen and the synthetic markers keep their
hashes, sizes and modification times. Installation and execution on physical
hardware retain their own acceptance.
[C677](../evidence/linux-x86-ci-7d01324-clean-consumer-c677.json).

Same-path migration from `f96a410` to C595 preserves hash and mtime for
seven cached and persistent files. The previous cache reopens for eight
frames on Vulkan/Lavapipe. The C595 CLI registers `web-recomp` when
`--spu2` is omitted and passes cancellation, VU update and refresh with an
owned ISO. [C598](../evidence/linux-x86-current-upgrade-c598.json).

C601 extracts the same C595 TAR.GZ at a new path and prepares the
installation offline with verified copies of the repositories and the three
EE numerical sources. The CLI compiles an owned ISO with freshly built
recompilers, verifies options and opens an X11 window on Vulkan/Lavapipe
with dummy audio. Final snapshots match between continuous execution and
resumption in a new process. The VM and all 64 processes with receipts
exit. The inventory still verifies 1,041 files. [C601](../evidence/linux-x86-current-cli-c601.json).

C606 builds GoW I and II from read-only retail ISOs in another extraction
of the C595 TAR.GZ, on Debian amd64 via Rosetta. The CLI registers
`web-recomp` with `--spu2` omitted and verifies both profiles. The caches
complete 600 frames at 1× and 2× with Vulkan/Lavapipe and dummy audio. All
four runs preserve the cards and record zero GS errors. The 305 producer
manifest paths outside `docs/` and `tests/` match the local source tree.
[C606](../evidence/linux-x86-current-retail-c606.json).

## GS/Metal libraries

`build-gs` prepares copies of the eight dylibs actually linked to native GS,
including transitive Brotli and SharpYUV. Installed versions, hashes and
notices are pinned in `pins.toml`; nothing is installed globally. The build
checks the real closure, refuses unknown/ambiguous dependencies and retains
the original developer files.

Copies use `@rpath`/`@loader_path`, receive ad hoc signatures and accompany
the runner in a directory identified by hash. The receipt verifies every
file and notice before execution. Preparation follows
[Apple guidance on relative references](https://developer.apple.com/documentation/xcode/embedding-nonstandard-code-structures-in-a-bundle).

The own fixture runs at 1×/2×/4× with Homebrew/GS-cache reads denied. A copy
outside the project also runs with origin and network blocked; signatures
and the eight libraries' instructions are checked. These probes use dummy
audio and no windows; they do not accept game fidelity or FPS.
[Evidence and limits](../evidence/macos-gs-libraries.json).

The default runtime and GS/Metal option retain separate contracts.
The GS4 package has local qualification with prepared dependencies; adoption,
clean-machine installation and trusted delivery remain open.

## Delivery criteria

The `d929ba5` ARM64 ZIP passes offline extraction, rebuilding and repair
on a prepared Mac. GoW I and II build from read-only ISOs. Four 1,500-frame
Metal boots at 1× and 2× match the C838 cycles, GS and VU1 counters. The
cards and caches remain intact. The replay is headless with dummy audio.
[C861](../evidence/macos-arm64-delivery-package-c861.json).

C867 migrates a prepared installation from `274537b` to `d929ba5`.
Verification rejects the mixed manifest. After the ZIP is applied, the
CLI reopens the synthetic cache with matching cycles and preserves seven
files, including the memory card. The same installation passes its option
and incremental update checks. [C867](../evidence/macos-arm64-delivery-consumer-c867.json).

The macOS ARM64 ZIP at `9160551` builds and reopens both GoW profiles
in Metal 1× and 2× from an isolated extraction on the prepared Mac.
The launcher matches the one in the `d929ba5` ZIP byte for byte and its ad
hoc signature passes strict verification. The upgrade from `d929ba5` to `9160551`
rejects a mixed manifest and preserves the synthetic fixture's card and
cache when reopened. The extracted CLI drains the native process group
with `--timeout 3` and retries the incremental build after an actual cancellation.
[C890](../evidence/macos-arm64-current-delivery-c890.json) ·
[C892](../evidence/macos-arm64-current-consumer-c892.json).

The `d929ba5` Linux x86_64 TAR.GZ passes upgrade from `67a9c62`. An offline
clean Debian amd64 guest with no persistent disk verifies 1,272 files and
reopens the CLI after repairing the truncated executable. A separate
Debian guest under Rosetta reproduces 29 synthetic CRT cases on
Vulkan/Lavapipe. [C864](../evidence/linux-x86-delivery-package-c864.json).

C866 builds GoW I and II from ISOs with the same TAR.GZ in an offline
Debian amd64 guest. Four headless boots at 1× and 2× complete 600 frames
per run on Vulkan/Lavapipe with dummy audio. The inventory, memory cards
and caches verify after execution.
[C866](../evidence/linux-x86-delivery-retail-c866.json).

C868 checks the CLI options and incremental cycle of the same TAR.GZ in
an APFS clone of the Debian VM. The inventory verifies after the tests,
and the guest shuts down before the disposable disk is retired.
[C868](../evidence/linux-x86-delivery-cli-c868.json).

C891 builds the Linux x86_64 TAR.GZ from `9160551`. The upgrade from
`67a9c62` rejects a mixed installation and preserves two test markers.
A fresh Debian amd64 guest with no persistent disk or network verifies
1,298 files and reopens the CLI after repairing the truncated launcher.
The prepared Debian extraction under Rosetta passes 29 synthetic cases
on Vulkan/Lavapipe. [C891](../evidence/linux-x86-current-delivery-c891.json).

C893 recompiles GoW I and II with the CLI from that TAR.GZ in the offline
Debian guest. The four cached boots complete 600 frames at 1× and 2× with
Vulkan/Lavapipe and SDL dummy audio. Cycles and GS counters match C839.
All eight command groups exit normally, and the test cards, caches and
installation inventory are preserved. [C893](../evidence/linux-x86-current-retail-c893.json).

C895 tests the CLI options and incremental AOT on the same Debian disk.
The CLI shuts down the runner group after `--timeout 3`. The interrupted
build resumes and reduces interpreted VU1 calls from one to zero, with
matching RAM and cycles across the qualified runs. All 31 process groups
from the two tests exit. The card and inventory pass the final check.
[C895](../evidence/linux-x86-current-cli-c895.json).

C889 builds the `9160551` Windows x86_64 ZIP with MSVC in an offline VM.
The PE32+ AMD64 CLI opens in a clean Windows Server 2022 x64 guest
without elevation or build tools and with no detected VC x64 redistributable.
The test verifies 1,305 files, repairs the truncated launcher and rejects
a mixed installation. Restoring the original `274537b` manifest lets the
previous installation verify and reopen its CLI. The managed upgrade
preserves the test markers and reopens the new CLI. In a separate offline
VM, the same launcher builds the VU1 fixture and reopens the cache on
D3D12/WARP. All five cases pass and the 1,504 mailbox bytes match. The
cached run completes eight headless frames with dummy audio and zero
interpreted VU1 calls.
[C889](../evidence/windows-x86-current-delivery-c889.json).

C894 uses the C889 ZIP CLI to inspect, build and verify GoW I and II in
fresh profiles in a prepared offline guest. All four cached launches
complete 300 frames with D3D12/WARP and SDL dummy audio. Each game's
cycles and GS qwords match across 1× and 2× and agree with C829/C852.
The test cards and read-only disks are preserved. The guest shuts down
normally and the recipe can recreate the VM.
[C894](../evidence/windows-x86-current-retail-c894.json).

The macOS candidate is signed ad hoc for local tests. A channel that requires
notarization needs Developer ID signing, Apple approval and verification of
the notarized package. The identity remains unavailable on this host.

The x86_64 packages pass installation and upgrade in CI VMs with an owned
ISO, software graphics and dummy audio. GoW I and II also launch in prepared
VMs with Vulkan/Lavapipe and D3D12/WARP. User-machine installation and
physical GPU and audio validation remain open.
[Linux](../evidence/linux-x86-retail-local-vm.json) ·
[Windows GoW I](../evidence/windows-x86-package-f96a410-retail-gow1-vm.json) ·
[Windows GoW II](../evidence/windows-x86-package-f96a410-retail-gow2-vm.json).

[Package evidence](../evidence/macos-package.json) ·
[Platforms and games](compatibility.md) · [Master plan](master-plan.md).
