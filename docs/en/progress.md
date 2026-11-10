# Engineering status

[Português (Brasil)](../progress.md) · **English**

Current checkpoint: November 10, 2026. Design belongs to technical pages,
numerical evidence to `../evidence/`, and detailed history to Git/private state.

| Area | Status |
|---|---|
| M4 | Initial functional integration complete: ARM64 GoW I, menu/cinematic and ship gameplay on the shared base |
| GoW II | Two encounters and real Bathhouse/Palace saves; progression to Eastern Ramparts entrance |
| Graphics | General AA1, PCRTC, sampling and VSync in the existing runtime |
| Audio | GoW II listening confirmed clean; final 9,001-frame GoW I control without PCM starvation |
| Input | Keyboard/scripts with SIO2 regressions; replacement controller pending |
| Next | M5 per-game/differential validation, then M6 resolution/performance and M7 distribution |

## Technical checkpoint

- C18 selects advertised Mailbox or FIFO; the user confirmed the cinematic
  tear disappeared. Internal images and cycles were preserved.
- Normal/native checks and synthetic Metal integration passed, followed
  by final audio regressions and ThreadSanitizer. Independent review
  approved C18/C19, documentation, results and deployed hashes.
- C19 signals EOF at producer completion and publishes final PCM before
  recognizing EOF. Baseline fails with slow UI; the fix drains all frames.
  The final GoW I control stopped at 9,001 frames, exit 0, in 150.91 s;
  all 7,197,184 PCM frames consumed, no underrun/concealment/refill. The
  original shortage has no conclusive causal attribution; extended coverage
  and AV sync remain in the matrix.

- Refresh reuses AOT sources and preserves saves. GoW II partially recompiled
  objects; size/mtime checks are not claimed as content hashes.
- Retired branches have a verified private bundle; unused artifacts went
  to Trash with an inventory. Saves, installed tools and active builds preserved.
- Credits identify PS2 Web/SDK/SDL/wgpu and inherited Play! IPU tables;
  authorship notices remain preserved.

Evidence: [M4](../evidence/gow1-shared-runtime.json),
[C18](../evidence/gs-vsync.json), [maintenance](../evidence/maintenance-2026-11-10.json).
[Compatibility](compatibility.md) · [Plan](master-plan.md) ·
[Rendering](rendering.md) · [Audio/cadence](audio-timing.md).

[C19 and final control](../evidence/audio-shutdown.json).

Native macOS fullscreen in GoW I: the user confirmed entering/exiting with ⌃⌘F.
[Evidence and scope](../evidence/macos-fullscreen.json).
