# Credits and code provenance

[Português (Brasil)](../credits.md) · **English**

PS2 Reloaded integrates and improves existing components to run GoW I and
GoW II natively. **The recompilation core and PS2 runtime come from PS2 Web
Recomp, by Samir Nuri and contributors.** The launcher reuses the portable
REA Launcher SDK core, by AkitaOnRails and contributors.

The preview packages reuse the PCSX2 GS and its native backends.
[PS2 Web Recomp](https://github.com/snuri00/ps2-web-recomp) ·
[REA Launcher SDK](https://github.com/akitaonrails/rea-launcher-sdk) ·
[PCSX2](https://github.com/PCSX2/pcsx2).

## Components used at execution

| Project and authorship | Responsibility here | Used version/revision | License |
|---|---|---|---|
| [PS2 Web Recomp — Samir Nuri / snuri00](https://github.com/snuri00/ps2-web-recomp/tree/e026b971324068773eed88bf502437de9e581b6b) | `eerecomp`, `vurecomp`, discovery/build pipeline; EE/VU, DMA, IOP, GS, SPU2 and IPU runtime; existing native host | `e026b971324068773eed88bf502437de9e581b6b` | MIT, with the IPU table BSD notice below |
| [PCSX2 GS — PCSX2 Dev Team and contributors](https://github.com/PCSX2/pcsx2/tree/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3) | GS, texture cache, shaders and Metal, Vulkan and Direct3D 12 backends for the preview | PCSX2 2.8.2, `fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3` | GPL-3.0-or-later |
| [PS2Float — PCSX2 Dev Team, GitHubProUser67 and contributors](https://github.com/GitHubProUser67/pcsx2/tree/0392a64e992ac3fa5445dbe484933616cb204674) | Scalar EE/ACC, DIV.S/SQRT.S/RSQRT.S, and VU1 EFU operations. Original Add/Sub, Booth, MAC composition, square-root/division and BitUtils | `0392a64e992ac3fa5445dbe484933616cb204674` | GPL-3.0-or-later |
| [microVU — PCSX2 Dev Team](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2/x86/microVU_Misc.h) | Coefficients for `ESIN` and all three arctangent instructions in the VU1 EFU | `fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3` | GPL-3.0-or-later |
| [REA Launcher SDK — AkitaOnRails and contributors](https://github.com/akitaonrails/rea-launcher-sdk/tree/ff00ab96b04789c6b92a2a54c75ad58315da1f2c) | Hashing, filesystem operations, paths, locks, logs and Rust test helpers | `ff00ab96b04789c6b92a2a54c75ad58315da1f2c` | MIT OR Apache-2.0 |
| [SDL2 — Sam Lantinga and contributors](https://github.com/libsdl-org/SDL/tree/5d249570393f7a37e037abf22cd6012a4cc56a71) | Window, events, keyboard/gamepad and audio output; local static build | 2.32.10, commit `5d249570393f7a37e037abf22cd6012a4cc56a71` | zlib |
| [wgpu-native — gfx-rs and contributors](https://github.com/gfx-rs/wgpu-native/tree/v29.0.1.1) | Graphics API for the legacy PS2 Web profile and experimental GS/wgpu integration | v29.0.1.1, SHA-256-verified ARM64 artifact | MIT OR Apache-2.0 |
| [Play! — Jean-Philip Desjardins and contributors](https://github.com/jpd002/Play-) | MPEG/IPU VLC tables already adapted and included by PS2 Web Recomp | `runtime/src/ipu/NOTICE` in the pinned PS2 Web revision | BSD-2-Clause |

Play! attribution follows code actually inherited by the runtime: upstream
identifies this origin in `runtime/src/ipu/tables.hpp` and `NOTICE`. The
[complete notice](../../licenses/ps2-web-recomp-Play-BSD-2-Clause.txt) is
preserved here alongside [Samir Nuri's MIT notice](../../licenses/ps2-web-recomp-MIT.txt).

The PS2 Web EE/VU tools translate original game logic into C++. The target
compiler produces the native executable, the PS2 Web runtime supplies PS2
devices, and the integration connects its SDL2 host to the PCSX2 GS. Rust
coordinates the process through the CLI and SDK. GoW I and II keep separate
generated code, receipts and saves.

## PS2 Reloaded contributions

- Rust CLI, game manifests, process integration/supervision, integrity
  receipts and persistent save locations.
- Audited general PS2 Web adaptations: AA1, PCRTC composition, texture
  precision, macOS queue/cadence, audio arithmetic/transport, input,
  persistence and synchronized presentation.
- Original synthetic fixtures/regressions, PT/EN documentation and records
  of per-title results and limits.

Adaptations under `patches/` apply to private build staging. The pins identify
the upstream source. The
[adaptation record](CONTRIBUTIONS.md) describes local changes, including the
withdrawn experiment. These contributions have not been submitted upstream.

Experimental component [`native/gs_wgpu`](../../native/gs_wgpu/README.en.md)
reuses **PCSX2 2.8.2 GS**, by the PCSX2 Dev Team and contributors. Frontend,
cache, selectors and shaders are theirs; mapping the GS interface to wgpu
and the host bridge are our adaptations, under GPL-3.0-or-later. The C42 host
reuses GS services and PS2 Web device/surface policy, retaining its runtime,
window/audio and each game's existing AOT. Rust/CMake organizes staging,
linking, provenance and cache for this experimental executable; it replaces
neither recompilers nor the GS frontend. The C44 codec and transport of
dimensions/MRU/age are ours; cache policy and data remain those of the reused GS.
The GS/wgpu trial used the original Metal backend as an independent control.
The preview selects the native GS backends by platform.
[Provenance](../../native/gs_wgpu/provenance.json)
and [verified scope](../evidence/gs-wgpu-assessment.json).

Candidate component [`native/spu2`](../../native/spu2/README.en.md) reuses
mixer, ADSR, interpolation, reverb, DMA and Freeze/Thaw from the same PCSX2
2.8.2 under GPL-3.0-or-later. Calculations are original; the PS2 Web IOP binding,
ADPCM/PCM state-history transport and Rust/CMake gates are ours. Only explicit
check targets select it; it is not the current game DSP.
[Pin and limits](../evidence/spu2-runtime-bridge.json).

## Windows GS build libraries

The preparer reuses original zlib (1.3.2, zlib), libpng (1.6.58, libpng-2.0),
libjpeg-turbo (3.2.0, IJG/BSD), FreeType (2.14.3, FTL/GPLv2 or later),
zstd (1.5.7, BSD/GPLv2), WebP (1.6.0, BSD) and DirectX-Headers
(1.619.1, MIT) sources. Authorship and notices remain in each project's
original files, copied to the dependency prefix. Exact versions, URLs,
hashes and notice paths are in `gs_windows` in
[pins.toml](../../third_party/pins.toml). These are graphics-component
dependencies; their isolated build does not qualify Windows GS or games.

## Development tools

Rust/Cargo and LLVM/Clang compile the CLI/native binaries. Python/Bash
coordinate the existing pipeline; CMake and Ninja manage C++ builds.
Gitleaks 8.30.1 scans for secrets before push and in CI. Rust packages are
identified individually in the Cargo inventory; Gitleaks and build tools
serve development tasks.

Native macOS packages redistribute CMake 4.1.3 and Ninja 1.13.0 from the
[scikit-build distributions](https://github.com/scikit-build), retaining
original notices. CMake retains BSD-3-Clause and component terms; its Python
distribution adds Apache-2.0. Ninja retains Apache-2.0, with contributions
from Ninja, Kitware and scikit-build; the installed binary reports
`1.13.0.git.kitware.jobserver-pipe-1`. Resources/licenses are verified through
`macos_build_tools` pins. These tools prepare builds and are not linked
into game executables.

[ps2autotests — unknownbrackets and contributors](https://github.com/unknownbrackets/ps2autotests/tree/97469ffbed8631277b94e28d01dabd702aa97ef3)
provides the hardware observations used by FPU control, MUL.S/MULA.S, DIV.S/SQRT.S/RSQRT.S
and DMA/VIF oracles. The CLIP, Q-latency and EFU tests reuse VU programs and the
original assembler to emit inputs on the host. Revisions/hashes are pinned in `pins.toml`
and oracle metadata; derived programs/expectations retain the
[ISC notice](../../licenses/ps2autotests-ISC.txt). This code is used only by
tests; it is not linked into game runners.

The RSQRT flag contract uses the hardware report by
[pstef and GitHubProUser67's confirmation in PCSX2](https://github.com/PCSX2/pcsx2/pull/12001#issuecomment-5074203305).
That report supports the C25 flag fixture. For numerical results, C45
incorporates an audited extraction of original PS2Float code under GPL in
[`native/ee_fpu/`](../../native/ee_fpu/README.en.md). Mathematics belongs to the
reused model; extraction, interface, staging and AOT/header binding are ours.
The component also reuses Add/Sub, the Booth product, MAC composition and
`common/BitUtils.h` helpers, preserving their original notices. Our runtime
carries ACC history through CPU, contexts and snapshots. New builds and `refresh-runtime`
use the unit; older cached runners remain runnable
until an explicit refresh.

The yaps2 Dev Team supplies published SCPH-90000 observations for the C47
numerical gate through two pinned ARMSX2 source files. We retain their
[GPL notice](../../licenses/yaps2-divunit-NOTICE.txt); extraction and EE
transport are our own. The authors' raw captures were not reaudited.

Revisions/artifacts: [pins](../../third_party/pins.toml) and [Cargo.lock](../../Cargo.lock).
On GitHub, `third_party/` contains the manifest; bootstrap obtains local
checkouts. [Code map](development.md) · [Licenses](../../THIRD_PARTY.en.md).

The root MIT license covers original contributions outside components with
specific licenses; `native/gs_wgpu/` and `native/ee_fpu/` use GPL-3.0-or-later. Component
licenses/notices retain their authorship and remain applicable. The macOS
candidate gathers notices for Rust crates resolved for ARM64; components
obtained by bootstrap retain their licenses. Other binaries/platforms require
their own inventory. Games/assets belong to
their respective rights holders and are not included in this repository.

The Linux GS/Vulkan component also reuses the original Vulkan backend.
GLSL→SPIR-V compilation uses [Shaderc v2023.2](https://github.com/google/shaderc/tree/69aead488f9761c3bf478deda5999549ffec2c28),
by the Shaderc Authors (Apache-2.0), with installed glslang (BSD) and SPIRV-Tools
(Apache-2.0). The C API is compiled unchanged; source selection, linking,
verification and host state codec are our integrations. Source/GLSL and
libraries participate in the build inventory. This is not a Linux game package.

The x86_64 GS helpers reuse Xbyak, by MITSUNARI Shigeo (BSD-3-Clause),
included in the same pinned PCSX2 source. Its
`3rdparty/xbyak/xbyak/COPYRIGHT` notice remains in the prepared tree.
