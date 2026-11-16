# GS on wgpu — experimental

[Português (Brasil)](README.md) · **English**

A `GSDevice` backend for the PCSX2 GS pinned in
[`third_party/pins.toml`](../../third_party/pins.toml). `GSState`,
`GSRendererHW`, the texture cache, selectors and shaders remain GS code.
This component translates resources and commands into wgpu. Normal game
runners still use the PS2 Web Recomp renderer.

| File | Responsibility |
|---|---|
| `GSDeviceWGPU.h/.cpp` | Textures, uploads, copies, downloads, pipelines and GS draw submission |
| `GSDeviceWGPUDisplay.cpp` | PCRTC composition and interlacing using GS shaders |
| `GSDeviceWGPUEmbedded.cpp` | Opt-in constructor with all four shaders embedded in the executable |
| `Context.h` | Retains instance/device handles supplied by the host; creates no adapter, window, surface or audio |
| `selector_macros.inc` | Maps GS selectors to reused Vulkan shader variants |
| `tests/` | Synthetic inputs, original Metal comparison and SW characterization |
| `provenance.json` | Revision, hashes and resource interface transformations |

The host defines CMake targets `ps2_reloaded_gs_core` and
`ps2_reloaded_wgpu_native`, with their prepared includes, definitions and
dependencies. `PS2_RELOADED_PCSX2_SOURCE` identifies the pinned tree.
`add_subdirectory` creates static library `ps2_reloaded_gs_wgpu`.
The host device must enable `Depth32FloatStencil8`, `DualSourceBlending`,
`TextureFormat16bitNorm` and `TextureAdapterSpecificFormatFeatures`.
The last two are native wgpu extensions; devices missing them are refused.
The host keeps `gswgpu::Context` alive until device destruction. It can supply
adapted shaders to the constructor or embed them at build time.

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
Preparation checks all 2,934 files against the pinned tree without changes.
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
Automatic acquisition of these prerequisites and adoption by game runners
remain pending.

TFX goes through five verified stages. Besides interfaces and bindings, the
preparation normalizes two cases in Naga's GLSL frontend: matrix-column alpha
access through a temporary vector and the `gl_FragDepth` built-in without a
redeclaration. The converter has two stages: split sampler and the same
depth built-in treatment. Original arithmetic is preserved. Fixtures compare
six converters, own values/patterns, unwritten borders and a later Z-tested
draw against independent expectations and original Metal.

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
`HOME`, `TMPDIR` and `XDG_CACHE_HOME` pointing into its test area.
Supervise execution with a finite deadline; callbacks have an internal
ten-second deadline. `--strict-sw-points` adds the HW/SW differential that
still fails on 18 pixels and returns a nonzero exit code.
The default gate materializes the Metal clear before ColorClip conversion,
preserving initial pixels while avoiding the reference's integer-literal
divergence. The candidate still exercises its deferred clear and integer
oracles. `--strict-metal-colclip-clear` retains the unnormalized Metal path
and fails. [C36: cause and limits](../../docs/en/CONTRIBUTIONS.md#c36--draft-for-pcsx2).

The implementation is partial and rejects missing operations explicitly.
EXTBUF/YUV and several converters have code but have not received acceptance.
Comparisons cover a finite Metal/M4 subset. The private GoW II AOT integration
displayed the menu and opening cinematic through EE frame 9,000 headlessly.
The Rhodes Bathhouse save loads through EE 2,400 with character and beam present.
One RGB frame compared with GS/Metal differs in 40/229,376 pixels (maximum
5/255), using the same AOT/runtime archives. Gameplay, other scenes and FPS
on this backend remain open.
Full bootstrap, presentation, audio, product integration and Windows/Linux
remain pending. [Component](../../docs/evidence/gs-wgpu-assessment.json) and
[AOT, GLSL regressions and limits](../../docs/evidence/gs-wgpu-aot.json).

PCSX2-derived code and this backend: **GPL-3.0-or-later**;
[full terms](COPYING.GPLv3). This component has its own license.
