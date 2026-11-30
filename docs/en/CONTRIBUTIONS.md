# General runtime adaptations

[Português (Brasil)](../CONTRIBUTIONS.md) · **English**

Local changes apply to pinned PS2 Web Recomp through exact-preimage staging.
The upstream checkout stays clean; game code/assets remain original. These
changes have not been submitted upstream. C13 is withdrawn.

| ID | Área / Area | Decisão / Design | Implementação / Implementation |
|---|---|---|---|
| C1 | Bash 3.2 | Portable case conversion/empty arrays | [ps2-web-recomp-port-bash32.patch](../../patches/ps2-web-recomp-port-bash32.patch) |
| C2 | CMake | VERBATIM preserves shader arguments | [ps2-web-recomp-cmake-verbatim.patch](../../patches/ps2-web-recomp-cmake-verbatim.patch) |
| C3 | Exit | Internal unwind prevents returning to guest code | [ps2-web-recomp-exit-unwind.patch](../../patches/ps2-web-recomp-exit-unwind.patch) |
| C4 | macOS | Fresh-inode signing and transactional replacement | [sign_local_tools.py](../../scripts/sign_local_tools.py) |
| C5 | VU AOT | Incremental compile-vu with integrity/rollback | [lib.rs](../../crates/runtime-bridge/src/lib.rs) |
| C6 | GS AA1 | General coverage, constant attributes and fog | [ps2-web-recomp-aa1.toml](../../patches/ps2-web-recomp-aa1.toml) |
| C7 | Fila GS / GS queue | Same-counter address wait/wake on macOS | [ps2-web-recomp-macos-queue.toml](../../patches/ps2-web-recomp-macos-queue.toml) |
| C8 | SPU2 | Wide intermediates before saturation | [ps2-web-recomp-spu2-wide.toml](../../patches/ps2-web-recomp-spu2-wide.toml) |
| C9 | PCM | SPSC ring, prefill, backpressure and drain | [audio_output.hpp](../../native/audio_output.hpp) |
| C10 | Superfície / Surface | Timeout/Occluded preserve surface and pending work | [ps2-web-recomp-aa1.toml](../../patches/ps2-web-recomp-aa1.toml) |
| C11 | UI/GS | Separate consumer and atomic resize/progress handoff | [ps2-web-recomp-host.toml](../../patches/ps2-web-recomp-host.toml) |
| C12 | Cards | Complete commit, retry and explicit shutdown error | [ps2-web-recomp-card-io.toml](../../patches/ps2-web-recomp-card-io.toml) |
| C13 | Apresentação / Presentation | Withdrawn: original blit remains active | [ps2-web-recomp-presentation.toml](../../patches/ps2-web-recomp-presentation.toml) |
| C14 | Gamepad | Port-one priority; keyboard restored on disconnect | [ps2-web-recomp-host.toml](../../patches/ps2-web-recomp-host.toml) |
| C15 | PCRTC | Two-circuit composition through one descriptor | [ps2-web-recomp-display.toml](../../patches/ps2-web-recomp-display.toml) |
| C16 | Sampler GS | Four-bit weights and per-axis truncation | [ps2-web-recomp-aa1.toml](../../patches/ps2-web-recomp-aa1.toml) |
| C17 | Input | Compose both sticks and release scripted input | [ps2-web-recomp-system.toml](../../patches/ps2-web-recomp-system.toml) |
| C18 | VSync | Advertised Mailbox, otherwise FIFO | [ps2-web-recomp-aa1.toml](../../patches/ps2-web-recomp-aa1.toml) |
| C19 | PCM EOF | PCM EOF signaled before UI/GS teardown | [ps2-web-recomp-host.toml](../../patches/ps2-web-recomp-host.toml), [audio_output.hpp](../../native/audio_output.hpp) |
| C20 | AppKit/Metal | Window availability avoids new acquisitions during transitions; GS continues | [macos_window.mm](../../native/macos_window.mm), [evidence](../evidence/presentation-lifecycle.json) |
| C21 | CDVD clock | Full UTC → GMT+9 conversion before BCD, including calendar carries in IOP/RPC | [ps2-web-recomp-rtc.toml](../../patches/ps2-web-recomp-rtc.toml), [evidence](../evidence/cdvd-clock.json) |
| C22 | FPU control | CFC1 aliases and FCR31 fixed/writable bits from published hardware observations | [ps2-web-recomp-fpu-control.toml](../../patches/ps2-web-recomp-fpu-control.toml), [evidence](../evidence/fpu-control.json) |
| C23 | EE DIV.S | I/D causes and SI/SD accumulation; C47 numerical results and VU preserved | [ps2-web-recomp-fpu-arithmetic.toml](../../patches/ps2-web-recomp-fpu-arithmetic.toml), [evidence](../evidence/fpu-div.json) |
| C24 | EE SQRT.S / AOT cache | State-aware helper, C47 numerical unit and generator-revision refresh; rollback forces relinking | [headers](../../patches/ps2-web-recomp-fpu-arithmetic.toml), [codegen](../../patches/ps2-web-recomp-fpu-codegen.toml), [evidence](../evidence/fpu-sqrt.json) |
| C25 | EE RSQRT.S flags | Independent I/D causes and SI/SD accumulation; numeric calculation and VU preserved | [headers](../../patches/ps2-web-recomp-fpu-arithmetic.toml), [evidence](../evidence/fpu-rsqrt-flags.json) |
| C26 | Escala interna / Internal scale | Opt-in 1–8× selection, per-resource limits and post-init confirmation; >1× experimental, target fidelity open | [planejamento / planning](../../native/gpu_scale.hpp), [evidência / evidence](../evidence/internal-resolution.json) |
| C27 | SDL2 / bootstrap | VERBATIM in privately staged header-copy and Wayland generation commands; separate cache preserves checkout | [SDL2-native.toml](../../patches/SDL2-native.toml), [evidence](../evidence/macos-package.json) |
| C28 | GPU raster | Four 8×8 groups per 16×16 bin; same per-pixel order, VRAM/subpixel validation and measured profile | [GS](../../patches/ps2-web-recomp-aa1.toml), [evidence](../evidence/gpu-raster-scheduling.json) |
| C29 | GS descriptors | Compute texture/frame/Z formats once on CPU; same logical layout and decode, 13-format and 1–8× phase regression | [GS](../../patches/ps2-web-recomp-aa1.toml), [evidence](../evidence/gpu-format-descriptors.json) |
| C30 | Decode coherence | Physical 8 KiB pages; uploads release only completely replaced pages, preserving sample planes with unaligned bases | [map](../../native/vram_pages.hpp), [evidence](../evidence/gpu-decode-pages.json) |
| C31 | Local-copy capacity | Compact or physical frozen sources within reserved scratch; display history preserved | [GS](../../patches/ps2-web-recomp-aa1.toml), [evidence](../evidence/gpu-local-copy.json) |
| C32 | Copy ordering | Final-writer election per field; proven direct path, checked resources/groups | [GS](../../patches/ps2-web-recomp-aa1.toml), [evidence](../evidence/gpu-copy-order.json) |
| C33 | Upload ordering | Per-field election and ordered chunks; physical 4 MiB conflicts with pending framebuffer/Z/texture accesses | [GS](../../patches/ps2-web-recomp-aa1.toml), [evidence](../evidence/gpu-upload-order.json) |

[Rendering](rendering.md), [audio/cadence](audio-timing.md), [input](input.md)
and [cards](memory-cards.md) explain behavior and tradeoffs. Regressions live
in tests/: synthetic architectural outputs, actual SIO2/filesystem, real
CPU/Metal work and delayed-lifecycle cases. Results/limits are in evidence/.
New fixes require an old-code failure and a relevant regression.

## C22 — Draft for PS2 Web Recomp

Target: `runtime/src/cop.cpp`. CFC1 returns zero for valid aliases and CTC1
accepts bits that the PS2 does not retain. Apply the read selection and mask
observed by ps2autotests at register access, without changing ABI, code
generation or arithmetic. Reproduce with
`python3 scripts/ee_reference_smoke.py --suite fpu-control`: 77 differing
cases before, 77 matching cases after, against pinned/licensed external data.
Status: draft; submission requires verifying a specific in-game impact.
Real game loads check integration without demonstrating that impact.

## C23 — Draft for PS2 Web Recomp

Target: `runtime/include/ps2/fpu.hpp` and `generated.hpp`. Separate I/D causes
and accumulate SI/SD in DIV.S while preserving the VU default. Current
numerical results use C47; nearest remains an isolated conversion contract,
insufficient to represent the console unit. Reproduce with
`python3 scripts/ee_reference_smoke.py --suite fpu-div`: 50/76 differing
cells before, all correct after. Values come from the 36 published
ps2autotests cases; seeded-state flags are contract projections. Status:
draft, needs a specific in-game impact verified before submission.
No exhaustive divider-accuracy claim is made.

## C24 — Draft for PS2 Web Recomp

Target: `recomp/codegen.cpp` and FPU headers. SQRT.S must call the helper that
updates I/D/SI while retaining the prior VU path. All 21 published
ps2autotests SQRT results have their own gate; current numerical results use
C47. Seeded states are contract projections. Reproduce with
`python3 scripts/ee_reference_smoke.py --suite fpu-sqrt`: 34/46 differing
cells before, all correct after. Rust integration validates sources, uses
a separate cache and regenerates EE by revision; the test covers post-link
failure, fresh-timestamp restoration, retry and object reuse.
Status: draft; a specific in-game impact needs verification before
submission. Exhaustive accuracy remains open.

## C25 — Draft for PS2 Web Recomp

Target: `runtime/include/ps2/generated.hpp`, only `fpu_rsqrt`. Treat raw Ft
sign and zero divisor as independent causes, replace I/D and accumulate
SI/SD. Ft=−0/Fs≠0 may set both causes. Reproduce with
`python3 scripts/ee_reference_smoke.py --suite fpu-rsqrt-flags`: 37/47 state
cells differed before, all pass after; the PCSX2 recompiler agrees. Numeric
calculation, VU and codegen stay intact; two known numeric differences remain
open. Status: draft; verify a specific in-game impact before submission.

## C28 — Draft for PS2 Web Recomp

Target: `runtime/src/gs/gpu/gpu.cpp` and the `raster` kernel in `gs.wgsl`.
Keep 16×16 bins and emit four 8×8 groups per bin with explicit quadrant
mapping. This reduces each group from 256 to 64 threads without changing
per-pixel order or enlarging CPU lists. In the finite GoW II 2×/M4 profile,
raster time went from 19.594 to 18.050 ms; this profile separates passes and
does not measure final FPS. Regressions check VRAM, subpixels and GoW I/II
replays. [Method and limits](../evidence/gpu-raster-scheduling.json).
Status: draft; measure focused FPS and other adapters before proposing a
universal default. Nothing has been submitted upstream.

## C29 — Draft for PS2 Web Recomp

Target: `gpu/gpu.cpp` and `load_setup` in ordinary/AA1 shaders. Compute
three address descriptors during CPU setup, retaining existing format rules
and defaults. Shaders load their fields; each setup grows from 25 to 40 words.
Four ABBA replays measured 11.2% lower raster time in the instrumented
interval; final FPS remains open. The fixture compares VRAM and every
phase at 1–8× across 13 formats, with decode on/off and a negative control.
[Evidence](../evidence/gpu-format-descriptors.json). Status: draft; extend
device coverage and measure presentation/audio before proposing a universal
default. Nothing has been submitted upstream.

## C30 — Draft for PS2 Web Recomp

Target: `gpu/gpu.cpp`. GS 256-byte bases do not always align with physical
8 KiB pages. Mark/query every intersected page; clear the hint only for
physical pages completely replaced by full-bit uploads. Merge contiguous
intervals before clearing to avoid unnecessarily rejecting native decode.
The fixture reproduces seven original failures and checks ten whole-VRAM
scenarios at 1–8×, including X/Y wrap, row gaps and positive decode controls.
[Evidence and limits](../evidence/gpu-decode-pages.json).
Status: draft with synthetic regression and integration verified; isolate
a specific in-game impact before upstream submission.

## C31 — Draft for PS2 Web Recomp

Target: `gpu/gpu.cpp` and ordinary/AA1 `copy_read`/`copy_write` kernels.
Copies above 1,048,576 pixels can overwrite display history or exceed
scratch. Keep compact snapshots up to that limit and freeze physical VRAM
for larger copies; writes extract normalized source-format fields. The
allocation remains unchanged. The fixture reproduces corruption and checks
five capacity cases and 13 source formats at 1–8×, whole VRAM and a history guard,
plus a negative control. [Evidence and limits](../evidence/gpu-local-copy.json).
Status: draft with synthetic regression and integration verified. Isolate
a specific in-game impact before upstream submission.

## C32 — Draft for PS2 Web Recomp

Target: `gpu/gpu.cpp` and WGSL copy kernels. Parallel execution does not
define the final writer when different pixels reach the same field. Keep
the direct path with a sufficient distinct-destination proof; otherwise,
clear transient indices, elect the largest destination index per field,
and apply only its frozen source. The preserved baseline reproduction
differs in six of 13 formats on Metal 2×; `tests/gs_copy_order.cpp` checks
the regression on the current implementation. The buffer is bounded to 32 MiB
independently of scale. Buffer/group creation is checked, and failures
cannot execute using the decode binding. [Evidence and limits](../evidence/gpu-copy-order.json).
Status: synthetic regression and integration verified. Isolate a specific
in-game impact before upstream submission.

## C33 — Draft for PS2 Web Recomp

Target: `gpu/gpu.cpp` and `upload`. Aliased destinations cannot receive
values from different pixels in parallel. Prove injectivity before batching;
otherwise, elect the final field writer and execute conflicting chunks in
ordered dispatches. Logical separation between rectangles or chunks of
one image does not prove physical separation. Pending framebuffer, Z and
texture conflicts use addresses modulo 4 MiB. Reuse the bounded local-copy
winner buffer. [Evidence and limits](../evidence/gpu-upload-order.json).
Status: synthetic regressions, native integration and replays verified.
Isolate a specific in-game impact before upstream submission.

## C34 — Draft for PS2 Web Recomp

Target: GS state, `gpu/gpu.hpp`, `gpu/gpu.cpp` and ordinary/AA1 shaders.
The page hint cannot distinguish native, rendered and unknown fields.
Keep per-physical-word R/U masks; uploads clear replaced fields, draws mark
actual writes and copies carry classification with their frozen source.
Eligible rendered-source bilinear filtering uses source texel and phase
instead of reusing the destination phase. Eligibility covers per-channel
dependencies, AEM, palette indices and taps with nonzero weights.
C34 retains POINT and feedback, serializes masks in v7 and treats upscaled
v6 states as unknown. The legacy control reproduces bilinear errors at 2×.
C164 resolves the point-identity mismatches recorded in C34 by evaluating
the UV/STQ plane on the integer subpixel grid.
[Point sampling](../evidence/gs-point-triangle.json).
[Evidence and limits](../evidence/gpu-source-provenance.json).
Status: regressions, independent review, integration and replays verified.
Compare reference scenes and resolve cost before upstream submission:
the GoW II 2× segment measured 47.9/47.8 FPS with audio failures on C34.
Nothing has been submitted upstream.

## C35 — Draft for PCSX2

Proposed target: review point-expansion conventions and feedback-copy bounds
in GS backends using `multidraw_fb_copy`. An experimental wgpu backend reuses
GS 2.8.2 frontend, cache, selectors and shaders. Centering expanded quads
aligns them with Metal hardware-point positions. Feedback copies must cover
the AA1 edge in native-pixel units, including upscaling; one physical pixel
of padding is insufficient. GPU DS snapshots can preserve previous depth.

GLSL/Naga portability notes: AEM expansion accesses dynamic matrix columns
through a temporary vector; the FMT32 fast path must not read uninitialized
columns. When dropping `depth_less`, keep the existing `gl_FragDepth` built-in
without the plain redeclaration that becomes a user output. GS arithmetic is
unchanged. [Synthetic reproductions and initial AOT boot](../evidence/gs-wgpu-aot.json).

Main→alpha submission retains the second pass masks, Z, AREF and barriers.
PS constants use distinct upload ranges: overwriting a range before
encoder submission would also change the first pass. RT/DS snapshots are
shared but refreshed at the required barriers, including overlapping groups.
`no_color` omits the color attachment. Independent/Metal oracles and three
deliberate-defect controls verify these contracts; complete game scenes and
performance remain open.

Native depth and `R32F` sources use a nonfiltering binding class, included in
pipeline identity and sampler selection. Original GS `texelFetch` paths are
unchanged; ordinary linear `R32F` reads are refused. Own/Metal oracles and
layout/cache/sampler controls verify the distinction. The cache control
causes a fatal wgpu-native submission-validation rejection, caught by a
private signal guard.

ColorClip retains its RGBA16Unorm target through GS ownership, preserving
initialization, accumulated bounds, early resolution and recycling. RGB uses
16-bit integer units; alpha keeps its 8-bit scale. Word/pixel oracles,
lifecycle cases and four private mutations verify transitions. The
`gl_FragDepth` normalization also covers all six DepthOutput converters:
the redeclaration left Z=0.5 and hid later geometry. The fixture checks depth
and subsequent visibility. A real GoW II load restores Kratos and the beam;
one frame is close, not identical, to Metal.

Status: **needs game and upstream-backend verification**. The synthetic Metal
gate passes; the strict HW/SW point differential retains 18 differences.
This does not establish a PS2 hardware defect or approve a patch for all
backends. [Code/provenance](../../native/gs_wgpu/README.en.md) and
[controls and limits](../evidence/gs-wgpu-assessment.json). Nothing sent externally.

Presentation borrows host targets and retains GS→COPY in one submission;
skips still submit GS work. Uploads use aligned pages, batched staging and
distinct ranges until enqueue. FIX is dynamic state outside pipeline identity;
VS/PS modules are reused by selector. Compatible HW passes retain the open
encoder; copies, clears and RT/DS changes end the pass, preserving order and
depth contents. These device adaptations preserve shaders, clocks and guest
logic. [Integration controls and limits](../evidence/gs-wgpu-host.json).

The device reuses samplers within a finite domain and returns temporary feedback
textures to the existing GS pool. Keys preserve documented filter/address
defaults; pending commands retain their resources after cache clearing.
Reduced creation counts retain separate FPS/audio acceptance.
[Contract and controls](rendering.md#resource-reuse-in-gswgpu).

## C36 — Draft for PCSX2

Target: ColorClip clear in the [pinned GS/Metal revision](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2/GS/Renderers/Metal/GSDeviceMTL.mm#L2433).
`GSVector4::cxpr(65535, 65535, 65535, 255)` selects integer storage. Float
literals preserve RGB/65535 and alpha/255 during RGBA16Unorm initialization.
C65 applies the fix to native GS/Metal and adds a frontend regression with
independent coverage, modulo256 addition and masked-alpha preservation.
[Current mechanism and limits](rendering.md#metal-colorclip-clear).

The C35/C36 evidence retains the pinned Metal control's 166,782 differences.
That result belongs to the archived artifact; the current component uses
the C65 recipe and regression. A specific game improvement has not been
isolated. [C65](../evidence/gs-metal-colorclip-clear.json) ·
[Previous control](../evidence/gs-wgpu-aot.json).

## C37 — Apple workaround reused from PCSX2

Origin: `GSMTLDeviceInfo.mm`, `GSDeviceMTL.mm` and `tfx.metal` at the pinned
revision. Metal already selects `BROKEN_SHADER_DEPTH` on Apple GPUs, adds
+2⁻³² at vertex loading before AA1, subtracts it in the fragment before
flooring, and forces shader depth for Z tests/writes. C37 ports that rule to
the wgpu device and prepared GLSL; the mechanism belongs to upstream.

The query uses the borrowed host adapter because pinned wgpu-native does
not implement `DeviceGetAdapterInfo`. Selection combines Metal with Apple
name/vendor; no per-game option. Own tests cover constant/sloped Z, compact
AA1 and overlaps with physical/native readback. Controls remove each part
of the pair and forced shader depth. Native Metal with its workaround
disabled exactly reproduces the defective GoW I menu frame.

Status: finite M4 comparison; remaining scenes, focused fluency/audio and
other systems stay open. No upstream submission.
[Receipts, provenance and remaining differences](../evidence/gs-wgpu-apple-depth.json).

## C38 — Integer-load addresses in GS/wgpu

Target: interface adaptation of reused Vulkan TFX for wgpu. Metal's shader
converts coordinates to unsigned types and uses integer reads; compared
paths saturate negative axes and return zero beyond the upper extent.
WebGPU robustness permits redirecting an invalid address to an in-bounds
texel. C38 makes that rule explicit after wrap/region handling, with one
helper shared by four `Texture` load sites. Framebuffer fetch, filtered
samplers and GS decodes retain their paths.

Own fixtures cover upper extents, maximum 12.4 UV, distinct row/column
patterns, region/channel paths, depth/R32F and framebuffer-fetch bypass at
1×/2×/4×. Per-callsite and lower-policy controls retain separate results.
Finite equivalence does not certify extreme casts, every scene, FPS/audio
or other platforms. [Receipts and limits](../evidence/gs-wgpu-integer-loads.json).
No upstream submission.

## C39 — Depth regions in the GS/wgpu device

Destination: our GPU API adapter, preserving the reused GS.
WebGPU rejected a partial `Depth32FloatStencil8` texture-to-buffer copy.
C39 reads the complete source and selects the region in the buffer-to-`R32F`
leg, preserving the depth bits. Scratch scales with the source; no new
shader or CPU conversion is introduced.

Own fixtures compare regions and guards against analytic expectations and
Metal, including pending clears, destination offsets and row padding.
Controls introduce incorrect origins. Scene coverage and FPS/audio
acceptance remain separate. [Evidence](../evidence/gs-wgpu-depth-regions.json).
No upstream submission.

## C40 — AA1 coordinates in the GS/wgpu device

Destination: our shader adaptation of the reused GS. `LineAA1` expansion
retains the original Metal coordinate frame; Y inversion moves from vertex
loading to output-position assignment. Two preimage/hash-checked substitutions
retain other selectors and existing formulas.

The own grid detects geometry/interpolation differences in short lines,
with coverage on/off and Always/GEQUAL. The same binary fails before, passes
with the adaptation and reproduces its failures when disabled. Full RGBA is
compared; raw Z confirms the seed and absence of writes. Finite coverage
does not certify every backend or FPS/audio.
[Evidence](../evidence/gs-wgpu-aa1-coordinates.json). No upstream submission.

## C41 — GS/AOT session and Freeze v9 boundary

Target: our integration boundary; possible PCSX2 report about FIFO state.
`AotSession` reuses original GIF paths, FIFO and Freeze/Defrost, with thread
ownership, global exclusion and a pinned envelope. It changes neither the
frontend nor upstream files.

Draft: Freeze v9 serializes `m_tr.total/start/end/write` but not `m_tr.buff`.
A partial read A, then read B and Defrost of A, returns B for the portion
that depended on the omitted cache. Own fixtures reproduce zero or one qword
already consumed. Our session refuses this save/load and preserves the current
read; completing FIFO is a precondition for saving.

Status: mechanism isolated by synthetic Metal/wgpu tests on M4; impact on
full PCSX2 save states has not been established. Guest snapshots, incomplete
primitives and GPU history need separate acceptance. Removing the guard
reproduces failure; missing-scissor controls are caught by own patterns.
The no-Defrost control aborts and is not a completed run.
[Evidence and scope](../evidence/gs-wgpu-aot-session.json). No external submission.

## C42 — Reproducible GS/AOT host build

Target: PS2 Reloaded integration. Rust imports each game's existing AOT and
the GS CMake target graph. Eight exact source adaptations connect the GS
queue consumer to C41, retaining GIF ordering/CPU effects and the existing
SDL runtime/host. Device, surface and services have explicit ownership and
GS-thread teardown without depending on the synthetic test host.

The experimental cache includes sources, SDL, AOT, headers and component
receipt. A header change after configuration prevents installation; restoring
it permits retry and object reuse. Normal receipt/runner and cards are outside
write destinations. Staging checks the entire batch before replacing private
files.

Status: builds and sampled replays of both titles on macOS ARM64; adoption,
focused FPS/audio, GoW I restore and other platforms remain open.
[Contract](development.md#experimental-gs-runner-build),
[evidence](../evidence/gs-wgpu-aot-build.json). No external submission.

## C43 — RTA clear quantization

Target: PCSX2 GS/HW; draft, game impact not yet isolated. `TryTargetClear`
uses `min(A * 2, 255)` for integer alpha up to 128, while TFX writes use
`A / 128`. At 94, UNORM8 bytes are 188 and 187; conversion back to VRAM can
turn 188 into 95. Proposal: quantize clear with `(A * 255 + 64) / 128` inside
the existing guard. Only 65–127 change; Ad, AA1, formats and masks retain
their paths.

A derived GS translation unit is prepared with full hashes; the checkout
is not edited. Own fixtures compare clear/TFX, physical RGBA and VRAM for
all alphas in 1×/2×/4×. 1× history passes; reversal in the same binary
reproduces failure. Strict upscaled history still fails and GoW I restore
retains its differences. [Mechanism](rendering.md#rta-clear-alpha-in-the-experimental-gs),
[evidence](../evidence/gs-rta-clear.json). No external submission.

## C44 — Target-size history in GS snapshots

Target: GS/AOT integration and PCSX2 cache API; draft with limited scope.
Freeze v9 omits BP/BW/PSM size history. Recreating targets at different heights
changes coordinate normalization. GS envelope 2 transports key/dimensions/age
and retains MRU order; it validates before mutation and applies history after
Defrost. Format 1 remains readable without it. The API exports/imports the
existing list without changing cache policy.

The own fixture observes targets actually created after GIF drawing, including
a control that omits only history, plus MRU/expiration and invalid files.
GoW I 1× retains equal sampled images and final GS state after load; GoW II
retains a short first-frame difference. GPU pixels/interlacing and general
states are not accepted. [Contract](rendering.md#target-size-history-in-snapshots),
[evidence](../evidence/gs-target-history.json). Not submitted upstream.

## C45 — EE RSQRT result and AOT consistency

Target: PS2 Web Recomp/runtime and build integration; draft, not submitted.
Previous arithmetic differs in two of the 39 RSQRT rows published by
ps2autotests. Proposal: reuse the original integer PS2Float numerical unit,
by the PCSX2 Dev Team, GitHubProUser67 and contributors, under GPL-3.0-or-later.
One numerical C function feeds the EE helper; C25 flags and VU arithmetic
retain their contracts. [Source and terms](../../native/ee_fpu/README.en.md).

Our integration verifies two pinned files and derives one internally linked
unit without changing mathematical bodies. A content revision recompiles
runtime/AOT together. Successful receipts bind archive and headers; the GS
consumer refuses missing or mismatched bindings, including after failed refresh.

The numerical fixture passes 125 slots/2,064 bytes, with 14 differences in
the previous control and all 47 flag cases retained. Pre-compilation/post-link
failures, late header edits, retry, warm cache and an original populated card
are checked. Broad related-model crosschecking is supporting evidence without
new physical measurements. Game states/timing and performance require their
own validation. [Method](differential-testing.md#ee-rsqrt-numerical-result),
[evidence](../evidence/fpu-rsqrt-runtime.json).

## C46 — VIF transfers and pending state

Target: PS2 Web Recomp runtime; draft, not submitted. The existing decoder
differs in 58 of 570 VIF cases published by ps2autotests: WL=0, MODE=3 ROW
writeback and UNPACK observability without payload. The correction uses the
same loops/storage, normalizes cycle width and retains raw register values.
V4_5 retains its MODE exception; the EE shadow performs ROW updates needed
by the VU consumer role.

The original fixture sends normal DMA packets and compares every mailbox
byte with pinned observations, without a model generating expectations.
Separate mode, pending-state and role-dispatch controls use the actual
decoder/queue/serializer, with negative shadow and V4_5 reversions. The recipe
checks preimage/result hashes and uses atomic staging replacement, preserving
the checkout. Partial consumption, IRQ/stalls, concurrency and timing remain
outside accepted scope. [Method](differential-testing.md#dmavif-transfers).

## C47 — EE divide-unit DIV/SQRT results

Target: PS2 Web Recomp runtime; draft, not submitted upstream. DIV.S and
SQRT.S use the integer PS2Float functions already present in C45 extraction,
through new C entries and unchanged mathematical bodies. Flags and VU keep
their contracts; compilation revision and GS/CMake hashes retain AOT binding.

`python3 scripts/ee_reference_smoke.py --suite fpu-divunit` checks 359 cases
and 380 results against yaps2 published console columns: 77 differing cases/81
values in the baseline, zero in the candidate. Twenty-one SQRT→DIV sequences
also read the intermediate root. Extraction verifies two pinned sources and
retains the GPL notice, without model expectations. Specific in-game impact,
timing and exhaustive accuracy remain open.
[Method](differential-testing.md#ee-divide-unit-results),
[evidence](../evidence/ee-divunit-results.json).

## C48 — CRT cadence and event deadlines

Destination: PS2 Web Recomp runtime; draft, not submitted externally. The EE
period follows `SetGsCrt` and existing PAL/NTSC overrides. Each next vblank
starts from the intended deadline; block overshoot does not shift subsequent
periods. Loading uses the existing event timestamp and serialized CRT fields,
without a new layout or changes to clocks, game code or AOT ABI.

Six modes have independent original-core observations. The gate
`python3 scripts/video_timing_smoke.py` checks 30 finite runs and two snapshot
cycles; initial phase, complete hardware and game AV sync remain outside
this acceptance scope.
[Method](differential-testing.md#video-cadence-by-crt-mode) ·
[Evidence](../evidence/video-timing.json).

## C49 — Partial UNPACK NUM

Destination: PS2 Web Recomp runtime; draft, not submitted externally. The
pending counter accounts for vectors represented by received payload,
retaining VIF0 NUM encoding, the decoder and existing states.

    python3 scripts/ee_reference_smoke.py --suite vif-partial

Eighty own cases against both original-core EE modes: 48→0 differences,
23,104 bytes checked. The prior VIF gate retains 570 cases; 156 own controls
check modes, partial state and role dispatch. Both 600-frame GS/Metal boots
pass; gameplay impact, VU visibility and timing need separate validation.
[Method](differential-testing.md#num-during-partial-unpack) ·
[Evidence](../evidence/vif-partial-num.json).

## C50 — GS/Metal telemetry

Target: PS2 Reloaded integration; local draft, not submitted externally. The
host enables the pinned GS `SetGPUTimingEnabled`, retains its presentation
callback and drains only remaining intervals on the GS owner. One atomic
accumulator feeds the SDL handoff. The counter stays outside snapshots and
adds no per-frame GPU wait. GS/wgpu continues to report unsupported timing.

The explicit `ps2_reloaded_gs_runtime_checks` target checks Metal work,
pixels, double counting, queries, save/load and reinitialization without a
guest CPU. Finite game comparisons preserve images, commands, cycles and
final state; focus, window title, FPS/audio and performance gains need their
own measurements. [Contract](performance.md#gsmetal-command-time) · [Evidence](../evidence/gs-metal-timing.json).

## C51 — SPU2 component and ADPCM history

Target: PS2 Reloaded integration; possible PCSX2 Freeze/Thaw report. Local
draft, requiring game and current-upstream validation; nothing submitted
externally. DSP, ADSR, interpolation, reverb and DMA belong to the PCSX2 Dev
Team and contributors under GPL-3.0-or-later. Our bridge binds live IOP
RAM/registers, hardware jobs, PCM and verified builds without changing DSP.

Draft: in pin `fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3`,
`ThawIt` clears the decoded cache and gives voices non-null `SBuffer`
pointers. `GetNextDataBuffered` does not decode while that pointer is present.
An own ADPCM/reverb input resumed at sample 95 differs in 456 PCM values.
The independent original core reproduces it; retaining the actual referenced
block and null/non-null relationship removes PCM, entire RAM and within-process
original-state differences. This neither diagnoses prior audible crackles nor
claims physical PS2 behaviour.

The candidate also retains pending IRQs and PCM. Reproducible gate: 20 inputs,
120 strict files, 115 real-IOP checks and two fresh-process resumptions. Game
SPU2 is unchanged. IOP mirroring, broader DSP/MMIO coverage, EOF, game state,
packaging, listening, AV sync and performance remain open.
[Implementation and use](audio-timing.md#original-dsp-component-on-arm64) ·
[Evidence](../evidence/spu2-runtime-bridge.json).

Private linkage to both AOTs reaches menus in 600 frames with PCM. Image/timing
differences against the earlier mixer lack an independent game expectation;
they are neither accepted as improvements nor corrected by clock adjustment.
[Control](../evidence/spu2-game-linkage.json).

## C52 — DICR/DICR2 status and recheck

Target: PS2 Web Recomp; local draft, not submitted externally. The general
adaptation derives IRQ summary, applies channel masking when recording DMA
completion and rechecks DICR/DICR2 word writes. It retains SIF bypass and W1C;
completion while disabled leaves no spurious request for later enable.
DMA deadlines, clocks, game code and state format remain unchanged.

The pinned original core supplies 792 readback/I_STAT expectations and
5,148 completion, acknowledgement and late-enable sequences. All eight full
streams agree; the unmasked control retains 2,508 immediate-delivery and 874
late-enable differences. Another 24 SPU2 controller/counter cases check
deadlines, registers and entire RAM. The six-channel word-write scan follows
that pin; HLE dispatch, partial MMIO and complete physical-controller behaviour
remain open. The new DSP remains separate from the product.
[Method](differential-testing.md#iop-dicrdicr2) ·
[Evidence](../evidence/iop-dma-irq.json).

## C53 — PCM producer finalization

Target: PS2 Web Recomp; local draft, not submitted externally. The execution
loop finalizes the SPU2 producer before WAV dumping and host EOF. The earlier
mixer emits complete batches; the original-DSP candidate submits its already
computed partial batch once. Finalization executes no extra DSP, advances no
clocks and changes neither gain nor state format. Game adoption still requires
the remaining integration/listening criteria.

The gate uses the actual transport and own sample counts 0–31 and 4,064–4,095:
every residue modulo 32, idempotence, WAV and draining. PCM is compared with
the known-length prefix of the frozen original capture under the same stimuli;
there is no temporal alignment or tolerance.
[Contract](audio-timing.md#pcm-producer-finalization) ·
[Evidence](../evidence/spu2-producer-eof.json).

## C54 — SPU2 build and state identity

Target: PS2 Web Recomp (runtime interface) and PS2 Reloaded (orchestration);
local draft, not submitted externally. Rust explicitly selects the mixer,
binds the choice to cache/receipt and checks the linked implementation's
report. CMake replaces the two corresponding IOP units. GS/Metal uses v12
snapshots for web-recomp and v13 for pcsx2; the header rejects another
combination before the CPU/RAM payload. Defaults and memory cards remain.

The actual CLI with own ELF/ISO checks build, independent resources, runs at
1×/2×/4×, restore, refusals and preservation after a failed rebuild. A
historical receipt without SPU2 was read/run with the new CLI. Both GoW loads
preserve 20 images and earlier-candidate PCM; four v12/v13 cross-refusals
precede the execution loop. This is not FPS/audio, campaign or older private
snapshot-migration acceptance. [Evidence](../evidence/spu2-build-selection.json).

## C55 — Boot identity in the GS artifact

Own Rust publication fix. The copied ELF retains its source filename under
`disc/<name>`; `boot_elf_name` participates in the hash-verified origin.
This preserves the `argv[0]` constructed by the PS2 Web runtime. The file has
its own namespace, names are single components and directory links are
rejected. Publication remains atomic; older origins retain their layout.

An own MIPS program observes argc/argv before `SetGsCrt`: the previous version
receives BOOT.ELF through native GS and the correct name through ordinary boot.
The regression exercises both CLI paths and retains v12/v13 snapshot checks.
An updated package, games and complete state retain separate criteria.
[Evidence and limits](../evidence/native-gs-boot-identity.json).

## C56 — Physical GS/Metal target state

Target: PS2 Reloaded's own GS/AOT bridge; local draft, not submitted.
Freeze v9 retains native VRAM but omits targets holding upscaled samples;
Defrost/Reset clears them from the cache.
The GS3 envelope carries RGBA8 color, f32/u8 depth/stencil planes, metadata,
order, epochs, transfers and all four expanded GIF paths. Creation/cache
policy remain in the original frontend; Metal copies preserve plane bits.
The inventory getter is read-only in the audited active tree; original
source files are not rewritten.

The bridge checks geometry, formats, bounds, Zstd and GIF/Freeze binding
before mutation. GS1/2 load without invented history; GS/wgpu retains GS2
and machine/audio state retains v12/v13. No per-game rule or per-frame wait.
The native gate includes continuous original Metal, partial passes, 96
histories, rehashed refusals and a real >16 MiB envelope; omitting only GIF
binding makes all four controls fail. Two 2× replays retain all 61 post-load
images, entire final state and PCM. Interlacing, partial vertices, extended
scenes, AV sync and interactive acceptance remain open.
[Contract](rendering.md#physical-gsmetal-target-state) ·
[Evidence](../evidence/gs-metal-target-state.json).

The local C56 ZIP also recompiles both games outside the checkout and
reproduces this gate with its own GS3 snapshots. Manual updating preserves
data, own AOT and the previous GS2 artifact. The environment uses prepared
dependencies; distribution signing, clean-machine installation and performance
retain separate acceptance. [Package qualification](../evidence/macos-gs3-package.json).

## C57 — Unfinished primitives in GS/Metal state

Target: own GS/AOT bridge; local draft, not submitted. Freeze v9 omits
unfinished vertices. GS4 adds typed buffer/cursor/XY history bound to PRIM.
An accessor in the audited tree reuses native growth without changing class
layout, assembly or raster logic. Validation excludes the checksum from
payload and precedes Defrost; earlier formats remain readable without
reconstructing data they never contained.

Transport qualified with own geometry and finite both-game 2× regressions.
The original-GS save/uninterrupted gate still fails; global fidelity,
timing and interactive acceptance remain open.
[Contract](rendering.md#unfinished-primitives-in-snapshots) ·
[Evidence](../evidence/gs-primitive-state.json).

## C58 — texel centers in point readback

**Status:** local draft, not submitted.

At even integer scales, point reconstruction can land on a physical texel
boundary. C58 moves the coordinate to the center selected by the
`floor(N/2)` contract, making the read independent of the download rectangle.
It reuses the original pass; a recipe binds the file by preimage/result hashes.

The fixture uses own physical textures and scalar RGBA32/Z32 expectations at
1×–8×, including the rectangle exterior. Both-game 2× replays check images,
state and PCM. General fidelity and other formats retain separate acceptance.
[Data and limits](../evidence/gs-readback-center.json).

## C59 — VIF interrupts and MARK

**Status:** local draft, not submitted; the component oracle does not
establish a specific game impact.

Target: `runtime/src/vif.cpp`. Separate INT from VIS/stalling for `MARK(I)`,
retain MRK until an EE write to MARK and expose decoding VPS when a following
command is blocked. This is a general opcode rule with no change to game
logic, clocks, ABI or state format.

Reproduce with `python3 scripts/ee_reference_smoke.py --suite vif-irq`: six
published console observations, eight differing baseline words and zero
after correction. The VIF gate includes 360 state/role checks with ASan/UBSan.
Reference FIFO/reset discrepancies stay separate; chains, backpressure,
boundaries and timing need further coverage.
[Method](differential-testing.md#vif-interrupts-and-mark) ·
[Evidence](../evidence/vif-interrupts.json).

## C60 — DMA branch condition

Draft for PS2 Web Recomp, not submitted. Target: `runtime/src/cop.cpp`.
`cpcond0` returns true unconditionally, so BC0F/T/FL/TL cannot observe an
incomplete selected channel. Read D_PCR.CPC0–9 and D_STAT.CIS through the
existing MMIO handlers; true means every selected completion flag is set.
Priority and interrupt masks do not participate. Existing FCR edits, clocks,
ABI, DMA scheduler and serialized layout remain intact.

Reproduce with `python3 scripts/ee_reference_smoke.py --suite cpcond`:
six published condition observations and eight own branch/delay/annul
contracts, six differing baseline words and zero after correction. The original
reference agrees in both EE modes; MMIO/state controls have separate scope.
Specific in-game impact and complete DMA timing remain unverified.
[Method](differential-testing.md#dma-branch-condition) ·
[Evidence](../evidence/dma-condition.json).

## C61 — Upload destination-layout history

Draft for PCSX2, not submitted. Target: `GSState::Write` at pinned revision
`fd9d310`. EE→GS history combines rectangles by DBP while retaining the
previous descriptor. Including DBW/DPSM in the merge condition prevents a
new upload from inheriting an earlier format or width. Matching keys keep
the union and ordering, with no game or asset rule.

`patches/pcsx2-gs-upload-history.toml` pins source and output hashes. The native
component's internal `--upload-history-only` fixture uses IMAGE/HWREG:
94 checks, 34 failures before and zero after. The actual builder reproduces
the positive; both-game 2× replays preserve images, PCM and GS4. Specific visual
impact in a game is not isolated. Rectangles remain preload hints; complete
coverage, aliases and existing strict failures retain their own acceptance.
[Mechanism](rendering.md#upload-destination-layout-history) ·
[Evidence](../evidence/gs-upload-history.json).

## C62 — Metal expansion-index initialization

Draft for PCSX2, not submitted. In revision `fd9d310`, the blit filling
`m_expand_index_buffer` writes an `Untracked` resource without a dependency
to its first indexed read. Marking this buffer `Tracked` uses Metal ordering,
preserving indices/shaders and adding no CPU wait. The recipe changes only
that option and checks preimage/output hashes.

Run the own copy through `--metal-init-only`. The optional
`ps2_reloaded_gs_metal_init_checks` target delays initialization on the GPU,
outside production. On Apple M4, six reversions mismatch all 4,096 pixels;
six corrected and three production controls pass. The actual builder and
both GoW 2× replays retain images, PCM and GS4 against C61. These controls
do not establish a historical failure's unique cause or general fidelity.
[Mechanism](rendering.md#metal-expansion-index-initialization) ·
[Evidence](../evidence/gs-metal-initialization.json).

## C63 — Exact dirty-region unions

Unsubmitted PCSX2 draft. Target: `GSTextureCache::AddDirtyRectTarget` at
revision `fd9d310`. The merge decision clips both operands to `m_valid` but
unites the originals. An outside region can collapse to an edge and include
an unwritten gap. Comparing the original operands keeps the existing merge
criteria in the result’s coordinate domain.

The readback recipe contains both substitutions with hashes. Reproduce in
the Metal component with `--dirty-union-only`: 84 own scenarios and a scalar
oracle; reversion fails and correction passes. The file participates in the
component’s Rust identity. Both GoW 2× replays retain sampled images, PCM,
cycles and GS4. Specific game impact and overall acceptance remain open.
[Mechanism](rendering.md#exact-dirty-region-unions) ·
[Evidence](../evidence/gs-dirty-union.json).

## C64 — Partial-upload invalidation

Unsubmitted PCSX2 draft. Target: `GSState::FlushWrite` at revision `fd9d310`.
Conservative height can include pixels whose payload has not arrived. The
correction invalidates delivered spans using the original cursor, preserving
the single swizzler call and legacy invalidation for unaligned inputs,
incompatible destinations, unsupported direction or wrap.

The upload recipe reproduces C61/C64 with complete hashes. The internal
`--upload-spans-only` test distinguishes a 13-format logical ledger from
physical CT32 images at 1×–4×; reversion fails and correction passes. Test
sources participate in component identity. Both GoW 2× replays retain the
finite acceptance recorded in the evidence; they establish neither a specific
visual game repair nor FPS.
[Mechanism](rendering.md#pixels-delivered-by-a-partial-upload) ·
[Evidence](../evidence/gs-upload-spans.json).

## C65 — Native ColorClip clear

Deferred-clear divisor type correction on C64. It reuses the Metal device
and shaders. The native test distinguishes deferred input from the same
materialized color and derives addition from original GS coverage. The
regression include participates in component build identity.
[Contract and validation](../evidence/gs-metal-colorclip-clear.json).

## C66 — GS/Metal target coherence

General fixes over the pinned GS: conservative physical coverage, pending
CPU-bit protection, synchronization before `Map`, ordered growth and discard
permission based on the current write. Reuses existing geometry, shaders,
swizzlers and state formats; consolidated recipes reproduce final hashes
without modifying the original checkout.

`--partial-growth-only` distinguishes C65 from the corrected implementation
in 48 scenarios at 1×–4×. Nearest preserves fields per sample; filtering uses
an independent reference with original shaders. H4 ForceBilinear retains the
fallback's Alpha8 semantics, separate from literal nibble conservation.
Builds and GoW replays retain their own finite acceptance scope.
[Mechanism](rendering.md#filtered-uploads-and-vram-coherence) ·
[Evidence](../evidence/gs-target-coherence.json).

## C67 — EE logical MIN/MAX selection

An unsigned key preserves zero, subnormal and extended-exponent encodings
in EE scalar helpers. The existing generator selects these helpers; VU,
comparisons and flags retain their implementation. Recipes validate
preimages/results and trigger the existing AOT revision mechanism; GS CMake
staging tracks the EE fingerprint without changing graphics logic.

Implementation: [headers](../../patches/ps2-web-recomp-fpu-arithmetic.toml) and
[generator](../../patches/ps2-web-recomp-fpu-codegen.toml). Numerical expectations:
pinned ps2autotests, ISC. [Gate and limits](../evidence/fpu-minmax.json).

## C68 — EE thread state by fields

The kernel recipe replaces thread PODs with explicit fields in new formats
and retains legacy reading. Shared policy selects per-family identifiers,
without changing AOT headers, guest, renderer or DSP. Common staging covers
builds and refreshes; GS build identity includes the policy. Regression uses
the actual kernel with per-field patterns, varying padding, truncation at
every byte, invalid `wait` values and thread maps.

[Implementation](../../patches/ps2-web-recomp-thread-state.toml) ·
[Contract](architecture.md#snapshots-and-ee-threads) ·
[Evidence](../evidence/kernel-thread-fields.json).

## C69 — Bounded launch staging

Own Rust integration: the same per-game staging area receives a fresh file,
signed/verified before the SDK swap. Bundles are reused by identity and
per-log origins remain available; artifacts and cards stay separate. No
recompiled-code or renderer change.
[Contract](development.md#macos-launch-staging) ·
[Regression](../../tests/test_launch_staging.py) · [Scope](../evidence/launch-staging.json).

## C71 — GS5 idle history

A data API in `GSRenderer.h` exposes existing previous-VSync counters. The
codec transports both fields before targets and restores them after
validation/Defrost; original idle detection, aging, class layout and shaders
remain in place. The full-hash recipe participates in active-tree and
component identity.

Metal reads GS1–4 and Vulkan reads GS4 with their missing-history limits.
Tests separate drawing from IMAGE uploads, reproduce failure by omitting
one field, and retain truncation/trailing-data rejection. Builds report GS5;
the integration smoke checks the actual envelope.
[Contract](rendering.md#idle-frame-history-in-snapshots) ·
[Evidence](../evidence/gs-idle-frame-history.json).

## C83 — Vulkan attachment feedback

`GSDeviceVK::UpdateHWPipelineSelector` retains feedback flags for framebuffer
fetch even after the frontend removes explicit barrier requests. It reuses
the original predicates, descriptors, subpasses and shaders. The no-fetch
branch is preserved. The exact-hash recipe participates in staging/cache;
a shared own fixture checks every color/transparency/DATE pixel.
[Implementation](../../patches/pcsx2-gs-vulkan-feedback.toml) ·
[Contract](rendering.md#vulkan-destination-feedback) ·
[Scope](../evidence/gs-vulkan-feedback.json).

## C191 — VU1 scalar EFU

`ERCPR`, `ESQRT` and `ERSQRT` use the PS2Float entries already linked
into `ps2runtime`. The interpreter and AOT code share the existing helper.
Staging verifies the header and interpreter source and binds both to the
build revision. The regression covers 48 P results after `WAITP` and `MFP`.
[Arithmetic](../../patches/ps2-web-recomp-fpu-arithmetic.toml) ·
[Interpreter](../../patches/ps2-web-recomp-vu-efu.toml) ·
[Evidence](../evidence/vu-efu-scalar.json).

## C192 — VU1 vector EFU

`ESADD`, `ERSADD`, `ELENG` and `ERLENG` use the already linked multiply,
add, divide and square-root entries. `ESUM` retains the intermediate
result of each addition in PS2 format. The shared calculation publishes
the raw word in P. The C191 regression grows to 128 results.
[Arithmetic](../../patches/ps2-web-recomp-fpu-arithmetic.toml) ·
[Evidence](../evidence/vu-efu-vector.json).
