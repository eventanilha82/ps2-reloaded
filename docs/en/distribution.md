# Distribution

[Português (Brasil)](../distribution.md) · **English**

M7 prepares a macOS ARM64 framework package. The candidate contains the
release CLI, publishable project sources, manifests and notices for crates
resolved for the target. It contains no ISOs, BIOS, game-generated code,
game executables, cards or developer caches.

## Local macOS candidate

In a development checkout, `python3 scripts/package_macos.py` builds the CLI,
checks ARM64 and system dependencies, applies an ad hoc signature and writes
a ZIP to `dist/`. The `package.json` inventory records every file's SHA-256
and permissions, source revision, local modifications and licenses.
Verification checks integrity against that inventory; authenticity requires
obtaining the ZIP digest through a trusted channel.

After extracting into a writable folder:

```sh
python3 scripts/package_macos.py --verify .
bash scripts/bootstrap.sh --dependencies-only
./ps2-reloaded doctor
./ps2-reloaded inspect "/path/to/your-game.iso"
./ps2-reloaded build "/path/to/your-game.iso"
./ps2-reloaded run gow2
```

Bootstrap obtains only pinned open-source dependencies and prepares tools in
`.tools/`, `.cache/` and `.work/`. `--dependencies-only` preserves the prebuilt
CLI and requires no Rust/Cargo on the consumer installation. Git, Python 3.11+
and Xcode Command Line Tools must be available on the Mac. Local builds still
require storage, a compiler and the player's own game copy.

Check the inventory before preparation: tools, builds and tests create
additional files. Do not relocate already built caches/receipts; they contain
absolute paths. Cards are persistent and must be preserved when updating.
[Persistence](memory-cards.md).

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

## Packaged GS/Metal inputs

To include the pinned GS source archive and the installed version's three
Metal shader libraries:

```sh
python3 scripts/package_macos.py --gs-source-archive "/path/pcsx2-original-source.tar.gz"
```

The packager checks revision/SHA-256 before compiling the CLI. Open sources
go to `share/gs-source/pcsx2-source.tar.gz`; the three `.metallib` files go to
`share/gs-metal/v2.8.2`. `package.json.native_gs` binds all four files to their
pinned sources/resources and the GS GPL license. The ZIP retains adapter
sources and notices; each game's runner is built locally.

After checking the inventory and running bootstrap, opt-in consumption uses
the same CLI actions:

```sh
./ps2-reloaded build "/path/to/your-game.iso"
./ps2-reloaded build-gs gow2 share/gs-source/pcsx2-source.tar.gz
./ps2-reloaded verify gow2 --native-gs
./ps2-reloaded run gow2 --native-gs --scale 2
```

GS builds require `pkg-config` and headers/libraries at the versions pinned
in `build_dependency` and `gs_macos_runtime`; the packager does not install
them. Rust prefers packaged shaders and refuses altered, missing or linked
inputs without hiding an incomplete package through developer-installation
fallback. Built artifacts receive their own resources and dylib closure.
This path remains experimental, with separate consumer, game, window/audio
and performance acceptance.

## Current qualification

The ZIP from commit `3ad60a4`, from clean `main`, contains GS4/C57/C58 and pinned
GS/Metal inputs. Inventory, ARM64 CLI, sources/shaders and ad hoc signatures
are checked in an extraction outside the checkout. The consumer builds
with already installed tools/dependencies; it invokes neither the Rust
compiler nor Cargo and downloads no replacement tool version.

The own MIPS program verifies scale/mixer selection, v12/v13 state,
cross-refusals and GS3 read/GS4 resave. These six runs emit no GIF or draws.
GS component pixel/history tests and both games check the graphics path
separately. GoW I/II generate fresh AOT from their ISOs and complete 2×
boot/menu/gameplay with checked captures and PCM.

Resume requires all 61 post-load images, entire final state, EE cycles and
PCM suffix to match per game, including the first frame. The PCM boundary
is observed without changing output. An input control changes images,
state and audio. Earlier GS3 saves with populated graphical targets also
load in GS4: five frames and the PCM segment match per game. This control
does not accept unfinished assembly missing from the older format.

Builds deny network and checkout reads; native runners also deny
Homebrew/GS-cache reads. Resources and eight dylibs accompany each runner.
Acceptance is on the same Mac with prepared dependencies; it does not
certify a clean machine, windows, physical audio, AV sync, FPS or independent
PS2 fidelity. Process records audit direct children without claiming
coverage of every descendant.
[GS4 artifact and gates](../evidence/macos-gs4-package.json).

The GS3→GS4 update keeps the same path and replaces only inventoried files.
Preflight refuses an altered candidate before copying; postflight verifies
the installed payload. Cards, additional settings, normal receipts, AOT and
GS3 artifacts remain preserved. The new CLI verifies/runs old executables,
and `build-gs` rebuilds GS4 from existing AOT. GS4 selection replaces only
the native receipt.

Replays using the same GS3 retain all 61 post-load images, entire state,
WAV and cycles before/after overlay. GS3→GS4 migration retains images, PCM
and cycles in the same intervals, with separate format comparison. This is
a completed manual overlay on the same prepared Mac; atomicity,
interruption recovery and automatic updating remain open.
[Scope and controls](../evidence/macos-gs4-update.json).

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

The ad hoc candidate enables local testing; it has no Developer ID signature
or notarization. macOS distribution requires a configured signing identity,
distribution signing, an actual Apple submission and validation of the
resulting artifact. No Developer ID certificate is available on the current
development host. Linux x86_64 and Windows x86_64 build/execution have their
own criteria; Linux CLI CI does not establish graphics-runtime or game support.

[Package evidence](../evidence/macos-package.json) ·
[Platforms and games](compatibility.md) · [M0–M7 plan](master-plan.md).
