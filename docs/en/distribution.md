# Distribution

[Português (Brasil)](../distribution.md) · **English**

M7 prepares native candidates for macOS ARM64, Linux x86_64 and Windows x86_64.
Each candidate contains the
release CLI, publishable project sources, manifests and notices for crates
resolved for the target. It contains no ISOs, BIOS, game-generated code,
game executables, cards or developer caches.

## Planned release flow

| Package | Initial architecture | Native GS backend |
|---|---|---|
| macOS | ARM64 / Apple Silicon | Metal |
| Windows | x86_64 | Direct3D 12 |
| Linux | x86_64 | Vulkan |

Each package delivers the framework. The user points it at their ISO;
preparation identifies format/edition, reports known coverage and builds
EE/VU AOT with the target runtime/GS. The ISO stays accessible for game data.
Initial preparation needs a C++ compiler and dependencies; later launches
reuse the build, with persistent saves kept separately.

The current interface is CLI. Graphical ISO selection and automatic dependency
preparation are product work still to deliver. The generic flow uses automatic
profiles for unregistered titles; known profiles add metadata/options.
Release validation will include a
previously untested third game through the [generalization gate](master-plan.md#final-generalization-gate).
A CLI existing on a target does not qualify its game, GS or package.

## Shared candidate contract

`python3 scripts/package_framework.py` builds a candidate for the current host;
it does not cross-compile. Cargo receives an explicit target and the packager
selects the executable from that same directory. `package_common.py` shares
publishable payload copies, target-resolved notices, SHA-256 and verification.
`package_macos.py` retains schema1 and ad hoc signing.

Linux produces TAR.GZ and a shell wrapper; Windows produces ZIP and uses
`bin/ps2-reloaded.exe --project .` from the extracted installation. Schema2
binds ELF64/PE32+ x86_64 to the target backend. The Linux inventory checks
POSIX modes; Windows checks the read-only attribute without certifying ACLs.
Linux `readelf` records libraries/interpreter/ABI versions; Windows
`llvm-readobj` records PE imports. These reports do not certify a complete
library closure on a clean machine.

Check the extraction before preparing dependencies:

```sh
python3 scripts/package_framework.py --verify .
python3 scripts/fetch_upstreams.py --sources-only
python3 scripts/package_framework.py --verify-installed .
```

On Windows use the installed Python. `--sources-only` fetches the three pinned
open-source checkouts; it does not prepare compilers, SDL or GS dependencies.
The initial build still needs the documented native tools and dependencies.
The base candidate contains no GS/SDL archives, libraries or game AOT.
The optional Metal package retains its [separate flow](#gsmetal-inputs-in-the-package).

CI generates and extracts the candidate outside the checkout under a path
with spaces and Unicode, verifies the inventory and executes the extracted
CLI. The proof covers help, version, inspection of an owned ISO, public source
preparation and doctor, tamper/extra-file refusal and preservation of an owned
card marker. Building/running a game from that package, clean installation
and updates retain separate gates. The Linux/Windows candidates await their
first native CI execution.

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

macOS keeps one execution copy per game, renewed and signed on each launch;
valid libraries are reused by identity. Logs/origins remain separate per
session. [Staging contract](development.md#macos-launch-staging).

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

The candidate from clean-`main` commit `f58a7b4` contains C60 and GS4/C57/C58,
with pinned sources/shaders, an inventory and ad hoc signing checked outside
the checkout. The consumer uses exact copies of installed tools and prepared
dependencies, without invoking the Rust compiler or Cargo or installing another tool version.

The C59→C60 same-path update preserves cards, extra configuration, normal
receipts, AOT and previous GS artifacts. Preflight refuses altered staged or
installed payloads before copying. The new CLI runs both old game executables;
explicit `build-gs` adopts C60 while reusing their AOT. Overlay alone does not
recompile existing executables.

The own DMA-condition program has six published condition observations and
eight separate branch/delay contracts: six differing words in C59 and zero
in C60, with all 352 bytes compared. Both GoWs retain ten sampled images,
complete WAV and cycles in 3,001-frame 2× replays. Cross-update raw states
differ by eleven Thread-padding bytes per game; all other bytes match,
without normalization. In the same C60 runner, restore retains 61 post-load
images, entire final state, cycles and PCM, including the first frame.
The PCM boundary is observed, and changed input changes images/state/audio.
[Artifact, protocol and limits](../evidence/macos-c60-update.json).

Builds deny network/checkout reads; runs also deny Homebrew/GS-cache reads
and use their own resources and eight dylibs. Qualification is finite on the
same prepared Mac, without window, listening, AV-sync or focused-FPS acceptance.
A completed manual overlay does not prove atomicity, interruption recovery
or automatic updating. Earlier GS3/GS4 compatibility keeps its own
[qualification](../evidence/macos-gs4-package.json).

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
development host. The public ISO→EE/VU AOT→GS flow passed on own programs
in Linux/Vulkan and Windows/D3D12 CI using software GPUs and dummy audio.
Consumer packages, clean installation, games and physical devices on those
targets retain separate acceptance. [Linux](../evidence/native-iso-build.json) ·
[Windows](../evidence/windows-aot-host.json).

[Package evidence](../evidence/macos-package.json) ·
[Platforms and games](compatibility.md) · [M0–M7 plan](master-plan.md).
