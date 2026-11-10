# God of War I — M4

[Português (Brasil)](../gow1-m4.md) · **English**

GoW I work started at the user's request on **November 10, 2026**. Gameplay
integration remains pending. A reproducible Rust CLI platform probe now
exists; GoW II results do not validate this separate ABI.

```sh
scripts/cargo.sh run --locked -p ps2-reloaded -- probe-runtime gow1
```

The command requires the pinned checkouts prepared by bootstrap or
`scripts/fetch_upstreams.py`. It archives immutable Git objects for
PS2Recomp `c5a9d02573410a2085a4b4b831b0b68ba3515440` and KIexster
`2d3c91dc173727058073c267bbfb27b3dab703a1`, applies all 40 adaptations in
`scripts/compilar.ps1` order and compiles only the unchanged upstream GS
context with an original diagnostic entry point. It does not execute the
PowerShell build script, compile the game, extract assets, open gameplay or
write cards. Original checkouts remain intact; sources, the GPL probe binary
and reports stay private.

## Reproduced M4 blocker

The probe executable is ARM64 Mach-O. Upstream `GSGL::Context::Create`
returned `EGL unavailable (libEGL.so.1)`: its non-Windows path loads Linux
EGL. A separate native CGL query returned Apple M4, OpenGL
`4.1 Metal - 91.7`, GLSL `4.10`. The upstream backend uses
`#version 430 core` shaders and newer storage/barrier functions.

The CLI writes `report.json`, reports `context_available: false` and exits
with an error. This is the expected failing platform gate, not a successful
game boot. Complete EE/VU/IOP compilation and portability remain untested.
[Sanitized evidence](../evidence/gow1-platform.json).

The first private staging attempt was excluded: Git discovered the outer
repository and skipped patch paths despite exit 0. The permanent command
isolates repository discovery with `GIT_CEILING_DIRECTORIES`, verifies creation
of the context and records all patch and compiled-source SHA-256 values.
An end-to-end CLI run reproduced the graphics failure.

## Required next work

Adapt an existing backend to macOS graphics APIs while preserving GS
results, before integrating the GoW I runner. Lowering the shader-version
number does not provide missing operations. The runtimes remain separate;
the GoW I manifest still refuses game builds. No menu, audio, save or
gameplay success is claimed.

PS2Recomp/KIexster and derived GS sources retain GPL-3.0 and their notices.
They link only into the private probe, not into the Rust CLI or GoW II
runner. Future distribution requires applicable notices and corresponding
source. [Components and licenses](../../THIRD_PARTY.en.md).
