# Native runtime checks

[Português (Brasil)](../RUNTIME_NOTES.md) · [Documentation](README.md)

Native CLI phase, Apple M4/macOS 27.0, November 5, 2026. Win32/Wine template
tests do not validate this platform.
Dated updates below identify the runner used for each result.

## God of War II SCUS_974.81

Runner: `08a9bc7bbe3a96bcc39ad92acda134df8c37cea956fe74f1b0c5d4f37fd4cd7a`.
Internal scale 1×; stereo 48 kHz; ISO read-only; private test cards.

| Path | Observed result |
|---|---|
| Frame limit | 900 combat/1,800 movie frames; terminal reason checked, process reaped |
| Audio in these clips | All 720,000/1,440,032 stereo frames consumed, zero PCM shortages |
| Minimize/restore | Two private pairs: worker zero shortages, UI path two each |
| Resize | Final host probe changed 800×600 → 960×720 in a real window |
| SDL close | SDL_QUIT injected into real poller; `window closed`, all 148,000 PCM frames drained, process reaped |
| OS close button | Physical click not performed; above covers SDL event and shutdown |
| Runtime refresh | Integrity verified; 157 sources/157 objects retained size/mtime; previous runner retained |
| Tutorial | Internal frame 9,902 at 512×448 byte-identical to previous result |
| Processes | Sixteen recorded test PIDs no longer existed at final inspection |

Listening, prolonged sync, in-game Quit, physical controller, fullscreen,
save→close→reopen→load, suspend/resume, multiple monitors and campaign remain
pending. No real persistent card existed for comparison. Ad hoc signatures
are development-only; packaging/notarization is unverified.

Synthetic Metal integration passed without commercial data: Exit, source/save
preservation, tamper refusal, incremental VU, GS, audio and concurrency regressions.
See [native cadence](native-cadence.md) and shared
[synthetic](../evidence/native-smoke.json)/[game metadata](../evidence/native-cadence.json).

## God of War I

Same PS2 Web Recomp → wgpu → Metal base as GoW II. ARM64 build, menu,
cinematic and first ship gameplay ran. Audio, saves, physical input, full
fidelity, timing and campaign need title-specific validation; [M4](gow1-m4.md).

## Persistence update C12

Current runner:
`0043705b1faacbfa422b9f45fe78e545cb7b3256d93d8a7ea7a9a1f12a785ba4`.
The 157 EE/VU source/object pairs retained size/mtime, with a runner backup.
Eight real-SIO2/filesystem cases and integrated Metal checks passed; six
failures were reproduced on the base. Persistent saves were still empty;
game probes use another private card. A 1,800-frame combat clip on this
runner consumed all 1,440,000 stereo frames with zero PCM shortages.
Listening/sync and actual game saving remain pending. The preceding table's
other window/movie results belong to its previous runner hash.
See [memory cards](memory-cards.md).

## PCRTC update C15 — November 6, 2026

Runner `59414ee8ddfb2e2e1f177db974b0028811d7d3540906dd211caf686c58cb1c60`.
Refresh/verify passed; 157 EE/VU pairs kept size/mtime and saves stayed empty.
C14/C15 deployed, original blit preserved. Internal tutorial: 512×448,
frame 9,902; both builds stopped at 9,906 with equal cycles. Combat: 900
frames, Metal window, no capture, SDL dummy; all 720,000 PCM frames consumed,
zero shortages, stop at 12,900 confirmed and process reaped. Median counter
56.9/s on both; neither unique-image FPS nor physical listening.
[Evidence and limits](gs-pcrtc.md).

## Texture precision C16 — November 7, 2026

Runner `bf746e208d1331522c3b0c805e13f9cd8b404593b9302ae1d860ed0cf1ddbf32`.
Normal/native checks, full Metal integration and integrated point/AA1 tests
passed. `verify gow2` checked ISO, ELF and executable; the first attempt
timed out at 30 s and was reaped, the second passed within a 180 s limit.
Refresh preserved size/mtime of all 157 EE/VU pairs, updated a valid receipt and preserved
persistent saves, still empty. The C15 backup stays private.

Internal Metal 1× capture: frame 9,902 at 512×448, byte-identical to the
candidate. Terminal frame limit: 9,906, 48,693,531,739 cycles, process reaped.
Compared after composition against the already-installed PCSX2;
[method and limits](gs-texture-filter.md). Motion, FFMD=1, campaign and the
actual save→close→reopen→load cycle remain unverified.

No-capture combat pair, Metal window and SDL dummy: 900 frames per build,
both stopped at 12,900 and 63,409,652,408 cycles, processes reaped.
Median counters: C15 58.9/s, C16 58.8/s; all 720,000 PCM frames consumed per
run, zero shortages. Short sample with different startup/cache conditions;
neither physical listening nor a statistical benchmark.

## Scripted input C17 — November 7, 2026

Runner `faebdb848f01e9dcc970c321ea32f65c05c195285157f5996474ab4aa8234be0`.
Normal/native checks and full Metal integration passed. Twenty real-parser/
input/SIO2 checks: thirteen baseline mismatches, zero with the fix. Refresh
and `verify gow2` passed; all 157 EE/VU pairs retained size/mtime, with C16
backup and saves preserved. Persistent saves were still empty. Physical
input and snapshot format are unchanged. Navigation to a save point uses
a private card; actual persistence remains pending until saving and menu
loading in a new process complete. [Method and limits](input.md).

## Save point and long session — November 9, 2026

The same C17 runner completed the first Colossus and reached Rhodes Bathhouse.
Original-game saving and fresh-process menu loading without a snapshot passed
on a test card and at the normal persistent path. The Rust CLI also used the
persistent card and stopped at 300 frames. No existing save was replaced.
Post-load progression reached the wall climb after the Colossus foot event;
the second fight remains pending.

Continuous control from Load: 21,811 frames without restoring a snapshot,
identical frame 21,600 and the same 107,208,469,263 cycles as the assisted
route. Frame-limit stop; not independent timing or campaign certification.

On an isolated copy, overwriting slot 1 and fresh-menu loading also passed
(0:09:59 → 0:10:07); the normal card stayed untouched. Other save points,
multiple slots and interruption during saving remain unverified.

SDL/Metal without capture: 36,001 frames, 601.06 seconds, 28,800,800 PCM frames
written and consumed, zero shortages/concealment/write stalls, final queue zero.
Stationary ambient/guard scene; not listening, sustained combat or AV-sync
certification. Visibility was not verified: the Mac was locked at the later
attempt to operate the existing PCSX2 v2.8.2. Its private BIOS/card/settings
copies reached the supervisor's 600-second deadline, without interoperability
or visual validation. Original files remain intact.

Runner/card/BIOS hashes rechecked. No additional PCSX2 version installed.
Replacement controller, SPU2 reverb, timing and campaign remain open.
[Method, evidence and limits](gow2-m3.md).

## Reference resumption and listening — November 9, 2026

Later native session: the user confirmed clean cinematics/screen audio;
all 9,414,912 PCM frames were consumed without shortage, without frame capture.
Normal `window closed` stop: 11,772 frames, 57,865,839,089 cycles, exit 0.

After manual unlocking, the native card copy loaded through the installed
PCSX2 v2.8.2 menu. The game wrote an empty second slot; fresh native processes
loaded slots 2 and 1 without snapshots. The normal persistent card was
preserved; validation covers two slots at the first save point. The same
slot's calendar differs by nine hours with unmatched regional settings.

Traversal replay is prepared but unexecuted: the Mac locked again before
opening it. The supervisor ended the last reference session at 1,800 seconds.
This does not prove timing, graphics, physics or additional progression.
[Current record and scope](gow2-m3.md).

Later progression: wall climb completed and second fight reached through
normal input on the same C17, including hook traversal and magic. Nine Metal
runs stopped at their requested limits; a no-WebGPU-adapter attempt timed
out in software fallback and was excluded. Private snapshots/captures;
no listening or benchmark. Fight completion, the next save point and
independent comparison remain pending. [Record](progress.md).

After another manual unlock, the `.p2m2` replay with 361 declared frames ran
in the installed PCSX2 and reached the same Bathhouse platform as the native
run. Qualitative check with numerically unaligned snapshots; not timing or
exact-frame image proof. Normal reference shutdown, exit 0, 448.08-second
session. [Method](differential-testing.md).

Later control without restoring snapshots: Load menu → second fight,
25,711 frames, 126,377,764,712 cycles, frame-limit stop, exit 0. Frame 25,200
matched the assisted route, with identical terminal cycles. Local consistency,
not independent timing certification or fight completion.

## Second fight and Palace save — November 9, 2026

The same C17 completed the second Colossus encounter, both QTEs and L1/R1
escape. Load → Rhodes Palace entrance also passed without snapshots:
42,681 frames, 209,788,868,562 cycles, requested limit, exit 0. Native final
captures matched; this does not certify independent timing. The next save,
Rhodes Palace / Normal / 0:23:25, was written to an empty slot of a private
copy and loaded on fresh boot. Original slot 1 also reloaded; both reads
preserved the hash. The normal card remained untouched. No new listening,
benchmark or runtime change occurred. M3 and the campaign remain open.
[Evidence and scope](gow2-m3.md).

## Consolidated M3 and GoW I gate — November 10, 2026

GoW II: a fresh Palace-save-to-beam-entry boot ran without snapshots for
35,421 frames / 174,104,558,266 cycles on Metal, stopping at the requested
limit. Image/cycles matched the assisted route; the card stayed unchanged.
Installed PCSX2 processed the longer replay; numerical alignment and a final
frame comparison remain absent. [M3 results and limits](gow2-m3.md).

GoW I: the previous PS2Recomp/KIexster reference probe found the EGL/GLSL
blocker. The owner then corrected the direction to GoW II's same PS2 Web
Recomp → wgpu → Metal base. The probe was removed from the CLI/build pins;
its result remains historical. The shared base compiled an ARM64 runner and
explored 3,600 Metal frames to the limit, capturing/compiling 316 VU entries.
[M4 integration](gow1-m4.md).

`scripts/check.sh --native` and `PS2_GS=off python3 scripts/native_smoke.py --gpu`
passed, including synthetic Metal comparisons. Campaign, prolonged listening,
physical input and complete scene/timing equivalence remain unverified.

## Consolidated C18 and M4 status — November 10, 2026

M4 is complete for initial functional GoW I integration: 137 C++ units,
500 VU entries, menu/cinematic/gameplay and a 9,001-frame Metal control.
Full acceptance remains open per game.

C18 is deployed to canonical runners: GoW I
`993e7b104e47b8906a5df39d1a03ca9459353df8fe7e493417a7055ddb3c0cde`;
GoW II `62b9ec8f98213126dd9a477461b30ddbf3c296ceefaea46350ec3b6330d115af`.
GoW I's 137 source/object pairs retained size/mtime. GoW II retained all 157
sources and object sizes; its log records 19 EE/VU compile steps, while 74
object mtimes differ from the earlier inventory. That difference has no
established cause; complete object-content hashing was not completed.
Runtime refresh did not rewrite persistent saves.

Six presentation and fifteen acquisition cases passed on Metal, including
final test-resource cleanup. Cinematic controls stopped at the limit with
matching images/cycles. A 1,200-frame window consumed all 960,032 PCM frames
without starvation. The user confirmed the tear disappeared; the subsequent
normal session exited with code 0. [C18](gs-vsync.md),
[evidence](../evidence/gs-vsync.json), [next milestones](master-plan.md).
