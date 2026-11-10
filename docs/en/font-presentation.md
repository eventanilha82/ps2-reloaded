# Tutorial fonts and native-scale presentation

[Português (Brasil)](../font-presentation.md) · [Documentation](README.md)

**C13 experiment withdrawn.** The owner rejected presentation smoothing as
a GS fidelity solution. This page preserves the historical investigation.
On November 6 staging was changed to restore the pinned original blit over
older materialized policies as well. The regression fails with C13 and passes
with restoration; the full synthetic Metal suite passed. PCRTC composition
has a [general fix and dedicated tests](gs-pcrtc.md). On November 7, the
[post-merge comparison](gs-texture-filter.md) confirmed the improvement and
exposed incorrect sampler precision, corrected internally at 1× by C16.
The reference uses the already-installed PCSX2; motion and full deinterlacing
remain unverified.

The historical `fr...` reference images came from `GSRendererSW::GetOutput`
before PCRTC merging. Framebuffer agreement does not validate final scanout.

The user confirmed clean audio in two short combat clips and identified poor
smoothing in command instructions, rather than missing button outlines.
The internal tutorial frame 9,902 remains **512×448 at 1×**, SHA-256
`f2eaf5dded78956b235d609883f1938e5cfb2fabddb739c8a2e55dbd3d80d212`.

Four fields of the same decoded GS stream were replayed with the official
PCSX2 v2.8.2 software renderer. The private recorder preserves Q and imports
initial VRAM unchanged. An original synthetic checkerboard/upload/sprite
calibrated the path. Prototypes reset Q between packets or serialized the
32-bit GSVertex UV/FOG fields as 64-bit values; these mistakes were corrected
before final comparison. A logical PSMCT32 import converged with the corrected
direct import; this does not establish differing VRAM layouts.
This is a graphics replay, not independent game boot or PS2 hardware capture.
The matching field's font region has a mean absolute error of 1.58 per channel
on the 0–255 scale. Rendering is not byte-identical; much of the distressed,
low-resolution letter shape also exists in the native-scale reference.

The observed display has 4,480×2,520 physical pixels and a 2,240×1,260 logical
desktop. The default 960×720-point window presents at 1,920×1,440, while internal
resolution remains 512×448. The old blit holds enlarged pixel interiors flat,
making letter steps more visible. PCSX2 v2.8.2 defaults to
[BilinearSmooth](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/Pcsx2Config.cpp#L719).

C13 tested smooth bilinear reconstruction in the existing presentation shader.
There is no font mask, game condition, texture replacement or game-code change.
Rasterization, AA1, internal resolution, clocks and audio transport are preserved.
This changes enlargement, not the detail contained in the original font atlas.

The [historical C13 test](https://github.com/eventanilha82/ps2-reloaded/blob/15de868cd7d4ad290e19e3fd74583c9c3454d693/tests/gs_presentation.cpp)
compared the actual WGSL against a real GPU linear
sampler, using original synthetic pixels and offscreen targets. Seven cases
cover exact 1:1 identity, integer/fractional scaling, reduction, aspect changes
and edge clamping. The base passes identity and fails 2×; the fix passes all
cases within one channel level. The oracle is fixed-function sampling, not
a CPU copy of the interpolation formula. An initial fixture omitted COPY_DST;
that setup error was corrected before recording the base/fix comparison.

For the same tutorial framebuffer at 1,920×1,440, the old filter differs above
tolerance in 95,418 of 281,688 instruction-region pixels. The new filter has
zero errors above one level and mean channel error 0.035 against smooth sampling.
Shared numerical evidence: [font-presentation.json](../evidence/font-presentation.json).
Game images/states/dumps remain private. The historical seven-case test was
removed with C13; current GPU checks preserve the original blit and validate
GS behavior. Dual PCRTC composition and the sampler now have a
[post-merge held-frame comparison](gs-texture-filter.md). Motion/deinterlacing
and complete texture/effect fidelity still require separate validation.
