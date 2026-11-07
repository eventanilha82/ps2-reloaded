# GS texture-sampling precision

[Português (Brasil)](../gs-texture-filter.md) · **English**

C16 corrects bilinear sampling in the existing CPU rasterizer and both GS
shaders. The runtime used float weights and rounded the final result. GS
uses four fractional weight bits and truncates after each axis; small errors
accumulated across scene passes. Integer interpolation preserves atlas data,
coordinates, primitives and game logic. The original presentation blit stays.

## Independent reference

The already-existing official PCSX2 v2.8.2 executable was reused, SHA-256
`10e7cc1b3180b5a9f48923f3dfc3900019cc8c0df7e280a0ea61190b86961390`.
No new PCSX2 was installed or compiled. Test settings/output were isolated.
Its Software renderer ran under Rosetta with Metal composition; this is
not a PS2 hardware capture.

The original [fixture generator](../../scripts/gs_texture_fixture.py) sends
point grids and 2×2 textures through GS. Eight patterns cover all 256 weight
pairs with UV 12.4 and STQ half steps between UV fractions. Separate grids
expose RGB directly and alpha through constant RGB=128 blended over zero.
This yields 4,096 RGBA samples from actual PCSX2 engine screenshots; the
golden generator does not implement the sampling formula. All inputs are
synthetic.

**Tools → Save Single Frame GS Dump** saves a PNG through
`SaveSnapshotToMemory`, after composition, at uncorrected internal resolution.
Earlier `fr...` images came from pre-merge `GetOutput`. Desktop capture is
not used for measurement. Numerical facts and provenance are in
`tests/fixtures/texture-filter-reference.{txt,json}`. No PCSX2 code is linked
to the product. Consulted primary sources:
[GSDrawScanline.cpp](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/GS/Renderers/SW/GSDrawScanline.cpp)
and [GSVector4i.h](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/GS/GSVector4i.h).

## Regression and staging

The same real-runtime draw test mismatched 3,526/4,096 samples on both CPU
and Metal before the fix. One UV example returned `80008080` instead of
`7F007F7F`. The candidate passed all 4,096 exact RGBA checks on CPU/Metal,
including scaled executions. The same reference is also drawn in fully
covered AA1 triangle interiors with constant texture coordinates and identity
blending, exercising the second shader independently of edge coverage.
Integration checks the runtime-reported scale as well as pixels.

`patches/ps2-web-recomp-aa1.toml` records exact preimages/results for
`raster.cpp`, `gs.wgsl` and `gs_aa1.wgsl`. Private staging reproduces the
adaptation; the pinned checkout stays unchanged. This remains the existing
sampler, with no font/title condition or replacement renderer.

After bootstrap:

```sh
./scripts/check.sh --native
python3 scripts/native_smoke.py --gpu
python3 scripts/gs_texture_fixture.py --output .work/texture-reference-inputs
```

The last command only creates original synthetic inputs for an existing
PCSX2. Regeneration matched the recorded stream SHA byte for byte.

## Matched 1× tutorial

The comparison uses frame 9,902 at 512×448. Original GS commands through
the selected field are preserved; subsequent fields hold the frame, alternate
CSR field bits and contain no draws. Anti-blur is off to retain game blending;
screen offsets are off to match the internal 512-pixel grid. Compared images
are not resized. Complete CRT canvas/timing remains unverified.

Automatic and Off produced identical reference PNGs for this held frame.
Its read registers stay constant across the four recorded fields. This does
not certify motion, transitions, FFMD=1 or every deinterlacing method.

| Version | Full-image mean RGB error | Font-region mean RGB error |
|---|---:|---:|
| C12 before dual-circuit composition | 5.764 | 6.076 |
| C15 composition | 4.187 | 1.536 |
| C16 sampler deployed to runner | 0.447 | 0.119 |

Per-channel levels on a 0–255 scale. Of 19,344 font-region pixels, 24 still
differ by more than two levels, maximum 32. Raster/color/coverage differences
remain. This is neither byte equality nor campaign validation. Candidate and deployed probes
stopped at 9,906 with equal guest cycles; capture time is not a benchmark.

Normal checks, `check.sh --native`, the full Metal pipeline and integrated
regression of both samplers passed. Deployed runner:
`bf746e208d1331522c3b0c805e13f9cd8b404593b9302ae1d860ed0cf1ddbf32`.
`verify gow2` passed. Refresh kept size/mtime of all 157 EE/VU pairs, a valid
receipt and save paths/contents. The persistent save directory was empty.
Canonical recapture exactly matched the candidate image, SHA-256
`1148620a8cb96543adfecb2e3dcd67800761d11cec4cd2ff7f331ad788364f6f`.

Shared evidence: [post-merge reference](../evidence/gs-postmerge-reference.json)
and [sampler](../evidence/gs-texture-filter.json). Commercial images/states stay
private under `.work/`; actual game saving remains a separate criterion.

One no-capture combat pair, Metal window and SDL dummy, ran 900 frames per
build. Median presentation counter: 58.9/s on C15 and 58.8/s on C16; both
consumed all 720,000 PCM frames without shortage. Both stopped at 12,900,
63,409,652,408 cycles, and were reaped. This is one sequential sample with
different startup/cache conditions, not unique-image FPS, physical listening
or a statistical performance benchmark.
