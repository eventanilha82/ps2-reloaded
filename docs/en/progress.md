# Progress and next steps

[Português: full chronological log](../progress.md) · [Documentation](README.md)

Updated November 10, 2026. This English page summarizes the current milestones;
the linked Portuguese page retains the full dated investigation history.

| Milestone | Observed status |
|---|---|
| M0 — audit | 22 initial sources, then six additional sources; decisions and revisions recorded |
| M1 — native toolchain | eerecomp, vurecomp, runtime, SDL2 and runner built for ARM64; synthetic fixture ran with Metal |
| M2 — Rust adapter | CLI, pinned SDK, manifests, inspect/build/run/verify/compile-vu/refresh-runtime/doctor, receipts, locks and save paths |
| M3 — first functional game | Functional round consolidated: two Colossus encounters, Bathhouse/Palace saves and progression to Eastern Ramparts beam entry; a fresh 35,421-frame route matched image/cycles. Full acceptance remains pending |
| M4 — GoW I integration | Complete for initial functional integration; shared PS2 Web Recomp → wgpu → Metal base selected by the owner; ARM64 game build, 103 EE units, 500 VU entries and a 9,001-frame Metal control to the limit, with menu, cinematic and initial ship gameplay. Former OpenGL probe retired; [M4 integration](gow1-m4.md) |
| M5–M7 | Not complete |

## Implemented and checked

- Private staging with exact hashes; clean upstream checkouts and pinned inputs.
- Bash 3.2 portability, CMake shader quoting and syscall Exit unwind regressions.
- Fresh signed development copies of local tools/runners after Taskgated failures.
- Incremental VU compilation: 590 AOT entries; at least 152,100 sampled calls
  matched the upstream interpreter in the checked scene.
- General AA1, independent synthetic geometry, constant interpolation/fog fixes,
  SPU2 wide multiplication and bounded SDL callback transport.
- GS queue address-based wakeups, keyboard right stick/L3/R3 and SIO2 tests.
- Independent GS/Metal consumer on macOS, coalesced atomic resize/progress,
  ordered stats, scoped Objective-C pools and transient surface recovery.
- Complete-file card commit with retry, validated raw input and forced shutdown
  commit/error reporting. Six reproduced base regressions, eight real-SIO2
  cases; [details and limits](memory-cards.md).

Current normal checks passed: formatting, ten Rust tests, Clippy and fourteen Python tests.
One test of the retired reference-probe parser was removed with that module.
Native synthetic integration with Metal also passed, including preservation
of generated sources/objects and a save marker, tamper refusal and VU updates.

Earlier C12 runner (historical refresh, before the later C15–C17 updates):
`1c7d632f388c29f4d5305f741e8f34295cf67f328009d2a6b6b99892b32223a1`.
Runtime refresh retained size/mtime for 157 game C++ sources and 157 objects,
with a previous-runner backup. There was no real persistent card to compare.
A full content-hash inventory blocked reading one source and was interrupted;
the synthetic integration separately verifies source contents. The host I/O
cause has not been established.

The C13 update uses smooth bilinear presentation at native internal scale,
matching the reference default on the observed 2× HiDPI display. Seven
real-GPU cases pass against fixed-function linear sampling; same-scene PCSX2
SW replay and actual HiDPI readback are documented in
[font presentation](font-presentation.md). The internal tutorial hash stays
unchanged. The user confirmed clean audio in the earlier two short combat
clips and okay sound in the free session. Full synthetic Metal integration
passed after C13; the free session still uses its separate previous-runner copy.

Previous runner `08a9bc7b…` combat: 900 frames, 720,000 stereo PCM frames
consumed, no shortage. Cinematic: frames 6,000→7,800, 1,440,032 stereo frames
consumed, no shortage.
Both had a 59.9/s median GS counter. Short runs do not certify full audio,
unique image FPS, timing or campaign. Tutorial frame 9,902 stayed identical
at 512×448. A private resize/SDL_QUIT probe exited normally and drained audio.

Two clean, reverse-order minimize/restore comparisons recorded two shortages
per UI-path control and zero per worker run. Diagnostic warnings remain in
other process threads; they were absent from the host's three instrumented
threads. Diagnostic runs are excluded from performance results.

The SDK cleanup removed 39 duplicate test binaries/objects, about 799.4 MiB,
after a dry run. The warm game build, tools, Cargo cache, previous runner,
evidence and saves were retained.

## Next steps

1. Extend progression beyond the first validated real save/load cycle; validate replacement controls interactively.
2. Extend combat/movie coverage and listening; check long-term audio sync.
3. Compare text, effects and equivalent gameplay states against an independent reference.
4. Validate GoW I through the same PS2 Web Recomp runtime, with separate generated game code and saves (November 10 correction).
5. Optimize the existing GS/backend and validate higher internal resolutions,
   including the 4K target, with cadence and audio measurements.

The quality bar is to match or exceed reference projects by demonstrated
capability, through general fixes, comparable measurements and reproduced
regressions. Boot success or an FPS title alone does not establish superiority.

## Repository organization

The initial history is grouped by dependency base, integration, regressions,
documentation and CI, without fabricated past dates. PT/EN indexes, nine CLI
snapshots using the SDK helper, seven publication-hygiene regressions and
issue/PR templates were added. Sixteen evidence files had local paths replaced
by placeholders; raw originals remain ignored. Upstream MIT notice is retained.
Hosted checks validate Rust/CLI, source-only hygiene, fixture hashes and secret
scanning; they do not certify Linux game execution or a packaged release.
The generic SDK Win32/GUI/release template audit is not this native CLI's
platform validation; no waivers were added. Its Reloaded-name DRM match is a
text false positive, not identification of a modified executable.

## Latest session: presentation rollback and physical controller diagnosis

The owner rejected presentation smoothing as a GS fidelity fix. The runner
and receipt were restored byte-for-byte to C12
`0043705b1faacbfa422b9f45fe78e545cb7b3256d93d8a7ea7a9a1f12a785ba4`.
C13 remains an experiment in branch history; removing its source application
and restoring previously staged shaders before another refresh is pending.

A private diagnostic panel reuses the real SDL host poller and SIO2, displays
all buttons, sticks and triggers, and records JSONL plus its own SDL framebuffer.
The four face buttons were absent; the other DS4 buttons and both sticks and
triggers produced input. Independent Apple GameController polling found an
extended profile without remapped elements, positive reference inputs and
zero face-button values. Read-only IOKit capture received 11,699 HID reports.
In the user-confirmed L1 → four face buttons → L1 sequence, both L1 pulses
were received while all face bits remained zero.

This establishes absence before SDL/SIO2 in that capture, not a confirmed
physical failure: macOS exposes an intermediate HID device. Reconnection did
not restore face buttons according to the owner. After inspection/reassembly,
USB data transport was confirmed by IOKit and IOUSBHostDevice. Independent
capture received 37,969 USB reports of 64 bytes: D-pad, shoulders and triggers
responded while all four face bits remained zero. The owner confirmed the
face-button failure over the cable. USB conclusions use the independent IOKit
collector, not the SDL panel's port selection after hotplug. The symptom
persists outside Bluetooth and before SDL/SIO2; an internal contact fault is
a hypothesis. Another host, the specific component and a repair remain unverified.

The private panel was relaunched with active-controller selection across
BT/USB transitions corrected in the diagnostic only. The owner then reported
L2 activation when pressing Square very hard. With grips supported and
triggers free, the owner reported this only under excessive force. A preserved
USB capture prefix kept the Square bit at zero and recorded L2 pulses up to
18/255. Mechanical loading or intermittent contact are hypotheses; no short
or specific faulty component is confirmed. Seating/inspection and another
host remain pending. Production runner mappings were not changed.

The owner identified JDM-011 and reported a PCB bridge test. The supplied
image shows the film mating-contact strip, not the two exact bridged pads
or a verified ground. RDC's revision-specific PCB/via maps (Acidmods) were
reviewed; a verified complete JDM-011 schematic was not identified. The map
documents active-low face-button signals to GND. That initial test did not
rule out the film/return or establish a failed processor.

In the November 5 follow-up, Gummo's Shoryuken/SuperCombo guide supplied the
18-contact pinout and explicitly included JDM-011. After instructions to
bridge 9 (GND) to 14 (Square), the owner reported success. The panel confirmed
seven active Square state records in SDL and seven corresponding SIO2
responses (`0x7fff` mask); these are not seven independently established
physical presses. The event prefix was preserved in `.work/`, with its hash
in public metadata. The PCB-to-SIO2 path works for this button under bridge.
Film, mating contacts and seating are now the leading hypotheses, without a
specific faulty part established. At that first stage, the other three face
buttons, restored normal physical operation and any repair were still pending.
No electrical GND measurement or photograph of the actual bridged endpoints
was obtained.

The owner then confirmed all four face buttons working with wire bridges.
The panel recorded Cross, Circle, Triangle and Square in SDL and SIO2 with
the expected bits, in a newly preserved event prefix with its hash in public
metadata. All four PCB inputs work under bridge; investigation now focuses
on film, mating contacts, common return and seating. No specific failed part
or normal physical operation after repair is established. Next: inspect/reseat
the assembly with power disconnected, then test without bridges.

The owner also reported trying another face-button rubber pad without
restoring response. Its condition and compatibility were not independently
verified. This reduces suspicion of the original rubber pad without proving
a particular break: common return or film mating contact remain hypotheses.
A photo of the actual film is needed to identify its return contact before
instructing a targeted GND bypass there.

On November 6 the owner ended the old-controller investigation and decided
to buy a replacement. Evidence is preserved; no specific faulty part or
completed repair is claimed. Full physical validation awaits the replacement
while project work resumes on graphics. C14 was reproduced again from exact
preimages: base fails right-stick ownership, candidate passes 18 SIO2 cases,
and the normal check passes. The local C12 runner awaits refresh after C13
source withdrawal. Graphics work first prevents stale staging from reviving
the smooth policy, then validates existing-runtime PCRTC composition.

C13 source application was withdrawn using a pinned identity entry that
restores the original blit in fresh/older staging. The regression fails with
the smooth policy and passes after restoration. The seven policy-specific
GPU tests were retired; historical evidence remains. Normal check and full
synthetic Metal suite passed after a restricted no-adapter attempt and an
input compile timeout. No failed attempt became a success or waiver.

The real refresh encountered a missing project-local Ninja after signature
verification and restored C12 plus its receipt. All 157 EE/VU sources and
157 objects kept size/mtime; saves remained empty. Staging now contains the
original blit. Ninja was recovered from the private backup; the disappearance
cause is not established and deployment awaits retry. Evidence:
`../evidence/presentation-withdrawal.json`. Earlier PCSX2 `fr...` images were
confirmed as `GetOutput` dumps before PCRTC merging, hence framebuffer-only
references. A new original synthetic case reproduces circuit-2-only output.

A controller-priority candidate passed 18 synthetic SIO2 cases and the normal
check, but has not been deployed and does not fix missing HID inputs.
Sanitized metadata: `../evidence/controller-input-diagnostic.json`.
Full physical controls, real save points and campaign remain unverified.

## C15 deployed: general PCRTC composition

The red/blue PMODE `0x8023` regression fails on the base. Both read circuits
now compose in the existing CPU/Metal scanout, retaining formats, rectangles,
magnification and captured background. 31 CPU cases and 547 CPU/Metal cases
at each of 1×/2×/3× passed, including ALP/pixel alpha against hardware blending.
Normal check and full synthetic Metal integration passed, including stale-blit
restoration and EE/VU/save-marker preservation.

After local Ninja recovery, real refresh and `verify gow2` passed. Runner
`59414ee8ddfb2e2e1f177db974b0028811d7d3540906dd211caf686c58cb1c60`
contains C14/C15 and the original blit. All 157 EE/VU sources and objects
kept size/mtime; receipt matches, and saves stayed empty and preserved.
The tutorial was internally recaptured at frame 9,902, 512×448. Its circuits
read the same buffer one line apart with ALP 128/255; scanout now applies
that blend without changing atlas/game logic. Both probes stopped at 9,906
with the same guest-cycle total.

A sequential 900-frame combat pair used Metal windows, no capture and SDL
dummy audio: median presentation counter 56.9/s on both; each consumed all
720,000 PCM frames without shortage. This is neither unique-image FPS,
physical listening nor a statistical benchmark; startup/cache differed.
[Method and limits](gs-pcrtc.md).

Next graphics validation needs an independent post-merge scene reference,
separating PCRTC from deinterlacing. Real save points and longer audio/sync
sessions follow; physical controls await replacement. GoW I and higher
resolutions retain their separate roadmap and criteria.

## Post-merge reference and C16 sampler — November 7

The existing official PCSX2 v2.8.2 was reused; no new PCSX2 was installed
or compiled. Engine snapshots and private settings were used. An initial
macOS INI-subdirectory mistake exited before replay and was discarded.
The Downloads path later became unavailable; an existing project copy with
the identical executable hash was reused. Cause is not established. All
reference instances were closed and reaped.

An original red/blue fixture confirmed post-merge RGB 128/0/127. The matched
512×448 tutorial confirms C15: font-region mean error 6.076 → 1.536 levels
per channel. Automatic/Off yielded identical held-frame PNGs; motion and
FFMD=1 remain unverified. The original command prefix/VRAM are preserved;
subsequent capture fields hold the image without new draws.

Residual color differences exposed general float/rounded bilinear sampling
instead of four-bit GS weights and per-axis truncation. Eight original 2×2
textures yielded 4,096 independent RGBA values, UV/STQ. The valid draw test
mismatched 3,526 samples on baseline CPU/Metal and passes with the candidate.
An early driver used ST instead of UV fields; its result and an initial
build-logging failure were discarded.

A private shader-only game candidate stopped at 9,906 with the same
48,693,531,739 guest cycles, preserving canonical runner/receipt. Full-image
mean RGB error fell 4.187 → 0.447; font region 1.536 → 0.119. Twenty-four
of 19,344 region pixels still differ by more than two levels. Normal checks,
`check.sh --native` and full Metal integration passed. The final regression
draws the same reference in points and AA1 interiors, 4,096 exact comparisons
per CPU/Metal path, with GPU scale verified at 1×/2×/3×.
[Method and limits](gs-texture-filter.md).

The first native integration refused the checkout because its Git index
was absent and an ownerless stale lock remained. All 110 worktree blobs and
110 lock entries matched the pinned tree. The lock was backed up privately;
only index metadata was reconstructed, with no upstream source writes.
The complete integration passed after recovery.

Deployed runner:
`bf746e208d1331522c3b0c805e13f9cd8b404593b9302ae1d860ed0cf1ddbf32`.
C15 backup retained; all 157 EE/VU pairs kept size/mtime, the receipt is
valid and persistent saves remain preserved and empty. `verify gow2` passed
in 66.55 s; an earlier 30 s attempt timed out and was reaped before capture.
Canonical 1× recapture exactly matched the candidate, stopping at 9,906
with the same 48,693,531,739 cycles.

The generic SDK checker was interrupted after 220 s with partial Win32/GUI/
release-template findings and scans of ignored caches. This is not validation
for the native CLI phase defined by AGENTS/CONTRIBUTING; no waiver was added.
Project-native checks were completed separately.

One no-capture combat pair used Metal windows and SDL dummy, 900 frames per
build: median presentation counters C15 58.9/s, C16 58.8/s. Each consumed all
720,000 PCM frames without shortage and stopped at 12,900, 63,409,652,408
cycles; processes reaped. Sequential sample with different startup/cache
conditions, not unique-image FPS, listening or a statistical benchmark.
Sanitized evidence and the C16 contribution draft are updated in PT/EN.

Next milestone: a real game save point, close/reopen and load progress;
then prolonged audio/sync sessions. Replacement controller, GoW I and
higher resolutions retain their separate pending criteria.

## C17 and resumed save-point cycle — November 7

Private navigation resumed the pre-Colossus balcony snapshot on C16, with
a separate new card and existing persistent saves preserved. The save point
has not been reached yet. Loading the ballista required dismissing its
tutorial; firing without stunning the boss did not finish the fight. These
are navigation attempts, not demonstrated storage failures.

Inspection found a general scripted-input defect: `--axis` centered all
four axes, cancelling `--press` stick directions and continuing to overwrite
live input after its last event. Twenty original checks use the real parser,
input application and SIO2 packets; baseline mismatches thirteen. The
candidate composes both sticks, keeps explicit-axis precedence during a hold
and yields after the final boundary; all twenty pass. Physical input and
game logic are unchanged. Normal/native/Metal checks passed. Deployed runner
`faebdb848f01e9dcc970c321ea32f65c05c195285157f5996474ab4aa8234be0`;
refresh/verify passed and all 157 EE/VU pairs and saves were preserved.
Metadata: `../evidence/scripted-input.json`.

## Master checklist and continuation point — November 8

M0–M7 were checked against the original request in
[master-plan.md](master-plan.md), with a PT version. M0–M2 are delivered in
the initial macOS/CLI scope; M3/M5/M6 are partial; M4/M7 remain pending.
C17 is deployed and verified locally. Combat can resume from private
snapshot frame 27,369. No workspace game/tool process was running at the
inspection, and neither the private card nor persistent directory contained
a game save. The actual save-point cycle remains open; eight storage tests
and twenty input checks do not establish it.

## Actual save, cold load and long session — November 9

The first Colossus encounter completed through normal input, without changing
game instructions/attributes. After Bathhouse swimming and the underwater
barrier, the original game formatted a card, displayed **Save Complete** and
committed two complete 8,650,752-byte files. A fresh process without
`--load-state` booted from ELF/ISO, opened **Load**, listed **Rhodes Bathhouse**
and resumed gameplay. Loading preserved the card hash.

The same cycle passed at the normal persistent launcher path, previously
empty, without replacing any save. A Rust CLI run verified inputs/ELF/runner,
used that card with Metal and stopped at the requested 300-frame boundary;
that CLI run did not select the save. Runner C17, persistent card and original
BIOS hashes were rechecked unchanged.

Overwriting slot 1 also passed on an isolated card copy: original confirmation,
Save Complete, one whole-file commit and a fresh-menu load without a snapshot.
The game listed its updated time, 0:09:59 → 0:10:07. The copy's hash changed
on saving and stayed unchanged on loading; the normal persistent card was
untouched. Multiple slots and other save points remain outside this result.

Post-load traversal covered the grapple, platforms, gate, attacks/magic combat,
ladder and Colossus foot sequence. The subsequent wall climb started; the
second fight has not been reached. Scripted route-alignment attempts do not
establish a physics/collision bug. Private development snapshots assisted
navigation; this is not a completed continuous campaign run.

A control run repeated Load and that route in one process, without loading
snapshots: 21,811 frames, frame-limit termination, identical frame 21,600 and
the same 107,208,469,263 internal cycles as the assisted route. This establishes
route consistency to the wall climb, not independent timing equivalence.

A 36,001-frame real SDL/Metal window run without capture took 601.06 seconds
at the Bathhouse, stationary and guarding. All 28,800,800 PCM frames were
consumed: zero underruns, concealment, refills or write stalls; final queue zero.
It does not validate listening, sustained combat or campaign-wide AV sync.
Visibility was not verified: the Mac was locked during the subsequent UI check.

Only the existing PCSX2 v2.8.2 was reused, with private BIOS/settings/card
copies and unchanged originals. The locked Mac prevented UI operation; the
supervisor ended the process at 600 seconds. No card interoperability, graphics
or timing result is claimed. The user still has no replacement controller.

An additional MIT reference, `exoteric33/ps2-native-recomp` at revision
`830c7c33f8fc82d23825c019716563602fe5afd9`, received a selected license/README/
FPU/SIO2/SPU2 review. Its upstream campaign report is not local validation.
The pinned base leaves SPU2 reverb unimplemented; the reference DSP path
requires routing, arithmetic and state validation before adoption. No pin,
runtime or code was imported from that reference.

A private harness extracted the exact reference SPU2 `mul15` function and
used original synthetic sums under UBSan: the 16,384 control passed; 786,408
with coefficient 32,767 triggered signed overflow. This does not show its
occurrence in GoW II or full reverb fidelity; arithmetic validation is needed
before adoption. [Review and inventory](additional-upstreams.md).

Sanitized [evidence](../evidence/gow2-save-cycle.json); raw artifacts remain
ignored in `.work/`. The first save cycle is complete; M3 remains open under
the criteria in [gow2-m3.md](gow2-m3.md) and [master-plan.md](master-plan.md).

## CI scanner download — November 9

At head `b970065`, push CI passed; PR Rust/CLI/hygiene passed but two attempts
failed before scanning: repeated HTTP 504 downloading Gitleaks 8.30.1 through
the release link. The official API returned the same archive with the SDK's
pinned SHA-256. CI now prepares it in the job's temporary directory, requires
agreement with the SDK pin and runs the full scan with implicit fetch disabled.
No check was removed or turned into success. The exact preparation block
passed locally using the existing project Python; the Linux binary was not
executed on Mac. Runtime, PCSX2 and global installations are unchanged.

## Confirmed listening and cross-runtime saves — November 9

The user confirmed clean cinematics/screen audio in a fresh C17 session
without frame capture. It stopped on `window closed` at frame 11,772,
57,865,839,089 cycles, exit 0. All 9,414,912 PCM frames were consumed, with
zero underruns, concealment, refills or write stalls and final queue zero.
This listening is separate from the ten-minute ambient run; it does not
certify sustained combat, a full movie or campaign-wide synchronization.

After manual Mac unlocking, the installed PCSX2 v2.8.2 loaded the native
Rhodes Bathhouse / Normal / 0:09:59 card copy and resumed gameplay. The
original game then wrote its empty second slot and showed Save Complete.
Fresh native processes without runtime snapshots loaded slot 2 (0:14:13)
and slot 1 (0:09:59), resuming gameplay. Loading did not change card hashes.
The normal persistent card, runner and original BIOS stayed intact; no
additional PCSX2 was installed.

Both native tests stopped at the requested 1,801-frame limit, with
8,855,238,031 and 8,855,237,769 cycles respectively, exit 0. An earlier attempt
moved from remembered slot 2 to empty slot 3 and was discarded as navigation,
not a storage failure. Separate D-pad/stick keys in the private reference
profile removed a duplicate menu selection; no product or game code changed.

Internal reference captures used Software 512×448, 1×. The same slot-1
calendar differs by nine hours; BIOS/HLE regional settings have not been
aligned and the cause is not established. This validates two slots at this
point, not timing/rendering equivalence or the complete filesystem.

A per-frame replay using PCSX2's own format was prepared for traversal
comparison. The Mac locked again before it could be opened; playback remains
unexecuted and unvalidated. The supervisor ended the reference session at
1,800 seconds; this deadline is not a gameplay result. Comparison awaits
manual unlocking. [Sanitized evidence](../evidence/gow2-save-cycle.json) and
[remaining M3 criteria](gow2-m3.md).

## Wall climb completed and second fight reached — November 9

The frame-21,810 control snapshot resumed on the same C17 runner. Normal
directions/jumps completed the climb and triggered the second Colossus
introduction and fight. Hook, magic tutorial, Poseidon's Rage and boss attacks
ran. Adjusting hook-release timing crossed to the other platform. An earlier
attempt fell and displayed You Are Dead; it was neither counted as success
nor attributed to a runtime failure.

Nine Metal 1× runs stopped at their requested frame limits, exit 0. They
used snapshots/internal captures, without listening or benchmarking. A
retry without a WebGPU adapter fell back to software and hit a 50-second
timeout; the helper terminated/reaped its group but did not record the
runner's final code. It was excluded. The same commands completed with
native Metal access; no code changed.

Fight completion, the next save point and a continuous run without snapshots
covering this extension remain pending. The earlier continuous run ends at
the wall. Independent PCSX2 replay is still prepared but unexecuted, awaiting
manual unlocking. [Evidence and scope](gow2-m3.md).

## Independent replay executed — November 9

After another user-confirmed manual unlock, existing PCSX2 v2.8.2 accepted
the original format-1 `.p2m2` input file with 361 declared frames. Its reader
logged version, author, game and initial internal frame 76,014. Playback
paused automatically at the end. The same left/jump/R1/jump sequence reached
the opposite Bathhouse platform in both reference and native runs. The picker
rejected the initial `.p2m` extension; using the installed version's required
extension resolved selection.

The final capture required a resumed VSYNC after playback; the file extended
by recording mode was archived and original input restored. Initial states
and clocks were not numerically aligned, so this is qualitative rather than
timing or exact-frame image certification. The reference shut down normally
through its UI, exit 0, after 448.08 seconds. No other PCSX2 was installed
and no code changed. [Protocol and scope](differential-testing.md).

Post-shutdown verification found eight changed bytes at `0x210..0x217` in
the private reference card: the installed version writes its checksum there.
Every other byte matched the in-session copy. The complete raw file, without
masking bytes, loaded slot 2 in a fresh native process; gameplay and final
capture matched the earlier load. Stop: 1,801 frames, 8,855,238,031 cycles,
exit 0. Native loading retained its hash; normal card and original BIOS/MEC/NVM
stayed unchanged. [Details and primary source](memory-cards.md).

Finally, a fresh process repeated the complete Load-menu to second-fight
route without restoring snapshots: 25,711 frames, Metal 1×, frame-limit stop,
126,377,764,712 cycles, exit 0. Frame 25,200 matched the assisted route byte
for byte, with identical terminal cycles. Wall time was 219.48 seconds with
captures; not a benchmark or independent timing reference. Fight completion,
the next save point and campaign remain pending.

## Second fight completed and second save point — November 9

C17 completed both second-fight takedowns and the L1/R1 escape, ran the next
movie and loaded Rhodes Palace. Normal controls opened the door and reached
the altar; the climb required aligning the jump between railings. Missed
approaches remain recorded as navigation, not a diagnosed physics fault.
No code or dependency pin changed.

A fresh process repeated Load → completed second fight → Palace entrance
without snapshots: 42,681 frames, 209,788,868,562 cycles, Metal 1×, exit 0,
frame-limit stop. Cycles matched the assisted route. Two-frame continuations
from the final states yielded byte-identical images at 42,681/42,682. The
397.49 seconds with captures are not a benchmark or independent timing
comparison; no new audio listening occurred.

The original game wrote empty slot 2 of the private card copy, showed Save
Complete and a fresh boot without a quick state loaded Rhodes Palace through
the menu: Spartan (Normal), 0:23:25. Another fresh boot resumed original
Rhodes Bathhouse slot 1, 0:09:59. The card retained its hash on both loads;
the normal persistent card remained untouched. The second real save → close
→ reopen → load cycle passed, not the full campaign.

Two SIO2 diagnostics confirmed FF L2 pressure and neutral sticks; explicitly
centering the right stick left the final capture identical. Earlier lost
spells corresponded to recovery/animation timing and Circle used outside a
spell, without a mapping change.

The longer 27,451-frame replay was prepared for installed PCSX2 v2.8.2, but
the locked Mac prevented opening it. Playback never started; the supervisor
ended it on requested stop at 154.70 seconds, exit 0, without gameplay
validation. M3 remains open: replacement controller, independent timing,
moving-scene fidelity, long sessions, SPU2 reverb and the campaign are pending.
[Sanitized evidence](../evidence/gow2-save-cycle.json), [M3 scope](gow2-m3.md).

## November 10: M3 consolidation and M4 start

A fresh 35,421-frame Palace-to-beam-entry run used no snapshots and matched
the assisted route's 174,104,558,266 cycles and frame 35,400 exactly. The card
remained unchanged. Both pressure gates, lift, eye, Zeus cinematic and upper
walkway were exercised; the third save and full campaign remain unverified.

Installed PCSX2 v2.8.2 processed all 27,451 declared replay frames and paused
automatically. Gameplay was captured during playback, not at the final frame;
initial states were not numerically aligned. The supervisor ended the session
at its 900.49-second deadline, exit 0. The original recording prefix remained
intact with one additional trailing 36-byte record. [M3 scope](gow2-m3.md).

At the user's request GoW I work started while full M3 acceptance remains
open. The Rust CLI stages pinned sources and all 40 patches, compiles the
unchanged upstream GS context for ARM64 and records its reproducible Linux-EGL
failure on Mac. CGL reports OpenGL 4.1/GLSL 4.10; upstream shaders use 4.30.
No game runner or commercial generated code was produced. [M4 gate](gow1-m4.md).

Normal/native checks passed: eleven Rust tests, fourteen Python tests, EE/VU
regressions and synthetic integration with actual Metal comparisons. GoW II's
C17 runner and saves remain unchanged; replacement-controller validation is pending.

## Shared-base GoW I — owner correction on November 10

The owner clarified that GoW I must reuse GoW II's PS2 Web Recomp → wgpu →
Metal base. Its manifest now selects the existing adapter. The OpenGL probe,
module and PS2Recomp/KIexster build pins were retired; historical evidence
remains without importing that ABI, renderer, overrides or generated code.

The first build produced 103 EE units and 316 VU entries. Compiling 167
additional recordings expanded coverage to 500 entries, including 99 jump
targets. The final ARM64 runner has 137 C++ units. A fresh 9,001-frame boot
stopped at its frame limit after 44,244,916,327 cycles, exit 0, Metal 1×.
Captures show the menu, cinematic and initial ship gameplay. The private
9,000-frame state resumed for two inspection frames. No game logic was
patched or reconstructed; initial harness failures were recorded/excluded.

CLI verify/run passed a two-frame launch. Ten Rust tests, fourteen Python
tests, fmt and Clippy passed; GoW II's C17 runner and normal-card hashes
stayed unchanged. A GoW I window was opened without capture at the owner's
request for live audio/input evaluation. Listening, actual saves, physical
input, sustained speed, timing, full fidelity and campaign remain pending.
[M4 results and limits](gow1-m4.md), [evidence](../evidence/gow1-shared-runtime.json).

## Functional M4 closure, C18 and maintenance — November 10, 2026

M4 completes original initial functional integration: ARM64 GoW I, menu,
cinematic and ship gameplay on shared PS2 Web Recomp. The owner's later
choice supersedes the initial KIexster reference. Full per-game criteria
remain in the matrix; prolonged audio, actual GoW I saves, physical input,
timing and campaigns are not marked complete. [Next milestones](master-plan.md).

C18 fixes presentation tearing by selecting advertised Mailbox or FIFO.
Real Metal offers FIFO/Immediate; the baseline chose Immediate. Three
baseline failures reproduce the defect; six presentation and fifteen
acquisition cases pass. Independent review caught per-case resource cleanup;
the final Metal regression passed. Eight 640×480 images remained identical,
and both controls stopped at 3,540 frames / 17,402,911,353 cycles by the limit.
A 1,200-frame window took 20.52 s and consumed all PCM without starvation.
The user confirmed the line disappeared; the later normal session exited 0.

Existing PCSX2 v2.8.2 replayed a 210-field private GS dump with one held field
in Software/1×. UI capture was qualitative; F8 produced no internal PNG.
This is not an independent boot or IPU validation. No additional installation.
[Method](gs-vsync.md), [evidence](../evidence/gs-vsync.json).

Both canonical runners received C18. GoW I retained size/mtime for 137 EE/VU
source/object pairs. GoW II retained all 157 sources and object sizes, but
logged 19 recompilations; 74 object mtimes differ from the earlier inventory.
The cause is not established. Complete object hashing was interrupted with
exit 143 and is not a passed check. [Runner hashes/limits](RUNTIME_NOTES.md).

Four retired branches were preserved in a verified private bundle. Main's
post-PR-3 tree equals the old consolidated branch; the other retired branches
are its ancestors. PR #1 was closed as superseded; C13 remains withdrawn.
The new PT/EN guide documents responsibilities, caches, review and recoverable
cleanup without new subsystems. [Guide](development.md),
[maintenance record](../evidence/maintenance-2026-11-10.json).

Cleanup moved four clean reference checkouts, 31 old synthetic builds and
one failed/inactive GoW I build to Trash: 36 items, about 1,154.78 MiB
allocated. The destination was verified; this does not claim freed disk
space. Saves, active/warm builds, installed tools and game evidence remain
preserved. A slow auxiliary metadata copy was interrupted (130); complete
originals remain in the retired tree and the partial copy also went to
Trash. Final normal/native checks passed: ten Rust tests, fourteen Python
tests, snapshots, fmt/Clippy, EE/VU regressions and the integrated fixture.
The final Metal surface regression passed after review.

The final normal GoW I log shows `window closed` at 3,990 frames /
19,614,838,886 cycles. All 3,188,384 written PCM frames were consumed, but
one underrun, 44,576 concealed frames and 43 refill callbacks occurred.
Zero starvation applies to the 1,200-frame short control; the longer normal
session leaves GoW I audio open for M5/M6.

Final independent review approved without blockers: code, M4 scope, PT/EN,
logs and hashes checked; all 36 paths verified in Trash. Retired remote refs
are absent and fetch --prune removed stale tracking. repo_check.py passed
197 publication candidates. GoW II's normal-card hash still matches the
earlier value; GoW I has no real card yet.
