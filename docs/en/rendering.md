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
Default is 1×. `run <game> --scale N` selects 1–8× and overrides the manifest,
without changing assets, logic or clocks. It configures the existing renderer's
scale constant; shaders and pixel rules remain unchanged.
No additional smooth-presentation filter is active.

C26 bounds the choice by adapter buffer, storage-binding and texture limits.
The calculation covers fixed cache/decode buffers (16 MiB) and scaled scratch
(8 MiB × N²); it is not a total memory budget or a guarantee for a scene's
dynamic buffers. Configuration also requests the advertised texture limit.
The bin-reference accumulator uses 32 bits; extreme high-scale workloads can
exceed it. Count/capacity guards and splitting or refusing large batches remain
pending before accepting those workloads.
The requested/effective confirmation appears only after complete initialization;
mirror presents through the CPU at 1×. The launcher refuses to certify an
upscaled run with fallback, GPU errors or a different effective scale.

An older cache needs `refresh-runtime` before requesting scale >1×; refusal occurs
before opening the game. Changing N on an updated runner does not recompile
EE/VU. [Measured scope and actual pixels](performance.md#resolution).
Scales above 1× are experimental. A bilinear 1:1 copy of a target containing
its own subpixels preserves sprite values but shifts intermediate samples
in triangles. The 1× control passes; identical native-grid points do not
detect this defect. General rendered-target sampling is the next quality
criterion.

Mipmaps, feedback alpha, full interlacing/timing, scene coverage and sustained
performance remain under validation.

## Decode coherence

C30 tracks physical 8 KiB pages. GS bases use 256-byte units, so one logical
page can cross two physical pages. Marking and queries include both, wrapping
within 4 MiB of VRAM. Uploads permit native decode only after replacing every
byte and bit of a physical page; contiguous logical-page intervals are merged
before this decision. Partial-bit formats remain conservative.
The 2048-coordinate wrap is split independently on each axis before computing
the pages reached by uploads and local copies.

This prevents a single-phase cache from discarding rendered-target subpixels
after unaligned uploads/copies. The map remains a conservative decode
eligibility control. Filter selection for native, scaled or mixed sources
requires its own provenance model and remains open.
[Regressions and limits](../evidence/gpu-decode-pages.json).

## Local-copy capacity

C31 bounds the source snapshot to the copy region of scratch, separate from
display history. Rectangles up to 1,048,576 native pixels retain the compact
snapshot; larger copies freeze the physical 4 MiB of VRAM across all scale
phases and extract source-format fields during writes. This prevents packed
pixels from expanding beyond the reserved capacity without growing the
allocation or changing format normalization.

Regression checks cover whole VRAM and a display-history guard at 1–8×, including
the maximum 4095×4095 rectangle, 13 source formats, directions and wrap.
The C31 fixture uses equal values at colliding destinations. C32 handles
ordering between different writes.
[Method and limits](../evidence/gpu-local-copy.json).

## Local-copy ordering

C32 retains the direct path when it proves destination fields are distinct.
The proof requires unwrapped coordinates, a page width compatible with pitch,
and a span below the physical period of 512 pages. Otherwise, a pass elects
the largest destination index `y*w+x+1` per field; only that pixel writes,
across every phase. DIR still selects the frozen source. This reproduces
the existing CPU runtime's contract.

Transient winner storage grows on demand from 4 to 32 MiB, independently
of scale. Every copy clears its domain before election. Adapter limits and
creation failures are checked; old groups are replaced only after new groups
are created, and pending groups cannot execute. Raster/decode and copy use
separate groups with the same slot 7 in
[statically disjoint entry-point interfaces](https://www.w3.org/TR/WGSL/#resource-interface).
Winner storage is excluded from snapshots; its values are never reused as
state between copies.

Regressions check 4/8/16/24/32-bit fields, winner indices even with equal
data, queued commands, buffer growth and return to decode/raster.
This does not define the provenance needed for scaled target filtering.
[Contract, controls and limits](../evidence/gpu-copy-order.json).

## Uploads and physical ordering

C33 applies stream order to host → VRAM uploads. Operations without a
distinct-destination proof execute separately: per-field election selects
the final pixel, which writes every phase. Chunks of the same image can
share a dispatch only when their stream intervals are disjoint and their
combined rectangle has an injectivity proof.

Conflicts with pending framebuffer, depth and texture accesses use circular
intersection of the physical 4 MiB address space. An upload cannot move
ahead of a draw when their overlap crosses the end of VRAM. Snapshot
intersections retain their existing contract.

Election reuses C32's bounded buffer. Clearing 4–32 MiB per non-injective
chunk has a cost; proven distinct destinations retain the direct path.
This does not implement provenance or the new scaled-target filter.
[Controls and limits](../evidence/gpu-upload-order.json).

The GS supervisor terminates its test group in `finally`, including on
cancellation. The native test uses the same supervisor with a global
deadline for the larger matrix and a longer cleanup grace than its child.

## Raster scheduling

C28 keeps the 16×16 primitive bins and distributes each bin across four
8×8 groups. The C++ command and ordinary/AA1 shaders share the mapping:
the linear index divided by four selects the bin; its two low bits select
the quadrant. Position, subpixel phase and per-pixel primitive order remain
identical. CPU bin tables and lists retain their size.

The raster fixture compares entire VRAM after 13 rectangles across every
phase at 1–8×, including packed formats, masks and color/Z. An interior
Gouraud region checks each phase's position analytically. GoW I/II replays
preserve captures and serialized state in the checked segment.
[Performance](performance.md#gpu-raster) records measured GPU cost and limits;
enhanced fidelity and rendered-target sampling retain their earlier criteria.

## Format descriptors

C29 computes texture, framebuffer and depth address descriptors on the CPU
when preparing state. Ordinary/AA1 shaders and decode load the same five
fields per descriptor: base, pages per row, table, layout bits and mask.
This avoids repeating format switches per pixel. Each setup grows from 25
to 40 words, increasing setup traffic without changing per-pixel buffers.
Cache keys retain their original fields.

The regression compares whole VRAM against CPU draws across 13 formats,
with CLUT, UV/STQ, bases near wrap and decode on/off. Separate physical
regions preserve every color/Z observation in every phase at 1–8×.
[Method, cost and limits](../evidence/gpu-format-descriptors.json).

Implementation: `patches/ps2-web-recomp-aa1.toml`, `ps2-web-recomp-display.toml`
and `ps2-web-recomp-presentation.toml`. [Adaptation map](CONTRIBUTIONS.md).
Evidence: [AA1](../evidence/aa1-audio-validation.json),
[PCRTC](../evidence/gs-pcrtc.json), [sampling](../evidence/gs-texture-filter.json),
[VSync](../evidence/gs-vsync.json).
[Differential validation](differential-testing.md) · [Audio/cadence](audio-timing.md).
