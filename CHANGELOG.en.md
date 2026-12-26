# Changelog

[Português (Brasil)](CHANGELOG.md) · **English**

## 0.1.0-preview.1

- **Technical preview:** PT/EN guide for using your own ISO with the Metal,
  Vulkan and Direct3D 12 packages, with validation scope by platform.
  [Installation and scope](docs/en/distribution.md#install-the-technical-preview).
- **4K screenshots:** gameplay scenes in Athens and Rhodes at 3840 × 2160
  Metal output and 2× internal scale on M4. [Measurements](docs/evidence/macos-metal-uhd-preview-c1276.json).
- **Packages:** macOS ARM64 as the reference and experimental Linux and
  Windows x86_64 builds. [Archives and verification](docs/evidence/technical-preview-packages.json).

## Integration history

- GS source extraction has a 180-second limit on Windows. Preparation
  attempts to remove its temporary directory after success or failure. The
  extractor was still running at the reported 75-second mark in the VM.
  [Measurement](docs/evidence/windows-gs-source-extraction-c833.json).

- **GS/Metal warmup:** the launcher reuses locally observed pipelines by
  game, scale and build identity. The 2× replays of GoW I and II preserve
  state, PCM and sampled images.
  [Profile verification](docs/evidence/gs-metal-launcher-profile-c665-c666.json).

- **macOS installation validation:** the smoke test verifies the extracted
  installation using the Unicode path returned by the volume. C668 passes
  inventory, repair and headless runs at 1× and 2× in both GoW titles.
  [Metal ZIP verification](docs/evidence/macos-metal-delivery-c668.json).

- **First Windows launch:** the packaged CLI now requests static linkage of
  the MSVC C runtime. The packager checks PE imports.
  [Clean-VM diagnosis](docs/evidence/windows-clean-launch-2022.json).

- **IPU input DMA** now wraps the 16-bit counter when a normal transfer
  starts with `QWC=0`. GoW II returns to gameplay after the Prometheus
  cutscene. [Evidence](docs/evidence/ipu-dma-normal-zero.json).

- **EE arithmetic flags:** existing model overflow/underflow feed O/U and
  sticky SO/SU; ACC retains independent history. ABS/NEG/MIN/MAX clear causes
  without changing results. Refresh regenerates coherent EE/AOT;
  DIV/SQRT/RSQRT, VU and snapshot formats are preserved.

- **Mac package discovery:** portable libraries prepared before GS/host linking
  and reused at finalization; removes absolute Homebrew imports from discovery
  rounds while preserving pinned inputs.

- **Packaged Mac build tools:** pinned CMake/Ninja with resources/licenses;
  bootstrap stages private copies and preserves the CLI without global installation.

- **Packaged GS/Metal dependencies:** pinned headers, eight dylibs and
  notices, explicit CMake imports and Rust verification before/after building.
  Incomplete/altered prefixes are refused without installed fallback;
  tools/SDK and complete clean installation retain separate criteria.

- **Native ISO updates:** `compile-vu` and `refresh-runtime` accept
  `--native-gs --source-archive`. They reuse discovery inputs in the original
  pipeline without new exploration, with a separate stage and origin v3.
  Publication occurs last, retaining the prior profile during failure/cancellation.

- **Per-target candidates:** shared inventory/notices, explicit Cargo target
  and ELF/PE inspection. Linux uses TAR.GZ; Windows uses ZIP. macOS retains
  schema1. Extracted consumption has its own CI proof; game builds, dependency
  closure and clean installation retain separate acceptance.

- **Target-aware diagnostics:** `doctor` uses actual generator caches and
  distinguishes bootstrap, pending preparation, a verified receipt and an older
  revision. It checks recorded bytes and architecture without rebuilding the
  cache. Exit 0 means inspection completed; dependencies/readiness stay explicit.

- **Windows ISO builds:** the direct CLI reuses EE/VU discovery/recompilation
  and GS/D3D12 through `--dependency-archives`. Registered profiles/resources
  are verified before execution; later launches reuse the existing build.
  The host preserves the ELF filename at guest boot and saves cards with an
  exclusive temporary, synchronization and replacement that supports retry.
  Per-target/edition acceptance and packages retain their own criteria.

- **Vulkan feedback (C83):** configures attachment/subpass feedback even without
  explicit barriers. Fixes DATE/transparency while retaining framebuffer fetch
  and original shaders/game code; shared literal regression coverage.

- **GIF alignment (C81):** the bridge supplies 16-byte-aligned input to the
  original GS, reusing scratch only when needed. Fixes the x86 VIF payload
  fault; decoder, shaders, AOT and formats retained. Own regression and both
  games' Metal 2× replays checked.

- **Snapshot capacity (C78):** Vulkan shares Metal's native 576 MiB cap;
  formats, compression, validation and sub-bounds retained. Own large-state
  and fresh-process continuation regression; bridge limits and both GoWs'
  2× replays checked.

- **Snapshot requests (C77):** pending saves serviced at the shutdown safe
  point; closed enqueue, explicit completion/cancellation and actual errors
  propagated. Codec, clocks and guest code preserved. Own controls and both
  GoWs' 2× continuations checked; campaigns and AV acceptance remain separate.

- **VU AOT qualification (C76):** the existing recording/compiler flow
  retains 500 entries and adds seven in the GoW I GS/Metal candidate.
  2× replays retain state, PCM, cycles and images; 601 frames remove the
  15,626 observed fallbacks. Compiler/runtime and daily profiles preserved;
  performance and campaigns retain separate acceptance.

- **Native ISO build (C73):** `build-gs --iso` reuses EE/VU discovery and the
  shared host/GS without an intermediate ordinary build. Direct origin v2,
  verified libraries/resources and Linux bootstrap with separate toolchains.
  Vulkan receives its window before selecting presentation extensions/queues,
  including warm startup. Completion reports the actual result after GS
  shutdown, on wrapper return or before the window host's `_Exit`.
  Own flow passed on Mac and Linux x86_64/software-Vulkan CI, including
  normal/warm virtual X11 windows and whole-state continuation. Short GoW
  regression retained; Linux games and interactive experience remain unqualified.

- **Native AOT host (C72):** shared Metal/Vulkan CMake driver with imported
  archives or sources from the existing recompiler. Retains the SDL/audio
  host, separates Vulkan states by ISA/mixer and uses SHA-256 from an
  existing dependency. Direct Rust orchestration follows in C73.

- **GS5 snapshots (C71):** Metal/Vulkan preserve previous-VSync counters,
  retaining original idle-frame detection and cache age after load. Legacy
  readers keep their missing-history limits; AOT headers and cards retain
  their contracts.

- **GS/Vulkan (C70):** isolated Linux builder by ISA, original shaders and
  snapshots bound to physical D32/S8 layout. Pinned original GLSL compiler;
  separate x86_64 graphics CI. Host/orchestration follow in C72/C73.

- **macOS execution (C69):** one staging area per game replaces accumulating
  session copies. Each launch gets a fresh signed/verified file; libraries
  are reused and per-log provenance is retained.

- **EE state (C68):** threads use explicit fields without ABI padding in
  new formats. Legacy reading stays distinct per renderer/mixer family;
  memory cards and AOT headers remain separate from this contract.

- **EE MIN/MAX (C67):** logical selection preserves zeros, subnormals and
  extended exponents without input flush. Flags, comparisons and VU retain
  their existing paths.

- **GS/Metal coherence (C66):** target growth preserves GPU fields and
  pending CPU uploads; margins are synchronized before mapping.
  Conservative physical coverage, write-authority discard and partial
  transfer regression at 1×–4×; integration remains opt-in.

- **Metal ColorClip clear (C65):** float divisors preserve RGB/alpha during
  deferred initialization. Frontend regression and GoW replays checked;
  native GS remains opt-in.

- **Partial GS uploads (C64):** invalidation follows the pixels delivered by
  each chunk, preserving the remaining GPU target. Keeps the original
  swizzler and conservative fallbacks; own regression and GoW 2× replays.

- **GS dirty regions (C63):** coalescing preserves unwritten gaps between
  uploads, including outside the target’s valid area. Own Metal-component
  regression and both GoW 2× replays checked; integration remains opt-in.

- **Metal initialization (C62):** the opt-in GS tracks the dependency between
  filling expansion indices and their first GPU use. Reversion regression
  and both GoW 2× replays checked; artificial delay stays in the test target.

- **Engineering contract:** native checks and review on `main`; the SDK is
  a technical dependency. CI and option coverage retain their own criteria.

- **GS upload history (C61):** the opt-in build keeps distinct destination
  formats and buffer widths in separate entries, preserving shaders and game
  code. Build cache binds the effective tree; own and game regressions checked.

- **DMA condition (C60):** BC0 branches read the selected completion flags
  instead of a constant. Original DMA state and FCR control behavior remain;
  six published observations, delay slots and state contracts have native gates.

- **VIF reference cross-check:** compares original JIT/C++ paths while
  retaining indeterminate components and DMA-partition sensitivity.
  Expectations and strict diagnostic retained; no runtime candidate adopted.

- **macOS C60 package:** same-path manual update preserves cards/AOT/old
  artifacts and refuses altered payloads. New GS runners reuse AOT and pass
  the DMA-condition program; both games retain complete state/PCM and
  61 post-load images in 2× restores. Ad hoc; no trusted-release acceptance.

- **VIF interrupts (C59):** with ERR.MII=0, MARK(I) signals INT without
  stalling. The command sets MRK and an EE write clears it; VPS distinguishes
  a blocked command. Existing decoder, clock, ABI and state contracts remain.

- **VIF format diagnostic:** own transport covers formats, cycles and
  continuation against the original core; `--suite vif-formats` retains
  strict differences and fails. No runtime candidate was adopted.

- **Manual GS3→GS4 update:** preflight/inventory, altered-package refusal
  and preserved cards/additional settings/AOT/previous artifacts. New CLI
  runs GS3; GS4 rebuild reuses AOT and retains images/PCM/cycles in both GoW
  intervals. No atomicity or interruption-recovery acceptance.

- **GS4/C57/C58 package:** macOS consumer rebuilds both GoW AOT programs
  and preserves images/state/PCM in 2× resumes. Graphical GS3 states load
  and resave as GS4; ad hoc signing and prepared dependencies retain
  distribution limits.

- **GS upload diagnostic:** GIF/FIFO, physical-channel and affine-field
  controls separate VRAM coherence from alignment. Global phase change
  rejected; runtime and shaders retained.

- **Point readback (C58):** explicit physical centers at even scales stabilize
  RGBA32/Z32 across rectangle sizes. Own 1×–8× patterns and both-game 2× replays
  checked; state formats retained and general fidelity still open.

- **GS/Metal primitives (C57):** GS4 retains unfinished vertices, cursors and
  the XY ring while preserving GS1/2/3 reads and machine formats. Assembly
  and raster stay in the original frontend. Transport and 2× replays checked;
  the strict original-flush difference keeps separate, open acceptance.

- **Functional AOT comparison:** two real functions per GoW with identical
  original input and unchanged normal archives. One agrees entirely per game;
  the other retains numerical differences. Operand breakpoints isolate SQRT/DIV;
  no runtime change or global state/timing acceptance.

- **GS/Metal state (C56):** GS3 retains upscaled color, depth/stencil,
  metadata, epochs, transfers and expanded GIF cursors. GS1/2 stay readable;
  v12/v13 machine state and cards retain their contracts. Finite replays of
  both GoWs retain every post-load frame, entire final state and PCM;
  the ARM64 package also passed with fresh AOT for both games and a manual
  update preserving data/builds. Interlacing, extended scenes and interactive
  acceptance remain open.

- **Installed verification:** `--verify-installed` checks declared payload
  after bootstrap without traversing builds/saves. Pristine extraction checks
  remain strict; linked metadata and parent directories are refused.
  Manual same-path update qualified with preserved cards/settings/AOT and
  both-GoW replays from the corrected package.

- **GS boot identity (C55):** new artifacts retain the original ELF filename,
  preserving `argv[0]`. Hashed origin and confined directory; earlier receipts
  remain readable and can be rebuilt.

- **Native-build SPU2 (C54):** experimental --spu2 pcsx2, cache/receipt/log
  identity and GS/Metal v13 snapshots. The web-recomp/v12 default and older
  receipts remain supported; memory cards are unchanged.

- **PCM finalization (C53):** submits the candidate DSP partial batch before
  EOF without new cycles or gain changes. Regression over every residue modulo
  32 samples, with original PCM, WAV and the existing transport.

- **DICR/DICR2 (C52):** corrected summary, DMA completion masks and IRQ
  recheck in the shared IOP. Regression with 792 writes and 5,148 completion/ack/
  enable sequences against the original core; clocks and state format preserved.

- **Candidate SPU2 component (C51):** original DSP/DMA bound to the real IOP
  in Rust/CMake check targets. State retains active ADPCM blocks, IRQs and
  pending PCM; 20 inputs, 115 checks and independent resumptions. Game
  adoption, listening and performance remain pending.

- **SPU2 diagnostic:** offline original-mixer samples and a strict routing/
  envelope comparator. Current differences retained; no product audio change
  or complete DSP-fidelity claim.

- **VIF continuation oracle:** 80 streams/160 register, ROW and VU-memory
  observations with expectations from both original EE modes. Aborted-reset
  diagnostic kept separate; product decoder and behaviour preserved.

- **GS/Metal telemetry (C50):** completed-command time from the original API,
  explicit capability and SDL handoff. No new per-frame GPU waits;
  counter independent of snapshots and whole-chip utilization.

- **Opt-in GS/Metal package:** `--gs-source-archive` includes hashed GS sources
  and three shaders. Rust consumes packaged resources; the prebuilt CLI
  orchestrates local builds with pinned dependencies, without a consumer Rust
  toolchain.

- **Partial VIF NUM (C49):** the counter accounts for received payload,
  retaining the decoder and state format. Eighty original-core cases:
  48→0 differences; prior VIF gates and partial-state controls preserved.

- **GS/Metal libraries:** pinned transitive closure, eight dylibs and notices
  retained in owned copies. Relative paths and ad hoc signing enable execution
  without Homebrew/GS caches; older receipts remain readable.

- **Native GS CLI (experimental):** `build-gs` imports AOT and publishes
  an atomic receipt with separate executable, ELF and Metal shaders. `run/verify
  --native-gs` check origin/resources; execution requires effective scale and
  explicit teardown. Failed rebuilds preserve the prior artifact; adoption,
  audio and FPS remain open.

- **CRT cadence (C48):** EE events follow `SetGsCrt` mode and retain their
  scheduled deadline, without accumulating basic-block overshoot. Six modes
  compared to the original core; 30 AOT runs and two snapshot cycles check
  cadence/restoration. EE/IOP clocks, AOT and state layouts stay unchanged;
  full phases, AV sync and game behaviour retain separate acceptance gates.

- **Target-based GS build (experimental):** Rust selects GS/Metal on macOS
  and verifies pinned GPU libraries. Snapshots distinguish Metal/wgpu;
  Linux/Windows builders and game/window acceptance remain pending.

- **C47 state consistency:** GoW I/II retain entire normal v7 snapshots,
  cycle counts and captures after resuming measured intervals. An input
  control detects differences; independent comparison and experimental GS remain separate.

- **EE numerical unit (C47):** DIV.S/SQRT.S reuse already integrated
  PS2Float integer bodies. New console gate: 359 cases/380 values,
  77→0 differing cases; flags, VU and state formats preserved.

- **VU CLIP oracle:** reproducible ISC programs, 28 published VU0 reads and
  VU1 AOT/interpreter projections. Registration/selector controls and 9,280
  bytes checked; shared EE/DMA transport preserves VIF. No runtime change
  or new game-compatibility claim.

- **GS/wgpu resources:** bounded sampler caching and RT/DS feedback through
  the existing GS pool. Fixtures check mipmaps, clearing with pending commands
  and dirty-content reuse; 2× cadence/audio retain separate acceptance.
- **GS state reference:** the fixture's direct Metal control retains the same
  native size history as C44. Upscaled histories still fail; runtime and
  shaders are unchanged.
- **GS history (C44):** experimental snapshots retain native dimensions,
  cache MRU order and age. Machine format 11/GS 2 reads 10/1; normal formats
  stay unchanged. An audited active tree keeps sources, includes and PCH
  consistent. GoW I 1× replay matches after load; complete coverage and the
  short GoW II difference remain open.
- **RTA clear (C43):** optimized-clear alpha uses TFX write quantization; one
  hash-verified derived GS source keeps the original tree intact. Fixtures
  check clear/TFX/VRAM and 1× history; GoW I restore and upscaled histories
  remain open.

- **GS/AOT build (C42):** Rust/CMake entry builds the experimental host
  using existing AOT and exported GS targets. Complete preimage staging,
  SDL/header/library identity and before/after checks; separate cache
  preserves normal runner, receipt and cards. GoW I/II retain sampled
  replays; adoption and AV acceptance remain open.
- **GS/AOT session (C41):** library over the reused frontend, with one owner,
  handoff, GIF/FIFO/registers and pinned Freeze/Defrost. Validates its envelope
  before restore and refuses the pending FIFO cache omitted by the original
  format. Own fixtures and replays retain integration behavior; product
  adoption and window/audio acceptance remain open.
- **AA1 coordinates in GS/wgpu (C40):** line expansion in the original
  GS/Metal frame, with Y conversion at output. Two hashed adaptations
  preserve other selectors and formulas; an own fixture verifies RGBA,
  unwritten depth and short-line visibility.
- **Depth copies in GS/wgpu (C39):** `Depth32FloatStencil8` regions reach
  `R32F` through a complete-source GPU read and a buffer offset. Preserves
  bits, destination guards and clears; own/Metal fixtures cover padding,
  boundaries and shifted origins.
- **Integer GS/wgpu loads (C38):** per-axis lower saturation and zero at/past
  the actual upper image extent. Four audited load sites; filtered sampling
  and framebuffer fetch retain their paths. Own/Metal oracles cover region,
  channel and color/depth/R32F sources.
- **Apple depth in GS/wgpu (C37):** reuses PCSX2 Metal's workaround, with
  bias before AA1 expansion and compensation before flooring. Adapter-based
  selection and hash-audited GLSL preparation. GoW I/II have own 2× replays;
  fluency/audio acceptance remains pending.
- **Experimental GS/wgpu host:** COPY presentation to a borrowed host target,
  one draw/present submission and GS progress on skips. Batched uploads use
  reusable pages; dynamic FIX stays out of pipeline identity and VS/PS modules
  are cached; compatible HW passes are reused. Pixel, depth, ordering and
  lifecycle fixtures; 2× cadence/audio remain
  under assessment against native GS/Metal.
- **Processes:** SIGINT and SIGTERM share supervised cancellation.
- **Experimental GS:** `native/gs_wgpu` reuses PCSX2 GS over wgpu graphics
  pipelines, with AA1/depth, PCRTC and interlace compared to Metal. Code,
  fixtures and provenance have a GPL-3.0-or-later component license.
  All four shaders have audited Rust preparation and opt-in CMake embedding.
  Rust/CMake component build from verified original sources, with pinned local
  prerequisites and supervised caching. AEM and GLSL fragment-depth output
  normalized for Naga without changing GS arithmetic. Alpha second pass has
  its own AREF, masks, Z and feedback; `no_color` preserves color, including
  without a color target. Native depth/`R32F` sources have format-appropriate
  bindings, samplers and pipeline caching; ordinary linear `R32F` reads fail
  explicitly. RGBA16Unorm ColorClip retains GS transitions and accumulated
  bounds; converters also use the fragment-depth built-in. Private GoW II
  AOT loads Rhodes Bathhouse with character/beam present. Own oracles,
  Metal comparison and separate strict controls; product integration,
  complete gameplay, audio/cadence acceptance and sustained FPS remain pending.
- **Rendered-source filtering:** field provenance selects the physical source
  grid for eligible upscaled bilinear samples. Feedback and native paths
  retain existing sampling; v7 states persist classification and read v6.
  C34 missed 60 FPS in the measured GoW II 2× segment, with audio failures;
  graphics architecture assessment now precedes further compute optimization.

- **Integration:** Rust CLI with pinned SDK; GoW I/II share PS2 Web Recomp →
  wgpu → Metal, with separate AOT builds, receipts and saves.
- **Graphics:** general AA1, two-circuit PCRTC composition, GS-precision
  sampling, surface recovery and synchronized presentation.
- **GPU raster:** 8×8 groups process the same 16×16 bins; VRAM, masks, depth
  and subpixel-phase regressions cover scales 1–8×. The GPU profile improved
  on M4; sustained FPS acceptance remains open.
- **GS formats:** CPU-precomputed texture/frame/Z descriptors; VRAM and
  decode regressions across 13 formats and subpixel phases at 1–8×.
- **GS cache:** physical-page marking and invalidation preserve subpixels
  across uploads, copies and texture queries with unaligned bases.
- **GS copies:** snapshots bounded to their reserved region preserve display
  history during large transfers; formats and 1–8× phases checked.
- **Copy ordering:** per-field election for overlapping destinations preserves
  the CPU contract's final writer. Proven distinct destinations retain the
  direct path; buffer/group limits and creation failures are explicit.
- **VRAM uploads:** aliased fields preserve stream order across all phases;
  pending-draw conflicts account for physical wrap. Cancelling the GS
  supervisor terminates and reaps its test process.
- **Audio/cadence:** wide mixer intermediates, SPSC PCM transport,
  prefill/drain, a GS consumer separate from UI, and AppKit availability
  controlling new presentation acquisitions on macOS.
- **Input/persistence:** full keyboard, gamepad priority, scripted input
  composition and complete memory-card commits with retry.
- **CDVD clock:** GMT+9 conversion carries the day, month and year before
  BCD calendar encoding, in both IOP and RPC interfaces.
- **FPU control:** CFC1 aliases and FCR31 fixed/writable bits; 77 cases
  against published/licensed ps2autotests hardware observations.
  Complete arithmetic-operation coverage remains open.
- **EE DIV.S:** correct I/D causes and SI/SD accumulation; EE nearest
  conversion preserves prior VU behavior. Gate with 76 cases and all
  36 division results published by ps2autotests.
- **EE SQRT.S/cache:** I/D/SI flags and nearest conversion through a runtime
  helper; 46 cases using all 21 published SQRT results. Separate cache for
  existing recompilers, generator revision and failure/rollback/retry regression.
- **DMA/VIF:** WL=0 write cycle handled as 256, MODE=3 ROW writeback and visible pending
  UNPACK registers; V4_5 ignores MODE. Original EE fixture with 570 published
  observations and state/shadow controls, retaining the existing decoder.
- **EE RSQRT.S:** numerical result through reused integer PS2Float under GPL;
  125 slots checked against published observations. Independent I/D causes
  and persistent SI/SD retain the 47 flag cases. Build/refresh bind archive
  and headers; GS import refuses inconsistent or legacy AOT until explicit
  refresh, with rollback/retry and warm-cache behavior checked.
- **Engineering:** pinned dependencies, audited staging, original fixtures,
  PT/EN technical docs and credits/notices for used components.
  A 52-case EE oracle compares 896 bytes against PCSX2 2.8.2 captures;
  the native gate rejects incomplete or differing results.
- **Preparation:** release launcher by default in bootstrap/script, preserving
  full integrity verification and CLI tests against both profiles.

- **Internal resolution:** experimental 1–8× selection in the existing renderer,
  adapter limits and effective-scale confirmation; default 1× retained.
  Upscaled target copies and sustained performance remain open.

- **macOS package:** ZIP candidate with ARM64 CLI, SHA/mode inventory and
  Rust notices; dependency bootstrap without rebuilding the CLI. SDL2 uses
  privately staged VERBATIM CMake commands for apostrophe paths; output
  namespaces checked before writes. Developer ID/notarization pending.

Per-game status and limitations: [compatibility](docs/en/compatibility.md).
