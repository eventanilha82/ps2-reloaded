# CLI contract and coverage

[Português (Brasil)](../cli-validation.md) · **English**

The inventory follows [main.rs](../../crates/launcher/src/main.rs).
Evidence distinguishes syntax, host effects, owned PS2 execution and games.
Each result retains its revision and platform; global M7 coverage remains open.

At `9fcb76b`, the CLI extracted from the x86_64 packages passes the
synthetic ISO tests in CI, including incremental update and recovery.
Package launch and repair pass in clean offline VMs running Debian amd64
and Windows Server 2022 x64. [x86_64 receipts](../evidence/m7-x86-clean-vms-9fcb76b.json).

At `10aa92c`, the CLI from all three packages opens outside the checkout.
In a clean Windows Server guest, `--version` and `--help` work without
elevation. In Debian under Rosetta, repair restores the CLI and update
preserves the synthetic save and cache markers. On the Mac, the updated
installation also reopens the fixture from its GS/Metal cache.
[Receipts for all three packages](../evidence/native-packages-10aa92c.json).

The `67a9c62` macOS ARM64 and Linux x86_64 packages check the options
with the extracted CLI and the owned ISO. The four cases stop at 1, 5, 8
and 8 frames at 1×, 1×, 3× and 8×. Discovery compares one round with two
under a cap of three. The 3 s timeout ends the observed runner and its
process group. Both backends run headless with dummy audio.
[Metal](../evidence/macos-arm64-current-cli-c785.json) · [Vulkan](../evidence/linux-x86-current-cli-c786.json).

C851 repeats the CLI matrix shipped in the `274537b` ARM64 ZIP. Four
cases stop after 1, 5, 8, and 8 frames at 1×, 1×, 3×, and 8×. The test
compares one AOT round with two and observes the runner and its process
group exit after the 3 s limit. The cached profile and synthetic ISO stay intact.
[C851](../evidence/macos-metal-aligned-cli-c851.json).

The `d929ba5` packages repeat CLI startup and repair on macOS ARM64 and
Debian amd64. The Metal CLI builds GoW I and II and reopens both profiles
at 1× and 2×. The Linux CLI builds the synthetic CRT ISO. The
Vulkan/Lavapipe replay verifies 29 cases. The same Linux CLI builds both GoWs
with fresh state, verifies the profiles and reopens them at 1× and 2× for
600 frames per run.
[Metal](../evidence/macos-arm64-delivery-package-c861.json) · [Vulkan](../evidence/linux-x86-delivery-package-c864.json) · [GoWs on Linux](../evidence/linux-x86-delivery-retail-c866.json).

Both `d929ba5` packages also pass the CLI matrix with the synthetic ISO.
Four cases stop at 1, 5, 8 and 8 frames at 1×, 1×, 3× and 8×. The 3 s
timeout ends the observed runner and its group. The incremental cycle
cancels a started build, retries it and refreshes the runtime. RAM, cycles
and the memory card verify across boots in each environment. Metal uses
`pcsx2` and Vulkan/Lavapipe uses the default `web-recomp`. An additional
check with the corrected script and the ZIP's same launcher records
expected and observed exit codes of 1 for six invalid limits and one timeout.
[Metal](../evidence/macos-arm64-delivery-consumer-c867.json) · [Vulkan](../evidence/linux-x86-delivery-cli-c868.json).

At `9160551`, the extracted macOS and Linux CLIs repeat the synthetic
option matrix and incremental cycle. The 3 s timeout reaps the observed
runner group. Retrying the cancelled build takes interpreted VU1 calls
from one to zero while preserving RAM, cycles and the card. The Windows
CLI opens in a clean offline VM, with repair and upgrade verified. In a
prepared VM, the same Windows launcher builds and verifies the VU1 fixture
and reopens the D3D12/WARP cache, with zero interpreted calls over eight frames.
[Metal](../evidence/macos-arm64-current-consumer-c892.json) ·
[Vulkan](../evidence/linux-x86-current-cli-c895.json) ·
[Windows installation and WARP](../evidence/windows-x86-current-delivery-c889.json).

In C894, the same Windows ZIP passes `inspect`, `build-gs auto --iso`
and `verify --native-gs` on both ISOs. The `run --native-gs` command
reopens both profiles at 1× and 2× with `--headless --frames 300 --timeout 1200`
and D3D12/WARP. All ten commands exit with no remaining processes.
[C894](../evidence/windows-x86-current-retail-c894.json).

C984 repeats `inspect`, `build-gs auto --iso`, and `verify --native-gs`
for GoW I and II on the `5e4574b` Windows ZIP. The CLI reopens each
cache at 1× and 2× with `--headless --frames 300 --timeout 1200`. The ten
command receipts confirm process cleanup. [C984](../evidence/windows-x86-aligned-retail-c984.json).

On Windows x86_64, the extracted `67a9c62` CLI passes `build-gs auto --iso`,
`verify --native-gs` and `run --native-gs --headless --scale 1 --frames 8 --timeout 180`
with a synthetic ISO. Omitting `--spu2` selects `web-recomp`. The test uses
WARP and dummy audio in a prepared VM.
[Direct3D 12](../evidence/windows-x86-current-vu-c784.json).

With the same CLI, `build-gs auto --iso` registers GoW I with fresh game
state and prepared native dependencies. `verify --native-gs` passes and
`run --native-gs --headless --frames 300 --timeout 1200` reopens the cache
at 1× and 2× with `--scale`. C801 checks the stop reason, card and exit
of each process. GoW II passes `inspect`. The host free-space guard
stops the build after the CLI announces AOT recompilation.
[C801](../evidence/windows-retail-zip-c801.json).

In the `274537b` ZIP, `build-gs auto --iso` and `verify --native-gs`
pass with fresh profiles for both GoW titles. `run --native-gs` reopens GoW I
at 1× and GoW II at 1× and 2× at the 300-frame limit. The test process
probe times out before launching GoW I at 2×. The boots use WARP.
[C829](../evidence/windows-x86-aligned-retail-c829.json).

C852 reopens GoW I at 2× from the same Windows ZIP cache. The runner
completes 300 frames with the same cycles and GS qwords as 1×. The
guest disk confirms the CLI exit despite the missing exit code in
the outer PowerShell wrapper. [C852](../evidence/windows-x86-aligned-gow1-scale-c852.json).

| Surface | Checked effect | Remaining coverage |
|---|---|---|
| `--project`, `PS2RECOMP_PROJECT`, `--state-dir` | Mac, Linux and Windows confirm environment selection outside the project directory, explicit precedence and isolated state with the extracted CLI. All three hosts exercise Unicode paths. Default state has a process fixture. | Clean-host installation and game combinations. |
| `-h`/`--help`, `-V`/`--version` | Aliases in the shared CLI suite; ten snapshots and actual extracted package CLI execution. | Preserve the surface when adding modes/options. |
| `inspect ISO` | Generic/known identity, ELF, hashes, read-only input and malformed-metadata refusals. | Identity feeds the per-edition compatibility matrix. |
| `build ISO --frames N --rounds N` | The macOS `5e4574b` ZIP builds a synthetic ISO through the ordinary flow with a limit of two frames per round and a cap of two rounds. C1016 verifies reopening after `refresh-runtime` and `compile-vu`. The Linux TAR.GZ refuses the ordinary build because wgpu-native is absent. [C1016](../evidence/macos-arm64-ordinary-cli-c1016.json) · [C1032](../evidence/linux-x86-cli-routes-c1032.json) | Native adoption in the default command, an equivalent Windows check, and broader game coverage. |
| `build-gs GAME ARCHIVE --iso ISO --frames N --rounds N` | Owned discovery/AOT/registration on all three hosts. `auto` needs no title registration. Mac and Linux compare one round with convergence in two under a ceiling of three. Invalid bounds are refused before creating state. | Broaden commercial game coverage in direct mode. |
| `build-gs GAME ARCHIVE` | Mac AOT import with header binding, preserved ordinary build and separate artifact. | Import is not implemented on other hosts. |
| `build-gs --dependency-archives DIR` | The Windows ZIP CLI prepares GS/SDL from pinned sources. Missing inputs are refused before staging. The other hosts refuse the option. | Clean-host installation and game coverage. |
| `build-gs --spu2 MIXER` | Both mixers pass in Mac components and on the `bae1ffe` Windows ZIP with the owned ISO, D3D12/WARP and dummy audio. Omitting `--spu2` selects `web-recomp` on that Windows ZIP, on the `f96a410` and C595 Linux TAR.GZ archives with an owned ISO, and on the C590 Metal ZIP with both GoWs. An invalid mixer is refused before state creation. [C568](../evidence/macos-metal-default-spu2.json) · [C592](../evidence/macos-metal-c592-retail.json) · [C594](../evidence/linux-x86-default-spu2-c594.json) · [C598](../evidence/linux-x86-current-upgrade-c598.json) · [C625](../evidence/m7-bae1ffe-hosted.json) | Game audio and physical devices. |
| `run GAME --native-gs --headless --frames N --timeout S --scale N` | All three packages check frame limits of 1/5/8 and the default 1× scale. Mac/Linux exercise 1×/3×/8× and a 3 s deadline with POSIX groups. Windows exercises 1×/2×/3× and a 5 s deadline with a Job under both mixers. The tests confirm precedence under a conflicting environment and refusals before launch. | Physical window/audio/FPS and retail game scales/scenes. |
| `run GAME` | Ordinary path retained; manifest scale, integrity and launch staging have separate proofs. | Final acceptance after native GS adoption and per-platform coverage. |
| `verify GAME [--native-gs]` | Artifact hashes, architecture and GPU resources/libraries; corruption controls on all three hosts. | Keep verification aligned with future build origins. |
| `--legacy-gs` | In the `677d06f` ARM64 ZIP, `verify` distinguishes the two retail profiles for both GoWs and rejects a missing selected receipt. `run` reopens both Web Recomp caches at 1× and 2× for 300 headless frames. [C1097](../evidence/macos-retail-paired-legacy-selector-c1097.json) · [C1099](../evidence/macos-retail-legacy-reopen-c1099.json) | Sustained retail sessions. |
| `compile-vu GAME RECORDINGS`, `refresh-runtime GAME` | Without a selector, follow the package default profile. With `--native-gs --source-archive`, update in a separate stage. On Windows, also pass `--dependency-archives DIR` for the explicit selection. All three packages check VU 1→0→0, RAM/cycles and cancellation/retry with an owned ISO. The Windows ZIP uses `pcsx2` for this test. Both GoWs also have short Metal continuations. | Broader game coverage and distribution. [Owned ISO](../evidence/native-package-incremental.json) · [Windows](../evidence/windows-x86-package-8fa50bb.json) · [GoW I](../evidence/gow1-native-iso-lifecycle.json) · [GoW II](../evidence/gow2-native-iso-lifecycle.json) |
| `doctor` | Real states of the same caches on all three hosts; read-only inspection without preparation. | Broader distribution readiness and clean installation. |
| `prepare-runtime-sources` (hidden bootstrap) | Public acquisition/verification of pinned numeric sources in preparation flows. | Clean installation and final-package preparation coverage. |

In the ARM64 ZIP `677d06f`, the ordinary commands use the bundled GS
inputs. C1054 registers an owned ISO with `build`, reopens it with `run`,
records the interpreted VU1 program, and updates it through `compile-vu`
and `refresh-runtime`. SIGINT preserves the selected profile and retrying
reduces interpreted VU1 calls from one to zero. RAM, cycles and the card
match across the three runs. `verify` uses the native receipt and
`--legacy-gs` still requires a Web Recomp receipt.
[C1054](../evidence/macos-native-default-cli-c1054.json).

With the same ZIP, C1058 verifies and runs both GoW caches through the
ordinary GS/Metal flow. With a synthetic ISO, `--legacy-gs` reopens an
existing Web Recomp build, preserves its save marker and reaches `Exit`
with the reference EE values. [C1058](../evidence/macos-retail-default-cache-c1058.json).

In the C1114 macOS ARM64 upgrade, `verify` and `run` use `--native-gs`
with package `5e4574b`. After installing `677d06f` at the same path,
the ordinary commands select the same GoW I and II GS/Metal caches.
The four 1,500-frame boots at 2× preserve the test cards.
[C1114](../evidence/macos-native-default-retail-upgrade-c1114.json).

In C1122, ARM64 ZIP `7b4de2a` creates both profiles from the same synthetic
ISO through `build` and `build --legacy-gs`. Both select the same memory
card. The legacy software updates preserve cycles, RAM and the Metal
profile. The VU1 entry recorded before these updates is no longer recorded
afterward, while the fixture still observes 37. The default update
commands register and verify both Metal artifacts and preserve the legacy
profile.
[C1122](../evidence/macos-paired-cli-c1122.json).

In C1123, `run` uses the CLI extracted from the same ZIP to execute the
control at 1×, the `compile-vu` profile at 1× and 2×, and the
`refresh-runtime` profile at 1×, 2× and 4×. Each run completes eight
frames and 40,402,403 cycles with identical RAM and its test card intact.
Interpreted VU1 calls fall from one in the control to zero after the
updates. [C1123](../evidence/macos-metal-updated-replay-c1123.json).

C1097 extracts ARM64 ZIP `677d06f` and places both verified profiles for each
GoW in isolated state. `verify` selects GS/Metal by default, and
`--legacy-gs verify` checks Web Recomp. A missing selected receipt or
conflicting selectors returns an error. All 58 preexisting state files retain their
hashes and mtimes. [C1097](../evidence/macos-retail-paired-legacy-selector-c1097.json).

C1099 uses the CLI from the same ZIP to reopen each retail cache with
`--legacy-gs run`. Four 1× and 2× runs stop at the 300-frame limit with
WebGPU active on Apple M4 and the cards preserved. Two GS/Metal controls
at 1× retain distinct cycle totals.
[C1099](../evidence/macos-retail-legacy-reopen-c1099.json).

C1075 repeats `verify` and `run` after updating the GoW I cache with
`compile-vu` from the same ZIP. In a separate state directory,
`refresh-runtime` rebuilds the control from the original cache. The CLI
uses GS/Metal for both profiles, with 300-frame boots preserving the test
cards. [C1075](../evidence/gow1-hydra-native-default-vu-aot-c1075.json).

The Linux x86_64 TAR.GZ from the same revision repeats the lifecycle with
Vulkan/Lavapipe. Ordinary commands preserve the card, and the three 1× runs
repeat the cycles and RAM hashes observed on Mac. An additional run opens
the same profile through virtual X11.
[C1055](../evidence/linux-native-default-cli-c1055.json).

The C1057 Windows x86_64 ZIP from the same revision selects Direct3D 12
by default in the manifest. The extracted CLI passes `--version` and
`--help` and reopens after repair. In a prepared VM, C1063 passes build,
`compile-vu` cancellation and retry, `refresh-runtime`, and `verify`
using the synthetic ISO in WARP. Window, physical audio and the complete
option matrix have separate acceptance.
[C1057](../evidence/windows-native-default-package-c1057.json) ·
[C1063](../evidence/windows-native-default-warm-c1063.json).

## Discovery and AOT coverage

`--frames` and `--rounds` bound exploration. The origin records the observed
stop; counters and subsequent execution results check coverage. In the owned
program, one round discovers the EE jump and leaves one interpreted VU call.
The second round records the VU and enables AOT, with zero interpreted calls.
The four FIFO words and VU integer remain equal in this set; whole state and
timing retain separate gates.

Ordinary and native profiles keep distinct receipts. On Mac, updating an
ordinary profile and running `build-gs` without `--iso` reimports its AOT.
Direct profiles use explicit `--native-gs --source-archive` continuation:
origin v3 separates initial discovery and current AOT. The original pipeline
rebuilds EE/VU without exploring again; inputs, old artifacts and saves are
preserved. Mac incremental qualification does not close the M7 matrix.

In ARM64 package `7746dc8`, the extracted CLI runs `build-gs auto --iso`
with GoW I and applies `compile-vu --native-gs` to the registered profile.
The truncated-recording control preserves the previous cache. Both artifacts
pass `verify --native-gs`, and `run --native-gs` reopens the updated one from
1× through 4× without recompiling. [C420](../evidence/macos-athens-vu-package.json).

In C1038, a fresh extraction of the `5e4574b` ARM64 ZIP identifies GoW II
through `build-gs auto --iso`. The CLI rejects a truncated VU1 recording
and preserves the selection and card. It then applies 206 valid entries
through `compile-vu --native-gs`. Four new `run --native-gs` processes
reopen the cache from 1× to 4× without creating another build. Each boot
reaches the 1,500-frame limit with matching cycles and GIF qwords.
[C1038](../evidence/macos-rhodes-native-package-c1038.json).

The Linux and Windows consumer tests also require continuation of a native
profile registered by the extracted package. An owned ISO produces a VU
recording. The test cancels the first compilation after observing preparation,
retries with the same recording and applies `refresh-runtime`. All three
boots compare frames, cycles, whole RAM and the memory card. Linux observes
POSIX groups. Windows requires the Job process tree to close and uses the
extracted dependency archives. The ARM64 control passed on Metal with the
PCSX2 mixer. The Linux TAR.GZ at `3983c6a` passed with Lavapipe and the PCSX2
mixer. The Windows ZIP at `8fa50bb` passes the same update on
D3D12/WARP with `pcsx2`. [Windows proof](../evidence/windows-x86-package-8fa50bb.json).
[C423](../evidence/native-package-incremental.json) · [C436](../evidence/linux-x86-package-3983c6a.json).

When qualifying a newly produced Linux package, the incremental test
omits `--spu2` from the CLI invocation. The migration test passes `pcsx2`
explicitly to the predecessor script. The `f96a410` script accepts `pcsx2`
and rejects the new test driver's `default` value. The receipt regression
passes on the Mac. With the extracted `f96a410` CLI, the current driver
verifies that `web-recomp` is selected and retained through `compile-vu`
and `refresh-runtime`. [C579](../evidence/package-incremental-legacy-spu2-c579.json) · [C594](../evidence/linux-x86-default-spu2-c594.json).
C598 repeats the lifecycle with the C595 TAR.GZ after migrating the same
installation path. All three profiles record `web-recomp` and the replays
preserve RAM, cycles and card. [C598](../evidence/linux-x86-current-upgrade-c598.json).

C681 uses the extracted `7d01324` Metal ZIP CLI on a prepared Mac.
`compile-vu --native-gs --source-archive` adds 18 programs to the GoW I
profile. `verify --native-gs` accepts both origins. The Metal 2× replay
matches cycles, state, PCM, six images and the card.
[C681](../evidence/gow1-hydra-long-route-aot-c681.json).

## Reproduction

After preparing the owned program with
[gs_iso_smoke.py](../../scripts/gs_iso_smoke.py), use its `state` and generic ID:

```sh
python3 scripts/cli_options_smoke.py --project . --cli CLI_PATH \
  --state OWN_STATE --game OWN_ID --source-archive GS_ARCHIVE \
  --work NEW_DIRECTORY
```

The test accepts both pinned variants of the owned ISO, with default or
mixed-case `BOOT2`, and checks the image hash against the receipt. It runs
headless with dummy audio. It reuses existing supervision, preserves five
cached files in each profile and removes its temporary RAM dump. The test
observes the real runner PID and fails if it must clean up a group left
alive by the deadline.
Failure cleanup is bounded, records TERM/KILL and confirms final PID/PGID
absence. The control passes on Mac ARM64 with Metal and on Linux x86_64 with
the installed Lavapipe ICD. Games, FPS, AV and campaigns retain M5/M6 gates.

The macOS `1c055c0` ZIP passed the frame, 1×/3×/8×, discovery and timeout
controls with the mixed-case variant and the test included in the ZIP. The
supervisor observed the process group while the binary ran isolated and
offline. The inventory remained intact. [Package proof](../evidence/macos-stock-bootstrap-consumer.json).

The Linux package gate runs this test from the extracted installation,
using its CLI and owned state. Candidate retention requires the x86_64
host report and hashes for the script, CLI and result. The Linux TAR.GZ
at `3983c6a` passed with the owned ISO.
[Integration and scope](../evidence/linux-package-cli-options-gate.json) ·
[CI result](../evidence/linux-x86-package-3983c6a.json).

The `5e4574b` TAR.GZ repeats the 1/5/8/8-frame stops, 1×/1×/3×/8× scales
and `--timeout 3` control in offline Debian. The CLI returned after 3.85 s
with the runner group reaped.
The incremental update with a synthetic ISO resumes after cancellation,
reduces VU1 interpreted calls from one to zero and preserves RAM, cycles
and the test card. Inventory verification passes with Vulkan/Lavapipe
and SDL dummy. [C980](../evidence/linux-x86-aligned-cli-c980.json).

C1032 checks both commands with the same CLI and owned ISO. `build ISO`
stops at the missing wgpu-native static library and preserves the ISO and
selected artifacts. `run GAME --native-gs` reopens the C980 build on
Vulkan/Lavapipe, stops at the eight-frame limit and verifies the boot,
four FIFO words and VU1 result of the program.
[C1032](../evidence/linux-x86-cli-routes-c1032.json).

The `5e4574b` ARM64 ZIP repeats the 1/5/8/8-frame stops at 1×/1×/3×/8×
and confirms `--project` precedence, discovery limits, and six invalid
parameter refusals. With `--timeout 3`, the CLI returns in 3.71 s after
both the runner and its process group exit. The incremental update with
`--spu2 pcsx2` resumes after `SIGINT`. Interpreted VU1 calls drop from one
to zero with RAM, cycles, and the card preserved.
[C1000](../evidence/macos-arm64-aligned-cli-c1000.json).

C601 repeats the gate with the CLI extracted from the C595 TAR.GZ on
offline Debian amd64 via Rosetta. The four controls stop at 1/5/8/8 frames
and confirm 1×/1×/3×/8× scales. The three-second timeout observes the
running child and confirms that the process and group exit. Five cache
files retain their SHA-256 and mtime. [C601](../evidence/linux-x86-current-cli-c601.json).

C606 uses `build-gs auto --iso` for both GoWs through the C595 CLI. Omitting
`--spu2` selects `web-recomp` in each game's receipt and runner. `verify`
passes on both profiles, and the four cached boots stop at the actual
600-frame limit. [C606](../evidence/linux-x86-current-retail-c606.json).
The `10aa92c` TAR.GZ repeats bootstrap and the
`build-gs auto --iso`, `verify --native-gs` and `run --native-gs` sequence
from a fresh state directory. Omitting the option still selects
`web-recomp`, and the four starts preserve the cards and files for both
profiles. [C765](../evidence/linux-x86-aligned-retail-c765.json).
On the `23fe790` Linux installation prepared in C821, C822 builds both
GoWs from ISOs and verifies their profiles. The build uses
`--frames 1800 --rounds 3`. The four headless boots use `--frames 600`
and `--timeout 220` with `--scale 1` and `--scale 2`. All eight process
groups exit and the boots preserve both game profiles.
C839 repeats the same options with the `274537b` TAR.GZ.
[C822](../evidence/linux-x86-current-retail-c822.json) ·
[C839](../evidence/linux-x86-aligned-retail-c839.json).

The Windows consumer proof uses the same native CI driver with the extracted
CLI. For both mixers it requires identical inspection through the environment
and explicit `--project`, actual stops at 1/5/8 frames, and default 1× and
explicit 1×/2×/3× scales with `PS2_SCALE=8` in the environment. Invalid bounds
must be refused before writing a runner log or starting discovery. For
`--timeout 5`, the driver requires a D3D12 startup log while the CLI is
running, a deadline error before the frame cap, and no active processes in
the Windows Job on return. The verifier binds these results to the extracted
CLI, the same WARP adapter and the registered cache. At `36ea06f`, the
3× frame takes 5,898,242 cycles, matching the 1× control. All five cache
files retain their SHA-256 and mtime with both mixers.
[CI driver](../../crates/launcher/examples/windows_iso_proof.rs) ·
[Windows package](../evidence/windows-x86-package-c4ed8b1.json) ·
[Windows 3× proof](../evidence/windows-x86-cli-scale-36ea06f.json).

C602 runs `cargo check --workspace --all-targets` for
`x86_64-pc-windows-msvc` with the official Rust 1.100.0 toolchain on Mac ARM64.
The CLI and consumer example pass the Windows target check. C984 omits `--spu2`
from the `5e4574b` ZIP commands and records `web-recomp` in both GoWs on D3D12/WARP.
[C602](../evidence/windows-msvc-cross-check-c602.json) ·
[C984](../evidence/windows-x86-aligned-retail-c984.json).

[Run options](../evidence/cli-options.json) · [Incremental lifecycle](../evidence/native-incremental.json) ·
[CLI tests](../../tests/test_cli.py) · [Staging](../evidence/launch-staging.json) ·
[Native ISO flow](../evidence/native-iso-build.json) ·
[Windows](../evidence/windows-aot-host.json).
