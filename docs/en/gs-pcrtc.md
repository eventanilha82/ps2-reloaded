# GS display-circuit composition

[Português (Brasil)](../gs-pcrtc.md) · **English**

C15 fixes PCRTC composition inside the existing runtime. Previously, EN2
selected circuit 2 and discarded circuit 1. An original red/blue fixture
with `PMODE=0x8023` produced `FFFF0000` instead of the documented blend
`FF7F0080` (RGBA in a little-endian word). This is a general scanout bug;
it does not by itself establish the cause of every tutorial-text complaint.

## Implementation

A common descriptor decodes `PMODE`, `DISPFB1/2`, `DISPLAY1/2` and `BGCOLOR`.
Each circuit retains its own framebuffer, format, offset and magnification.
Composition applies EN1/EN2, MMOD, ALP and SLBG. Fixed alpha uses 255 as unity;
framebuffer alpha is expanded and clamped. The 16/16S/24/32-bit formats retain
their respective read alpha. RGB is rounded to the nearest integer.

CPU, asynchronous capture and Metal presentation use the same descriptor.
GPU composition stays in the existing `display` compute pass, with no new
renderer, presentation readback or later filter. Queued display registers
capture `BGCOLOR`. The original presentation shader is preserved. No game
logic, atlas, glyphs or draw coordinates change; no title/screen-region test
is added.

Exact-preimage/result SHA-256 manifests reproduce the adaptation in private
staging through runtime-bridge. The pinned checkout stays unchanged. Existing
AA1/render-owner manifests include the change to files they already adapted;
the new display manifest contains the header descriptors.

## Synthetic validation

`tests/gs_display.cpp` contains no commercial data or PCSX2 code. It checks
31 explicit CPU cases and 547 cases per CPU/Metal execution, at each of 1×,
2× and 3×. Cases cover selection, alpha, formats, offsets, independent
rectangles, magnification, DBY, captured background and existing scratch bounds.

The independent numerical reference uses the GPU's fixed-function blending
unit in a separate raster pass. Its shader only supplies colors and alpha;
it does not repeat the compositor's RGB equation. All 256 ALP values and
256 pixel alphas are checked on CPU/GPU, permitting one RGB level. Manual
cases require exact values. Asynchronous capture and presentation execute
real Metal work; only surface acquisition is replaced with Timeout, avoiding
a test window. No game archive is linked.

Integrated reproduction after bootstrap:

```sh
./scripts/check.sh
python3 scripts/native_smoke.py --gpu
```

The integration test also atomically replaces a staging symlink with an
obsolete policy. Refresh must restore the original blit while preserving
upstream, generated EE/VU sources/objects and the fixture's save marker.

## Sources and limits

- [Sony GS User's Manual 6.0](https://raw.githubusercontent.com/ninjadynamics/PS2Docs/3a6e97416b0e23c4e94288515adef521cf077682/GS_Users_Manual.pdf), pages 85–88 and 155: read/merge circuits and PMODE. PDF SHA-256 `daf72c776f6e27721149f28dc46ad47443e560b22a04f3d8ff4bcf74f254bf12`.
- [PCSX2 v2.8.2 merge.glsl](https://github.com/PCSX2/pcsx2/blob/v2.8.2/bin/resources/shaders/opengl/merge.glsl) and [GSRenderer.cpp](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/GS/Renderers/Common/GSRenderer.cpp): separate references; no GPL code is incorporated into the MIT runtime.

Earlier PCSX2 `fr...` images came from `GetOutput`, before PCRTC merging.
C13 framebuffer error measurements do not validate final composition.
An independent post-merge scene comparison is still required.

AMOD/feedback alpha, complete CRT timing and all interlacing modes remain
unverified. Host output stays opaque. Existing field expansion/temporal
blending is preserved, without claiming PS2 equivalence. Canvases exceeding
scratch capacity are refused. Synthetic 2×/3× coverage establishes neither
game performance nor internal 4K.

## GoW II deployment — November 6, 2026

The normal check, `check.sh --native` and full synthetic Metal pipeline passed.
The native check includes three EE, ten native VU and ten Wasm VU regressions.
[CPU evidence](../evidence/native-smoke-cpu.json) and
[Metal evidence](../evidence/native-smoke.json). Real refresh
also passed: 157 EE/VU sources and 157 objects retained size/mtime, receipt
matches the executable, and the save directory was preserved. It remained
empty, which does not validate an actual game save point. C14 was deployed
with this update. Runner:
`59414ee8ddfb2e2e1f177db974b0028811d7d3540906dd211caf686c58cb1c60`.

The same tutorial snapshot advanced from 9,900 to 9,906, with an internal
capture at frame 9,902. Both runs used Metal, 512×448, stopped at the requested
frame limit and reported the same guest-cycle total. The game enables both
circuits, ALP 128/255, and reads the same buffer one line apart. Composition
now affects the full image, including text, as those registers request.
Atlas and raster are not replaced. Capture differences are not an independent
reference-error measurement or campaign proof.

Sanitized evidence: [gs-pcrtc.json](../evidence/gs-pcrtc.json). Captures,
snapshots, executables and test cards remain private under `.work/`.

## Post-merge reference — November 7

A held-frame post-merge screenshot from the already-existing PCSX2 confirmed
the C15 improvement and isolated C16 texture sampling. Automatic/Off produced
identical PNGs for that frame; motion, FFMD=1 and all modes remain unverified.
[Method and results](gs-texture-filter.md).
