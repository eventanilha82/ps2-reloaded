# Local upstream contribution drafts

[Português: full drafts](../CONTRIBUTIONS.md) · [Documentation](README.md)

None has been posted. Runtime drafts target PS2 Web Recomp
`e026b971324068773eed88bf502437de9e581b6b`. No draft patches commercial game code.
Publishing this private project repository does not authorize posting issues
or pull requests in upstream repositories.

| ID | Target and proposed change | Evidence/status |
|---|---|---|
| C1 | `scripts/port.sh`: portable lowercase conversion and empty-array behavior for macOS Bash 3.2, retaining discovery logic | Synthetic hostile paths and GoW II build/exploration validated |
| C2 | CMake shader generation: add VERBATIM so spaces/apostrophes reach the compiler correctly | Original quoting failure reproduced; ARM64 build passed |
| C3 | `kernel.cpp` Exit syscall: set internal unwind after halt so generated code returns to host | Synthetic forbidden store after Exit remains untouched; commercial effect not established |
| C4 | Local development signing: fresh-inode, signed tool/runner copies and atomic replacement | Taskgated rejection reproduced; subsequent local runs passed; not distribution signing |
| C5 | Adapter: expose existing VU capture/compiler through incremental `compile-vu`, with transactional receipt/runner preservation | 424 missing programs found; 590 AOT entries; 152,100 sampled interpreter comparisons without reported differences |
| C6 | GS raster/WGSL: general line/triangle AA1, constant-preserving interpolation and correct fog weights | 1,600 independent geometries, 53,869 fragments, CPU/Metal matrices; full GS/hardware fidelity pending |
| C7 | macOS queue: public address-based wait/wake on the same counter and timeout mechanism | Old idle-wakeup regression reproduced; 18 cases passed |
| C8 | SPU2: wide mix/master multiplication before saturation | Old 24-voice case produced −144 instead of 32767; six sanitized cases passed |
| C9 | SDL host: bounded callback/SPSC PCM transport, backpressure, prefill, short transition ramps and bounded drain | Exact steady PCM, 200,000 concurrent frames, ThreadSanitizer and real dummy callback drain passed |
| C10 | GPU surface: submit pending work and skip Timeout/Occluded without reconfiguring a still-valid surface | Old code failed; 15 real-Metal driver-boundary cases passed; one window pair reduced 478→1 configurations |
| C11 | macOS host/GS: separate existing consumer from SDL UI, publish resize/progress atomically and serialize stats through existing FIFO | Stats regression fails on base; handoff/TSan passed; two clean minimize/restore pairs: UI two shortages each, worker zero |
| C12 | SIO2/host storage: complete-file commit, retain pending data after failure, validate raw input and force commit at shutdown with authoritative error | Six base regressions fail and pass with fix; eight cases and integrated Metal pipeline passed; first real save cycle and overwrite/fresh-load passed; two-slot round trip with the existing PCSX2 passed at Rhodes Bathhouse; later points/additional slots pending |
| C13 | Withdrawn presentation-smoothing experiment; current staging restores the pinned original blit | Historical seven-case sampler/replay evidence retained; owner rejected it as a GS fidelity solution. Restaging regression and full synthetic Metal suite pass after restoration |
| C14 | Existing host poller: connected port-1 gamepad owns gameplay input; keyboard is restored on disconnection | Base fails right-stick ownership; 18 SIO2 cases and normal check pass. Full physical replacement-controller test remains pending; no remap for missing HID buttons |
| C15 | Existing CPU/Metal PCRTC scanout composes both read circuits using PMODE, independent DISPFB/DISPLAY and captured BGCOLOR | Circuit-2-only bug reproduced; 31 explicit CPU cases and 547 CPU/Metal cases at each of 1×/2×/3×, including all ALP/pixel-alpha values against hardware blending. C16 adds the held-frame post-merge reference; full motion/interlace fidelity remains pending. [Method](gs-pcrtc.md) |
| C16 | Existing CPU/GS/AA1 texture samplers: four-bit weights and truncation after each axis | 4,096 original RGBA UV/STQ samples from the existing official PCSX2; baseline CPU/Metal mismatch 3,526, both candidate samplers exact. Normal/native/Metal checks pass, runner deployed, canonical image matches candidate; 157 EE/VU pairs and saves preserved. [Method](gs-texture-filter.md) |
| C17 | Compose scripted stick directions and explicit axes in the existing runtime input stage; yield after the last axis boundary | 20 parser/input/SIO2 checks: baseline mismatches 13, candidate 0. Normal/native/Metal checks, refresh and verify passed; 157 EE/VU pairs and saves preserved. Game logic/clocks and physical input unchanged. [Method](input.md), [evidence](../evidence/scripted-input.json) |

C4 is a local development adaptation. C5 concerns this adapter rather than a
replacement runtime. All others retain audited preimages and reproducible
staging patches. Preserve existing FIFO message IDs, fallback paths and shutdown order.

The C11 pool helper uses public ObjC calls; synthetic objects are destroyed
before thread exit with the pool, unlike the control. Missing-pool warnings
persist in other process threads, so no full leak-resolution claim is made.

Detailed descriptions, reproductions and qualification limits are in the
Portuguese drafts, [AA1/audio](aa1-audio-research.md),
[queue](gs-queue.md) and [native cadence](native-cadence.md).
Card storage details and platform/durability limits are in
[memory cards](memory-cards.md).
Before upstream submission, verify the exact target revision, reproduce the
failure/fix and review the patch independently. Only submit a draft the owner
has explicitly approved for that upstream destination.

## C18 — Prevent presentation tearing

Select advertised Mailbox, otherwise FIFO, in the existing GPU's
`attach_surface`. Metal on the M4 offers FIFO and Immediate; the old policy
selected Immediate. The fix preserves internal framebuffers, game logic
and clocks. Three of six capability cases fail on the baseline; all pass
on the fix, together with fifteen acquisition cases and real Metal work.
Review caught per-case resource cleanup; the final regression passed.
Eight cinematic images and final cycles remained identical. A 1,200-frame
window consumed all PCM without starvation, and the user confirmed the
line disappeared. Installed PCSX2 supplied qualitative GS replay, not an
independent boot/decoder comparison. [Method and limits](gs-vsync.md),
[evidence](../evidence/gs-vsync.json). Deployed to both local runners;
our draft has not been submitted upstream.
