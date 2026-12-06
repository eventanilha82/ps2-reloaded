# CLI contract and coverage

[Português (Brasil)](../cli-validation.md) · **English**

The inventory follows [main.rs](../../crates/launcher/src/main.rs).
Evidence distinguishes syntax, host effects, owned PS2 execution and games.
Each result retains its revision and platform; global M7 coverage remains open.

| Surface | Checked effect | Remaining coverage |
|---|---|---|
| `--project`, `PS2RECOMP_PROJECT`, `--state-dir` | Mac, Linux and Windows confirm environment selection outside the project directory, explicit precedence and isolated state with the extracted CLI. All three hosts exercise Unicode paths. Default state has a process fixture. | Clean-host installation and game combinations. |
| `-h`/`--help`, `-V`/`--version` | Aliases in the shared CLI suite; ten snapshots and actual extracted package CLI execution. | Preserve the surface when adding modes/options. |
| `inspect ISO` | Generic/known identity, ELF, hashes, read-only input and malformed-metadata refusals. | Identity feeds the per-edition compatibility matrix. |
| `build ISO --frames N --rounds N` | Ordinary PS2 Web flow in the Mac smoke, including AOT and incremental lifecycle; invalid bounds refused. | Broader current requalification and ordinary Linux/Windows lifecycle. |
| `build-gs GAME ARCHIVE --iso ISO --frames N --rounds N` | Owned discovery/AOT/registration on all three hosts. `auto` needs no title registration. Mac and Linux compare one round with convergence in two under a ceiling of three. Invalid bounds are refused before creating state. | Broaden commercial game coverage in direct mode. |
| `build-gs GAME ARCHIVE` | Mac AOT import with header binding, preserved ordinary build and separate artifact. | Import is not implemented on other hosts. |
| `build-gs --dependency-archives DIR` | The Windows ZIP CLI prepares GS/SDL from pinned sources. Missing inputs are refused before staging. The other hosts refuse the option. | Clean-host installation and game coverage. |
| `build-gs --spu2 MIXER` | Both mixers in the owned Windows flow and Mac components; the new Mac proof uses `pcsx2`. The declared default is `web-recomp`. | Complete defaults/combinations in native direct flows and game audio acceptance. |
| `run GAME --native-gs --headless --frames N --timeout S --scale N` | All three packages check frame limits of 1/5/8 and the default 1× scale. Mac/Linux exercise 1×/3×/8× and a 3 s deadline with POSIX groups. Windows exercises 1×/2×/3× and a 5 s deadline with a Job under both mixers. The tests confirm precedence under a conflicting environment and refusals before launch. | Physical window/audio/FPS and retail game scales/scenes. |
| `run GAME` | Ordinary path retained; manifest scale, integrity and launch staging have separate proofs. | Final acceptance after native GS adoption and per-platform coverage. |
| `verify GAME [--native-gs]` | Artifact hashes, architecture and GPU resources/libraries; corruption controls on all three hosts. | Keep verification aligned with future build origins. |
| `compile-vu GAME RECORDINGS`, `refresh-runtime GAME` | Without a selector, retain the ordinary receipt. With `--native-gs --source-archive`, update in a separate stage. On Windows, also pass `--dependency-archives DIR`. All three packages check VU 1→0→0, RAM/cycles and cancellation/retry with an owned ISO. The Windows ZIP uses `pcsx2` for this test. Both GoWs also have short Metal continuations. | Broader game coverage and distribution. [Owned ISO](../evidence/native-package-incremental.json) · [Windows](../evidence/windows-x86-package-8fa50bb.json) · [GoW I](../evidence/gow1-native-iso-lifecycle.json) · [GoW II](../evidence/gow2-native-iso-lifecycle.json) |
| `doctor` | Real states of the same caches on all three hosts; read-only inspection without preparation. | Broader distribution readiness and clean installation. |
| `prepare-runtime-sources` (hidden bootstrap) | Public acquisition/verification of pinned numeric sources in preparation flows. | Clean installation and final-package preparation coverage. |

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

[Run options](../evidence/cli-options.json) · [Incremental lifecycle](../evidence/native-incremental.json) ·
[CLI tests](../../tests/test_cli.py) · [Staging](../evidence/launch-staging.json) ·
[Native ISO flow](../evidence/native-iso-build.json) ·
[Windows](../evidence/windows-aot-host.json).
