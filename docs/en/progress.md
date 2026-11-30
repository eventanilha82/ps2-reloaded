# Engineering status

[Português (Brasil)](../progress.md) · **English**

Updated November 30, 2026. Technical pages record decisions and mechanisms.
Results and their limits are in `../evidence/`.

Product direction: one generic ISO→AOT→execution→save/load→cache flow.
GoW I/II are the regression baseline for M5–M7.
The [M8 test set](compatibility.md#generalization-test-set) diversifies
engines and mechanisms with a third retail ISO.

| Area | Status |
|---|---|
| Native suite | Headers match the runner, the RSQRT control follows the current recipe, and CRT resume uses format 24. `check.sh --native` passed 189 base tests, 18 differential suites and 30 CRT runs. Independent review passed. [Scope](../evidence/native-suite-requalification.json) |
| M7 candidate | ARM64 ZIP `1c055c0` extracted outside the checkout. Public bootstrap, owned ISO→EE/VU AOT→GS/Metal at 1×/2× and whole-state resumes pass. The included test checks frame limits, scales, discovery and timeout. CLI, original compilers and inventory preserved. Ad hoc signature. [Mac](../evidence/macos-stock-bootstrap-consumer.json) · [Linux/Windows CI blocker](../evidence/macos-m7-candidate.json) |
| CLI options in the Linux package | The consumer proof requires the test included in the extracted package. The call was checked against the prepared ARM64 ZIP. Linux x86_64 execution remains pending. [Scope](../evidence/linux-package-cli-options-gate.json) |
| CLI options in the Windows package | Its consumer driver requires project precedence, measured frame limits, refusals before launch, and a deadline with D3D12 startup and a drained Job. The updated gate awaits a Windows x86_64 run. [Scope](cli-validation.md#reproduction) |
| GoW I — The Hydra Attacks | Reloaded and PCSX2 reach the altar and write slot 4 in continuous replays from slot 3. The reference replay was rebuilt so inputs are applied on their intended frames. Both runtimes load both writes from the game menu. [Native](../evidence/gow1-the-hydra-attacks.json) · [Reference](../evidence/gow1-pcsx2-continuous-hydra.json) |
| GoW I — Hydra altar timing | Independent menu boots reach the same chests after cancelling the save prompt. Both report +480 vblanks and +480 last-job entries. EE intervals differ by two cycles. Absolute phase and RAM differ. [Scope](../evidence/gow1-hydra-altar-timing.json) |
| GoW I — VU AOT through Poseidon | With 514 recordings, the candidate removes 390,743 interpreted calls up to the save menu and 14,501 in the separate slot-4 menu load. Both 2× pairs retain whole state, PCM, cycles, sampled images and card. [Scope](../evidence/gow1-vu-poseidon.json) |
| GoW I — Archer deck | From slot 3, the native build solves the crate puzzle, climbs and crosses the corridor to the walkway, matching the resumed run's whole state. A continuous replay in the original PCSX2 core climbs the archer deck, crosses the cabin and reaches the same walkway. [Reference](../evidence/gow1-pcsx2-archer-walkway.json) The VU candidate removes 50,894 and 75,072 interpreted calls across two 2× replays with identical state, PCM, cycles and captures. [Scope](../evidence/gow1-archer-deck.json) |
| EE arithmetic flags | O/U/SO/SU use status already computed by the model. Seven published values and 19 own controls checked; both GoWs at 2× retain cycles/PCM/images with state changes confined to expected flags. Whole-state restores and cached release CLI checked. Independent physics/timing, campaigns and AV/FPS remain open. [Scope](../evidence/ee-arithmetic-flags.json) |
| First Mac build | Clean-source ZIP `28e176fc`: fresh-extraction bootstrap and GoW II→GoW I ISO builds with checkout/Homebrew/network denied during build. Cached 1×/2× boots per title and GoW II 2× reopen; 2,879 entries preserved across boots. No consumer `card.ps2` materialized; original external cards preserved. Prepared host/dummy audio; another Mac, AV/FPS and Apple trust open. [Scope](../evidence/macos-fresh-install.json) |
| GoW II VU AOT | Candidate with 631 recordings and 708 functions. At 2× in the Colossus arena, two routes reduce interpreted calls from 753 and 853 to zero. Whole state, PCM, cycles, image and card match within each pair. Window, physical audio and performance retain separate validation. [Scope](../evidence/vu-aot-gow2.json) |
| GoW II — Eastern Ramparts | Reloaded and PCSX2 cross the bridge from slot 3 and return to the stairs after defeat. The reference drains the orbs in the first Blade charge and validates a separate route that replenishes health and magic before the crossing. [Save](../evidence/gow2-eastern-ramparts-save.json) · [Restart](../evidence/gow2-pcsx2-arena-restart.json) · [First charge](../evidence/gow2-pcsx2-blade-transfer.json) · [Refill](../evidence/gow2-pcsx2-refilled-arena.json) |
| GoW II — first charge with magic left | With restores along the refill route, PCSX2 drains the orbs and retains magic. In the recomposed boot replay, the hand stays in the arena. Frame and cycle totals match at the stop, with 24 differing common captures and 11 differing final snapshot members after the boundary. [Comparison](../evidence/gow2-pcsx2-refilled-first-charge.json) |
| GoW II — first charge in continuous execution | The adjusted movie uses slot 3 from boot and drains the orbs with magic left in PCSX2. It stops at 15,040 frames. The final state resumes the fight after the transfer. [Continuous route](../evidence/gow2-pcsx2-cold-first-charge.json) |
| GoW II — second charge | Restores and continuous execution from slot 3 deplete magic in PCSX2. The boot stops at 17,610 frames, and its final state resumes the fight. [Checkpoint restores](../evidence/gow2-pcsx2-second-blade-charge.json) · [Continuous run](../evidence/gow2-pcsx2-cold-second-charge.json) |
| GoW II — Return from Hades | A continuous AOT + GS/Metal run from Eastern Ramparts defeats the Colossus, escapes the statue and returns from Hades. The altar writes slot 4, and all four slots load through the menu in fresh native processes. The original PCSX2 2.8.2 core also loads slot 4 and reaches the altar. [Return from Hades](../evidence/gow2-return-from-hades.json) |
| GS copy coverage | Metal 1×/2×/4× preserves the fixture gradient and native gap. Hades at 2×/4× loses the lines and retains cycles and PCM. The matched GoW I runtime retains image and state at 2×. [Scope](../evidence/gs-sprite-copy-coverage.json) |
| EE/ACC arithmetic | 380 published numerical rows in 430 contexts/13,888 bytes, retained by the current gate. CPU/context history, current/legacy records and an own whole machine checked; formats 24–33 preserved. Complete flags, VU, games/timing and FPS retain separate acceptance. [Numerical contract](../evidence/ee-accumulator.json) |
| Metal surface | Suspension uses original skipped presentation and retains the layer until owner stop. Busy AppKit-queue control with a parentless NSView confirms GS/VRAM progress, resize and the first restored frame at 1×/2×/4×. In the C111 regression, GoW 2× continuations retained whole state, PCM, cycles, images and cards. Real audio/minimize/fullscreen remain open. [Mechanism](../evidence/metal-surface-lifecycle.json) · [Games](../evidence/metal-surface-games.json) |
| ISO input | Both builds receive the validated ELF, fixing case/slash divergence in `BOOT2`. The same own ISO went from extraction failure to ordinary execution; own GS/Metal 1×/2× retains pixels, EE/VU and cache. Games/AV/FPS and other hosts retain separate acceptance. [Scope](../evidence/generic-boot-binding.json) |
| Generic builds | Automatic profiles for unregistered titles; known GoW IDs/settings preserved. Own ISO passed EE/VU discovery, AOT and GS/Metal at 2×/1×, with literal FIFO/VU, verification and retained cached AOT. Third retail game and AV/FPS remain open; own-input Linux/Windows flows are qualified separately. [Scope](../evidence/generic-iso-profile.json) |
| Windows | Public ISO→EE/VU AOT→GSDevice12 flow passed native Windows x86_64/WARP CI with both mixers: registration/run/verify, 11 runs per mixer, local resources, three integrity controls, interrupted rebuild and SHA/mtime cache. Boot/FIFO/VU, whole states, Win32/dummy audio and nine SIO2/card cases per mixer checked. Games, physical AV/GPU, FPS, incremental lifecycle and consumer delivery remain open. [Scope](../evidence/windows-aot-host.json) · [Contract](development.md#windows-aot-host-proof) |
| Tool diagnostics | Public doctor checked on all three targets: 11 inspector cases, 11 actual Mac commands, Windows corruption/alias controls and Linux pre/post-AOT cache; SHA/mtime and absent state preserved. [Scope](../evidence/native-tool-diagnostics.json). [Contract](development.md#tool-diagnostics) |
| CLI contracts | Mac: real project/precedence, frames/scale 1×/3×/8× and deadlines. Direct native continuation with both mixers: VU 1→0, equal full EE/IOP/SPU2 dumps and cycles, corruption refused, cancellation/retry and preserved prior inputs. Games/AV/FPS, the complete matrix and Linux/Windows repetition remain open. [Matrix](cli-validation.md) · [Incremental](../evidence/native-incremental.json) · [Run](../evidence/cli-options.json) |
| Distribution candidates | Normal checks use the same source validator as packaging. Release CLI generated/extracted on all three hosts. Linux consumes an owned ISO with fresh dependencies, Vulkan/virtual X11 and whole states. Mac consumes GoW I/II from GS/Metal packages outside checkout: fresh AOT, incremental VU/refresh, two compared input sequences and cached 1×/2× boots with retained card; GoW I includes retained ZIP/receipt and verified received copy. Prepared hosts; Mac ad hoc signing. Windows consumption, clean install, AV/FPS and distribution trust remain open. [Common](../evidence/framework-packages.json) · [Mac](../evidence/macos-native-consumer.json) · [GoW II package](../evidence/macos-gow2-consumer.json) |
| Vulkan feedback C83 | Destination reads retain attachment/subpass setup with framebuffer fetch: 24 literal Metal and 48 Linux ARM64 cases pass; baseline failed nine DATE cases. GoW I menu restored with fetch active, retaining residual differences from Metal; fidelity/Linux AV/FPS remain separate. [Scope](../evidence/gs-vulkan-feedback.json) |
| GIF alignment C81 | Bridge supplies original GS SIMD alignment for VIF payloads: 96 cases on Metal and Linux x86 under QEMU; six previous states per backend and GoW 2× replays preserved. Commercial Linux qualification and AV/FPS remain separate. [Scope](../evidence/gs-transfer-alignment.json) |
| Native ISO build | Own-ISO flow passed on Mac and Linux x86_64/Lavapipe CI: EE/VU discovery, AOT, registration, execution and whole-state continuation; VU effect37/control0. Linux adds 172 GS checks and normal/warm virtual X11 windows. Legacy-import GoWs retain short 2× replays; Linux games and physical AV/FPS remain open. [Scope](../evidence/native-iso-build.json) |
| GoWs — direct ISO | Mac/GS-Metal/PCSX2 SPU2: both titles complete discovery through combat, AOT, incremental VU, refresh and cached launch. GoW I adds two input sequences with preserved whole state/PCM/cycles/images and zero interpreted VU calls in both. Finite 2× comparisons; independent physics/timing, campaigns and AV/FPS remain open. [GoW I](../evidence/gow1-native-iso-lifecycle.json) · [GoW II](../evidence/gow2-native-iso-lifecycle.json) |
| C78 native state capacity | Metal/Vulkan share a 576 MiB cap while retaining codec/sub-bounds. Low-compressibility 1×/4× states, mutation/restore, whole resave and fresh-process continuation checked on Mac and Linux ARM64/software Vulkan; three bridge limits and GoW 2× regression pass. Large whole-machine state, Linux games and AV/FPS retain separate acceptance. [Scope](../evidence/native-state-capacity.json) |
| C77 snapshot requests | Shutdown services saves at the safe point, closes enqueue and reports errors/cancellations. Original host: 18 own Mac cases; both GoWs at 2× retain entire state, PCM, cycles and images after exact-halt save/continuation. Campaigns, window/audio and performance remain open. [Contract and limits](../evidence/state-request-lifecycle.json) |
| GoW I VU coverage C76 | GS/Metal candidate with 408 recordings and 507 AOT entries, retaining the prior 500. Short 2× resumptions: 156/676/806→0/0/0 interpreted VU1 calls; 601 frames: 15,626→0. Entire state, WAV/PCM, cycles and sampled images identical. Progression, FPS and adoption remain open. [Scope](../evidence/vu-aot-gow1.json) |
| M4 | GoW I initial functional integration complete: ARM64, menu/cinematic and ship gameplay |
| EE MIN/MAX C67 | Logical ordering without input flush: 72 published lines, 432 AOT contexts and whole mailbox. Baseline: 18→0 result mismatches; flags/VU retain the previous contract. Fresh GoW AOT/GS in isolated profiles; 2× restores retain saved state, cycles, four sampled images and PCM digests. [Scope](../evidence/fpu-minmax.json) |
| EE thread state C68 | Explicit 756-byte fields and legacy reading; 10,784 own controls. In both GoWs at 2×, resumed new/old states match the entire continuous final state, cycles, sampled images and PCM. Whole-state portability and global acceptance remain open. [Scope](../evidence/kernel-thread-fields.json) |
| GS5 idle history C71 | Two previous-VSync fields preserve cache age after load. Separate draw/IMAGE controls on Metal and Vulkan; both GoW 2× runs retain whole final GS5 state, cycles, two sampled images and WAV/PCM across comparable executions. Listening, window, FPS and campaigns remain open. [Scope](../evidence/gs-idle-frame-history.json) |
| macOS staging C69 | One execution binary per game, renewed/signed on launch; identity-based library reuse and per-log provenance. Two actual launches each of EE/GoW I/II retain payload size, with no growth on the second session. Global installation/recovery remain open. [Scope](../evidence/launch-staging.json) |
| M5 | In progress: per-game validation, persistence, scenes, input and timing |
| M7 | Manual macOS repair checked after SIGKILL and write failure; intact package reapplied at the same path, cache/AOT/cards retained and GoW II cached 1×/2× boots without rebuilding. Prepared Mac, ad hoc; clean installation, Apple trust and other hosts remain open. [Scope](../evidence/macos-update-recovery.json) |
| GS/Vulkan C70 | Original component on Linux ARM64/Lavapipe: 64 drawing, FIFO, state and D32/S8 plane checks. GS/Metal retains 17,305 cases without failures; 502 inputs preserved. Rust builder and the same 64 checks passed in Linux x86_64/Lavapipe CI; Linux games and performance remain open. [Scope](../evidence/gs-vulkan-component.json) |
| CT/Z readback | Eight layouts at 1×–4×: conversion/phase, 24-bit mask and whole VRAM checked in 768 rectangles; strict suite passes. Tests/docs only; growth/dirty/aliases and scenes remain open. [Scope](../evidence/gs-native-readback.json) |
| CT24/H8 fields | RGB24/Alpha8 writes into CT32 targets checked at 1×–4×: complement, growth, consumer and FIFO. Permanent 80-scenario regression and strict suite pass; game executables preserved. Broader fidelity and interactive acceptance remain open. [Scope](../evidence/gs-layout-fields.json) |
| CT16/CT16S growth | 16 synthetic nearest scenarios at 1×–4× cover partial/full IMAGE, growth across pages, a copy into CT32 and both FIFOs. A one-bit payload change is detected by five comparisons per scenario. [Scope](../evidence/gs-ct16-growth.json) |
| C66 GS/Metal coherence | Opt-in CPU/GPU fields, growth and conservative coverage. Strict Flush passes; both-game 2× restores retain all 61 images, entire final state, cycles and PCM, with controls. General fidelity and window/FPS acceptance remain open. [Scope](../evidence/gs-target-coherence.json) |
| M6 | GS/Metal prioritized on macOS; target selection and experimental Rust/CMake build. Opt-in CLI qualified; adoption, transitions and both-game acceptance pending; GS/wgpu experimental |
| Window transitions at 2× | Measurements are prepared for both GoWs. Instrumentation controls retain state, PCM and cycles. Windowed sessions and listening remain pending. [Controls](../evidence/metal-attended-preparation.json) |
| GPU pixel investigation — before C56 | Private color-target counterfactual restores both GoWs' first 2× frame and 96 own histories at 1×/2×/4×; subpixel control breaks equality again. Private proof before the C56 integration below; wider coverage retains separate acceptance. [Scope](../evidence/gs-target-pixels.json) |
| C55 boot identity | Original ELF filename/argv[0] bound to origin; legacy contract and path controls. Own MIPS and corrected both-game artifacts checked in the ZIP. [Contract](../evidence/native-gs-boot-identity.json) · [Package](../evidence/macos-native-gs-update.json) |
| C47 GS/Metal build | Rust/CMake imports coherent AOT for both games; 8,490 own cases/871,375,320 checks pass at 1×/2×/4×. Real menu loads and ten 1024×896 captures per game, explicit teardown and preserved cards; focused FPS/audio and adoption remain open. [Scope](../evidence/gs-metal-build.json) |
| C56 physical GS/Metal state | GS3 retains color/Z/stencil, cache and GIF; 8,893 own cases pass. GoW I/II at 2×: all 61 post-load images, entire final state, cycles and PCM equal continuous execution. Capacity above 16 MiB checked; interlacing, campaigns, listening/FPS and independent timing remain open. [Scope](../evidence/gs-metal-target-state.json) |
| Point readback C58 | Explicit physical phase in the original pass; 576 RGBA32/Z32 comparisons at 1×–8× with exterior preserved. GS/Metal gate and both-game 2× replays checked; other formats/interactions and interactive acceptance remain open; C66 checks strict Flush. [Scope](../evidence/gs-readback-center.json) |
| ColorClip clear C65 | Float divisors preserve RGB/alpha in native Metal deferred clears. Native regression at 1×–4× and both-game builds/replays checked; general acceptance remains open; C66 checks strict Flush. [Scope](../evidence/gs-metal-colorclip-clear.json) |
| Partial uploads C64 | Invalidation follows delivered pixels; original swizzler and fallbacks preserved. A 13-format ledger and physical CT32 RGBA at 1×–4×: reversion has 2,534 differences/assertions, correction has none. GoW 2× builds/replays checked; general coherence and interactive acceptance remain open. [Scope](../evidence/gs-upload-spans.json) |
| Dirty regions C63 | Exact unions inside/outside `m_valid`, preserving gaps. 84 own scenarios; reversion has 581 failures and correction has none. Rust builds and GoW 2× replays retain images/PCM/cycles/GS4; broader interactions and interactive acceptance remain open. [Scope](../evidence/gs-dirty-union.json) |
| Metal indices C62 | GPU tracks the first indexed-draw dependency. Controlled reversion fails in six processes; correction passes all six and three production controls. Both games retain images, PCM and GS4 in Rust-built 2× replays; C66 checks the strict gate; general acceptance remains open. [Scope](../evidence/gs-metal-initialization.json) |
| Upload history C61 | Opt-in GS separates destinations by DBP/DBW/DPSM while preserving compatible unions and order. IMAGE/HWREG regression: 34→0 failures in 94 checks; actual builder and both-game 2× replays checked. C66 checks strict Flush; interactive acceptance remains open. [Scope](../evidence/gs-upload-history.json) |
| C57 unfinished primitives | GS4 retains vertices, cursors and the XY ring. Transport checked in 918 cases and 61 post-load images per GoW; C66 adds cache coherence and passes the strict Flush suite. General fidelity and M6 acceptance remain open. [Transport](../evidence/gs-primitive-state.json) · [Coherence](../evidence/gs-target-coherence.json) |
| C54 SPU2 selection | Opt-in Rust/CMake build, cache/receipt/log identity, v12/v13 and historical receipt. GS2 replays recorded a first-frame difference; C56 resolves it in both measured intervals, retaining the entire final state and PCM. Local package checked; listening, AV sync and default adoption open. [Build](../evidence/spu2-build-selection.json) · [State and limits](../evidence/spu2-game-state-roundtrip.json) |
| C53 PCM finalization | 64 own sample counts equal original PCM: every residue modulo 32, WAV, idempotence and actual transport drain. Clocks/DSP preserved; listening, AV sync and adoption remain pending. [Scope](../evidence/spu2-producer-eof.json) |
| C52 IOP DICR/DICR2 | Summary, completion masks and recheck: 792 writes and 5,148 completion/ack/enable sequences equal the original core. Deadlines/RAM checked in 24 DMA cases. Boots preserve 19 captures/PCM; real menu save loads revalidated. HLE dispatch and partial MMIO open. [Scope](../evidence/iop-dma-irq.json) |
| C51 ARM64 SPU2 reuse | Experimental Rust/CMake component over live IOP RAM/DMA/scheduler: 20 inputs/120 reference-equal files, 115 checks and two fresh-process resumptions. State retains active ADPCM blocks and pending PCM; partial ASan found no issues. IOP mirroring and game acceptance open; current mixer preserved. [Scope](../evidence/spu2-runtime-bridge.json) |
| SPU2 core 1 | The ARM64 bridge matches 24 outputs and four MMIO transcripts for local voice, external input and reverb. A fresh-process resumption preserves the whole IOP and 1,056 captured PCM frames, including 31 pending frames. Game listening and AV sync remain pending. [Routing](../evidence/spu2-core1-routing.json) · [Resumption](../evidence/spu2-core1-restore.json) |
| Private SPU2/game linkage | Both AOT/GS/Metal builds complete 600-frame boots to menus with nonzero PCM. Only 2/10 GoW I and 3/9 GoW II images match the earlier mixer; GoW I same-binary repeat is identical. Independent timing, gameplay, state, listening and adoption open. [Scope](../evidence/spu2-game-linkage.json) |
| SPU2 fidelity | Eight own inputs against the original mixer; MMIX/VMIX, inter-core output and ENVX differences retained. Comparator returns 1; product unchanged. Reverb enabled in both inspected game states; DSP/listening/AV sync open. [Method](audio-timing.md#spu2-fidelity) · [Failures](../evidence/spu2-routing.json) |
| GS/Metal timing C50 | Original command-time API; 63 own checks at 1×/2×/4×. Both-game 2× replays preserve 20 captures, commands, cycles and complete final snapshots. No FPS/audio/window acceptance. [Scope](../evidence/gs-metal-timing.json) |
| GS/Metal libraries | Eight dylibs/notices by hash, relative load paths and ad hoc signing; own program at 1×/2×/4×, 13 negative controls and an outside-project copy. GoW I/II complete 600-frame 2× boots with Homebrew/GS caches denied. No window/FPS/real-audio or final-package acceptance. [Scope](../evidence/macos-gs-libraries.json) |
| Packaged GS inputs | Hashed archive/shaders, outside-checkout builds/replays and no runtime Homebrew/GS-cache access. Own 1×/2×/4× program and original DSP checked in the updated ZIP; prepared dependencies. Window transitions/FPS/physical audio and clean-machine installation open. [Scope](../evidence/macos-native-gs-update.json) |
| Native GS CLI | `build-gs` and `verify/run --native-gs`: atomic publication, owned resources and ten refusal controls. Own program at 1×/2×/4×; finite GoW I/II builds/boots at 2× without windows and with dummy audio. FPS/audio acceptance stays open. [Scope](../evidence/gs-native-cli.json) |
| EE capture and GoW I functions | Hook/breakpoint qualified with an own program. One real function matches all 171 words/32 MiB on identical input; another differs in 13 words/eight bytes, with isolated SSE/PS2Float SQRT differences. No global state/timing acceptance. [Method](../evidence/ee-pc-alignment.json) · [Functions](../evidence/gow1-leaf-state.json) |
| GoW II AOT functions | Identical original input and normal archive: one function agrees on 171 words/32 MiB; another differs in nine words/six bytes. SQRT and DIV differences isolated to 1 ULP; controls change 12 output bytes per function. Hardware, global state and timing remain open. [Scope](../evidence/gow2-leaf-state.json) |
| C48 CRT cadence | Six modes compared with the original core; 30 AOT runs and two state cycles. Zero accumulated error in measured intervals; initial phase, complete timers and game timing/AV sync pending. [Scope](../evidence/video-timing.json) |
| DMA condition C60 | BC0 constant replaced by selected completion flags. Six published observations plus eight delay/annul contracts: 6→0 differing words, 352 bytes equal. 196,914 MMIO/state checks pass. Both GoWs preserve 20 sampled images/WAV in 2×; raw states differ only in Thread padding. Independent timing remains open. [Scope](../evidence/dma-condition.json) |
| VIF interrupts C59 | Six console observations, complete MASK/STAT: eight differing baseline words and zero after correction. State, MRK/MII/STC/INTC and roles have 360 ASan/UBSan checks. GoWs at 2×/3,001 frames preserve 20 captures and WAV; states differ in MRK/padding. FIFO/chains/timing retain separate acceptance. [Scope](../evidence/vif-interrupts.json) |
| VIF fill selector | Current-runtime V4-32 minimum: 16 streams/32 observations per program, ROW and following-command controls. Reference selector X0 depends on the next word; physical latch/correction remain open. Decoder/strict gate preserved. [Scope](../evidence/vif-fill-selection.json) |
| VIF formats — diagnostic | 3,984 streams/7,968 observations; AOT retains 2,652 differing observations/31,367 words. C++/JIT cross-check identifies indeterminate W and shared-buffer limits; 30,951 words still differ where both agree. Runtime and expectations unchanged. [Matrix](../evidence/vif-formats.json) · [Cross-check](../evidence/vif-reference-engines.json) |
| VIF continuation | 80 streams/160 observations; 46,144 equal bytes across AOT and both original EE modes. Memory/ROW without intermediate reset; aborted UNPACK history isolated in the oracle, no runtime change. Physical console/timing open. [Scope](../evidence/vif-stream.json) |
| Partial VIF NUM C49 | 80 own cases against both original-core EE modes: 48→0 differences; 23,104 equal bytes. Prior gates: 570 cases and 156 state/role controls pass. Two 600-frame GS/Metal 2× boots; gameplay/timing and partial VU visibility open. [Scope](../evidence/vif-partial-num.json) |
| Saves | GS/Metal: Shipwrecked Vessel and The Hydra Attacks in GoW I. Bathhouse, Palace, Eastern Ramparts and Return from Hades in GoW II. In-game menu save/load, original-core readback and gameplay resumed through fresh boots. Canonical cards preserved; complete filesystems, global state/timing and campaigns open. [GoW I](../evidence/gow1-save-slot-interop.json) · [GoW II exchange](../evidence/gow2-save-slot-interop.json) · [Eastern Ramparts](../evidence/gow2-eastern-ramparts-save.json) |
| C47 GoW I revalidation | Second Hydra and submerged-area transition observed natively and in the original reference with recorded pad input. Different checkpoints/frames; no whole-state or timing equality. [Scope](../evidence/gow1-hydra-c47.json) |
| Hardware GS proof | PCSX2 2.8.2 without guest CPU: 184,320 pixel comparisons, native/physical readback and freeze/defrost; no game or FPS measurement |
| GS + AOT proof | Fixtures: 65,319 checks per scale at 1×/2×/4×; continuous/resumed replay with identical entire state. Owner observed GoW II at 2×/4×; window-transition audio cut and correction performance remain open |
| GS + wgpu assessment | 39 synthetic cases/60,672 pixels checked on M4: GS pipelines, texture, blending, ordered feedback, copy-based DATE and depth; three controls detect a frozen copy. Complete backend, variants, scenes and FPS pending |
| C35 GS + wgpu device fixture | 14,431 cases/33,220,622 checks without failures at 1×/2×/4×; C40 short-line AA1 grid at 2×. Strict controls retain 18 HW/SW point and 166,782 Metal-clear differences |
| GS/wgpu resources | Bounded sampler cache and GS pool reuse for RT/DS feedback. Extended gate: 33,223,222 checks without failures; mipmaps and dirty reuse with pending commands. Both games retain 57 2× captures and commands; focused evaluation indicates improvement, without fluency/audio acceptance |
| Metal commands — private proof | wgpu coalescing reduces 51,001→2,402 buffers in the measured segment. Time −8.2% against the lazy-allocation prototype: a 600-frame headless interval, two samples per variant. 57 captures/commands preserved; default-library adoption and FPS/audio acceptance remain separate |
| VU AOT coverage — private proof | The existing compiler adds 18 GoW II programs: 7,985→0 missing-program dispatch calls in the replay. A 42 MB serialized snapshot, seven resumed images and 27 boot-replay images are preserved. Mean cost −41.1% in a 600-frame headless 2× interval, two samples per version with run-to-run variation. Current build, complete fidelity and FPS/audio acceptance remain separate |
| GS + wgpu AOT | GoW II loads Rhodes Bathhouse through the existing SDL/audio host. Current 2× evaluation: owner's best version so far, still with stutter/audio flaws; 21 underruns over 4,500 frames and focus in all 78 samples. No sustained acceptance. Native GS/Metal at 2× was accepted in the segment; integration remains experimental |
| Apple depth C37 | PCSX2 Metal workaround ported to GLSL before AA1, selected by adapter identity |
| Integer loads C38 | Per-axis lower saturation and zero at the upper extent, matching observed Metal behavior. GoW I at 2×: maximum delta drops from 62 to 1 across three compared frames; GoW II retains its three previous frames. GS inputs agree; headless does not certify FPS/audio |
| Depth regions C39 | 348 outputs per backend verify f32 bits, padding, guards and pending clears. The API receives the complete source; the region is selected in the GPU buffer |
| GS/AOT session C41 | Public ownership/GIF/FIFO/state boundary and 57 retained 2× captures. Pending FIFO reads refused; C44 handles target-size history. General state, product/window/audio open |
| RTA clear C43 | Clear quantization aligned with TFX writes. Full alpha domain in 1×/2×/4×; 1× history checked. Upscaled histories remain open |
| GS history C44 | New snapshots retain dimensions/MRU/age. GoW I 1×: 107 resumed captures and final GS state equal; GoW II: final GS equal, first frame delta 1. Old formats readable; general state open |
| GS state reference | Direct Metal retains the fixture's same native history. GoW II control reproduces the first-frame effect at 1×/2×; a no-load intervention isolates the target-associated cache class. Upscaled histories still fail |
| GS/AOT build C42 | Rust/CMake compiles runtime/host with both games’ existing AOT; audited staging, exported GS graph and separate cache. 57 2× captures retained; adoption, complete state and focused FPS/audio open |
| AA1 coordinates C40 | 6,920 own cases at 2×; strict RGBA, visibility and Z seed. Same-binary control: 540 differences before, zero with adaptation, 540 on reversion; only coordinate conversion changes |
| GS/wgpu scenes | 30 GoW I and 27 GoW II samples at 2×, with equal GS input digests. C40 lowers GoW I maximum delta from 35 to 2; GoW II retains all 27 captures and maximum delta 3. Residual differences, FPS/audio and broader coverage remain open |
| GS + wgpu resources | Four shaders prepared in Rust with hashes at each stage; embedded header verified by CMake. Gate repeated without external GLSL files |
| GS + wgpu build | Rust checks 2,934 intact originals and a consistent active tree with four adaptations. Sources/includes/PCH verified before/after build; exports targets for the C42 runner |
| Source provenance | C34 mechanism/state regressions verified; GoW II at 2× measured 47.9/47.8 FPS with audio failures. Partial controls at 59.8; complete ABBA protocol not satisfied |
| Internal resolution | 1–8× selection and 4096×3584 captures verified. C34 handles eligible rendered-source bilinear. C164 verifies synthetic UV/STQ point identity and perspective STQ at 2–8×. C165 bounds bins and verifies order on the M4. Effects and sustained FPS remain open. [Sampling](../evidence/gs-point-triangle.json) · [Bins](../evidence/gs-bin-capacity.json) |
| EE oracle | Original 52-case fixture; 896 identical bytes in native AOT and both EE modes of PCSX2 2.8.2; reproducible gate, game states/timing open |
| Headless reference | Original PCSX2 2.8.2 core, private frontend and 1,338 used sources/headers checked. Both EE modes reproduce the frozen 896 bytes; a 300-frame GoW I replay repeats ten captures, with eight differences under neutral input. x86_64/Rosetta reference; no AOT equivalence, timing or performance acceptance. [Scope](../evidence/pcsx2-headless-reference.json) |
| FPU control | C22: 77 cases and 1,296 bytes match PS2 observations published by ps2autotests; PCSX2 recompiler agrees, interpreter differs; arithmetic/exceptions open |
| EE division | C23: 76 cases/1,280 bytes; 36 published hardware results, contract-derived flags and original variants; conversion regressions and preserved VU behavior |
| EE square root/cache | C24: 46 cases/800 bytes; all 21 published SQRT results; generator upgrade, failure/rollback/retry and warm cache verified |
| EE RSQRT flags | C25: 47 cases/816 FCR31 bytes verified; numerical results have a separate C45 gate |
| EE RSQRT result C45 | PS2Float integrated into new builds/refreshes: 14→0 differences across 125 slots/2,064 bytes, retaining 47 flag cases. Consistent runtime/AOT revision, archive/13-header binding, failure/rollback/retry and warm cache checked. Both private 2× game replays retain 57 images/GS inputs; RAM changes in 40/64 bytes. Normal runners and graphical candidate preserved; no FPS/audio measurement. [Scope](../evidence/fpu-rsqrt-runtime.json) |
| EE DIV/SQRT results C47 | Already reused PS2Float bodies exposed through C entries; flags/VU preserved. Gate of 359 cases/380 values: 77→0 differing cases and 81→0 values, all 5,808 bytes checked. Includes 21 SQRT→DIV sequences with intermediate reads; third-party observations. GoW I completes its private replay and GoW II loads through the menu; scene/state equivalence and timing remain open. [Scope](../evidence/ee-divunit-results.json) |
| VIF transfers C46 | 58→0 differing cases across 570 published observations/164,224 bytes. Another 84 own V4_5, pending-state and EE/VU-role controls; negative controls detect 4/22 failures. Private staging and original source checked; 2× replays retain 57 images/GS inputs and C45 snapshot EE regions. Other sections differ in 11/14 bytes. Replays do not exercise filling; raw fill values, partial consumption, concurrency and timing open. [Scope](../evidence/vif-differential.json) |
| VU CLIP | 16 programs/28 published VU0 FCGET reads and separate VU1 projections. AOT/fast/exact: 9,280 equal bytes; controls verify registration and selectors. No runtime change or 24-bit/timing acceptance. [Scope](../evidence/vu-clip.json) |
| Normal C47 snapshots | GoW I/II: continuous/resumed 1,200-frame intervals retain every final snapshot byte, cycle counts and ten post-split images per game. Input-release control detects state/image changes. Finite v7 consistency; PS2 accuracy and experimental GS remain separate. [Scope](../evidence/game-state-roundtrip.json) |
| Historical GoW I progression | First two Hydra encounters/QTEs and route to Shipwrecked Vessel, from checkpoints; swimming, net, beams and archer introduction complete |
| Historical GoW I replay | Deck through second Hydra victory: 14,100 frames without intermediate loads; entire final snapshot and 117 captures match the nine segments |
| GoW I EE precision | Current control/C45-C46: 14,100 frames, 117 equal captures; final frame and cycles match; 33 differing state bytes. The old script has a different outcome on the current control; first short differing stage C23. New/formatted media does not explain the observed difference; independent reference pending. [Scope](../evidence/gow1-precision-replay.json) |
| GoW I reference | PCSX2 2.8.2: route through deck, one chest and second Hydra introduction observed; qualitative comparison without frame/state equivalence; reference fight incomplete |
| GoW II | Bathhouse, Palace and Eastern Ramparts load in native AOT and reference. The native runner defeats the Colossus and writes Return from Hades after crossing Hades. Native and reference runners load slot 4 at the altar. [Return from Hades](../evidence/gow2-return-from-hades.json) |
| Graphics | General AA1, PCRTC, sampling and VSync in the existing runtime |
| GPU raster | C28: four 8×8 groups per 16×16 bin; VRAM/subpixels 1–8× and both game replays preserved; measured GPU profile, focused FPS comparison still open |
| GPU descriptors | C29: one calculation per setup; 13 formats/decode and 1–8× phases checked on Metal; both game replays preserved, sustained FPS open |
| Decode coherence | C30: physical pages and X/Y wrap; ten cases at 1–8×/decode on-off, native gates and both game replays preserved |
| Copy capacity | C31: snapshots within reserved scratch; 144 Metal cases at 1–8× and both game replays, without changing cards or generated code |
| Copy ordering | C32: 184 Metal copies at 1–8×, resource controls and return to decode, native gates and both game replays verified; cards and generated code preserved |
| Upload ordering | C33: 432 Metal cases at 1–8×, 92 CPU pairs, four lifecycle controls and both game replays; cards and 588 AOT files preserved |
| Audio/UI | C20 preserves GS work during AppKit unavailability; controls and limits in evidence |
| Input | Keyboard/scripts with SIO2 regressions; replacement physical controller pending |
| CDVD clock | C21 preserves the GMT+9 calendar. The GoW I nine-hour difference was isolated to OSD version/timezone with the same intact card; production default preserved. [Cause and limits](../evidence/osd-calendar.json) |
| Next closure | Validate focused GS/Metal 2×, audio and window transitions in both games; expand to 4× after acceptance. Extend CRT phases and game state/timing comparisons in M5 |

## Current contracts

- GoW I/II share PS2 Web Recomp → wgpu → Metal. AOT sources, receipts and
  saves remain per title; refresh preserves persistence.
- The priority is stabilizing PCSX2 GS/Metal on macOS with EE/VU AOT and
  the existing SDL/audio host. Rust selects the target backend; Vulkan/Linux
  and D3D12/Windows have component builders and public ISO→AOT→GS pipelines
  qualified with own programs in x86_64 CI. Linux/Windows games, physical
  AV/GPUs, performance and packages retain separate qualification.
  GS/wgpu remains experimental; current runners are preserved until the
  replacement passes both games, window transitions and performance gates.
- C18 keeps synchronized presentation. C19 publishes EOF at producer
  completion and makes final PCM visible before draining.
- C20 signals AppKit availability and avoids new acquisitions while the
  window cannot present. GS compute/readback continue; failure callbacks
  preserve SDL recovery. Acquisitions already in progress are not cancelled.
- Clean listening in observed segments does not certify extended AV sync.
  Builds, initial gameplay, saves and campaigns retain separate criteria.

Presentation, uploads, caches and HW passes: [contracts, controls and limits](../evidence/gs-wgpu-host.json).
Apple depth and per-game replays: [C37](../evidence/gs-wgpu-apple-depth.json).
Integer loads and current comparison: [C38](../evidence/gs-wgpu-integer-loads.json).
Depth regions and expanded coverage: [C39](../evidence/gs-wgpu-depth-regions.json).
AA1 coordinates and current scenes: [C40](../evidence/gs-wgpu-aa1-coordinates.json).
Session/state boundary: [C41](../evidence/gs-wgpu-aot-session.json).
Host AOT build and integrity: [C42](../evidence/gs-wgpu-aot-build.json).
Target-size history and restore: [C44](../evidence/gs-target-history.json).
Metal reference and cache reconstruction: [controls and limits](../evidence/gs-state-reference.json).
Resource reuse and Metal coalescing proof: [contract and evidence](../evidence/gs-resource-reuse.json).
VU AOT coverage: [GoW II and headless cost](../evidence/vu-aot-coverage.json) ·
[GoW I on GS/Metal](../evidence/vu-aot-gow1.json).

[Per-game matrix](compatibility.md) · [Master plan](master-plan.md) ·
[Rendering](rendering.md) · [Audio/cadence](audio-timing.md).

Evidence: [GoW I integration](../evidence/gow1-shared-runtime.json),
[isolated GS/Metal proof](../evidence/gs-hardware-proof.json),
[experimental GS + AOT proof](../evidence/gs-aot-proof.json),
[GS + wgpu assessment](../evidence/gs-wgpu-assessment.json),
[GS/wgpu AOT boot and GLSL adaptations](../evidence/gs-wgpu-aot.json),
[independent EE/FPU/memory](../evidence/ee-differential.json),
[C22 FPU control](../evidence/fpu-control.json),
[C23 EE division](../evidence/fpu-div.json),
[C24 EE square root/cache](../evidence/fpu-sqrt.json),
[C25 RSQRT flags](../evidence/fpu-rsqrt-flags.json),
[C45 RSQRT result/cache](../evidence/fpu-rsqrt-runtime.json),
[C46 VIF transfers](../evidence/vif-differential.json),
[VU CLIP and dispatch](../evidence/vu-clip.json),
[EE precision in the GoW I replay](../evidence/gow1-precision-replay.json),
[C26 internal resolution](../evidence/internal-resolution.json),
[C28 raster scheduling](../evidence/gpu-raster-scheduling.json),
[C29 GS descriptors](../evidence/gpu-format-descriptors.json),
[C30 page coherence](../evidence/gpu-decode-pages.json),
[C31 copy capacity](../evidence/gpu-local-copy.json),
[C32 copy ordering](../evidence/gpu-copy-order.json),
[C33 upload ordering](../evidence/gpu-upload-order.json),
[C34 provenance and sampling](../evidence/gpu-source-provenance.json),
[macOS package and C27 bootstrap](../evidence/macos-package.json),
[GoW I state replay](../evidence/gow1-state-replay.json),
[GoW I progression](../evidence/gow1-progression.json),
[GoW I beam replay](../evidence/gow1-beam-replay.json),
[GoW I deck replay](../evidence/gow1-deck-replay.json),
[second Hydra and independent control](../evidence/gow1-second-hydra.json),
[GoW I saves](../evidence/gow1-save-cycle.json),
[GoW I interoperability](../evidence/gow1-save-interop.json),
[GoW I reference control](../evidence/gow1-reference-control.json),
[GoW II saves](../evidence/gow2-save-cycle.json), [C18](../evidence/gs-vsync.json),
[C19](../evidence/audio-shutdown.json), [C20](../evidence/presentation-lifecycle.json).
Native macOS fullscreen via ⌃⌘F: [user confirmation and scope](../evidence/macos-fullscreen.json).
