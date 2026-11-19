# Engineering decisions

[Português (Brasil)](../research.md) · **English**

The goal is to integrate/improve an existing recompilation base while
preserving original game logic. The design favors few components, explicit
contracts and verifiable general fixes.

| Decision | Rationale and consequence |
|---|---|
| PS2 Web Recomp for GoW I and II | Reuses recompilers, runtime, scripts and native host. Improvements share one foundation; generated code, receipts and saves remain per game. |
| Rust CLI with REA Launcher SDK | Reuses identity, filesystem, locks, paths and logs; the bridge supervises tools/processes through their existing interface. |
| Reuse runtimes and shaders | EE/VU translation remains in PS2 Web Recomp. The experimental GS reuses PCSX2 frontend, cache and shaders; our component maps its GPU interface without recreating GS decisions. |
| wgpu-native → Metal on Mac | Uses the base's native backend and avoids macOS OpenGL limitations. API portability does not validate another platform. |
| PCSX2 2.8.2 GS over wgpu — own adaptation C35 | Retains frontend, cache, selectors and shaders; the device maps resources, ColorClip/depth and host presentation. Batched uploads, dynamic FIX and VS/PS caches follow Metal backend contracts. The component is partial; 2× cadence/audio and product integration remain unaccepted. [Mechanism](CONTRIBUTIONS.md#c35--draft-for-pcsx2), [evidence](../evidence/gs-wgpu-host.json). |
| GS/AOT boundary — own integration C41 | One session over the existing frontend retains GIF/FIFO/registers and makes thread ownership and pinned state explicit. Refuses pending FIFO omitted by Freeze v9; guest snapshots and product integration need separate acceptance. [Contract](rendering.md#gs-session-and-aot-snapshots), [evidence](../evidence/gs-wgpu-aot-session.json). |
| GS target-size history — own integration C44 | Snapshots retain native dimensions, MRU order and age already calculated by the cache. Restored after Defrost, preserving GS policy. Sources and headers share a consistent audited active tree; the current revision contains three adaptations. [Contract and limits](rendering.md#target-size-history-in-snapshots). |
| RTA clear — general correction C43 | Optimized clear uses TFX UNORM8 quantization. A source copy with preimage/result hashes replaces one GS translation unit; original tree intact. [Mechanism and limits](rendering.md#rta-clear-alpha-in-the-experimental-gs). |
| GS/Metal telemetry — integration C50 | Reuses command-buffer timing and the host handoff. Asynchronous metric, no new per-frame waits or serialized state. [Contract](performance.md#gsmetal-command-time), [draft](CONTRIBUTIONS.md#c50--gsmetal-telemetry). |
| GS/AOT build — own integration C42 | Imports existing AOT and exported GS targets; reuses PS2 Web runtime/host through audited staging and a separate cache. Headers, SDL and libraries participate in identity and before/after checks. [Contract](development.md#experimental-gs-runner-build), [draft](CONTRIBUTIONS.md#c42--reproducible-gsaot-host-build). |
| AA1 coordinates — own adaptation C40 | Keeps line expansion in the original GS/Metal frame and converts Y at output. Own RGBA, visibility and Z-seed fixture; two hashed substitutions, no game-specific rule. [Mechanism](rendering.md#line-coordinates-in-gswgpu), [evidence](../evidence/gs-wgpu-aa1-coordinates.json). |
| Regional Z copies — own adaptation C39 | Reads the complete depth subresource and selects its region in the GPU buffer, preserving f32 and destination guards. [Mechanism](rendering.md#depth-copies-in-gswgpu), [evidence](../evidence/gs-wgpu-depth-regions.json). |
| Texel addresses — C38 adaptation | Makes lower saturation and upper-extent zero explicit for integer loads, matching observed Metal. API robustness policy no longer determines that result. [Mechanism](rendering.md#integer-loads-in-gswgpu), [evidence](../evidence/gs-wgpu-integer-loads.json). |
| Apple depth — C37 adaptation of PCSX2 Metal | Ports the VS/PS bias pair and adapter-based shader-depth selection. Preserves pre-AA1 operation order and audited preparation; neither a new driver discovery nor a game-specific fix. [Mechanism](rendering.md#apple-depth-in-experimental-gswgpu), [evidence](../evidence/gs-wgpu-apple-depth.json). |
| Metal ColorClip clear — own finding C36 | Integer literals in `GSVector4::cxpr` produce integer bits, not floating-point divisors. The fixture isolates clear saturation; our device uses floating-point divisors. Game impact is not isolated; [draft needs verification](CONTRIBUTIONS.md#c36--draft-for-pcsx2). |
| Hashed staging adaptations | Pinned, clean upstream; exact preimage/result checks. Dependency bumps require explicit reaudit. |
| General mechanism fixes | AA1, PCRTC, sampling, audio and VSync do not identify games, screens, icons or coordinates. |
| DICR/DICR2 — general fix C52 | Retains the existing IOP runtime; IRQ summary, completion masks and word-write recheck follow original-handler observations for controls/masks/W1C. Clocks/state preserved. [Method](differential-testing.md#iop-dicrdicr2), [draft](CONTRIBUTIONS.md#c52--dicrdicr2-status-and-recheck). |
| SPU2 selection — own integration C54 | Rust/CMake orchestration, actual mixer identity and per-mixer state; previous backend remains default. [Contract](audio-timing.md#spu2-selection-and-snapshots), [draft](CONTRIBUTIONS.md#c54--spu2-build-and-state-identity). |
| Boot identity — general C55 fix | Rust publication retains the ELF filename in its own directory and binds it to the origin. It reuses runtime argv construction; older names retain their contract. [Mechanism](development.md#experimental-gs-runner-build) · [Evidence](../evidence/native-gs-boot-identity.json). |
| GS/Metal primitives — own C57 integration | A data API retains frontend vertices/cursors; GS4 binds PRIM and excludes the footer from payload reads. Original assembly/raster and GS1/2/3 reads preserved; flush invariance has a separate failing gate. [Contract](rendering.md#unfinished-primitives-in-snapshots). |
| Physical GS/Metal state — own C56 integration | GS3 supplements Freeze with physical targets/planes, epochs, transfers and GIF; uses original creation methods and validates before Defrost. GS/wgpu retains GS2. [Contract](rendering.md#physical-gsmetal-target-state), [draft](CONTRIBUTIONS.md#c56--physical-gsmetal-target-state). |
| PCM finalization — general fix C53 | Finalizes the producer before host EOF; submits only the already-computed batch, without new cycles or gain changes. [Contract](audio-timing.md#pcm-producer-finalization), [draft](CONTRIBUTIONS.md#c53--pcm-producer-finalization). |
| Layered SPU2 — own integration C51 | Reuses original DSP/DMA/state with live IOP RAM and scheduling. Snapshots retain active decoded blocks and pending PCM, without recreating DSP. The own gate is separate from the current mixer; adoption requires games, AV sync and packaging. [Contract](audio-timing.md#original-dsp-component-on-arm64), [draft](CONTRIBUTIONS.md#c51--spu2-component-and-adpcm-history). |
| AppKit availability | Atomic window state controls new Metal acquisitions; GS/PCM continue during transitions and the SDL delegate retains its recovery. |
| Incremental AOT | Discovery/compile-vu expand coverage without rebuilding the entire pipeline; misses and stop reasons remain visible. |
| Saves outside builds | Persistence survives staging; complete-file replacement and retry avoid partial commits. |
| Full CDVD calendar | C21 shifts the timestamp to GMT+9 before extracting day/month/year and encoding BCD. Both interfaces follow the same rule; display timezone and OSD remain separate. |
| Hardware-observed FPU control | C22 fixes read aliases and FCR31 fixed/writable bits in the existing runtime. Expectations derive from pinned ps2autotests data (ISC); the PCSX2 recompiler agrees, interpreter differs. Arithmetic exceptions remain open. [Method](differential-testing.md#fpu-control-registers). |
| EE division — C23 flags | Replaces I/D causes and accumulates SI/SD, with seeded state and aliases checked. Current numerical results use C47; VU retains its helper. [Method](differential-testing.md#ee-division). |
| EE square root and AOT revision — Our own (C24) | Route SQRT.S through the state-aware helper and C47 numerical unit. Prepare the existing recompiler in a separate cache; generator changes regenerate EE from original ELF/entries, preserve VU and force linking after rollback. [Method](differential-testing.md#ee-square-root-and-aot-cache). |
| Accuracy before upscaling | 1× is the reference. 2×/3×/4K require fidelity, frame-time and audio measurements. |
| RSQRT state separate from numeric approximation (C25) | Raw Ft sign and a zero divisor independently update I/D; SI/SD accumulate. Evidence supports a flag fix without promoting a numeric composition merely because it matches a finite set. [Method](differential-testing.md#ee-rsqrt-flags). |
| VIF transfers — own correction C46 | Retains the existing decoder; WL=0, MODE3/ROW, V4_5 and pending registers follow published observations and separate contracts. Private staging and canonical oracle identity. [Method and limits](differential-testing.md#dmavif-transfers), [draft](CONTRIBUTIONS.md#c46--vif-transfers-and-pending-state). |
| Partial VIF NUM — own fix C49 | Counter accounts for received payload; decoder, AOT and state retained. Original-core register oracle; VU-memory/timing separate. [Method](differential-testing.md#num-during-partial-unpack), [draft](CONTRIBUTIONS.md#c49--partial-unpack-num). |
| EE numerical unit — C45/C47 integration | Reuses original integer PS2Float bodies under GPL for DIV/SQRT/RSQRT; flags and VU remain separate. Source checks, compilation revision and AOT/header binding prevent mixed runtimes. [Gate and limits](differential-testing.md#ee-divide-unit-results), [cache](differential-testing.md#ee-rsqrt-numerical-result). |
| VU CLIP oracle | Reuses ISC ps2autotests programs/assembler with our EE/DMA transport. Separates 28 published VU0 reads from VU1 projections; controls prove AOT/interpreter paths without changing the runtime. [Method](differential-testing.md#vu-clip-and-flag-reads). |
| Continuation-aware VIF oracle | Keeps a command through complete payload and observes registers/ROW/memory. Aborted-reset diagnostics retain original-core differences separately; no product fix is inferred from this history. [Method](differential-testing.md#unpack-continuation-over-dma). |
| Layered validation | Fixtures isolate mechanisms, games validate integration, independent comparisons assess behavior/timing. These levels are distinct. |
| Local-copy capacity — own adaptation (C31) | Compact snapshots when they fit; physical VRAM snapshots for larger rectangles. Preserves frozen sources and display history without growing scratch. [Mechanism](rendering.md#local-copy-capacity), [draft](CONTRIBUTIONS.md#c31--draft-for-ps2-web-recomp). |
| Copy ordering — own adaptation (C32) | A sufficient proof keeps distinct destinations on the direct path; colliding fields elect the final writer before applying the frozen source. Resources and groups are checked before execution. [Mechanism](rendering.md#local-copy-ordering), [draft](CONTRIBUTIONS.md#c32--draft-for-ps2-web-recomp). |
| Ordered uploads — own adaptation (C33) | Batching requires distinct physical destinations; aliases elect the final writer, and pending-draw barriers use circular VRAM intersection. [Mechanism](rendering.md#uploads-and-physical-ordering), [draft](CONTRIBUTIONS.md#c33--draft-for-ps2-web-recomp). |
| Field provenance — own adaptation (C34) | R/U masks follow actually written bits and copies. Eligible rendered-source bilinear filtering uses the physical source grid; native paths and feedback visibility are preserved. Version 7 states retain classification. [Mechanism](rendering.md#pixel-provenance-and-upscaled-filtering), [draft](CONTRIBUTIONS.md#c34--draft-for-ps2-web-recomp). |

**KISS:** one responsibility per module/page. **Pragmatic:** measure the
problem and make the smallest general fix. **Quality:** preserve semantics,
provenance and verification limits; extend coverage when execution needs it.
Accuracy, latency, integrity and coverage provide concrete quality criteria.

Design: [architecture](architecture.md), [rendering](rendering.md),
[audio/cadence](audio-timing.md), [cards](memory-cards.md).
Status: [compatibility](compatibility.md), [plan](master-plan.md).
Authorship/versions: [credits](credits.md), [pins](../../third_party/pins.toml).
