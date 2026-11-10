# God of War I — M4

[Português (Brasil)](../gow1-m4.md) · **English**

On **November 10, 2026**, the owner corrected the M4 direction: GoW I must
use the same base as GoW II, **PS2 Web Recomp → wgpu → Metal** on macOS.
PS2Recomp, KIexster and Waffle remain research references. Their ABI,
renderer, overrides and generated code are not imported into this integration.

## Shared path

`games/gow1.toml` selects experimental `ps2-web-recomp-native`. The CLI
identifies the ISO and invokes the same existing `port.sh`: extract the ELF,
recompile EE, discover indirect calls and record/compile VU microprograms.
Private staging applies the same general AA1, PCRTC, sampler, audio, input
and card-persistence corrections as GoW II. Upstream sources and ISO stay intact.

```sh
scripts/cargo.sh run --locked -p ps2-reloaded -- build "/games/God of War.iso"
scripts/cargo.sh run --locked -p ps2-reloaded -- verify gow1
scripts/cargo.sh run --locked -p ps2-reloaded -- run gow1
```

The titles share the compiler/runtime/renderer while keeping separate
recompiled EE/VU code, receipts and saves. GoW II success does not certify
GoW I boot, menu, gameplay or campaign. The cross-platform target uses Metal
on Mac and available wgpu backends elsewhere; Windows/Linux game execution
has not yet been validated in this project.

## Initial M4 validation

The SCUS_973.99 ISO was read without modification. The build generated 103
EE units; initial exploration completed 3,600 Metal frames and compiled 316
VU entries. The next run recorded 167 additional programs. `compile-vu gow1`
expanded coverage to 500 entries, including 99 jump targets. The final
runner contains 137 C++ units and its Mach-O ARM64 header was checked.

A fresh boot ran **9,001 frames / 44,244,916,327 cycles**, Metal 1×, exit 0,
stopping with `frame limit reached`. Captures show New Game, the opening
cinematic and **ship gameplay with Kratos, enemies and HUD**. The private
9,000-frame snapshot also resumed for two inspection frames. No game code,
attributes or gameplay logic were changed.

CLI `run gow1 --headless --frames 2 --timeout 30` verified hashes, created
its execution copy and stopped at the limit on Metal. GoW II's C17 runner
and normal persistent-card hashes stayed unchanged. The GoW I window was
opened at the owner's request without capture for live evaluation.

Ten Rust tests, fourteen Python tests, fmt and Clippy passed. GoW I listening,
actual game save/load, physical input, sustained speed, timing, full fidelity
and campaign remain pending. The 76.92-second headless capture run is not a
benchmark or proof of 60 FPS. [Sanitized evidence](../evidence/gow1-shared-runtime.json).

The restricted no-GPU attempt was interrupted. An invalid initial snapshot
argument and a first capture without its directory supplied no valid visual
evidence; the corrected 9,001-frame run fixed the harness. Sources, ISO,
generated code, images, logs, snapshots and cards remain private in `.work/`.

## Historical probe, retired as an integration path

Before this decision, an independent probe compiled only the PS2Recomp
`c5a9d02573410a2085a4b4b831b0b68ba3515440` GS context with KIexster
`2d3c91dc173727058073c267bbfb27b3dab703a1` adaptations. Its context failed
to load Linux EGL; native CGL reported OpenGL 4.1/GLSL 4.10 while that
backend used GLSL 4.30 and newer operations. The
[historical evidence](../evidence/gow1-platform.json) remains for traceability.

This describes the other reference, not a requirement of the original game
or chosen runtime. `probe-runtime` and its build dependencies were removed
from the CLI. M4 does not require an OpenGL upgrade, translation layer or
port of that renderer. Private GPL probe sources/binary retain their notices
and stay separate from the PS2 Web MIT runners. [Licenses](../../THIRD_PARTY.en.md).

## M4 closed — initial functional integration

Original M4 covers integration/runtime reuse and gameplay. The owner's later
shared-PS2-Web decision replaces KIexster as the integration component. That
scope is delivered: ARM64 build, menu, cinematic, ship gameplay, tests, logs
and CLI reproduction.

The owner also confirmed the horizontal line disappeared with C18, the
[general VSync correction](gs-vsync.md). The eleven acceptance criteria stay
separate: actual saves, physical input, prolonged listening/sync, independent
fidelity/timing and campaign remain in M5/M6 and are not marked passed.
[Updated plan](master-plan.md).
