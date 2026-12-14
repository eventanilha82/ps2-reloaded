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
and contributors**; SDL2 supplies window/input/audio and wgpu-native accesses Metal.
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

GoW I runs its menu, cinematic and initial ship gameplay. GoW II crosses the
Eastern Ramparts beams and saves at the altar, alongside the Bathhouse/Palace
saves. The new save loads through menus in native AOT and the original PCSX2
core. M4 is complete
for initial functional integration. Full acceptance remains per game.
Bluetooth DualShock 4 was validated in GoW II on Mac. Campaigns, timing and
extended audio/rendering coverage remain open. [Compatibility matrix](docs/en/compatibility.md).

On Apple Silicon, the C668 Metal ZIP runs both GoW titles headless at 1× and
2× internal resolution on a prepared Mac. Separate sessions measure 3840×2160
UHD output in both titles. [Metal package](docs/evidence/macos-metal-delivery-c668.json) ·
[Output measurements](docs/evidence/metal-package-presentation.json).

Revision `7d01324` passes CI on all three targets. The Linux and Windows
packages run a synthetic ISO through Vulkan/Lavapipe and D3D12/WARP. The
local Metal ZIP from the same revision passes with a synthetic ISO on the
prepared Mac. Clean installation, physical GPU and audio on x86_64 targets,
and distribution trust remain in qualification.
[Distribution](docs/en/distribution.md) ·
[M5–M7 checklist](docs/en/progress.md#m5-to-m7-checklist).
[CPU, GPU and system requirements](docs/en/distribution.md#cpu-gpu-and-system-requirements).

Graphics priority: PCSX2 GS/Metal with PS2 Web EE/VU AOT and SDL/audio host.
The [experimental CLI](docs/en/development.md#experimental-gs-runner-build)
exposes `build-gs` and `run/verify --native-gs` with verified artifacts/resources
for both games. `build-gs --iso` reuses EE/VU discovery to build directly on
Metal/macOS, Vulkan/Linux and D3D12/Windows. The public own-ISO flow passed on
Mac and native Linux x86_64/Lavapipe and Windows x86_64/WARP CI, including
EE/VU discovery, registration, execution and whole-state continuation.
Linux includes virtual X11. Windows includes normal and warm Win32 and both
mixers. GoW I and II also launch from the packages in prepared environments
with Metal on Mac, Vulkan/Lavapipe in the Linux VM and D3D12/WARP in the
Windows VM. Performance and physical devices retain their own acceptance.
[Distribution](docs/en/distribution.md) · [Metal/Vulkan](docs/evidence/native-iso-build.json) · [Windows](docs/evidence/windows-aot-host.json).
Windows builds also require `--dependency-archives`.
[Prerequisites](docs/en/development.md#windows-aot-host-proof).
`--spu2 pcsx2` links the original PCSX2 DSP; the previous
mixer remains the default. GS/wgpu remains experimental. Default adoption, focused 2×
performance/audio, full fidelity and physical acceptance on other targets remain open.

## Setup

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

## Build and run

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
