# Native GS and experimental wgpu

[Português (Brasil)](README.md) · **English**

A `GSDevice` backend for the PCSX2 GS pinned in
[`third_party/pins.toml`](../../third_party/pins.toml). `GSState`,
`GSRendererHW`, the texture cache, selectors and shaders remain GS code.
This component translates resources and commands into wgpu. Normal game
runners still use the PS2 Web Recomp renderer.

| File | Responsibility |
|---|---|
| `AotSession.h/.cpp` | GS frontend session for an AOT host: GIF paths, registers, FIFO, thread ownership and pinned Freeze/Defrost codec |
| `GSDeviceWGPU.h/.cpp` | Textures, uploads, copies, downloads, pipelines and GS draw submission |
| `GSDeviceWGPUDisplay.cpp` | PCRTC composition and interlacing using GS shaders |
| `GSDeviceWGPUEmbedded.cpp` | Opt-in constructor with all four shaders embedded in the executable |
| `Context.h` | Queries the borrowed adapter identity and retains host instance/device; creates no adapter, window, surface or audio |
| `selector_macros.inc` | Maps GS selectors to reused Vulkan shader variants |
| `tests/` | Synthetic inputs, original Metal comparison and SW characterization |
| `runtime/` | Experimental GS/AOT host: device/surface, services, session and existing AOT linked through the SDL host |
| `provenance.json` | Revision, hashes and resource interface transformations |

The host defines CMake targets `ps2_reloaded_gs_core` and
`ps2_reloaded_wgpu_native`, with their prepared includes, definitions and
dependencies. `PS2_RELOADED_PCSX2_SOURCE` identifies the pinned tree.
`add_subdirectory` creates static library `ps2_reloaded_gs_wgpu`.
The host device must enable `Depth32FloatStencil8`, `DualSourceBlending`,
`TextureFormat16bitNorm` and `TextureAdapterSpecificFormatFeatures`.
The last two are native wgpu extensions; devices missing them are refused.
The host constructs `gswgpu::Context(instance, adapter, device)` with the
adapter that created the device. The constructor queries `wgpuAdapterGetInfo`
without retaining the adapter. The context outlives the device. It can supply
adapted shaders to the constructor or embed them at build time.

To present, the host supplies `Context::presentation`, implementing
`has_surface`, `acquire` and `finish`. This object also outlives the device;
its callbacks run on the GS owner. The host retains the surface, window and
target handles; the GS borrows a texture, view, format and dimensions.
An empty acquisition is skipped; a partial or invalid lease is returned
through `finish(false)`.

Normal GS commands and `PresentRect(COPY)` share one encoder;
`EndPresent` submits before `finish(true)`. The host area is cleared to black
in `RGBA8Unorm`/`BGRA8Unorm`, with point or bilinear sampling. Explicit skips,
missing surfaces and empty acquisitions still submit pending GS work.
Destruction returns any active lease before releasing the device. The COPY
shader is reused; additional filters and a GS-owned UI remain outside scope.
Synthetic fixtures check pixels and submission using readback external to GS,
as well as skips, partial targets, repeated calls and cancellation.

`UploadStream.h` maintains 1 MiB pages and ranges aligned to the device's
uniform/storage buffer limits. Vertices, indices and constants occupy distinct
ranges during a submission. Allocation copies CPU data; `submit` batches
staging by page before enqueuing commands, then recycles the offsets. Queue
order protects earlier submissions without an extra GPU wait. Downloads and
copy scratch remain separate. The fixture verifies growth, padding and reuse
across submissions without a CPU wait, alongside GS pixel/AREF checks.

HW draw passes are reused while color and depth attachments match. The
device retains their views until the pass ends; copies, clears, utilities,
downloads and submissions end the pass before continuing. Each draw reapplies
its bindings and dynamic state. Fixtures check copy ordering and pixels/Z
after RT/DS changes. FIX stays outside the immutable blend key; VS/PS modules
are reused by selector, retaining the complete pixel-shader key.

## GS session for AOT

`ps2_reloaded_gs_aot` provides `gswgpu::AotSession` over the existing device.
The host lends initialized `Context`, ImGui context and GS services; it owns
adapter selection, queues, window and audio. The session owns the GS frontend
and device. A global reservation prevents two sessions; every operation requires
the owner thread. `releaseOwner` drains GS work before handoff. Close precedes
destruction of borrowed objects.

Transfers preserve the runtime's three GIF paths; FIFO uses original GS APIs.
Frames carry 19 privileged registers, field and number; a repeated number does
not present again. Snapshots wrap original Freeze v9 with source revision,
scale, metadata, size and checksum. Identity and length are checked before
restore. Format 2 also transports native cache dimensions, MRU order and age;
format 1 remains readable without that history. Freeze v9 omits the read FIFO cache, so snapshots with pending reads
are refused. The format also omits interlace/upscaled-target history;
continuation of partially assembled primitives is not accepted.
[C41 contract, coverage and limits](../../docs/en/rendering.md#gs-session-and-aot-snapshots).

The target defaults ON with the audited shader pack.
`PS2_RELOADED_GS_AOT_SESSION=OFF` retains the isolated device build; forcing ON
without that pack is refused. The Rust builder enables the session and also
returns `ps2_reloaded_gs_aot_checks`. This own fixture takes the Metal resource
directory, uses the device test's isolation/finite supervision, and starts no
guest CPU. This GS/wgpu path was executed only on macOS ARM64/M4; the
interface's Vulkan convention mapping does not certify Linux/Windows.
The original GS/Vulkan component has [separate acceptance](../../docs/evidence/gs-vulkan-component.json).

The Metal reference uses Freeze/Defrost and a typed native size-history list,
independently of the `AotSession` envelope/parser. Strict upscaled-history
comparison still fails on both devices.
[Reference state and limits](../../docs/evidence/gs-state-reference.json).

Resource preparation is a Rust development tool:

```sh
scripts/cargo.sh run --locked -p runtime-bridge --example prepare_gs_wgpu -- . "$PCSX2_SOURCE"
```

`PCSX2_SOURCE` identifies the pinned source revision. The tool checks all
four originals and every transformation against `provenance.json` without
changing the source. Its output under `.work/gs-wgpu/resources/` contains
GLSL, `gs_wgpu_resources.h` and `origin.json`. Warm preparation preserves
files; damaged content is repaired using whole-file replacement.

Pass that directory as `-DPS2_RELOADED_GS_WGPU_RESOURCES=...` to the host's
CMake build. It verifies all five outputs directly against the versioned
manifest and enables `GSDeviceWGPU(context, api)`, requiring no GLSL file
reads at runtime. The generated header embeds PCSX2 GPL code and retains
that license. A Rust entry also builds the full component on macOS ARM64:

```sh
scripts/cargo.sh run --locked -p ps2-reloaded --example build_gs_wgpu -- . "$PCSX2_ARCHIVE"
```

`PCSX2_ARCHIVE` is the PCSX2 source archive identified in `pins.toml`.
Preparation checks all 2,934 original files against the pinned tree without
changes to that tree. A complete active tree retains the same files with six
preimage/result-verified adaptations: renderer coverage/growth/RTA, cache
history/field protection, `GSState.h` vertices, `GSState.cpp` uploads and Metal
initialization/clear. C66 recipes preserve shaders and geometry. Sources,
relative includes, PCH and consumers use this tree, whose inventory is checked
before/after build. Changed content, extra files and links are refused;
receipts record `active_source_overrides = 6` and the tree hash.
Seven helpers are extracted with their original function bodies.
`standalone/` builds GS/common, dependencies included in the source, our
device and the test host. It does not compile guest EE/VU/IOP CPUs.

This build requires CMake/Ninja/Clang, pkg-config and the developer libraries
at the versions pinned in `third_party/pins.toml`; it uses the macOS SDK's
zlib and the already prepared wgpu-native. No installer is invoked.
Receipts record linked libraries, inputs and binaries. Preparation refuses
modified sources and links at mutable destinations; warm builds reuse
objects. Input hashes invalidate local objects even when timestamps are
preserved. The command does not execute the test or open a window.
Automatic acquisition of these prerequisites and adoption by normal runners
remain pending. The component exports `GSComponentTargets.cmake`, retaining
the actual library graph, includes and definitions for the experimental host.

Rust builder `gs_runner` links existing game AOT to `runtime/` in a
separate cache. GIF queue/ordering, CPU, audio, window, input and cards remain
PS2 Web Recomp code; GS receives commands through the C41 session. All eight
source adaptations are checked before writing staging files. Original files,
normal receipt and saves are read-only during the build.
[C42 command and contract](../../docs/en/development.md#experimental-gs-runner-build).
This entry builds without running a game or promoting the backend.

Pipeline identity includes immutable descriptor state; FIX remains dynamic
blend color on each draw. Selector-indexed VS/PS modules are retained and
reused across pipelines, following the Metal backend. The fixture varies FIX
through 129 values, checks pixels and distinguishes three blend operations
using the same modules.

TFX goes through eight verified stages. Besides interfaces and bindings, the
preparation normalizes two cases in Naga's GLSL frontend: matrix-column alpha
access through a temporary vector and the `gl_FragDepth` built-in without a
redeclaration. The converter has two stages: split sampler and the same
depth built-in treatment. These normalizations preserve arithmetic. The
sixth TFX stage ports the original Metal depth workaround for Apple GPUs:
+2⁻³² at both vertex loads before AA1 expansion and −2⁻³² in the fragment
before flooring. The device forces shader depth for depth-tested or writing
draws. Selection requires the Metal backend and Apple identity, without
identifying games. Only intermediate depth changes; original color and guest
logic remain. [Origin, controls and limits](../../docs/evidence/gs-wgpu-apple-depth.json).
The seventh stage makes addresses explicit at the four integer `Texture`
loads: negative axes saturate to zero; loads at/past the actual upper image
extent return zero. This follows GS wrap/region rules and preserves
framebuffer-fetch branches and filtered sampling. Own tests cover color,
native depth and R32F, including nonuniform patterns and negative coordinates.
[C38 contract](../../docs/evidence/gs-wgpu-integer-loads.json).
Fixtures compare
six converters, own values/patterns, unwritten borders and a later Z-tested
draw against independent expectations and original Metal.

C39 handles depth regions with a complete-source GPU read and a buffer
offset for the `R32F` write. Own/Metal oracles verify guards, f32 bits and
pending clears; scratch scales with the source.
[Copy contract](../../docs/evidence/gs-wgpu-depth-regions.json).

The eighth TFX stage keeps original `LineAA1` coordinates during expansion
and converts Y only at output-position assignment. An own grid compares full
RGBA, visibility and unwritten Z, with constant/gradient interpolated color;
IIP remains enabled. Other selectors retain their paths.
[C40 contract](../../docs/evidence/gs-wgpu-aa1-coordinates.json).

Draw submission runs the main and alpha second pass in GS order, sharing
geometry and textures. Each pass retains its selectors, color mask, depth,
alpha reference and barriers. Separate constant buffers prevent the second
AREF from replacing the first before submission. Feedback copies follow
writes between passes and groups. A `no_color` pass uses only the depth
attachment. When `no_color` is set and DS is absent, no draw is submitted.

Native depth textures and `R32F` use nonfiltering read bindings; color textures
retain filtering bindings. Resource class participates in pipeline identity
and sampler selection. Depth/channel paths retain original GS `texelFetch`
and arithmetic without an extra conversion. An ordinary linearly filtered
`R32F` read is refused before drawing. Own fixtures compare depth formats
1/2/3, coordinates, AEM, clamp/wrap and class switching against integer
expectations and original Metal.

ColorClip uses `RGBA16Unorm`, retaining RGB in the 16-bit integer range and
normalized 8-bit alpha. The device runs the original init/resolve converters
and retains the target through the GS `Get/SetColorClipTexture` contract.
Accumulated bounds, early resolution and recycling follow frontend
transitions. Clears use floating-point 65535/255 divisors. Own fixtures check
raw 16-bit words, wrapping, masks, feedback and lifecycle; four deliberate
defect controls verify these contracts.

`PS2_RELOADED_GS_WGPU_TESTS=ON` adds macOS fixture
`ps2_reloaded_gs_wgpu_checks`, requiring test-service target
`ps2_reloaded_gs_test_host`. Arguments, in order: adapted TFX path,
`convert-wgpu.glsl` path and the pinned version's Metal resources directory.
`merge-wgpu.glsl` and `interlace-wgpu.glsl` sit alongside the converter.
With embedded resources, the only required argument is the Metal directory;
the fixture does not read GLSL files.
The fixture uses a private working directory containing `tmp/`, with
`TMPDIR` and `XDG_CACHE_HOME` pointing into its test area.
Supervise execution with a finite deadline; callbacks have an internal
ten-second deadline. `--strict-sw-points` adds the HW/SW differential that
still fails on 18 pixels and returns a nonzero exit code.
The default gate materializes the Metal clear before ColorClip conversion.
`--strict-metal-colclip-clear` retains a deferred clear in the Metal control.
The C35/C36 failure belongs to the archived integer-divisor artifact; C65
applies float divisors to the reused device. The GS/wgpu component requires
a fresh run to qualify its result with that source.
[C65 contract and limits](../../docs/evidence/gs-metal-colorclip-clear.json).

Native GS/Metal includes C66 coherence and `--partial-growth-only`:
80 CT32/CT24/H8/H4 upload/growth scenarios into CT32 at 1×–4×.
Strict Flush passes the native
suite; the legacy RTA diagnostic remains separate. This does not qualify
GS/wgpu execution or focused window/audio/FPS.
[C66 contract](../../docs/evidence/gs-target-coherence.json).

Samplers use a cache of up to 64 combinations normalized by the pinned API's
defaults. Temporary RT/DS snapshots reuse the original GS pool; copies and
barriers preserve read/overwrite order. Counters distinguish resource creation
from passes and submissions.
[Contract, controls and limits](../../docs/en/rendering.md#resource-reuse-in-gswgpu).

The implementation is partial and rejects missing operations explicitly.
EXTBUF/YUV and several converters have code but have not received acceptance.
Comparisons cover a finite Metal/M4 subset. The private AOT integration
uses separate GoW I/II code and saves through the existing SDL/audio host.
At 2×/1024×896, 30 GoW I and 27 GoW II images have maximum channel deltas
2 and 3 against Metal. GS command digests agree; FIFO returns were not exercised.
[Scenes and limits](../../docs/evidence/gs-wgpu-aa1-coordinates.json).
The owner's 2× evaluation still fails: stutter/choppy audio, with 23 audio
underruns in the 4,500-frame session. Focus was lost during part of the run;
it does not certify sustained performance. New 4× measurements await 2× acceptance.
Full bootstrap, other-scene fidelity, sustained audio/cadence, window
transitions, product integration and Windows/Linux remain open.
[Component](../../docs/evidence/gs-wgpu-assessment.json),
[AOT/GLSL](../../docs/evidence/gs-wgpu-aot.json) and
[host, performance and limits](../../docs/evidence/gs-wgpu-host.json).

PCSX2-derived code and this backend: **GPL-3.0-or-later**;
[full terms](COPYING.GPLv3). This component has its own license.

## Native devices

`NativeDevice.h` selects `MetalDevice.mm` or `VulkanDevice.cpp`.
These adapters reuse `GSDeviceMTL`/`GSDeviceVK`, exposing submission, drain
and physical state planes without reimplementing rendering.
The Linux Vulkan component has its own build/tests; the Linux game runner
is not integrated yet. [Usage](../../docs/en/development.md#linux-gsvulkan-component).
