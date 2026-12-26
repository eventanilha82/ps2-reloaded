# PS2 Reloaded

<img src="assets/branding/ps2-reloaded.png" width="128" height="128" alt="PS2 Reloaded">

[Português (Brasil)](README.md) · **English**

**Your PS2 games, recompiled for your computer.**

PS2 Reloaded builds a native executable from your ISO. Future sessions reuse
that build and the same memory card. The original game logic still drives
physics, collisions, AI and animation.

On Apple Silicon Macs, *God of War* and *God of War II* already run as
recompiled ARM64 code with Metal rendering. They are the first reference
games for a platform designed to bring other titles through the same process.

**Use your own ISO.** You must own the game and supply your own ISO copy.
PS2 Reloaded distributes the framework and build tools. Games, BIOS files,
and memory cards are kept outside the packages.

## Technical preview

[Download v0.1.0-preview.1](https://github.com/eventanilha82/ps2-reloaded/releases/tag/v0.1.0-preview.1) · [Installation and requirements](docs/en/distribution.md#install-the-technical-preview)

| Platform | Backend | Scope |
|---|---|---|
| macOS ARM64 (Apple Silicon) | Metal | Reference platform for both games. Test ZIP with local ad hoc signing and no notarization. |
| Linux x86_64 | Vulkan | Experimental TAR.GZ. VM validation with Vulkan/Lavapipe. |
| Windows x86_64 | Direct3D 12 | Experimental ZIP. Extraction, CLI launch and repair in a VM. |

### 4K captures on the M4 Mac

| *God of War* — SCUS_973.99 | *God of War II* — SCUS_974.81 |
|---|---|
| ![Kratos at the Athens balcony save point](docs/screenshots/god-of-war-athens-4k.png) | ![Kratos beside the Bath of Rhodes save point](docs/screenshots/god-of-war-ii-rhodes-4k.png) |
| **59.72 FPS** · Athens Balcony | **59.69 FPS** · Bath of Rhodes |

Captured directly from the **3840 × 2160** Metal output at **2×** internal
scale. The figures count frames presented over 29 seconds in each scene,
with a 16.67 ms p99 interval, measured before image readback.
[Method and results](docs/evidence/macos-metal-uhd-preview-c1276.json).

All rights to *God of War* and *God of War II*, including content shown in
the screenshots, belong to Sony Interactive Entertainment and the respective
rights holders. PS2 Reloaded is an independent project.
[PlayStation copyright and trademark notice](https://www.playstation.com/en-us/legal/copyright-and-trademark-notice/).

[Controls](docs/en/input.md) · [Roadmap](docs/en/master-plan.md).

## From ISO to executable

**ISO → identification → EE/VU discovery → native build → execution →
save/load → cached launch**

Rust orchestrates static recompilation on top of the PS2 Web Recomp runtime.
Each valid PS2 ISO gets an automatic profile with its own build, cache and
saves. We track compatibility per game, edition and platform. A third retail
title will exercise the complete flow in M8.
[Proposed test set](docs/en/compatibility.md#generalization-test-set).

The shared runtime provides CPU, devices, rendering, audio, input and
persistence. Fixes to shared mechanisms enter regression checks for the
previously verified games.

We reuse most of the required technical foundation: EE/VU recompilers, PS2
runtime, GS, IOP, SPU2, IPU and native host from **PS2 Web Recomp, by Samir
Nuri and contributors**. Upstream already provides native execution and
wgpu. The launcher uses **REA Launcher SDK's portable core, by AkitaOnRails
and contributors**. SDL2 supplies the window, input and audio. The GS from
the **PCSX2 Dev Team** provides Metal, Vulkan and Direct3D 12 in the preview.
Scalar EE arithmetic and DIV.S/SQRT.S/RSQRT.S results reuse the **PS2Float integer model, by the
PCSX2 Dev Team, GitHubProUser67 and contributors**, under GPL-3.0-or-later.

## What we add

| Contribution | Responsibility |
|---|---|
| Rust CLI + SDK | Identity, build preparation, supervision, integrity and persistent paths |
| Incremental build | VU capture/compilation and refresh for ordinary and direct GS profiles, with receipts/failure recovery |
| Rendering | General AA1, PCRTC composition, sampler precision, surface recovery and VSync |
| Audio/cadence | Mixer arithmetic, PCM transport and separate GS/UI with explicit lifecycle |
| Input/cards | Gamepad priority, scripted composition and complete card commits with retry |
| Validation | Original fixtures, regressions and per-game compatibility criteria |

Improvements target shared mechanisms while preserving original game logic.
[Credits and code provenance](docs/en/credits.md) · [Licenses](THIRD_PARTY.en.md).

## Status

On Mac, both games have validated gameplay, saves loaded in new processes,
and cached launches at 1× and 2×. DualShock 4 was validated in GoW II. On the Mac with an
M4 chip, the Metal candidate measured about 60 presentations per second in
two scenes at 2×, with zero runtime audio underruns in the window-transition
tests. Listening tests for the final build have their own acceptance check.
[Measurements](docs/evidence/macos-metal-package-pacing-c1270.json) ·
[Compatibility](docs/en/compatibility.md).

The preview focuses M5–M7 on that playable flow and the three packages.
M8 extends campaign coverage, fidelity, scaling and x86_64 hardware testing,
and adds a third ISO. M9 brings a frontend with automatic graphics and
controller setup. [Preview checklist](docs/en/master-plan.md#approved-technical-preview-scope).

## Development checkout setup

Requires Git, Python 3.11+, Rust 1.100+, Clang C++20 with `std::format`, Objective-C++, and
macOS 14.4+ queue primitives. Bootstrap prepares CMake, Ninja, SDL2 and wgpu
and the two pinned EE model sources within the workspace. Use the Cargo
wrapper to keep its cache local.

```sh
git clone https://github.com/eventanilha82/ps2-reloaded.git
cd ps2-reloaded
./scripts/bootstrap.sh
./script/build_and_run.sh
```

`build_and_run.sh` builds the release CLI and runs `doctor`. Diagnostics show
per-target tool availability and distinguish a current cache from pending
preparation; [states and scope](docs/en/development.md#tool-diagnostics).
Use `./script/build_and_run.sh --debug <command>` for an LLDB session.
Revisions/artifacts are pinned in [pins.toml](third_party/pins.toml) and [Cargo.lock](Cargo.lock).

## Build and run from a checkout

```sh
target/release/ps2-reloaded inspect "/games/game.iso"
target/release/ps2-reloaded build "/games/game.iso"
```

The result includes `game_id`. Replace `GAME_ID` below with that value;
known profiles retain `gow1` and `gow2`. For the ordinary flow, use
`verify GAME_ID` and `run GAME_ID`.

For the experimental native GS, with its pinned tools and GS source archive
already prepared:

```sh
target/release/ps2-reloaded build-gs auto "$PCSX2_ARCHIVE" --iso "/games/game.iso"
target/release/ps2-reloaded verify GAME_ID --native-gs
target/release/ps2-reloaded run GAME_ID --native-gs
```

Use the `game_id` returned by that build. Rust selects the host backend;
Windows also requires `--dependency-archives`. The first build discovers and
compiles code; later launches reuse the existing AOT. New EE/VU paths may
require broader discovery. Recompiled sources, receipts and saves remain
per game. `verify` checks integrity/architecture; gameplay and campaigns have
their own validation.
[Contract and prerequisites](docs/en/development.md#generic-identification-and-builds).

```sh
# Refresh the runtime; regenerate EE only if its generator revision changed.
target/release/ps2-reloaded refresh-runtime gow2
# Experimental internal scale (1..8); default remains 1×.
target/release/ps2-reloaded run gow2 --scale 2
# Add VU coverage from existing private captures.
target/release/ps2-reloaded compile-vu gow2 /private/vu-recordings
# Bounded diagnostic run.
target/release/ps2-reloaded run gow2 --headless --frames 600 --timeout 120
```

AOT builds live in `.work/ps2recomp/builds/`; persistent saves live in
`.work/ps2recomp/saves/`, outside staging. Updates may recompile invalidated
objects; a normal launch uses the existing executable.
[Persistence](docs/en/memory-cards.md) · [Controls](docs/en/input.md).

## Design

Rust coordinates identity, manifests, tools, integrity, processes and saves.
PS2 Web translates EE/VU into C++; Clang compiles for the target CPU.
The runtime supplies PS2 services/devices; in the native GS flow, Rust selects
Metal, Vulkan or D3D12 for the host. General
adaptations under `patches/` have exact preimages and apply to private staging.
Commercial inputs and original game logic/assets are preserved.

- [Architecture and AOT](docs/en/architecture.md)
- [Performance, cache and build profile](docs/en/performance.md)
- [Rendering: AA1, PCRTC, sampler and VSync](docs/en/rendering.md)
- [Audio, queues and cadence](docs/en/audio-timing.md)
- [Technical decisions](docs/en/research.md)
- [Development and validation](docs/en/development.md)
- [Next milestones](docs/en/master-plan.md)

Commercial ISOs, BIOS, ELF/IRX, generated game code, snapshots, saves and assets
stay outside Git. [Documentation](docs/en/README.md).
