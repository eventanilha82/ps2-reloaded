# PS2 Reloaded

[Português (Brasil)](README.md) · **English**

A Rust adapter for recompiling and running PS2 games with existing runtimes.
The first implementation uses native **PS2 Web Recomp** and the portable
**REA Launcher SDK** core. Tested platform: macOS ARM64, Apple M4.
The name references Matrix Reloaded; RE also evokes reverse engineering.
Repository and CLI name: **ps2-reloaded**.

**Current status:** God of War II SCUS_974.81 completed two Colossus encounters
and reached the Eastern Ramparts beam entrance as native ARM64 code through
SDL2/wgpu/Metal. Fresh menu boots loaded the Bathhouse and Palace saves; the
launcher's normal persistent card remains preserved.
After expanding AOT VU coverage, the user reported 60 FPS and apparently good
audio, up from 20 FPS with broken audio. The latest short combat and cinematic
tests had no detected PCM underruns. Full campaign, timing, listening quality
and later save points remain unverified. GoW I now uses the same
PS2 Web Recomp → wgpu → Metal base. Its ARM64 build ran the menu, cinematic
and initial ship gameplay, completing M4's initial functional integration.
Audio, saves and campaign retain [title-specific acceptance](docs/en/compatibility.md).

For GoW I, pass its ISO to the same `build` command, then use `verify gow1`
and `run gow1`. Both titles share the runtime while keeping separate generated
code and saves. The former OpenGL-reference `probe-runtime` was removed.

Rust coordinates identification, private builds, existing tools, integrity,
logs and persistent save locations. Gameplay logic is not reconstructed.

## Development environment

Existing host prerequisites: Git, Python 3.11+, Rust 1.95+ and Clang with C++20
and `std::format`. The local checks used Rust 1.99.1. Native queue primitives
require macOS 14.4+. Bootstrap installs CMake/Ninja and builds SDL2 **inside
this repository**. It does not install global packages or Emscripten.

```sh
git clone https://github.com/eventanilha82/ps2-reloaded.git
cd ps2-reloaded
./scripts/bootstrap.sh
./script/build_and_run.sh
```

The repository is private; cloning requires an authorized GitHub account.
The last command builds the CLI and runs `doctor`. Dependency revisions and
the wgpu artifact digest are pinned in `third_party/pins.toml` and Cargo.lock.
The current bootstrap targets macOS ARM64. Linux/Windows game execution and
distribution packages have not been validated.

Local executables receive development-only ad hoc signatures because macOS
rejected some build-tool signatures during testing. Backups are kept under
`.work/tool-signing/`. Signing a package for distribution is a separate task.

## Use your own game copy

```sh
./scripts/cargo.sh run --locked -p ps2-reloaded -- inspect "/games/God of War II.iso"
./scripts/cargo.sh run --locked -p ps2-reloaded -- build "/games/God of War II.iso"
./scripts/cargo.sh run --locked -p ps2-reloaded -- verify gow2
./scripts/cargo.sh run --locked -p ps2-reloaded -- run gow2
```

After building, run the same commands through `target/debug/ps2-reloaded`.
Use the repository root or pass `--project /path/to/project`.
`PS2RECOMP_PROJECT` and the internal `.work/ps2recomp` directory retain their
original names to preserve local state. `--state-dir` selects a private state
directory, relative to the project unless absolute.

`inspect` reads ISO9660 and ELF32 little-endian MIPS, fingerprints ISO/ELF and
reports BOOT2. A recognized serial identifies a candidate title; no commercial
revision is marked certified. Unknown titles can be inspected but are refused
for building. No commercial hashes or patches are invented.

`build` reuses upstream discovery of indirect calls, modules, overlays and VU
microprograms. Both titles explore 12,000 frames per round, at most eight rounds;
`--frames` changes the exploration limit, not the game clock. Discovery can
still stop at missing code. A completed build means compiled, not compatible.

For a bounded headless run:

```sh
target/debug/ps2-reloaded run gow2 --headless --frames 600 --timeout 120
```

`run` verifies integrity/architecture, waits for the child and checks its
actual stop reason, even if the runner exits zero. Ctrl+C and timeout stop
the process group created by the adapter. `verify` does not certify gameplay.

## Controls

Arrows move; **A/S/Z/X** = Square/Triangle/Cross/Circle; **Q/W** = L1/R1;
**1/2** = L2/R2; **Enter** = Start; **Backspace** = Select;
**I/J/K/L** = right stick up/left/down/right; **U/O** = L3/R3.
**F11** requests fullscreen, which has not been interactively validated.
Keyboard/gamepad mappings were checked through real SIO2 protocol bytes;
a physical controller is still pending. See [input](docs/en/input.md).

## Reuse the warm build

```sh
target/debug/ps2-reloaded refresh-runtime gow2
```

This stages audited runtime/host adaptations and relinks while reusing
translated EE/VU code. It preserves the previous runner on failure and updates
the receipt only after success. Normal `run` loads the existing executable.

New scenes may contain interpreted VU programs. For investigation, upstream
`PS2_VU_RECORD=/private/path/vu1` records misses. Then
`ps2-reloaded compile-vu gow2 /private/path/vu1` incrementally translates the
recordings and relinks. Never publish those recordings or generated game code.
Frame capture disables upstream workers and is not a normal performance test.

General AA1 handles lines/triangles with texture, Gouraud and fog. The tutorial
symbol is complete at native 1×, without game-specific conditions. The mixer
uses wider intermediates; SDL transport uses a bounded SPSC ring and transient
ramps. On macOS, the existing GS/Metal consumer runs separately from SDL UI;
Timeout/Occluded acquisition preserves the surface. See
[AA1/audio](docs/en/aa1-audio-research.md) and [cadence](docs/en/native-cadence.md).
Texture-sampling precision has a [matched independent 1× reference](docs/en/gs-texture-filter.md).

## Local files and saves

- Original ISO: read-only.
- Builds, extracted ELF and derived C++: `.work/ps2recomp/builds/`, ignored.
- Latest receipt: `.work/ps2recomp/games/<id>/build.json`.
- Memory card: `.work/ps2recomp/saves/<id>/<ELF-SHA-256>/card.ps2`.
- Logs: `.work/ps2recomp/launcher.log` and `.work/ps2recomp/logs/`.

Rebuilds do not replace the save directory. Back it up before removing any
local state. Real game save/load remains unverified. To remove the environment,
keep saves and remove only the build/cache directories you choose.

## Checks and contribution workflow

```sh
./scripts/check.sh
./scripts/check.sh --native
python3 scripts/native_smoke.py --gpu
```

The normal check covers formatting, Rust tests, Clippy and CLI tests. The
native path adds upstream regressions and the synthetic ISO pipeline with
spaces, accents and apostrophes in paths. It uses no commercial game inputs.
`--gpu` requires a real adapter for AA1 and surface recovery checks.

Tests cover EE outputs, nonreturning Exit, integrity refusal, save preservation,
incremental VU, AA1/reference geometry, queue wakeups, input, mixer, SDL audio
and render ownership. Twenty scripted-input checks exercise composition and release through SIO2. The optional PCSX2 oracle runs separately on synthetic
inputs; no PCSX2 code is linked into the product. Full differential replay
against PCSX2/PS2 hardware remains pending.

Eight additional real-SIO2/filesystem cases cover card persistence, reopening,
partial writes, retry and shutdown. See [memory cards](docs/en/memory-cards.md);
the actual game save-point cycle is a separate validation.
The smooth-presentation experiment was withdrawn; refresh restores the
original blit over older staging too. Two-circuit PCRTC composition has 31
explicit CPU cases and 547 CPU/Metal cases at each of 1×/2×/3×, including
fixed-function hardware blending references. Texture sampling compares 4,096
RGBA UV/STQ values from engine screenshots of the already-installed PCSX2
on CPU and, with Metal, at all three scales. Points and full-coverage AA1
interiors exercise both samplers. No additional PCSX2 is installed or
linked into the product. See [GS composition](docs/en/gs-pcrtc.md),
[texture precision](docs/en/gs-texture-filter.md) and the
[presentation history](docs/en/font-presentation.md).

Use focused Conventional Commits, branches named `codex/...` and pull requests
into `main`. The workflow and checks are described in [CONTRIBUTING](CONTRIBUTING.md).
Hosted CI checks Rust/CLI, documentation and repository hygiene; it does not
certify native game execution. There is no automatic release publication.

## Evidence, limitations and credits

[Master-plan checklist](docs/en/master-plan.md): delivered, partial and pending milestones.

[English documentation](docs/en/README.md) · [Portuguese documentation](docs/README.md)
· [compatibility](docs/en/compatibility.md) · [progress](docs/en/progress.md).
Machine-readable evidence is under `docs/evidence/`. Public logs replace local
paths with placeholders; raw investigations stay ignored in `.work/`.

Internal 4K for GoW I/II is a target, not an implemented feature. The existing
backend exposes scales 1–3; the normal CLI uses 1×. A larger output window does
not prove higher internal resolution. The initial 2× game trial lost audio
stability and performance, so it was not made the default.

Built on [REA Launcher SDK](https://github.com/akitaonrails/rea-launcher-sdk)
by Akita and [PS2 Web Recomp](https://github.com/snuri00/ps2-web-recomp)
by Samir Nuri. GoW I research references
[KIexster](https://github.com/KIexster/god-of-war-recomp),
[Waffle565](https://github.com/Waffle565/God-Of-War-Native-Port) and
[PS2Recomp](https://github.com/ran-j/PS2Recomp).
[Third-party notices](THIRD_PARTY.en.md) explain licenses and provenance.
Local upstream contributions remain drafts; none were posted automatically.

No ISO, BIOS, ELF, IRX, generated commercial game code, memory dump, save or
game asset is included. Use original files you own. This source publication
is not a packaged game release.

## Development

[Code map and maintenance](docs/en/development.md) ·
[Master plan and next milestones](docs/en/master-plan.md).
C18 selects advertised Mailbox or FIFO; the user confirmed the horizontal
line disappeared in GoW I's cinematic. [Validation and limits](docs/en/gs-vsync.md).
