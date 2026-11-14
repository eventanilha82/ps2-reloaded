# Performance

[Português (Brasil)](../performance.md) · **English**

## Warm execution

The game uses its existing C++ AOT executable. Normal startup neither
translates MIPS nor recompiles VU. The Rust launcher checks the ISO, ELF and
runner before starting the process; full-file reads are preparation time.
`refresh-runtime` rebuilds invalidated dependencies and regenerates EE when
the generator revision changes. Saves live outside this cache.

Bootstrap and `script/build_and_run.sh` use the Rust release profile by default.
Checks retain the development profile; `--debug` in the script opens the
development build in LLDB. Release preserves the same SHA-256, receipt,
architecture and process-supervision checks.

In the initial Apple M4 measurement, `verify` fell from about 64 s to 4 s for
each title. This is one paired pass per game, with uncontrolled OS file cache.
It measures neither compilation, FPS nor time to gameplay.
[Values, commands and limits](../evidence/launcher-profile.json).

## Game profiling

Measure the final path with UI, GS consumer and audio active. Frame capture,
dummy audio, disabled GS and `PS2_TIME` change work or scheduling; they serve
separate diagnostics. Record scene, runner, scale, backend, frame times,
CPU/GPU/VU work and audio failures. Window FPS and clean listening do not
establish timing equivalence with PS2.

## Resolution

Internal scale multiplies the GS raster; window size and HiDPI concern
presentation. Record actual pixels: a 4K window does not establish internal
4K. The measured GoW I/II segments produce 512×448 scanout at 1×; other
modes/scenes may change that size. 2×/3× and the 4K target need their own
game validation, GPU-memory checks and sustained-performance measurements.

[Rendering](rendering.md) · [Audio/cadence](audio-timing.md) ·
[M5–M7 plan](master-plan.md).
