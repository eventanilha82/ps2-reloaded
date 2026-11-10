# Technical audit and decisions

[Português: detailed audit](../research.md) · [Documentation](README.md)

Audit dates: November 4–5, 2026. The shortest verified path for GoW II on
Apple Silicon reuses **PS2 Web Recomp** and the portable **REA Launcher SDK**
core through a Rust CLI. On November 10 the owner selected the same base
for GoW I, with separately recompiled EE/VU code and saves. This supersedes
the separate PS2Recomp/KIexster adapter proposal; those remain references
without importing their ABI, renderer or overrides.

November 9 M3 update: the first real game save/fresh-menu-load cycle passed.
A selected review of the additional MIT reference `exoteric33/ps2-native-recomp`
found a reverb lead and synthetic overflow requiring separate validation;
no pin/runtime/code was imported. Its campaign report is not local evidence.
[M3 results](gow2-m3.md) · [reference scope](additional-upstreams.md).

| Component | Decision | Rationale |
|---|---|---|
| REA Launcher SDK | Reuse/adapt | Portable hashing, atomic writes, paths, locks and logs; no Win32/egui dependency in the CLI |
| PS2 Web Recomp | Reuse for GoW I and II | Existing eerecomp, vurecomp, native SDL/wgpu host and discovery pipeline; generated game code and saves stay separate |
| PS2Recomp/KIexster | Historical reference only | Its separate ABI/OpenGL path is not used for the owner-selected GoW I integration |
| Graphics and audio | Existing runtime | GS/raster/WGSL, IOP/SPU2 and SDL; general missing functionality fixed locally |
| Input and saves | Reuse/adapt | Existing SDL/SIO2, persistent paths outside staging and SDK-style whole-file card commit; eight storage cases and first real save/fresh-menu-load cycle passed; later points pending |
| Rust bridge | Implement glue only | Identity, manifests, supervised process execution, integrity and receipts |
| PCSX2 | Reference only | Independent synthetic AA1 oracle; full state replay still pending |
| REA/Ghidra | Analysis tools | Use for a concrete reverse-engineering problem; no global installation or MCP changes |
| New MIPS/LLVM compiler or Metal renderer | Discard | Would duplicate available components without evidence of need |

## Platform and game evidence

The native build produced ARM64 recompiler tools/runtime with Apple Clang 21.
The owner's GoW II SCUS_974.81 ran menus, introduction and short combat on M4.
That local execution is distinct from upstream's Chrome demonstrations.
GoW I now has a local ARM64 build and observed initial ship gameplay;
upstream reports remain separate from this evidence.

The initial ELF generated 118 EE translation units; unit counts are not
function counts or compatibility scores. Missing VU programs were later
captured and compiled incrementally. Full indirect-entry/scene coverage,
campaign and timing remain unverified. GoW II has real save/menu-load
cycles at two points; GoW I still needs its own real save/load validation.

The manifest's BOOT2 candidates come from inspected references, including
PCSX2's pinned GameIndex. Serial recognition identifies a title, not a verified
revision. Unknown revisions remain explicitly experimental; hashes alone do
not establish compatibility.

## Research scope and licenses

The original inventory covers 22 requested repositories; six additional
sources were audited separately. Revisions, source hashes, branch/tag refs,
selected issues/PRs and releases are recorded in
[upstreams.json](../evidence/upstreams.json) and
[additional-upstreams.json](../evidence/additional-upstreams.json).
AA1/audio research selected 347 files/documents across 28 references;
this is not a review of all code or proof of universal superiority.
Build inputs are defined by `third_party/pins.toml`, not reference HEADs.

The current adapter/runtime base is MIT, with separate SDK/SDL/wgpu licenses.
PS2Recomp, KIexster and PCSX2 carry GPL obligations; no GPL runtime is merged
into the MIT GoW II product. The optional PCSX2 tool runs privately/separately
on original synthetic inputs. Shipwright had no verified root license in
the audited revision and contributes no code. See
[third-party notices](../../THIRD_PARTY.en.md).

Native adaptations address SDL2 Metal attachment, C++20, pinned wgpu-native,
Bash 3.2 portability, CMake quoting and development signing. Python/Bash build
tools are retained to reuse discovery instead of implementing a second compiler.
The game logic stays original; a visually plausible rewritten game would not
establish behavioral equivalence.

## Reproduced issues and remaining uncertainty

Full SDL/source reads and some Git status operations blocked during local
investigation. Bounded reads succeeded; the filesystem cause was not proven.
Normal bootstrap checks revisions/artifact hashes. Optional
`python3 scripts/fetch_upstreams.py --verify-sources` audits every source blob;
the bridge still refuses tracked runtime modifications before building.
Owned stuck diagnostics were terminated without resetting Git or global settings.

Taskgated rejected some local executables despite on-disk signature checks.
Fresh-inode copies, local ad hoc signatures and backups are reproduced in the
workspace. This is not distribution signing or a system security change.

General AA1, PCRTC composition, texture-filter precision, SPU2 overflow,
callback transport, queue wakeups and native cadence have separate evidence
and limits. C1–C18 are recorded;
C13 is withdrawn and the others remain local contribution drafts.
See [AA1/audio](aa1-audio-research.md), [native cadence](native-cadence.md) and
[memory cards](memory-cards.md), [GS composition](gs-pcrtc.md),
[texture sampling](gs-texture-filter.md) and current
[compatibility](compatibility.md).
Preserve simple integration and raise quality
through measured, general fixes rather than game-specific conditions.

The already-installed official PCSX2 v2.8.2 supplied independent post-merge
engine screenshots and 4,096 original UV/STQ texture samples. No new PCSX2
was installed or compiled, and none is linked into the product. Full replay
and campaign validation remain pending.

C17 corrects composition and release of scripted sticks in the existing input stage. Twenty real-parser/SIO2 checks reproduce thirteen baseline mismatches and pass with the candidate; [method](input.md) and local contribution draft C17.

## M4 platform gate — November 10, 2026

The separate PS2Recomp `c5a9d025...` / KIexster `2d3c91dc...` base is now
pinned. Rust stages all 40 ordered patches without executing PowerShell and
compiles only the unchanged upstream GS context. It fails on missing Linux
EGL; Mac CGL reports OpenGL 4.1/GLSL 4.10 against backend shaders using 4.30.
The [M4 gate](gow1-m4.md) is not a game runner or gameplay validation. Staging
does not approve all upstream overrides/clock changes for future integration.

The compiled GS source retains its GPL-3.0 notice and LightVelox origin
`ac9efa070638ad3b3accd284de6f898d5ab271d1`. The current
[Waffle README](https://github.com/Waffle565/God-Of-War-Native-Port#credits-and-license)
states that its runtime branch retains GPL-3.0. No GPL renderer code is
linked into the GoW II runner or Rust CLI. [Notices](../../THIRD_PARTY.en.md).

## Owner-corrected direction — November 10, 2026

GoW I must reuse **PS2 Web Recomp → wgpu → Metal**, the base that worked
with GoW II. This supersedes the earlier PS2Recomp/KIexster selection and
OpenGL-layer investigation. Its original ELF is recompiled with the chosen
`eerecomp`; no generated ABI is mixed. The pipeline, general fixes and
renderer are shared while generated code, receipts and saves remain per title.
The former probe/build pins were removed; historical evidence stays intact.

The current [exoteric33/ps2-native-recomp README](https://github.com/exoteric33/ps2-native-recomp)
reports GoW I among tested titles in the PS2 Web family. This is a feasibility
lead, not local validation or a reason to change the pin. The first local
shared-base build/exploration reached 3,600 Metal frames without importing
reference code. [M4 result](gow1-m4.md).

## Functional M4 closure and C18 — November 10, 2026

GoW I's final control reached initial gameplay in 9,001 frames with 500 VU
entries. This completes the original functional integration scope; full
per-game acceptance remains in the matrix. [Updated plan](master-plan.md).
C18 fixes the observed horizontal tear by preferring advertised Mailbox or
FIFO over Immediate. Six regressions, identical internal images/cycles and
user confirmation support the fix. Installed PCSX2 supplied qualitative
native-output GS replay, not decoder certification. [Method](gs-vsync.md).
No code was imported from the historical alternative runtime.
