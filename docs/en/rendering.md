# Rendering

[Português (Brasil)](../rendering.md) · **English**

Rendering uses PS2 Web Recomp's GS with general PS2 Reloaded adaptations.
CPU/WGSL retain the existing pipeline. The priority is accurate GS behavior
at 1× before upscaling; game assets/code remain original.

## AA1 and interpolation

AA1 computes line/triangle-edge coverage with seven-bit alpha. Edges test
depth without writing Z; interiors retain writes. Texturing, Gouraud, fog,
scissor, alpha test, DATE, PABE, FBA and masks follow the existing pipeline.

Original geometry helpers in `native/aa1_geometry.hpp` and a dedicated WGSL
AA1 pipeline preserve batch order. Difference-form interpolation preserves
constant attributes; fog uses 256−f and f weights. Ordinary shading receives
the same attribute/fog fixes. No game/icon/frame/tutorial-coordinate detection.

## Texture sampling

Filtering uses four-bit fractional weights and per-axis truncation instead
of float interpolation rounded only at the end. CPU and both WGSL samplers
share the rule and preserve constant colors/alpha. This improves textured
text without replacing fonts or adding a presentation filter. Sampling
precision and AA1 solve different mechanisms.

## PCRTC composition

Scanout describes both DISPLAY/DISPFB circuits, formats, offsets, rectangles
and magnification. PMODE controls selection/blending; MMOD, ALP, SLBG and
captured BGCOLOR belong to the same descriptor. Capture/presentation use
the composed image, including both enabled circuits.

## Surface and VSync

Timeout/Occluded retain the surface and submit pending work. Outdated/Lost/Error
request surface reconfiguration. Presentation prefers
advertised Mailbox, otherwise FIFO. Both synchronize whole frames. FIFO can
add waiting; Mailbox can discard intermediate presentations. Emulated
clocks remain unchanged.

On macOS, C20 checks AppKit-published availability before image acquisition.
During transitions/occlusion, GS work submits without presentation; recovery
and failures preserve the SDL delegate.
[Mechanism and concurrency limits](audio-timing.md#ui-and-gs-consumer).

## Resolution and limits

Internal scaling multiplies the GS grid; window size/HiDPI controls
presentation. A larger window does not add detail to original textures.
Default is 1×; 2×/3× have synthetic coverage. Internal 4K, mipmaps, feedback
alpha, full interlacing/timing and complete scene coverage remain open.
No additional smooth-presentation filter is active.

Implementation: `patches/ps2-web-recomp-aa1.toml`, `ps2-web-recomp-display.toml`
and `ps2-web-recomp-presentation.toml`. [Adaptation map](CONTRIBUTIONS.md).
Evidence: [AA1](../evidence/aa1-audio-validation.json),
[PCRTC](../evidence/gs-pcrtc.json), [sampling](../evidence/gs-texture-filter.json),
[VSync](../evidence/gs-vsync.json).
[Differential validation](differential-testing.md) · [Audio/cadence](audio-timing.md).
