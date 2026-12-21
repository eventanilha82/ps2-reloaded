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

macOS execution renews one staging area per game, retaining the original
artifact and per-session provenance. [Copies, signatures and libraries](development.md#macos-launch-staging).

## Snapshots and EE threads

Snapshots have separate renderer, mixer and ABI families. The common policy
in `native/state_format.hpp` and the CLI retains explicit reader sets:

| Family | Current writer | Legacy reader |
|---|---|---|
| Normal runtime | 44 | 2–7, 14, 24, 34 |
| GS/wgpu, Web Recomp SPU2 | 45 | 10/11/15/25/35 |
| GS/Metal, Web Recomp SPU2 | 46 | 12/16/26/36 |
| GS/Metal, PCSX2 SPU2 | 47 | 13/17/27/37 |
| GS/Vulkan x86_64, Web Recomp / PCSX2 | 48 / 49 | 18/28/38 · 19/29/39 |
| GS/Vulkan ARM64, Web Recomp / PCSX2 | 50 / 51 | 20/30/40 · 21/31/41 |
| GS/D3D12 x86_64, Web Recomp / PCSX2 | 52 / 53 | 22/32/42 · 23/33/43 |

Starting with formats 34–43, snapshots record the pending VSINT deadline in
the EE event vector. An earlier state already contains the CSR and FIELD produced by that
runtime. The reader restores those values and the recorded events, and
the next VBlank applies the current phase. [C365 regression](../evidence/video-phase.json).

Formats 44–53 save the partition between the input FIFO and the IPU's
internal buffer. `CTRL.IFC` and `BP.IFC` report the same queue count. FDEC
advances at command start and preserves its phase while
waiting for the read. When loading a legacy state, the runtime preserves
bytes and cursor. It reconstructs prefetch for a completed FDEC and
otherwise starts with the remaining data in the FIFO.
[Emotion Engine User's Manual, §8.3](https://studylib.net/doc/25813272/emotion-engine-user-s-manual).

Outside FDEC and VDEC, reading `IPU_CMD` requests 32 bits without moving
the cursor and updates the held value once all 32 bits are available.
FDEC and VDEC expose the command result. Snapshots preserve the held value
in the existing `g_result` field. [C387 regression](../evidence/ipu-command-data-integrated.json).

While a DMA channel is active, a write to `CHCR` can change only `STR`.
Clearing that bit stops the channel. The next write with the channel
stopped can change direction, mode and tag. The snapshot format records
the channel state in the existing fields. [C389 regression](../evidence/dmac-chcr-integrated.json).

Hidden ACC overflow travels with CPU and thread contexts. In the measured
ARM64 ABI it occupies padding in the 1,440-byte CPU; the in-memory thread
grows from 768 to 784 bytes. Field records occupy **760 bytes**, compared
with 756 in formats 14–23. The legacy POD reader consumes a frozen 768-byte
prefix with compile-time size/offset checks.

Pre-24 states initialize absent history to zero, even if older padding
contains other bits. This cannot reconstruct history the old producer never
saved. Current records reject values other than 0/1. CPU/thread reads use
temporaries, preserving those destinations on truncation/invalid flags
without making the entire load transactional.

Build, refresh and GS staging share headers/codecs; receipts bind archives
to all 13 effective headers. Older executables retain older readers. Memory
cards remain separate from snapshots. Other PODs, native byte order and ABIs
retain whole-format portability limits.
[Regressions and limits](../evidence/ee-accumulator.json).

## Warm AOT and resolution

`build` translates and compiles the game. `compile-vu` extends VU coverage;
`refresh-runtime` rebuilds changed runtime dependencies and relinks existing
EE/VU objects for ordinary profiles. `run` loads the ready executable. Startup still includes hashes,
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
from the pin and codegen adaptation accompanies generated sources; ordinary
refresh regenerates EE only when it changes. Regeneration reuses original ELF/entries,
keeps VU sources and writes only changed content. Failures preserve the prior
runner/receipt; the next link does not trust the restored binary's timestamp.

For native ISO profiles, `gs_incremental.rs` checks prior inputs and invokes
`port.sh --no-explore` in a new stage. The original pipeline recompiles EE/VU;
origin v3 separates initial discovery, current AOT and lineage. Publication
occurs last, preserving the selected artifact and saves during failure or
cancellation. [Flow and limits](development.md#continuing-a-direct-native-profile).

## Hardware graphics backend — under assessment

AOT and graphics architecture address different costs. Translating EE/VU to
ARM64 preserves CPU work; the current GS rasterizes primitives in compute
shaders. Metal compiles those shaders for the GPU, but this does not turn the
algorithm into rasterization by the GPU's dedicated raster units.

The priority is stabilizing PCSX2 GS/Metal on macOS, preserving EE/VU AOT
and the PS2 Web window/audio host. The default remains PS2 Web Recomp → wgpu
→ Metal; the hardware GS has a reproducible opt-in CLI flow.
Rust selects the backend by target OS. The shared CMake driver accepts
imported AOT or sources from the existing translators. `build-gs --iso`
orchestrates EE/VU discovery, GS, registration and execution on macOS/Metal
and Linux/Vulkan; direct origins and legacy imports have distinct contracts.
Linux still needs qualification per game, GPU and package. The Direct3D 12/
Windows component reuses `GSDevice12`, its shaders and original libraries;
its native gate uses WARP with own inputs. The Windows game builder,
window/audio and physical GPU retain separate acceptance.
[Host contract](development.md#shared-native-aot-host).
The experimental Metal build stages three pinned original GPU libraries from
the installed PCSX2. Adoption requires both games, audio and window transitions.

| Retained component | Retirement condition |
|---|---|
| Experimental GS/wgpu | GS/Metal accepted in both games for performance, audio and transitions; retain one control |
| Private Metal bridge prototypes | Rust/CMake build reproduced and validated; retain useful reference and saves |
| Current compute renderer | Replacement and independent package validated; preserve EE/VU AOT and persistence |

wgpu also offers graphics pipelines with hardware rasterization. The measured
cost of the current compute renderer does not establish an API limit or rule
out 4×. Reusing GS and its Metal backend requires an integration bridge;
keeping wgpu with the same GS would require implementing and maintaining
another device backend. It must preserve the GS frontend and validate
feedback, shaders, performance and window transitions before adoption.

| Alternative | Benefit | Work and boundary |
|---|---|---|
| Existing compute GS | Preserves current integration, states and wgpu backend | C34 showed 47.9/47.8 FPS in one GoW II segment at 2×; no evidence of parity at 4× |
| Reuse PCSX2 hardware GS | Reuses graphics rasterization, target caching and specialized pipelines | GoW II prototype ran at 2×/4×; transition audio/presentation, comparable performance, fidelity and packaging remain open |
| PCSX2 GS with a new wgpu backend | Would preserve a portable graphics API, hardware rasterization and the existing host | Partial device with GS frontend/FIFO comparisons on M4; complete implementation, scenes, FPS and other platforms pending |

Experimental component [`native/gs_wgpu`](../../native/gs_wgpu/README.en.md)
implements `GSDevice` over the **pinned wgpu-native 29.0.1.1**. `GSState`,
`GSRendererHW`, the cache, selectors and shaders are reused. The host supplies
instance/device handles; the component retains them without creating another
window, surface, adapter selection or audio output. The device must enable
`Depth32FloatStencil8` and `DualSourceBlending`.

`AotSession` groups GS frontend ownership and the GIF/FIFO/frame contract
over that borrowed context. The host retains queues and services. Its pinned
Freeze/Defrost codec refuses pending FIFO reads omitted by the original
format. [C41 boundary](rendering.md#gs-session-and-aot-snapshots).

C42 makes the experimental host buildable through Rust/CMake: it imports
existing AOT and the exported GS target graph, stages queue-consumer
adaptations, and reuses PS2 Web runtime, window and audio. In the wgpu path,
`runtime/HostGPU` owns device/surface handles; the original Metal device retains
Metal presentation. `RuntimeBridge` owns the session and closes GS
on its owner thread before the SDL host. Test services are not linked into
the runner. Inputs, headers and libraries are checked before/after building;
the separate cache does not replace the normal runner/receipt.
[Build and write boundaries](development.md#experimental-gs-runner-build).

The CLI exposes `build-gs` and `run/verify --native-gs` for this opt-in path.
For normal-flow acceptance, the packager can select native GS in the
candidate manifest. This mode uses the bundled inputs for builds and updates.
Verification and execution read the same receipt. `--legacy-gs` selects the
Web Recomp receipt on request.
`gs_runtime.rs` registers artifacts by hash and publishes the receipt after
copying/verifying executable, ELF, origin and shaders. The host receives the
verified directory through `PS2_GS_RESOURCES`; the launched process does not
use the compiler cache for resources. Its linked runner is independent of
later AOT refreshes. Cards retain their ELF identity.
`macos_libraries.rs` closes dynamic dependencies against pins and prepares
eight dylibs/notices with relative load paths in signed copies identified by
hash. New artifacts/launches load those copies; older receipts retain the
previous contract. Consumer preparation and default adoption still have
separate gates. [Distribution](distribution.md#gsmetal-libraries).

The original GS Vulkan shaders retain their calculations. Adaptation makes
varyings explicit, splits image/sampler bindings, remaps constants and adjusts
viewport conventions. Expanded point quads are centered on hardware-point
positions. Hashes and transformations are in the
[component manifest](../../native/gs_wgpu/provenance.json).

Feedback follows `multidraw_fb_copy`: GPU snapshots and copies between
`drawlist` groups in original order. Upscaled AA1 copy bounds cover the
expanded edge in native-pixel units. Depth uses GPU DS snapshots and a
depth-aspect sampling view; DS -> R32F readback also stays on GPU until the
requested download. Uploads order previously encoded work, clears remain
pending until use, and completed downloads can be remapped.

The synthetic matrix compares physical color and native color/Z FIFO against
original Metal at 1×/2×/4×. It covers expansion, AA1, PCRTC composition and
weave/bob/blend/MAD histories. The native triangle matches the SW rasterizer;
the strict fractional-point HW/SW differential retains 18 differences. It
remains a failure and also occurs with the original Metal device.

Rust preparation verifies all four shaders and generates an embeddable header;
CMake checks their hashes against the versioned manifest.
The Rust/CMake build recompiles the component with the verified original GS tree;
it uses developer prerequisites already available at the pinned versions.
Automatic prerequisites and complete conversion/hazard, depth, multipass and
presentation coverage remain open. EXTBUF/YUV and initial interlace-history
fields have no acceptance. Both games' AOT replays retain the 57 C41 2×
captures; residual Metal differences and GoW I restore remain open.
Focused FPS/audio and window transitions need their own acceptance before
adoption. [Build, measurements and limits](../evidence/gs-wgpu-aot-build.json).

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

The next prototype connected this queue to GoW II AOT. Path1 uses the generic
`Transfer<3>` streaming entry, matching MTGS and preserving fragments/multiple
EOPs; paths2/3 keep independent entries. State adds initialized active read
FIFO bytes to upstream freeze/defrost. Fixtures passed at 1×/2×/4×, and a
continuous/resumed replay preserved the entire snapshot. Owner-observed
2×/4× sessions had window-transition audio cuts: an in-flight Metal acquisition
blocked GS and then the PCM producer. The asynchronous presentation candidate
has not passed the performance gate. [Results and limits](../evidence/gs-aot-proof.json).

Feedback/alpha/PCRTC, subpixels, presentation and gameplay with our own AOT
need broader validation, including comparable 1×/2×/4× audio-enabled measurements.
The synthetic test does not close fidelity or sustained performance. Adoption
depends on preserved behavior, improvement on the real path and independent
review; owner authorization does not replace those criteria.
Existing GS graphics backends allow investigating
Windows/Linux later; support requires our own builds and execution there.

[Measurements and limits](performance.md) · PCSX2 sources:
[GS interface](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2/GS/GS.h),
[GSRunner build](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2-gsrunner/CMakeLists.txt).
The proof uses the [pinned 2.8.2 release](https://github.com/PCSX2/pcsx2/tree/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3).

## Original SPU2 as a candidate component

`native/spu2` shares the GS pinned PCSX2 source. Original DSP, DMA and
Freeze/Thaw receive callbacks for existing PS2 Web IOP RAM, registers and
jobs. The boundary delivers PCM to the current sink; it imports no PCSX2
CPUs and runs no game during component checks.

Its own snapshot retains active ADPCM history, IRQs and the PCM batch.
Rust includes these files and the mixer choice in build identity. With
GS/Metal, build-gs --spu2 pcsx2 makes CMake replace the two IOP source units
and link the original bridge/DSP. The receipt records the backend and the
executable confirms it; web-recomp remains the default. Check targets stay
separate. The current SPU2 will be retired after substitute acceptance
in both games, state, MMIO/DMA, packaging, EOF, AV sync, audio and performance.
The candidate stays opt-in until that acceptance. Each GS/Metal mixer uses
its own snapshot family. The header rejects incompatible combinations before
reading CPU/RAM. Older receipts without an SPU2 field retain their original
contract. [Snapshot families](#snapshots-and-ee-threads) · [DSP contract](audio-timing.md#original-dsp-component-on-arm64).
