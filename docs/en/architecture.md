# Architecture

[Português (Brasil)](../architecture.md) · [Documentation](README.md)

```mermaid
flowchart TD
  CLI[Rust CLI] --> SDK[REA SDK: hashing, paths, locks, atomic writes, logs]
  CLI --> Manifest[Per-game TOML manifest]
  CLI --> Bridge[Runtime bridge]
  Bridge --> Inspect[Existing ISO reader with bounded validation]
  Bridge --> Port[Upstream pipeline in private staging]
  Port --> EE[eerecomp: R5900 to C++]
  Port --> VU[vurecomp: recorded microprograms]
  EE --> Native[Clang: native ARM64 runner]
  VU --> Native
  Native --> Runtime[Existing EE, VU, DMA, IOP, GS and SPU2 runtime]
  Runtime --> Host[SDL2 and wgpu-native / Metal]
```

Three crates separate responsibilities: `game-manifest` describes titles;
`runtime-bridge` prepares and supervises existing tools; `launcher` exposes
the CLI. The process interface is the runtime contract. Rust does not
implement another MIPS compiler, emulator, renderer or game engine.

`inspect` reuses upstream `scripts/disc.py` with bounded reads and JSON output.
SDK helpers implement hashing, atomic filesystem operations, path separation,
instance locks and logs. Win32 and egui are outside the current CLI build.

Private staging refers to pinned sources and applies exact-preimage patches.
Changes cover shell portability, shader quoting, syscall Exit, GS/AA1, queue
wakeups, SPU2 arithmetic, input and the SDL host. Upstream checkouts stay clean;
commercial inputs, EE/VU code and assets are not patched. Drafts explain each
fix in [CONTRIBUTIONS](CONTRIBUTIONS.md).

The upstream pipeline still discovers indirect entries, SNR2/XFF2 modules,
overlays and VU programs. Duplicating it in Rust would create two pipelines.
The project's explicit reuse requirement therefore keeps Python/Bash as
build/analysis dependencies. The compiled game runs natively without Wine,
Emscripten or PCSX2.

The v1 receipt records ISO/ELF/runner hashes, SDK/runtime revisions, host,
paths and exploration stop reason. It is atomically installed after a
successful build; failures retain the previous receipt and diagnostics.
`verify` rechecks hashes and native architecture, not game compatibility.

Saves live outside staging, indexed by title and ELF hash. Build/run share
a per-game lock. The Rust supervisor waits for and reaps its process group.
The upstream native VU worker is a separate runtime lifecycle detail.
State/receipt format changes after a release require tested migration.

## Warm AOT and resolution

`build` translates and compiles the game. `compile-vu` extends VU coverage;
`refresh-runtime` rebuilds changed runtime dependencies and relinks existing
EE/VU objects. `run` loads the ready executable. Startup still includes hashes,
loading and GPU pipeline creation; it does not translate the game every time.

Rust/REA SDK can select, validate and persist configuration. The existing
GS/wgpu backend performs rasterization, texture sampling and presentation.
SDK resolution types/UI helpers exist but that UI is not integrated here.

The runtime exposes `PS2_SCALE` 1–3 without recompiling the game. Normal CLI
execution stays at 1×. A private 2× trial improved the tutorial but lost speed
and audio stability. Internal 4K requires measured backend limits, internal
dimensions, correct aspect ratio, cadence and audio, plus Rust configuration.
PCSX2's FPS/VPS/speed and GS cost separation are measurement references.

By the owner's explicit November 10 decision, GoW I uses the same PS2 Web
Recomp → wgpu → Metal pipeline as GoW II. Recompiled code, receipts, locks
and cards stay per title; general runtime corrections are shared. The former
PS2Recomp/KIexster OpenGL probe remains historical evidence without importing
its ABI, renderer or overrides; [M4](gow1-m4.md). Linux/Windows game execution
and distribution packaging remain future work.
