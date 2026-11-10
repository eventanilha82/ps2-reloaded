# Synchronized presentation — C18

[Português (Brasil)](../gs-vsync.md) · **English**

On November 10, 2026, the owner noticed a horizontal split during Kratos's
opening fall in GoW I. Presentation selected Immediate when Metal exposed
FIFO and Immediate. This mode can swap images during display scanout,
producing tearing.

The general policy now prefers Mailbox when advertised and otherwise uses
FIFO. Both synchronize whole-frame presentation; Immediate and FIFO Relaxed
are never selected. This remains an audited adaptation of the existing PS2
Web renderer, shared by the games. It is our correction and has not been
submitted upstream.

## Evidence

- Actual pinned Metal/wgpu-native capabilities expose FIFO and Immediate;
  the previous algorithm chose Immediate. The corrected M4 runner reports
  `presentation: fifo (vsync)`.
- Six capability scenarios exercise real `attach_surface` code with a fake
  surface boundary and real shaders/GPU. The baseline fails three; the fix
  passes all six. The previous fifteen acquisition/recovery cases still pass.
- Identical cinematic snapshots advanced 240 frames before/after. Eight
  640×480 captures match byte for byte; both stop at 3,540 frames /
  17,402,911,353 cycles. Internal images/cycles are unchanged; this policy
  acts at presentation to the monitor.
- A 1,200-frame window run without capture stopped at its limit in 20.52 s.
  All 960,032 written PCM frames were consumed, with zero underruns,
  concealment, refills or write stalls.
- The owner confirmed **the line disappeared** with synchronized presentation.
  A normal unlimited session was then opened for the complete cinematic.

The existing PCSX2 v2.8.2 replayed a private 210-field GS dump with one held
field, Software 640×480/1×. UI comparison was qualitative: a UI screenshot
was observed but F8 produced no internal PNG. The dump begins at native
runtime output, so this compares GS/PCRTC rather than an independent game
boot or IPU decoder. No other PCSX2 version was installed or compiled.

Normal checks and synthetic Metal integration passed. This does not certify
all monitor rates, latency, VRR, Windows/Linux or campaign. FIFO can add
presentation waiting/latency; Mailbox can drop intermediate presentations.
The game clock is unchanged.

[Sanitized evidence](../evidence/gs-vsync.json) · [Contribution drafts](CONTRIBUTIONS.md).
Reference: [wgpu presentation modes](https://docs.rs/wgpu/latest/wgpu/enum.PresentMode.html).

The later normal session stopped by `window closed` at 3,990 frames /
19,614,838,886 cycles, exit 0. It consumed all 3,188,384 written PCM frames,
but recorded one underrun, 44,576 concealed frames and 43 refill callbacks.
This longer session does not repeat the short control's zero-starvation
result; complete GoW I audio remains open.
