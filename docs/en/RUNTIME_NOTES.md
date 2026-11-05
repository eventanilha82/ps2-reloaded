# Native runtime checks

[Português (Brasil)](../RUNTIME_NOTES.md) · [Documentation](README.md)

Native CLI phase, Apple M4/macOS 27.0, November 5, 2026. Win32/Wine template
tests do not validate this platform.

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

Adapter pending. GoW II results do not certify its different ABI/runtime.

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
