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
| `Context.h` | Retains instance/device handles supplied by the host; creates no adapter, window, surface or audio |
| `selector_macros.inc` | Maps GS selectors to reused Vulkan shader variants |
| `tests/` | Synthetic inputs, original Metal comparison and SW characterization |
| `provenance.json` | Revision, hashes and resource interface transformations |

The host defines CMake targets `ps2_reloaded_gs_core` and
`ps2_reloaded_wgpu_native`, with their prepared includes, definitions and
dependencies. `PS2_RELOADED_PCSX2_SOURCE` identifies the pinned tree.
`add_subdirectory` creates static library `ps2_reloaded_gs_wgpu`.
The host device must enable `Depth32FloatStencil8` and `DualSourceBlending`.
The host keeps `gswgpu::Context` alive until device destruction and supplies
adapted shaders. Automatic GS/resource staging remains pending.

`PS2_RELOADED_GS_WGPU_TESTS=ON` adds macOS fixture
`ps2_reloaded_gs_wgpu_checks`, requiring test-service target
`ps2_reloaded_gs_test_host`. Arguments, in order: adapted TFX path,
`convert-wgpu.glsl` path and the pinned version's Metal resources directory.
`merge-wgpu.glsl` and `interlace-wgpu.glsl` sit alongside the converter.
Supervise execution with a finite deadline; callbacks have an internal
ten-second deadline. `--strict-sw-points` adds the HW/SW differential that
still fails on 18 pixels and returns a nonzero exit code.

The implementation is partial and rejects missing operations explicitly.
EXTBUF/YUV and several converters have code but have not received acceptance.
Comparisons cover a finite Metal/M4 subset without games or FPS; full
bootstrap, presentation, AOT integration and Windows/Linux remain pending.
[Coverage and limits](../../docs/evidence/gs-wgpu-assessment.json).

PCSX2-derived code and this backend: **GPL-3.0-or-later**;
[full terms](COPYING.GPLv3). This component has its own license.
