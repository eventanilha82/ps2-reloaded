# PS2 Reloaded

<img src="assets/branding/ps2-reloaded.png" width="128" height="128" alt="PS2 Reloaded">

[Português (Brasil)](README.md) · **English**

PS2 Reloaded is a **static recompilation platform for PS2 games**,
orchestrated in Rust on top of the PS2 Web Recomp runtime. A valid PS2 ISO
receives an automatic profile, with builds, cache and saves separated by identity.

GoW I/II are the first reference games. The flow accepts titles without manual
registration; compatibility is recorded per game, edition and platform.
The final gate includes a previously untested third title, from ISO through
gameplay, save/load and build reuse.

Physics, collisions, AI and animation continue to run through the recompiled
original game logic. The shared runtime provides CPU/devices, rendering,
audio, input and persistence. Each new title follows this same pipeline;
fixes address the shared mechanism and enter regression checks for the
previously verified games.

We reuse most of the required technical foundation: EE/VU recompilers, PS2
runtime, GS, IOP, SPU2, IPU and native host from **PS2 Web Recomp, by Samir
Nuri and contributors**. Upstream already provides native execution and
wgpu. The launcher uses **REA Launcher SDK's portable core, by AkitaOnRails
and contributors**; SDL2 supplies window/input/audio and wgpu-native accesses Metal.
EE DIV.S/SQRT.S/RSQRT.S results reuse the **PS2Float integer model, by the
PCSX2 Dev Team, GitHubProUser67 and contributors**, under GPL-3.0-or-later.

## What we add

| Contribution | Responsibility |
|---|---|
| Rust CLI + SDK | Identity, build preparation, supervision, integrity and persistent paths |
| Incremental build | VU capture/compilation and runtime refresh for ordinary profiles, with receipts/failure recovery |
| Rendering | General AA1, PCRTC composition, sampler precision, surface recovery and VSync |
| Audio/cadence | Mixer arithmetic, PCM transport and separate GS/UI with explicit lifecycle |
| Input/cards | Gamepad priority, scripted composition and complete card commits with retry |
| Validation | Original fixtures, regressions and per-game compatibility criteria |

Improvements target shared mechanisms while preserving original game logic.
[Credits and code provenance](docs/en/credits.md) · [Licenses](THIRD_PARTY.en.md).

## Status

GoW I runs its menu, cinematic and initial ship gameplay. GoW II reached the
Eastern Ramparts entrance, with real Bathhouse/Palace saves. M4 is complete
for initial functional integration. Full acceptance remains per game;
campaigns, timing, physical input and extended audio/rendering coverage
remain open. [Compatibility matrix](docs/en/compatibility.md).

Validated platform: Apple Silicon/macOS ARM64, default internal 1× rendering.
Scales 2×/3× have synthetic coverage; 4K and Linux/Windows game acceptance remain goals.
[M0–M7 plan](docs/en/master-plan.md).
[CLI candidates for all three targets](docs/en/distribution.md): generation,
extraction, inventory and CLI use checked on each host. On Linux, an owned ISO
is also compiled and executed from the extracted package, with dependencies
and cache prepared in place. Retail games, clean installation and distribution
trust retain their gates.

Graphics priority: PCSX2 GS/Metal with PS2 Web EE/VU AOT and SDL/audio host.
The [experimental CLI](docs/en/development.md#experimental-gs-runner-build)
exposes `build-gs` and `run/verify --native-gs` with verified artifacts/resources
for both games. `build-gs --iso` reuses EE/VU discovery to build directly on
Metal/macOS, Vulkan/Linux and D3D12/Windows. The public own-ISO flow passed on
Mac and native Linux x86_64/Lavapipe and Windows x86_64/WARP CI, including
EE/VU discovery, registration, execution and whole-state continuation.
Linux includes virtual X11; Windows includes normal/warm Win32 and both
mixers. CI uses dummy audio/software GPUs; games, physical devices, FPS and
game consumption from packages retain separate acceptance.
[Metal/Vulkan](docs/evidence/native-iso-build.json) · [Windows](docs/evidence/windows-aot-host.json).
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
./scripts/bootstrap.sh
./script/build_and_run.sh
```

The second command builds the release CLI and runs `doctor`. Diagnostics show
per-target tool availability and distinguish a current cache from pending
preparation; [states and scope](docs/en/development.md#tool-diagnostics).
Use `./script/build_and_run.sh --debug <command>` for an LLDB session.
Revisions/artifacts are pinned in [pins.toml](third_party/pins.toml) and [Cargo.lock](Cargo.lock).
The repository is private; cloning/access requires an authorized account.

## Build and run

```sh
target/release/ps2-reloaded inspect "/games/God of War II.iso"
target/release/ps2-reloaded build "/games/God of War II.iso"
target/release/ps2-reloaded verify gow2
target/release/ps2-reloaded run gow2
```

Other valid ISOs receive an automatic profile and a `game_id` in the result.
The native GS path accepts `build-gs auto <GS-archive> --iso <ISO>`, followed
by `run <game_id> --native-gs`. [Generic contract](docs/en/development.md#generic-identification-and-builds).

For GoW I, pass its ISO to the same `build`, then `verify gow1` / `run gow1`.
The runtime is shared; recompiled sources, receipts and saves stay separate
per game. Serial recognition identifies a candidate title; `verify` checks
integrity/architecture. Build, boot, observed gameplay and campaign remain
distinct states.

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
