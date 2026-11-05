# General GS AA1

[Português (Brasil)](../gs-aa1.md) · [Documentation](README.md)

GoW II's tutorial exposed missing GS line/triangle-edge antialiasing. A narrow
flat/untextured prototype was replaced by general AA1 in the existing rasterizer.
There is no title, frame, icon or coordinate detection; ISO, EE/VU and assets
are preserved. Tutorial glyph textures are a separate sampling investigation.

- Lines cover adjacent pixels and use diamond termination.
- Triangles keep normal interiors and ordered external edges.
- Coverage alpha is quantized to seven bits and applied after texture when
  ABE is off or the resulting alpha is 128.
- Edges test depth without writing Z. Interior depth writes and the existing
  alpha/DATE/PABE/FBA/FBMSK/scissor/ZMSK pipeline remain in place.
- Edges support texture, Gouraud and fog. Difference-form interpolation
  preserves constants; fog uses weights 256−f and f.
- A separate AA1 pipeline preserves batch order. The common shader also
  receives interpolation/fog corrections and is no longer byte-identical upstream.

CPU geometry uses `native/aa1_geometry.hpp`; Metal uses WGSL. Scales 2×/3×
also evaluate a band between native samples. This is resolution enhancement,
not original PS2 sampling behavior. Internal 4K remains pending.

## Reference and reproduction

`scripts/aa1_reference.py` fetches a fixed PCSX2 revision, verifies hashes and
compiles **unmodified** SW rasterizer functions/GSVector in a separate private
tool. Inputs are original synthetic geometry, with no BIOS/ISO/assets. No
PCSX2 code is linked into the product or ordinary tests. Metadata and hashes
are in `tests/fixtures/aa1-reference.json`.

1,600 line/triangle geometries and 53,869 edge fragments match coordinates
and coverage exactly. The real runtime's pixel matrix applies GS rules to
those independent fragments; it does not run PCSX2's complete pixel shader.
CPU checks 28,800 draws. GPU defaults to 1,800 or 28,800 with `--full`.
Flat RGB, alpha and depth are exact; Gouraud RGB permits one level/channel.
`--scale 2`/`3` checks the native grid inside the larger framebuffer.

```sh
./scripts/check.sh
python3 scripts/native_smoke.py --gpu
python3 scripts/aa1_reference.py
python3 scripts/gs_reference_smoke.py --build-dir <build/native-id> --gpu --full
```

Optional reference regeneration requires network and ARM64 compilation.
Rust validates patch hashes/preimages and applies them privately. Build,
compile-vu and refresh-runtime share that path; refresh preserves warm EE/VU,
saves and the previous-runner backup.

## Limits

Sources: [PCSX2 AA1 PR](https://github.com/PCSX2/pcsx2/pull/13681) and
[pinned SW rasterizer](https://github.com/PCSX2/pcsx2/blob/1ccd6a8dc3574771c138849039d71951a3a1c175/pcsx2/GS/Renderers/SW/GSRasterizer.cpp).
The SW reference has its own precision uncertainties. No full PCSX2 replay or
PS2 hardware test occurred. Constant test textures do not certify CLUT,
perspective, varying depth, all fractional upscaled samples or every GS state.
Coordinates concentrate around a synthetic 64×64 viewport; extremes, offsets
and GPU intermediate overflow are not fully covered.

Historical prototype evidence is in `../evidence/gow2-gs-aa1.json`; current
general implementation and audio research are described in
[AA1/audio](aa1-audio-research.md).
