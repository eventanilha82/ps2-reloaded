# AA1 and audio research

[Português: full project-by-project review](../aa1-audio-research.md) · [Documentation](README.md)

November 5, 2026: selected review of 347 files/documents across 28 recorded
references. Revisions/hashes/URLs are in
[aa1-audio-upstreams.json](../evidence/aa1-audio-upstreams.json). This does not
certify every project or prove our implementation best in all cases.

General AA1 replaced the narrow tutorial prototype in the existing GS. The
SPU2 overflow and SDL transport discontinuities were independently addressed.
No ISO, EE/VU logic, assets or title/frame/coordinate conditions were added.

## Practices adopted

| Reference | Applicable finding |
|---|---|
| PCSX2 | Line/triangle coverage, endpoints, seven-bit alpha, interpolation and depth-test-only edges; separate pinned SW oracle |
| Waffle/Tobiichi/KIexster | Preserve PCM; inspect clock, interleaving, duplicate packets and refill; compare FMV PCM before filtering |
| Vnnc1 | Wide mix/master intermediates; equivalent local overflow reproduced before fixing |
| SDL | Explicit callback format, no blocking/allocation in callback; queue size does not prove DAC output |
| Akita SDK/launchers | Reproducible private staging, pinned community components and preservation of user files; no GS/SPU2 implementation |
| PS2 Web Recomp | Existing MIT base and AOT pipeline; local missing functionality fixed generally |
| REA/Ghidra/console-skill | Analysis and differential methods, not replacement render/audio runtimes |
| N64Recomp/OpenCMR2/Shipwright | Architecture/lifecycle references; no PS2 AA1 code incorporated |
| Play!/other PS2Recomp forks | State/SPU2/clock references; different ABIs, not drop-in Metal fixes |
| wgpu/LLVM | Pipeline validation, ARM64 compilation and sanitizers; explicit GS semantics still required |

The pinned SDK stays at v0.4.2. Reviewed v0.4.3 changes concerned Windows
PE/resources/antivirus, not AA1 or macOS SPU2. Complete identities remain in
the shared inventory and [reference overview](upstreams.md).

## Audio behavior

The real mixer multiplied mix × master in 32 bits before saturation. With
24 positive voices it produced **−144** instead of **32767**. Products and
diagnostics now use int64; six real-mixer cases pass signed-overflow sanitizer.
An earlier cinematic audit did not hit that limit, so it is not presented as
the proven cause of the user's pops.

Upstream queued 32-frame blocks, about 1,500 SDL calls/s, and could drop
blocks above 500 ms queued. The SPSC ring holds 16,384 stereo frames and starts
at 3,072 (**64 ms** at 48 kHz). Existing usual 80 ms pacing is preserved.
Full queues apply backpressure. The callback has no allocation, mutex, wait
or logs. Up to 128 frames (**2.67 ms**) ramp at start/gap/recovery/end.
Stable PCM stays identical: no continuous filter, gain change, resampling or
emulated clock change. Buffering has latency cost; low-latency tuning remains future work.

Shutdown drains for at most 250 ms. Counters report produced/consumed frames,
callback PCM shortages, concealment, refills, producer stalls and queue bounds
after shutdown. Shortages are not hardware DAC xruns. Ramps cannot create
missing samples; persistently slow production needs throughput/sync fixes.
Reverb, voice interpolation and MMIX have not received complete validation.

PCSX2's pinned AudioStream uses adaptive SoundTouch time stretching with
averaging/hysteresis. It is a concrete future option, distinct from smoothing,
with latency/signal-processing tradeoffs. It was not copied or enabled here.
App focus observations alone do not prove App Nap; no system energy/privacy
settings or process priorities were changed.

## Validation and scope

1,600 geometries and 53,869 edge fragments match separate unmodified PCSX2 SW
functions. The CPU/Metal matrices each validated 28,800 draws; flat RGB,
alpha/depth are exact, Gouraud permits one RGB level. The pixel model applies
GS rules to independent fragments, not PCSX2's complete pixel shader.
200,000 concurrent audio frames passed without loss and with ThreadSanitizer;
SDL dummy drained all 4,800 frames without shortage. Six mixer cases passed.

Historical combat tests still had 23 shortages/600 frames and 32/900 after
the transport change. A confirmed cinematic checkpoint completed 30 seconds,
1,440,032 stereo frames and no shortage. The old frame-9,000 checkpoint crosses
into combat and cannot be called an entirely cinematic measurement.
Subsequent UI/GS cadence fixes improved short combat tests too; see
[native cadence](native-cadence.md). Neither milestone certifies perfect audio.

No full PS2/PCSX2 replay occurred. Constant textures do not cover CLUT,
perspective or varying Z. Tutorial fonts need separate sampling/composition
work. Scales 2×/3× need real-scene measurements; internal 4K, campaign,
real game saves and long listening remain separate milestones.
Results: [AA1/audio validation](../evidence/aa1-audio-validation.json).
