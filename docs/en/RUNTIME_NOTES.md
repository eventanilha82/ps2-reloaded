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
