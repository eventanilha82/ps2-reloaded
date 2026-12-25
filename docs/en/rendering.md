# Rendering

[Português (Brasil)](../rendering.md) · **English**

Rendering uses PS2 Web Recomp's GS with general PS2 Reloaded adaptations.
CPU/WGSL retain the existing pipeline. The priority is accurate GS behavior
at 1× before upscaling; game assets/code remain original.

## GS session and AOT snapshots

C41 defines a small boundary between the AOT host and reused GS.
`AotSession` takes the same GIF paths, FIFO and 19 privileged registers;
the frontend continues interpreting commands, maintaining caches and deciding
draws. The host retains wgpu context, ImGui, GS services, window and audio.
The session is process-unique, belongs to one thread and allows handoff after
an explicit drain. There is no new compiler or guest CPU ABI.

Snapshots retain the pinned revision's `Freeze/Defrost`. An envelope with up
to 16 MiB of native payload identifies format, GS revision, core version 9, scale,
field, frame, statistics and registers; XXH3 detects accidental corruption.
Exact length, identity, fields and checksum are checked before GS mutation.
The original payload remains opaque; this is not a hostile arbitrary-state
parser or an interchange format with full PCSX2.

Version 9 saves the read FIFO cursor but omits its buffer. Restoring after
another read can return pixels from the newer buffer. The session refuses
save/load with a pending cached read, including before the first qword.
Validation uses only the pinned layout/revision; it does not reconstruct data
from VRAM. The current read remains intact after refusal. C56 adds targets
and C57 retains unfinished vertices in GS/Metal. Interlace history and Flush
invariance retain separate acceptance criteria. The C41 partial-GIF fixture
saves the AD packet before its vertices.

Own 1×/2×/4× fixtures compare VRAM/FIFO and composition with direct Metal and
analytic patterns, covering path interleaving, invalid state, frame dedup,
handoff and concurrent global-frontend acquisition. Missing-FIFO-guard and
missing-scissor-command controls fail; the no-Defrost control aborts before
completion and remains classified as incomplete. The large check count
includes bytewise state comparisons as well as pixels.

Integration retains all 57 2× captures and GS commands from the prior set.
Original state/CPU/RAM coverage is recorded in [C41](../evidence/gs-wgpu-aot-session.json);
the size history below corrects the isolated GoW I restore difference.
C56 extends GS/Metal target retention; complete game state, FPS/audio and
other platforms retain their own acceptance criteria.

## GIF boundary alignment

The runtime may supply VIF DIRECT payloads at a four-byte-aligned address.
The original GS uses SIMD reads requiring 16-byte alignment.
`AotSession::transfer` accepts whole qwords without imposing that alignment
on callers: unaligned input uses a session-owned buffer of 16-byte-aligned
elements, reused as needed. Already aligned input goes directly to the
frontend.

Copying follows path/size validation under the existing mutex/owner and
preserves bytes, order and counts. Scratch storage is not serialized. The
regression covers all three paths, offsets 0–15 and whole/split packets,
with varying in-payload RGBA and literal whole-FIFO pixels.
[Contract and scope](../evidence/gs-transfer-alignment.json).

## Target-size history in snapshots

The GS cache retains native dimensions by BP/BW/PSM, with MRU order and expiry
age. Even with equal VRAM and commands, losing this information can recreate
a texture at another height; coordinate normalization changes and may alter
pixels. C44 transports the history already calculated by the GS. Creation,
expansion and expiration policy remain in the original frontend.

GS envelope format 2 appends up to 65,534 little-endian 16-byte records:
key, width, height and age. Length, fields and duplicates are validated before
mutation; restoration follows `Defrost`, which clears the cache. Capture
preserves MRU/age without calling getters that modify them. Format 1 remains
readable with absent history, preserving old-file loading and its image limits.

The own fixture checks MRU, expiration, refusals and the dimensions of targets
actually created after GIF drawing. A same-binary control omits only the history
and detects cold creation. In the C44 GoW I 1× replay, 107 post-load
sampled images and the final GS state equal continuous execution. GoW II
retains equal final GS state, but the first resumed frame still has 519 differing
pixels, maximum delta 1. In format 2, GPU pixel history, interlacing and
incomplete primitives remain outside the contract.
[C44 evidence and limits](../evidence/gs-target-history.json).

Native dimensions and upscaled pixels have different contracts. Freeze stores
native VRAM; reconstructing a target from it loses the extra GPU samples.
The fixture's Metal reference retains the same typed list of dimensions,
MRU order and age through direct Freeze/Defrost, without the `AotSession` codec.
The `--strict-upscaled-rta-history` control still exposes lost history in
raw reference Freeze and GS/wgpu format 2. GS/Metal format 3 requires all 96
histories to match in its normal gate. Aligning reference data alone is not
a renderer improvement.

In the GoW II control, the original Metal device inside our session reproduces
the first post-load frame difference at 1× and 2×. Purging target-associated
caches while retaining dimensions also reproduces the 1× effect without load;
source-only purging does not reproduce it in the samples. The intervention
also clears sources, palettes and temporary Z; it does not isolate one field.
It does not exercise the complete PCSX2 application's state handling.
Cross-device differences and sampling limits remain in the
[reference evidence](../evidence/gs-state-reference.json).

## Physical GS/Metal target state

C56 retains original `Freeze/Defrost` and supplements what native VRAM cannot
represent: physical target pixels, cache metadata, draw/transfer epochs,
recent transfers and all four expanded GIF cursors. GS/Metal envelope format 3
uses original target creation, upload and download APIs. Cache policy and
game commands stay in the reused frontend. The [earlier causal proof](../evidence/gs-target-pixels.json)
separates lost subpixels from lost metadata.

Color uses RGBA8; f32 depth and u8 stencil use native Metal aspect copies,
without shader conversion. The codec retains MRU order, age, valid/dirty
regions, channels and alpha representation. Uploaded targets become `Dirty`,
so the next partial pass loads their content. Epochs/recent transfers retain
frontend validity decisions. Expanded GIF fields bind to the Freeze v9
trailer: idle paths can have metadata that `SetTag` does not reconstruct
when `NLOOP` is zero.

Typed little-endian records and level-1 Zstd frames have explicit limits:
256 targets, 512 MiB raw pixels, 65,536 dirty regions and 65,536 transfers.
The native Metal/Vulkan/D3D12 envelope allows up to 576 MiB; native Freeze payload remains
limited to 16 MiB. Geometry, formats, cursors, lengths, compression and GIF
binding are checked before `Defrost`. Later GPU allocation failure has no
transactional rollback guarantee. Readbacks/waits occur at state boundaries,
without a new wait in normal frames.

On D3D12, the bridge copies the native target's R32 and R8 subresources.
The original capability selects `R32G8X24_TYPELESS` or `D32_FLOAT_S8X24_UINT`.
`GetCopyableFootprints` supplies offsets and strides;
row padding stays in staging, while the codec receives only original f32/u8
bits. The device retains transitions, submission and binding invalidation.
Additional waits stay at snapshot boundaries. The `PS2D1201` envelope accepts
only format 5 and rejects another backend's state before restore.

GS/Metal format 5 retains this transport and reads 1/2/3/4 with their missing
data. GS/wgpu stays on format 2. The machine envelope uses v26/v27 according
to the mixer and reads legacy v12/v16 or v13/v17; the [EE codec](architecture.md#snapshots-and-ee-threads)
retains thread fields and ACC history. Interchange with full PCSX2 and interlace history remain unaccepted.

The gate compares a restored session against continuous original Metal, with
no oracle load. It includes 96 histories at 1×/2×/4×, physical planes at
1×/2×/3×/4×/8×, partial passes and rehashed corrupt inputs. Omitting only GIF
binding makes all four corresponding controls fail. A 4096×2048 target yields
a 37,750,575-byte envelope and restores every pixel; this is capacity testing,
without 4K/FPS measurement.

In the two finite 2× GoW intervals, all 61 post-cut images, the entire final
snapshot, EE cycles and PCM suffix match continuous execution, including the
first frame. PCM is before SDL transport; listening, AV sync, longer scenes
and independent timing retain separate criteria.
[Implementation, controls and limits](../evidence/gs-metal-target-state.json).

## Unfinished primitives in snapshots

C57 adds unfinished vertices, `head/next` cursors, the XY counter/four slots,
fan head and buffer-switch marker to GS4. A data API in `GSState.h` keeps
original assembly and raster logic. `next` may exceed the stored count after
a fan flush; the core uses the XY counter modulo four, without normalizing it.

The little-endian codec bounds the list to 1,048,576 32-byte vertices,
binds PRIM to the original payload and validates lengths/cursors before
`Defrost`. The checksum stays outside the payload reader. Allocation reuses
native buffer growth. GS1/2/3 remain readable without inventing missing
vertices; GS/wgpu keeps its earlier format.

The transport comparison uses original GS after the same save boundary.
The C57 strict save-versus-uninterrupted evaluation failed in 54 own
line-list cases. C66 passes the strict native suite; the raw Metal reference
upscaled RTA diagnostic retains 95,876 differences. Both GoW replays preserve
images/state/PCM at 2×; this does not close general fidelity or timing.
[Data, controls and limits](../evidence/gs-primitive-state.json).

The component built by the `5e4574b` ZIP repeats strict Flush invariance
and VRAM readback on the Mac GPU. The 1× and 4× synthetic states restore
the targets and produce byte-identical continuation in fresh processes.
The extended RTA test records 95,876 differences in raw `Freeze` at 2×
and 4× and equality in all 96 AOT session cases.
[C1003](../evidence/metal-delivery-component-gates-c1003.json).

The `Freeze`-without-`Flush` control isolates this draw boundary but does not
restore a pending batch. The session also Flushes before calling Freeze.
Avoiding both would require an additional contract for indices, environments,
buffer order and transfer payloads; removing the call does not complete GS4.
The original serializer still updates the GIF tag representation, so the
control does not establish mutation-free capture.
[Proof and limits](../evidence/gs-freeze-boundary.json).

## Idle-frame history in snapshots

GS decides whether to age its cache by comparing current draw/transfer
counters with those observed at the previous VSync. Restoring only current
counters loses that relationship: the first frame can be treated as active
without a new operation, incorrectly incrementing cache age.

GS5 retains `m_last_draw_n` and `m_last_transfer_n` through a data API in
`GSRenderer.h`, without adding instance fields. The two little-endian `u64`
values follow primitives and precede targets; checksum, bounds and GS
envelope validation precede `Defrost`. Rust binds the recipe, header and
consumers to one active tree. Original drawing, idle detection and aging
logic remain in use.

Metal reads GS1–4 and Vulkan reads GS4; these files lack the two fields and
retain their missing-history limitation. New saves use GS5. GS/wgpu keeps
GS2 and outer machine-state families remain unchanged.

Regression separates drawing from IMAGE uploads and omits one latch at a
time: the control reproduces extra aging and restoration recovers the whole
state. Controls cover Metal at 1×/2×/4×, software Vulkan and short 2× restores
of both GoWs. These are finite transport tests; audio/window, FPS, interlace,
campaigns and general fidelity retain separate acceptance.
[C71 evidence](../evidence/gs-idle-frame-history.json).

## Point readback and texel centers

C58 makes the sample used to reconstruct native VRAM from an upscaled target
explicit. Logical pixel center `x` maps to `N × (x + ½)`; the selected
physical texel is `N × x + floor(N/2)`. At even scales that coordinate falls
between two texel centers. Interpolation error can then change the selection
with the download rectangle size, even for the same texture.

The existing point pass receives a half-physical-texel offset at those scales.
Odd scales already reach the center; fractional scales retain prior behavior.
The adjustment depends on scale and physical target dimensions and retains
state formats.

The fixture writes own RGBA8 and f32 depth patterns, exercises the original
RGBA32/Z32 readbacks, and checks the selected phase and pixels outside the
rectangle at 1×–8×. Both-game 2× replays retain all 61 post-load images,
final state and PCM against uninterrupted execution of the same build.
Reconstructed VRAM can change where an older read selected another phase;
retaining state formats does not imply cross-version byte equality. Other formats, broader fidelity and sustained performance
retain separate acceptance criteria.
[C58 contract, data and limits](../evidence/gs-readback-center.json).

The regression also covers direct CT32/24/16/16S and Z32/24/16/16S
readback at 1×–4×. Known physical inputs check RGB5A1, Z integers exactly
representable in f32, the preserved high byte in 24-bit layouts and the
entire VRAM outside each rectangle. The 576 RGBA32/Z32 rectangles at 1×–8×
remain; the extension adds 768 rectangles.

This test uses complete `valid`, empty `dirty` and RTA off, BW1 and a full
read before cropped reads. Expected placement reuses the GS scalar
addresses; it is not an independent reference for physical PS2 swizzling.
Growth, pending uploads, aliases, general Z values and scenes retain
separate acceptance. [Coverage](../evidence/gs-native-readback.json).



## Pixels delivered by a partial upload

An IMAGE packet may deliver only part of the TRXREG rectangle. The previous
`FlushWrite` invalidation rounded that delivery to rows and blocks, potentially
assigning CPU ownership to pixels that still belonged to the GPU. Receiving
four pixels at the start of an eight-pixel row does not authorize replacing
the other four with stale CPU data.

C64 uses the existing cursor and the bits actually received. The delivered
region becomes at most three rectangles: the rest of the first row, complete
rows and the final prefix. All are invalidated before calling the original
swizzler once. Preload history remains a conservative hint.

Exact coverage requires complete pixels, a captured destination compatible
with the current dispatch (`DBP/DBW/DPSM`), supported direction and coordinates
without 2048 wrap. Four-bit formats require even row width and relative cursor
phase. Other inputs keep the previous invalidation; changes confined to
BITBLTBUF source fields do not change the EE→GS destination.

`--upload-spans-only` checks logical CPU fields for 13 formats against an
independent scalar ledger, including fragmented delivery and continuation.
Physical checks use CT32: complete RGBA images, distinct CPU/GPU pixels, five
sequences and scales 1×/2×/3×/4×. Reversion detects loss outside the delivery.
This finite set does not qualify aliases, every physical format, campaigns
or performance. [C64 recipe, controls and limits](../evidence/gs-upload-spans.json).

## Exact dirty-region unions

A dirty record describes a CPU region pending upload. It may extend beyond
`m_valid`, for example when the CPU writes before a target grows. The merge
decision must use the rectangles that will actually be merged: clipping them
first can collapse an outside region to an empty edge and create false
adjacency.

C63 compares the supplied rectangles in `AddDirtyRectTarget`. Existing
alignment, contact and containment tests remain; the result is their exact
union. Writes to `y60..63` and `y66..69` stay separate, preserving `y64..65`.
Format, buffer width, channels and order remain in the records.

The internal `--dirty-union-only` test checks 14 pairs, two orders and three
valid regions against scalar per-pixel membership. It covers gaps on both
axes, outside regions, contact, containment and L-shaped overlap. Reverting
the two lines is detected. This geometry contract does not accept aliases,
filtering, Flush, complete fidelity or FPS.
[C63 recipe, controls and limits](../evidence/gs-dirty-union.json).

## Metal ColorClip clear

ColorClip accumulates RGB in an RGBA16Unorm target before wrapping to eight
bits. A deferred clear must enter that representation as RGB/65535 and
alpha/255. Integer literals select integer storage in `GSVector4::cxpr`;
interpreting those bits as floating-point divisors saturates the input.

C65 selects the floating-point overload in the Metal device recipe. The
formula, shaders and GS API are preserved. Original coverage of two triangles
defines Cs+Cd modulo256 and masked-alpha expectations; deferred clear is
compared with the same materialized color at 1×–4×. The test include is part
of build identity. General fidelity retains its own acceptance criteria.
[C65 recipe, controls and limits](../evidence/gs-metal-colorclip-clear.json).

## Metal expansion-index initialization

GS/Metal fills its expansion-index buffer through a blit, then uses it in
indexed draws. In the pinned revision, the resource is `Untracked` and that
write does not publish a dependency to its first consumer. C62 marks this
buffer `Tracked`: Metal orders the GPU dependency between initialization and
read, preserving index generation and shaders. The change adds no CPU wait.
[Metal resource synchronization](https://developer.apple.com/documentation/metal/resource-synchronization).

The recipe checks preimage/output hashes; the original stays intact and Rust
selects a new active tree/cache. The `--metal-init-only` fixture checks all
4,096 pixels of the first indexed copy. The optional
`ps2_reloaded_gs_metal_init_checks` target, excluded from the default build,
adds a GPU copy chain before initialization: six reversions fail and six
corrected processes pass. Three ordinary production processes also pass.
C62 changes index tracking; the test workload stays in the optional target.

Both GoW 2× replays preserve ten images, the whole WAV, cycles and GS4 against
C61. The C62 evaluation retained the previous strict gate's failure sequence;
C66 passes the strict native suite. The controlled race reproduces a historical failure fingerprint
without proving its unique past cause. General fidelity, focus, physical
audio and sustained FPS retain separate criteria.
[C62 contract, data and limits](../evidence/gs-metal-initialization.json).

When Metal enumeration and default lookup return no device, the runner
stops initialization at frame zero. Device flags are initialized for
teardown. The own-ISO suite simulates both missing-device results and checks
the diagnostic and exit status.
[C170 startup control](../evidence/gs-metal-unavailable.json).

## Upload destination-layout history

The GS groups EE→GS upload history to decide which VRAM regions to preload.
Grouping solely by base address allows a new upload to inherit the previous
format or buffer width. An entry described as PSMT8H can then hide a valid
CT32 upload from preload.

C61 requires the same `DBP/DBW/DPSM` destination and EE→GS transfer type before
merging rectangles. Compatible uploads keep their union; layout changes retain
separate entries in order. Host source fields do not participate in this key.
The rectangle remains a preload hint: its union does not prove complete byte
coverage or cache-alias authority.

The recipe validates source and output SHA-256 in a derived tree. Rust includes
that tree's hash in component identity; source changes select another build
cache and preserve the previous component. The own IMAGE/HWREG regression
needs no device and also runs in the actual component. C66 extends physical
coverage and checks native Flush; filtering and additional interactions
retain separate criteria.
[C61 contract, controls and limits](../evidence/gs-upload-history.json).

## Filtered uploads and VRAM coherence

The cache distinguishes three domains: CPU pixels actually received,
valid GPU content and the margin required by filtering. A declared transfer
rectangle and block alignment locate data; they do not establish ownership
of unwritten fields.

C66 preserves GPU content as a target grows and prepares new bands before
copies consume them. Pending CPU records survive that operation; margin
readback protects their bits per pixel and format. Discard requires the
current write to cover the valid area and every valid GPU field in the same
layout. `FullRectDirty` remains a query with no discard side effects.

The original Metal device schedules an upload during `Map()`. Source and
margin synchronization therefore precede mapping. An update scope prevents
reentry into the same target; logical rectangles remain distinct from aligned
staging. Original affine phase and shaders are preserved. Shifting a linear
upload to match the point center would recover native values while moving
the upscaled field; that alternative is not used.

Physical coverage uses conservative `floor(min)`/`ceil(max)` bounds clipped
to the scissor. Lines have a separate native readback envelope; original GS
geometry and its rectangle are not shifted. Strict Flush invariance passes
the qualified native suite.

For eligible nearest H4 uploads, the original masked shader writes the
received nibble while retaining the GPU complement at each physical sample.
With `ForceBilinear`, the original fallback interpolates the entire alpha
byte; that mode has a separate Alpha8 reference and does not promise literal
nibble conservation. The default filter is unchanged. Native readback and
upscaled visual quality retain separate acceptance criteria.

The regression covers CT32, CT24, H8, H4HL and H4HH uploads into CT32 targets:
80 scenarios at 1×–4×, partial/full payload and growth from 64 to 128 rows.
It compares CPU memory, physical source, actual sprite-consumer destination
and FIFO. Nearest composes literal fields; filtering uses a known source
and coverage without deriving expectations from cache-emitted dirty rectangles.

| Write into CT32 | Received mask | GPU complement |
|---|---|---|
| CT24 (RGB24) | `0x00ffffff` | Alpha |
| PSMT8H (Alpha8) | `0xff000000` | RGB |

For these two layouts, nearest retains the complement per physical sample;
ForceBilinear interpolates only received channels through the original shader.
CT24 inputs of 96/144 bytes and H8 inputs of 32/48 bytes deliver exactly
32/48 pixels, with no additional pixel from IMAGE padding.
[Coverage and controls](../evidence/gs-layout-fields.json).

CT16 and CT16S color-target growth has a dedicated nearest test at 1×–4×.
Transfers of 32 or 48 pixels cross a page boundary. The test also draws a
four-pixel strip and checks preservation outside both written regions,
including the pending tail of the transfer. A copy into CT32 preserves RGB
and encodes logical alpha 128 as
255 in the physical target. The consumer FIFO returns 128 in the PS2 readback format.
[Coverage and one-bit control](../evidence/gs-ct16-growth.json).

Both 2× boot replays preserve sampled images, PCM, cycles and GS4 against
C65. A separate current-C66 round loads frame 3000, saves at 3060 and resumes
in a new process: all 61 post-load frames, entire final state, cycles and PCM
match continuous execution. The PCM boundary is observed at save; changing
one input changes images, state and audio. No normalization or alignment
search is used.

This snapshot test adds neither memory-card save points nor an independent
PS2 reference. Game FIFO returns, additional formats, aliases, DATE, feedback,
campaigns and windowed performance remain under validation.
[C66 contract and limits](../evidence/gs-target-coherence.json) ·
[Upload phase](../evidence/gs-preload-phase.json) ·
[Flush boundary](../evidence/gs-freeze-boundary.json).

## RTA clear alpha in the experimental GS

RTA targets store alpha normalized by 128 in UNORM8. C43 makes clears use
the same quantization as TFX writes: `E = (A × 255 + 64) / 128`, using integer
division, for `A ≤ 128`. Doubling the byte produced 188 for `A = 94`, while
ordinary drawing wrote 187; conversion back to VRAM could turn part of the
image into 95. This affected feedback, blending and restore.

The [recipe](../../patches/pcsx2-gs-rta-clear.toml) changes one expression in
the existing `TryTargetClear`. Format/mask guards, Ad, AA1 and shaders keep
their paths. Rust verifies the preimage/result and prepares `GSRendererHW.cpp`
in the [audited active tree](development.md#experimental-gs-runner-build).
The receipt identifies the adaptations; all 2,934 originals remain intact.

All 256 alphas are compared across clear, TFX, physical RGBA and VRAM/restore
in 1×/2×/4×. Feedback-history equality is required at 1×.
`ps2_reloaded_gs_aot_checks RESOURCES --strict-upscaled-rta-history` also
requires history equality in 2×/4× and retains known failures: Freeze does
not preserve supersampled targets. C44 size history has a separate contract.
[Clear evidence and limits](../evidence/gs-rta-clear.json).

## Resource reuse in GS/wgpu

Temporary RT/DS feedback snapshots use the existing GS pool, preferring reuse
and returning resources to the same device. The next copy closes the prior
pass before overwriting the texture; copies, regions and barriers retain their
order. The optimization reduces resource allocations.

Samplers use a bounded cache for 64 combinations of the device's emitted
domain: filters, wrap and LOD clamp. `Undefined` sentinels follow the pinned
API's defaults: nearest filtering and clamp addressing. Other descriptors
use ordinary creation. Cache and caller retain separate references;
`ClearSamplerCache` releases the cache without invalidating recorded commands.

Two-mip fixtures distinguish defaults from linear mip filtering in both use
orders, including clearing with pending draws. Distinct color/depth patterns
check contents and ordering during reuse before readback. Resource counters
measure object creation; FPS, GPU time and audio retain separate acceptance.
[Controls and limits](../evidence/gs-resource-reuse.json).

## Apple depth in experimental GS/wgpu

PCSX2 Metal enables `BROKEN_SHADER_DEPTH` on Apple GPUs because hardware
and shader Z interpolation differ. C37 carries this contract into reused
GLSL: +2⁻³² at each vertex conversion before AA1 expansion and −2⁻³² in the
fragment before flooring. GEQUAL/GREATER tests or Z writes force shader depth,
following the original device. Float operation order matters; a bias only
at the final VS output is insufficient.

The context queries the host adapter and enables the rule only on Metal/Apple.
Rust preparation verifies both vertex preimages, the fragment preimage and
final hashes. There is no game or screen selection. Own Z planes, variable-Z
AA1 and controls with parts removed compare color and depth with pinned Metal.
2× replays use separate AOT/cards per game; command agreement does not remove
remaining pixel differences or certify FPS/audio. These game replays do not
exercise FIFO returns; the synthetic fixture performs real color/depth readbacks.
[C37 evidence](../evidence/gs-wgpu-apple-depth.json).

## Integer loads in GS/wgpu

C38 makes integer texel addresses explicit. After GS wrap/region rules,
negative axes saturate to zero; if any axis reaches or exceeds the actual
mip-zero image extent, the result is zero. This matches the Metal paths
compared on M4. Filtered sampling, depth/color conversions and framebuffer
fetch remain in the reused shaders.

The [WebGPU contract](https://www.w3.org/TR/2026/CRD-WGSL-20261106/#textureload)
allows an invalid address to return an in-bounds texel. In
[wgpu 29.0.1 Metal](https://github.com/gfx-rs/wgpu/blob/v29.0.1/wgpu-hal/src/metal/device.rs),
`image_load` uses `Restrict` with checks enabled. Depending on that implicit
result changed an edge depth read; the difference then entered alpha and
RGB composition. Rust preparation adapts four load sites with exact
preimages/hashes, without editing the upstream tree.

Own fixtures compare upper extents, per-axis lower saturation, region/channel
paths, native depth/R32F and framebuffer-fetch bypass with original Metal.
Finite coverage does not certify every cast, overflow, effect or backend.
[C38 evidence](../evidence/gs-wgpu-integer-loads.json).

## Depth copies in GS/wgpu

C39 preserves `f32` bits when copying a depth region into `R32F`.
The [WebGPU API](https://www.w3.org/TR/webgpu/#validating-gputexelcopytextureinfo)
requires the complete depth subresource. The device reads that source into
a GPU buffer with 256-byte row alignment; the `R32F` write selects its region
using `offset = y × pitch + x × 4`. Destination guards and pending clears
are preserved, without a CPU round trip or a new shader.

Scratch size and read cost follow the source extent, even for a small region.
Full-source requests retain their dimensions and pitch. Fixtures cover
regions, offsets, padding, Z patterns and guards against own expectations
and Metal. [C39 contract](../evidence/gs-wgpu-depth-regions.json).

## Line coordinates in GS/wgpu

C40 keeps `LineAA1` expansion in the original GS/Metal coordinate frame.
Y inversion occurs at output-position assignment, after expansion; other
selectors retain their paths. Converting Y during vertex loading changed
geometry/interpolation for very short lines. Reused AA1, color and depth-test
formulas remain unchanged.

Two preimage/hash-checked substitutions form the eighth TFX stage. An own
grid varies direction, phase, Z and constant/gradient interpolated color,
with coverage on/off and Always/GEQUAL tests. It compares full RGBA and checks
the raw Z seed before/after; it does not measure interpolated fragment Z.
The same binary fails without the adaptation, passes with it and fails
again when it is disabled. [C40 evidence](../evidence/gs-wgpu-aa1-coordinates.json).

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

## GS coverage for one-to-one copies

The GS covers integer samples between a sprite's inclusive start and
exclusive end. In Hades one strip starts at x=16 and ends at x=31.5.
The next starts at x=32. Scaling those fractional positions directly leaves
uncovered columns.

The frontend applies native coverage to linear fixed-UV copies between
distinct render targets with the same format and scale. For an integer
start and a one-texel-per-pixel step along both axes, it rounds the far
edge up in `XYOFFSET`-relative coordinates and adds the same delta to U
or V. Sampling and native gaps are preserved.

The Metal fixture covers X, Y and a native gap at 1×, 2× and 4×. The
final executable preserves the 1× replay image and state. The lines
disappear from the Hades replay at 2× and 4×, with matching cycles and
PCM within each pair. Windowed pacing and physical audio remain open.
[Evidence](../evidence/gs-sprite-copy-coverage.json).

## Resolution and limits

Internal scaling multiplies the GS grid; window size/HiDPI controls
presentation. A larger window does not add detail to original textures.
Default is 1×. `run <game> --scale N` selects 1–8× and overrides the manifest,
without changing assets, logic or clocks. It configures the existing renderer's
scale constant; C34 distinguishes native and rendered-source grids when
selecting bilinear sampling.
No additional smooth-presentation filter is active.

C26 bounds the choice by adapter buffer, storage-binding and texture limits.
The calculation covers fixed cache/decode buffers (16 MiB) and scaled scratch
(8 MiB × N², plus 8 MiB of provenance when N > 1); it is not a total memory
budget or a guarantee for a scene's
dynamic buffers. Configuration also requests the advertised texture limit.

C165 counts references in 64 bits before walking the bins. Validation
checks the shader index limit and includes queued data, primitive and setup
records, the bin table, sentinel and packed indices. Over-limit batches
are rejected before packing. Refusal keeps the batch boundaries that govern
texture feedback visibility. The palette and upload queue reserves all its
records in the arena before emitting commands. Uploads that overlap pending
draws copy their payload after resolving the dependency. `g_data` grows to
the lower of the buffer and storage-binding limits using transactional allocation replacement.
[Evidence](../evidence/gs-bin-capacity.json).

C166 ends the Web Recomp session when the renderer rejects a batch. The
consumer records the first failure and retires the remaining packets in
order. This releases presentation, FIFO read, state and statistics waiters.
A canceled synchronous read preserves its destination buffer. A renderer
failure during GS serialization preserves the previous snapshot. The emulation
thread observes the failure, completes audio and card shutdown, and returns an
error code. The final queue barrier also catches failures that arrive after
the frame limit.
[Evidence](../evidence/gs-capacity-stop.json).

The requested/effective confirmation appears only after complete initialization;
mirror presents through the CPU at 1×. The launcher refuses to certify an
upscaled run with fallback, GPU errors or a different effective scale.

An older cache needs `refresh-runtime` before requesting scale >1×; refusal occurs
before opening the game. Changing N on an updated runner does not recompile
EE/VU. [Measured scope and actual pixels](performance.md#resolution).
Scales above 1× are experimental. C34 fixes the phase of eligible rendered
sources in bilinear copies, including triangles. For point-sampled
triangles above 1×, C164 divides by the triangle area directly to calculate
UV/STQ gradients and evaluates the plane on the integer subpixel grid.
S, T and Q keep a common scale until division. Identity and perspective
match the oracle at 2–8× on the Apple M4, with and without AA1. At 1×, PCSX2
software selects the previous X texel at the exact boundary of the 41×32
control. The original 32×32 identity and perspective tests also pass at
1× in PS2 Web Recomp.
[Evidence](../evidence/gs-point-triangle.json).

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
eligibility control. C34 selects filters using separate masks described below.
[Regressions and limits](../evidence/gpu-decode-pages.json).

## Pixel provenance and upscaled filtering

C34 keeps two 32-bit maps per physical VRAM word: `R` records bits drawn
in some phase; `U` records unknown origin. `U` dominates eligibility even
when the same bit appears in both maps. Equal phase values do not prove
native or upscaled origin.

Draws mark only bits actually written after tests and masks. Native
uploads clear only replaced fields. Copies carry masks with normalized
fields from the frozen source; snapshots freeze data and classification
together. The CLUT retains its captured native palette.

For sources disjoint from batch writes, bilinear sampling uses the physical
source grid: `p = (u − 0.5) × N`. Each tap selects its own coordinate and
phase independently of the destination phase. This enhancement contract
rounds coordinates to the nearest 1/16 physical texel, bounding error to
1/32; it is not a claim about PS2 precision. Clamp acts on this grid before
splitting native texel and phase.

Eligibility is per channel and requires the source bits of every tap with
nonzero weight, including AEM and palette-index dependencies. Native,
mixed or unknown channels retain the existing filter. The C30 hint skips
this lookup when the entire source is native. Feedback retains batch
boundaries, `TEXFLUSH`, own-word reads and snapshot visibility. POINT,
decoded textures and 1× retain their existing paths.

Above 1×, VRAM and scratch each grow by 8 MiB; display-history offsets stay
unchanged. Version 7 states persist both masks. Same-scale upscaled v6 states
enter as unknown; scale conversion retains phase-zero collapse/replication.
Counts are checked before allocating vectors or restoring GPU state.
This does not make whole-machine loads atomic: a malformed state retains
the runtime's safe halt. [Evidence and limits](../evidence/gpu-source-provenance.json).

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

## Vulkan destination feedback

The frontend removes explicit barriers when framebuffer fetch provides
per-pixel ordering. The device must still configure the render target as an
input: feedback flags select descriptors, layout, subpass and rasterization
order. The Vulkan selector considers fetch capability alongside barrier
requests, retaining the original color/depth-read predicates. The no-fetch
path retains its previous condition.

The [C83 recipe](../../patches/pcsx2-gs-vulkan-feedback.toml) verifies input/output
source hashes and participates in active-tree identity. It changes no shader,
register, geometry, clock, state format or per-game setting. Regression uses
the same 24 own cases on Metal and under each Vulkan policy: literal colors,
transparency, DECAL/MODULATE textures and DATE with both DATM values. Every
one of 4,096 pixels per case is checked; successive draws are distinct from
the internal `alpha_second_pass`. FBMASK and depth feedback retain separate
criteria. The menu check covers its recorded scenario.
[Scope](../evidence/gs-vulkan-feedback.json).

## Depth in Metal alpha-test passes

On devices with `broken_shader_depth`, the vertex shader adds one unit to Z.
The fragment shader removes the offset before writing depth. Modes such as
`FB_ONLY` and `RGB_ONLY` can write color and Z in separate passes. The device
enables `zfloor` for each pass according to that pass's depth test or write.
The adaptation is part of the source-cache identity on macOS.

An own sprite crosses the alpha threshold and checks CT32 color and Z32 depth
across the full 64×64 region at 1×, 2× and 4×. The fixture covers `ALWAYS` and
`GREATER` depth tests. Reverting the adaptation reproduces the one-unit
difference in `FB_ONLY` and `RGB_ONLY` in the same component.
[Adaptation](../../patches/pcsx2-metal-alpha-depth.toml) ·
[Evidence](../evidence/metal-alpha-test-depth-c1146.json).

## Vulkan component state

`NativeDevice` selects host operations on the original device; the GS frontend
and drawing decisions stay shared. Metal retains its envelope and GPU libraries.
Vulkan has its own magic and GS5, retaining the same targets, epochs, dirty
records, GIF, unfinished primitives and idle-frame history. Its GS4 reader
remains available with its earlier missing-history limitation.

GS may select D32 without stencil when using framebuffer fetch. The Vulkan
envelope binds that capability. The codec retains f32 bits and the S8 plane
when present; absent-stencil slots are explicit zero. Nonzero absent slots
and differing capabilities are rejected before Defrost. Copies respect
layouts/barriers and VMA coherence; staging data is consumed only after
checking the original queue fence. No new per-frame wait is introduced.

The native 576 MiB cap is shared by save, load and the bridge section;
GS/wgpu retains 18 MiB. Encoded size includes compressed targets, so more
than 18 MiB of raw pixels alone does not exercise that boundary. The own
program uses low-compressibility GPU uploads at 1×/4×, mutates/restores
targets and requires a byte-identical resave. A second process loads the
file and produces an identical complete continuation. Format/checksum/
layout/scale refusals preserve live data; three invalid length headers
exercise the bridge before payload allocation. This is neither a 576 MiB
stress test nor a large whole-machine continuation qualification.
[Capacity and limits](../evidence/native-state-capacity.json).

This contract belongs to the component. It does not extend C68 runner snapshot
families or Linux game qualification.
[Build and limits](development.md#linux-gsvulkan-component).
