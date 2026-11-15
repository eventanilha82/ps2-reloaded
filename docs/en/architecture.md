# Architecture

[Português (Brasil)](../architecture.md) · [Documentation](README.md)

The recompilation/runtime core and native host below come from PS2 Web
Recomp; portable launcher utilities come from REA Launcher SDK. PS2 Reloaded
provides Rust integration and general adaptations on that foundation.
[Authorship, components and responsibilities](credits.md).

```mermaid
flowchart TD
  CLI[Rust CLI] --> SDK[REA SDK: hashing, paths, locks, atomic writes, logs]
  CLI --> Manifest[Per-game TOML manifest]
  CLI --> Bridge[Runtime bridge]
  Bridge --> Inspect[Existing ISO reader with bounded validation]
  Bridge --> Port[Upstream pipeline in private staging]
  Port --> EE[eerecomp: R5900 to C++]
  Port --> VU[vurecomp: recorded microprograms]
  EE --> Native[Clang: native ARM64 runner]
  VU --> Native
  Native --> Runtime[Existing EE, VU, DMA, IOP, GS and SPU2 runtime]
  Runtime --> Host[SDL2 and wgpu-native / Metal]
```

Three crates separate responsibilities: `game-manifest` describes titles;
`runtime-bridge` prepares and supervises existing tools; `launcher` exposes
the CLI. The process interface is the runtime contract. Rust does not
implement another MIPS compiler, emulator, renderer or game engine.

`inspect` reuses upstream `scripts/disc.py` with bounded reads and JSON output.
SDK helpers implement hashing, atomic filesystem operations, path separation,
instance locks and logs. Win32 and egui are outside the current CLI build.

Private staging refers to pinned sources and applies exact-preimage patches.
Changes cover shell portability, shader quoting, syscall Exit, GS/AA1, queue
wakeups, SPU2 arithmetic, input and the SDL host. Upstream checkouts stay clean;
commercial inputs, EE/VU code and assets are not patched. Drafts explain each
fix in [CONTRIBUTIONS](CONTRIBUTIONS.md).

The upstream pipeline still discovers indirect entries, SNR2/XFF2 modules,
overlays and VU programs. Duplicating it in Rust would create two pipelines.
The project's explicit reuse requirement therefore keeps Python/Bash as
build/analysis dependencies. The compiled game runs natively without Wine,
Emscripten or PCSX2.

The macOS host has a small Objective-C++ bridge for AppKit lifecycle events
and SDL callback forwarding. It publishes availability to the existing
renderer; [audio/cadence](audio-timing.md) describes the contract.

The v1 receipt records ISO/ELF/runner hashes, SDK/runtime revisions, host,
paths and exploration stop reason. It is atomically installed after a
successful build; failures retain the previous receipt and diagnostics.
`verify` rechecks hashes and native architecture, not game compatibility.

Saves live outside staging, indexed by title and ELF hash. Build/run share
a per-game lock. The Rust supervisor waits for and reaps its process group.
The upstream native VU worker is a separate runtime lifecycle detail.
State/receipt format changes after a release require tested migration.

## Warm AOT and resolution

`build` translates and compiles the game. `compile-vu` extends VU coverage;
`refresh-runtime` rebuilds changed runtime dependencies and relinks existing
EE/VU objects. `run` loads the ready executable. Startup still includes hashes,
loading and GPU pipeline creation; it does not translate the game every time.

Rust coordinates configuration, validation and execution; the existing
GS/wgpu backend rasterizes, samples and presents. PS2_SCALE 1–8 is selected
at startup without recompiling game code; normal CLI execution uses 1×.
Internal scale, window size and HiDPI are distinct settings. 4K requires
backend expansion/validation and frame-time/image/audio measurements. Rust
configuration keeps 1× as default and labels upscaling experimental.

GoW I/II share PS2 Web Recomp → wgpu → Metal. Generated code, receipts, locks
and cards remain per title; general runtime fixes are shared.
[Compatibility](compatibility.md) · [Rendering](rendering.md) ·
[Audio/cadence](audio-timing.md).

The recompiler cache is separate from bootstrap tools. A revision derived
from the pin and codegen adaptation accompanies generated sources; refresh
regenerates EE only when it changes. Regeneration reuses original ELF/entries,
keeps VU sources and writes only changed content. Failures preserve the prior
runner/receipt; the next link does not trust the restored binary's timestamp.

## Hardware graphics backend — under assessment

AOT and graphics architecture address different costs. Translating EE/VU to
ARM64 preserves CPU work; the current GS rasterizes primitives in compute
shaders. Metal compiles those shaders for the GPU, but this does not turn the
algorithm into rasterization by the GPU's dedicated raster units.

The priority is to assess reusing PCSX2's hardware GS before investing in
further compute micro-optimizations. The implemented path remains PS2 Web
Recomp → wgpu → Metal; the alternative is not integrated.
On November 15, 2026, the owner authorized this proof and a backend replacement
conditional on technical acceptance. EE/VU AOT execution must be preserved.

wgpu also offers graphics pipelines with hardware rasterization. The measured
cost of the current compute renderer does not establish an API limit or rule
out 4×. Reusing GS and its Metal backend requires an integration bridge;
keeping wgpu with the same GS would require implementing and maintaining
another device backend. That additional implementation is not this proof's
priority.

| Alternative | Benefit | Work and boundary |
|---|---|---|
| Existing compute GS | Preserves current integration, states and wgpu backend | C34 showed 47.9/47.8 FPS in one GoW II segment at 2×; no evidence of parity at 4× |
| Reuse PCSX2 hardware GS | Reuses graphics rasterization, target caching and specialized pipelines | Requires component isolation, an adapter, and state/synchronization/presentation validation; FPS unmeasured in this integration |
| PCSX2 GS with a new wgpu backend | Would preserve a portable graphics API with hardware rasterization | Requires a backend implementation and operation validation; neither implemented nor measured |

The candidate boundary is the GS queue consumer, after GIF packet ordering.
EE/VU AOT, DMA/VIF, IOP, audio, input and cards remain in the current runtime.
The bridge must cover:

- GIF packets with separate per-path state and CPU-observable signals.
- Privileged registers, interlaced fields and presentation at the original VBlank.
- Transfers/readback with fences when the consumer needs the data.
- Reset and backend-identified snapshots, with migration or explicit rejection
  of incompatible states; memory cards remain independent.
- SDL/AppKit window and Metal device lifecycle under one owner.

Source exposes these operations through `GS.h`/`GSState`, but the
`pcsx2-gsrunner` target links the complete `PCSX2` core. Configuration, Host,
ImGui and resources also participate: the installed package has no standalone
GS library ready to replace `wgpu-native`. GS code uses `GPL-3.0+`; adoption
requires a pin, sources/notices and review of the resulting package.
PCSX2 remains reference-only in the implemented product.

The first proof isolated GS from **2.8.2**, matching the installed PCSX2,
and linked it for ARM64 without PCSX2's EE/VU/IOP CPU implementations. GS,
cache and Metal backend sources remain unchanged. A private bridge supplies
host services; shaders are read from the existing 2.8.2 app. The isolated build
passed with existing tools, without requiring SDL3. It does not yet provide
a package independent of the installed application.

Synthetic GIF commands passed through GS → Metal → readback at 1×/2×/4×:
184,320 pixel comparisons, including scaled physical targets, and GS state
restoration after mutation. Input slot 0 requires one complete EOP-terminated
packet per call; the bridge must respect that contract. Execution was headless
and used no game AOT code.
[Identities, method and limits](../evidence/gs-hardware-proof.json).

The next criterion is integrating the AOT runtime queue, transfers and states.
Feedback/alpha/PCRTC, subpixels, presentation and gameplay with our own AOT
require validation, followed by comparable 1×/2×/4× audio-enabled measurements.
The synthetic test does not close fidelity or sustained performance. Adoption
depends on preserved behavior, improvement on the real path and independent
review; owner authorization does not replace those criteria.
Existing GS graphics backends allow investigating
Windows/Linux later; support requires our own builds and execution there.

[Measurements and limits](performance.md) · PCSX2 sources:
[GS interface](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2/GS/GS.h),
[GSRunner build](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2-gsrunner/CMakeLists.txt).
The proof uses the [pinned 2.8.2 release](https://github.com/PCSX2/pcsx2/tree/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3).
