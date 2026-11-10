# Components and licenses

[Português (Brasil)](THIRD_PARTY.md) · **English**

Local checkouts in `third_party/*/` are ignored and fetched at revisions from
`third_party/pins.toml`. No commercial code, recompiled game code, BIOS or
assets are included. The root MIT license covers our adapter; component
licenses remain separate. The upstream MIT notice for code quoted in runtime
patches is preserved in `licenses/ps2-web-recomp-MIT.txt`.

| Used component | Declared license | Role |
|---|---|---|
| REA Launcher SDK, Akita | MIT OR Apache-2.0 | Commit-pinned portable Cargo dependency |
| PS2 Web Recomp, Samir Nuri | MIT | Existing local compiler/runtime/scripts |
| SDL2 2.32.10 | zlib | Local static build |
| wgpu-native v29.0.1.1 | MIT OR Apache-2.0 | SHA-256-verified ARM64 artifact; Metal backend |
| CMake 4.1.3 | BSD-3-Clause and notices | Local build tool |
| Ninja 1.13.0 | Apache-2.0 | Local build tool |
| Gitleaks 8.30.1 | MIT | SDK CI scanner; SHA-256-pinned Linux archive, not linked to the game |
| anyhow, serde, serde_json, toml, clap, ctrlc, libc | MIT OR Apache-2.0 as declared per package | Cargo.lock-pinned Rust dependencies |

Sources: [SDK](https://github.com/akitaonrails/rea-launcher-sdk),
[PS2 Web](https://github.com/snuri00/ps2-web-recomp),
[SDL2](https://github.com/libsdl-org/SDL/tree/release-2.32.10),
[wgpu-native](https://github.com/gfx-rs/wgpu-native/tree/v29.0.1.1),
[CMake](https://cmake.org/licensing/), [Ninja](https://github.com/ninja-build/ninja).

Cargo.lock records transitive dependencies. A future distribution package must
collect applicable licenses/notices, static-library notices, corresponding source
where required and platform signing/notarization. No such game package has been published.

PS2Recomp `c5a9d025...` / KIexster `2d3c91dc...` supplied only the private
context probe, removed from the CLI/build pins on November 10. Historical
artifacts retain GPL-3.0/notices, including `gs_gl.cpp` LightVelox origin
`ac9efa070638ad3b3accd284de6f898d5ab271d1`. They are not linked into the
CLI or either GoW I/II runner; both use PS2 Web MIT.
[Decision and historical evidence](docs/en/gow1-m4.md).

Reference-only projects include PCSX2 (GPL and
per-file notices), Play! (declared BSD), N64Recomp (MIT), OpenCMR2 (GPL),
Ghidra (Apache-2.0), LLVM (Apache-2.0 with LLVM exceptions), morluto/rea (MIT)
and Akita projects under their declared licenses. Shipwright's root license
was not established at the audited revision; no code was adopted. The second
requested REA URL returned 404, with no verifiable license.

Additional reference sources Tobiichi-Port, CodeAbhi826/God-Of-War-Recomp,
Vnnc1/gow-native-pc and cxldsakeb/GoW2-nativo-PS2 declare GPL-3.0;
console-skill declares MIT. Waffle565's derived runtime provenance/license
does not authorize code incorporation; GoW I uses the same PS2 Web MIT base as GoW II.
No code from those additional runtime checkouts is incorporated here.

Optional `scripts/aa1_reference.py` fetches PCSX2 revision
`1ccd6a8dc3574771c138849039d71951a3a1c175`, verifies the archive and compiles
unmodified SW functions with GSVector into a private separate test tool.
That tool follows PCSX2 GPL/notices, stays under `.work/` and is neither linked
into nor distributed with this product. Public fixtures are original synthetic
inputs and numerical facts; provenance is in `tests/fixtures/aa1-reference.json`.
The product renderer is our implementation over the PS2 Web MIT base.

C16 reference: the existing official PCSX2 v2.8.2 application was reused
without installing or compiling another copy. Engine screenshots produced
4,096 numerical RGBA facts from original synthetic inputs. Generator and
provenance: `tests/fixtures/texture-filter-reference.json`;
[method](docs/en/gs-texture-filter.md). Consulted GPL sources remain references;
no PCSX2 code is linked into the product's CPU/Metal sampler.

No official art, game fonts, textures, music or footage is included.

Additional November 9 reference: `exoteric33/ps2-native-recomp`, revision
`830c7c33f8fc82d23825c019716563602fe5afd9`, MIT (Samir Nuri/exoteric33).
License and selected FPU/card/SPU2 sources reviewed; no code imported or
dependency added. [Scope and hashes](docs/en/additional-upstreams.md).

C18 reference: the same installed PCSX2 v2.8.2 was reused for qualitative
GS replay. No PCSX2 code was linked into the product. The VSync fix is our
own adaptation of pinned MIT PS2 Web Recomp; licenses and pins are unchanged.
