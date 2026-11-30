# Components and licenses

[Português (Brasil)](THIRD_PARTY.md) · **English**

The recompilation core and PS2 runtime come from **PS2 Web Recomp**, by
**Samir Nuri**. PS2 Reloaded integrates this foundation with a Rust launcher
and maintains audited general adaptations. [Credits and responsibilities](docs/en/credits.md).

| Used component | License | Role and source |
|---|---|---|
| PS2 Web Recomp — Samir Nuri | MIT | Recompilers, runtime, host and scripts; [pinned source](https://github.com/snuri00/ps2-web-recomp/tree/e026b971324068773eed88bf502437de9e581b6b), [preserved notice](licenses/ps2-web-recomp-MIT.txt) |
| PS2Float — PCSX2 Dev Team, GitHubProUser67 and contributors | GPL-3.0-or-later | EE/ACC arithmetic, DIV.S/SQRT.S/RSQRT.S, and VU1 EFU operations. Bootstrap verifies the [pinned source](https://github.com/GitHubProUser67/pcsx2/tree/0392a64e992ac3fa5445dbe484933616cb204674) files. [Adapter and terms](native/ee_fpu/README.en.md) |
| microVU — PCSX2 Dev Team | GPL-3.0-or-later | Coefficients for `ESIN` and all three VU1 arctangent instructions in the runtime. [Pinned source](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2/x86/microVU_Misc.h) · [Terms](native/ee_fpu/COPYING.GPLv3) |
| Play! — Jean-Philip Desjardins | BSD-2-Clause | MPEG/IPU VLC tables inherited through PS2 Web; [preserved notice](licenses/ps2-web-recomp-Play-BSD-2-Clause.txt) |
| REA Launcher SDK — AkitaOnRails and contributors | MIT OR Apache-2.0 | Portable Rust core; [pinned source and licenses](https://github.com/akitaonrails/rea-launcher-sdk/tree/ff00ab96b04789c6b92a2a54c75ad58315da1f2c) |
| SDL2 2.32.10 — Sam Lantinga and contributors | zlib | Window, input and audio; [license at used revision](https://github.com/libsdl-org/SDL/blob/5d249570393f7a37e037abf22cd6012a4cc56a71/LICENSE.txt) |
| wgpu-native v29.0.1.1 — gfx-rs and contributors | MIT OR Apache-2.0 | Native graphics API/Metal; [sources and licenses](https://github.com/gfx-rs/wgpu-native/tree/v29.0.1.1) |
| CMake 4.1.3 | BSD-3-Clause and component notices | Included in native Mac packages with resources/notices; [licensing](https://cmake.org/licensing/) |
| Ninja 1.13.0 | Apache-2.0 | scikit-build/Kitware distribution included in Mac packages; [source](https://github.com/scikit-build/ninja-python-distributions) |
| Gitleaks 8.30.1 | MIT | Pre-push/CI scanner; [source](https://github.com/gitleaks/gitleaks/tree/v8.30.1) |
| Rust crates | Per package | Direct/transitive dependencies pinned in [Cargo.lock](Cargo.lock) |
| ps2autotests — unknownbrackets and contributors | ISC | Published FCR, DIV.S, SQRT.S, RSQRT.S and VIF0/VIF1 observations; CLIP programs/observations and assembler used only in tests; [pinned revision](https://github.com/unknownbrackets/ps2autotests/tree/97469ffbed8631277b94e28d01dabd702aa97ef3), [preserved notice](licenses/ps2autotests-ISC.txt) |
| EE unit observations — yaps2 Dev Team | GPL-3.0-or-later | Published console numeric columns used only by tests; [pinned sources in ARMSX2](https://github.com/ARMSX2/ARMSX2/tree/2d73c39f03e8ab515c36f4a9b0f91f0db79ca0e7/tests/ctest/core/recompilers), [notice](licenses/yaps2-divunit-NOTICE.txt), [extraction](scripts/emit_fpu_divunit.py) |
| PCSX2 — PCSX2 Dev Team and contributors | GPL-3.0-or-later | GS 2.8.2 reused in proofs and as the basis of experimental component [native/gs_wgpu](native/gs_wgpu/README.en.md): [pinned source](https://github.com/PCSX2/pcsx2/tree/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3), [preserved terms](native/gs_wgpu/COPYING.GPLv3), [provenance](native/gs_wgpu/provenance.json). C43 derives one GS translation unit using a [hash-verified recipe](patches/pcsx2-gs-rta-clear.toml) under the same GPL. Selected by opt-in GS builds; the candidate [SPU2](native/spu2/README.en.md) reuses DSP/DMA/state from the same pin under the same GPL, in explicit check targets and opt-in `--spu2 pcsx2` builds. The default path and qualified CLI package remain separate. [Scope](docs/evidence/gs-wgpu-assessment.json) |
| Shaderc — Shaderc Authors | Apache-2.0 | GLSL→SPIR-V compilation in the Linux GS/Vulkan component; [pinned source](https://github.com/google/shaderc/tree/69aead488f9761c3bf478deda5999549ffec2c28). glslang (BSD) and SPIRV-Tools (Apache-2.0) participate in linking; [scope](docs/en/credits.md). |
| FreeType — David Turner, Robert Wilhelm, Werner Lemberg and contributors | FTL and additional notices | GS/ImGui typography; [project](https://freetype.org/), [FTL terms](licenses/freetype-2.15.0-FTL.txt), [subcomponent notices](licenses/freetype-2.15.0-additional-NOTICES.txt) |
| libpng — libpng contributors | libpng-2.0 | Images in the experimental GS build; [project](http://www.libpng.org/pub/png/libpng.html) |
| libjpeg-turbo — libjpeg-turbo contributors | IJG AND Zlib AND BSD-3-Clause | Images in the experimental GS build; [project](https://libjpeg-turbo.org/) |
| Zstandard — Meta and contributors | BSD-3-Clause OR GPL-2.0-only | Compression in the experimental GS build; [project](https://facebook.github.io/zstd/) |
| libwebp — Google and contributors | BSD-3-Clause | Images in the experimental GS build; [project](https://developers.google.com/speed/webp) |
| Brotli — Google and contributors | MIT | `libbrotlidec`/`libbrotlicommon`, transitive FreeType dependencies in the pinned macOS runtime; [project](https://github.com/google/brotli) |
| SharpYUV — Google and libwebp contributors | BSD-3-Clause | Transitive libwebp dependency; [project source](https://chromium.googlesource.com/webm/libwebp/) |

The GS build uses FreeType, libpng, libjpeg-turbo, Zstandard and libwebp
pkg-config versions pinned in `pins.toml`; the command does not install them.
The `gs_macos_runtime` section pins eight dylibs and notices from six installed
families, including Brotli/SharpYUV. New GS/Metal artifacts receive verified
copies with adapted load paths/signatures, preserving their instructions.
Notices accompany the private closure produced by `build-gs`.
[Preparation and scope](docs/en/distribution.md#gsmetal-libraries).
The package's `--gs-source-archive` mode includes the pinned original PCSX2
source archive and three matching Metal shader libraries under the GS GPL.
`package.json.native_gs` records revision, origin and hashes; the archive
retains sources/notices. Build headers/dylibs remain local requirements.
GS also uses macOS SDK zlib (Zlib) and fmt (MIT), cpuinfo (BSD-2-Clause),
VIXL (BSD-3-Clause), ImGui (MIT), LZMA SDK (public domain) and, for x86_64
helpers, Xbyak — MITSUNARI Shigeo (BSD-3-Clause), included in the pinned
PCSX2 source. Their license files remain in the prepared tree.

[third_party/pins.toml](third_party/pins.toml) pins source/artifact identities.
Bootstrap obtains ignored local checkouts; Cargo resolves the SDK by Git
revision. Tools stay within the workspace.

The [root MIT license](LICENSE) covers original contributions outside
components with a specific license. `native/gs_wgpu/` and `native/ee_fpu/`,
including their adaptations, use GPL-3.0-or-later. A runtime built with
PS2Float contains that GPL component; its license is not reduced to the Rust
coordinator's MIT license. Component licenses/notices
remain applicable. Inherited IPU code retains the BSD
provenance identified upstream. Preserved texts under `licenses/` retain
authorship, conditions and disclaimers.

This source publication contains the adapter and runtime adaptations, without
commercial ISOs, BIOS, ELF/IRX, generated game code, saves or assets.

The M7 candidate includes notices for crates resolved for macOS ARM64;
where upstream supplies only a licensing declaration, complete MIT terms,
metadata, README and pinned provenance accompany it. SDL2, wgpu and native
tools are obtained by local bootstrap; their binaries are not in the ZIP.
[Candidate contents, use and limits](docs/en/distribution.md).
