# Componentes e licenças

**Português (Brasil)** · [English](THIRD_PARTY.en.md)

O núcleo de recompilação e o runtime PS2 são do **PS2 Web Recomp**, de
**Samir Nuri**. PS2 Reloaded integra essa base ao launcher Rust e mantém
adaptações gerais auditadas. [Créditos e responsabilidades](docs/credits.md).

| Componente usado | Licença | Papel e fonte |
|---|---|---|
| PS2 Web Recomp — Samir Nuri | MIT | Recompiladores, runtime, host e scripts; [fonte fixada](https://github.com/snuri00/ps2-web-recomp/tree/e026b971324068773eed88bf502437de9e581b6b), [notice preservado](licenses/ps2-web-recomp-MIT.txt) |
| PS2Float — PCSX2 Dev Team, GitHubProUser67 e contribuidores | GPL-3.0-or-later | Aritmética EE/ACC, DIV.S/SQRT.S/RSQRT.S e nove operações EFU da VU1. O bootstrap verifica os arquivos da [fonte fixada](https://github.com/GitHubProUser67/pcsx2/tree/0392a64e992ac3fa5445dbe484933616cb204674). [Adaptador e termos](native/ee_fpu/README.md) |
| microVU — PCSX2 Dev Team | GPL-3.0-or-later | Quatro coeficientes do polinômio de `ESIN` no runtime padrão. [Fonte fixada](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2/x86/microVU_Misc.h) · [Termos](native/ee_fpu/COPYING.GPLv3) |
| Play! — Jean-Philip Desjardins | BSD-2-Clause | Tabelas VLC MPEG/IPU herdadas por PS2 Web; [notice preservado](licenses/ps2-web-recomp-Play-BSD-2-Clause.txt) |
| REA Launcher SDK — AkitaOnRails e contribuidores | MIT OR Apache-2.0 | Núcleo Rust portátil; [fonte fixada e licenças](https://github.com/akitaonrails/rea-launcher-sdk/tree/ff00ab96b04789c6b92a2a54c75ad58315da1f2c) |
| SDL2 2.32.10 — Sam Lantinga e contribuidores | zlib | Janela, input e áudio; [licença na revisão usada](https://github.com/libsdl-org/SDL/blob/5d249570393f7a37e037abf22cd6012a4cc56a71/LICENSE.txt) |
| wgpu-native v29.0.1.1 — gfx-rs e contribuidores | MIT OR Apache-2.0 | API gráfica nativa/Metal; [fontes e licenças](https://github.com/gfx-rs/wgpu-native/tree/v29.0.1.1) |
| CMake 4.1.3 | BSD-3-Clause e notices próprios | Incluído no pacote nativo Mac com recursos/notices; [licenças](https://cmake.org/licensing/) |
| Ninja 1.13.0 | Apache-2.0 | Distribuição scikit-build/Kitware incluída no pacote Mac; [fonte](https://github.com/scikit-build/ninja-python-distributions) |
| Gitleaks 8.30.1 | MIT | Scanner antes do push e na CI; [fonte](https://github.com/gitleaks/gitleaks/tree/v8.30.1) |
| Crates Rust | Conforme cada pacote | Dependências diretas/transitivas fixadas em [Cargo.lock](Cargo.lock) |
| ps2autotests — unknownbrackets e contribuidores | ISC | Observações publicadas de FCR, DIV.S, SQRT.S, RSQRT.S e VIF0/VIF1; programas/observações CLIP e assembler usados somente em testes; [revisão fixada](https://github.com/unknownbrackets/ps2autotests/tree/97469ffbed8631277b94e28d01dabd702aa97ef3), [notice preservado](licenses/ps2autotests-ISC.txt) |
| Observações da unidade EE — yaps2 Dev Team | GPL-3.0-or-later | Colunas numéricas de console usadas somente em testes; [fontes fixadas no ARMSX2](https://github.com/ARMSX2/ARMSX2/tree/2d73c39f03e8ab515c36f4a9b0f91f0db79ca0e7/tests/ctest/core/recompilers), [notice](licenses/yaps2-divunit-NOTICE.txt), [extração](scripts/emit_fpu_divunit.py) |
| PCSX2 — PCSX2 Dev Team e contribuidores | GPL-3.0-or-later | GS 2.8.2 reutilizado nas provas e base do componente experimental [native/gs_wgpu](native/gs_wgpu/README.md): [fonte fixada](https://github.com/PCSX2/pcsx2/tree/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3), [termos preservados](native/gs_wgpu/COPYING.GPLv3), [proveniência](native/gs_wgpu/provenance.json). C43 deriva uma unidade GS por [receita com hashes](patches/pcsx2-gs-rta-clear.toml), sob a mesma GPL. Selecionado pelos builds GS opt-in; o componente candidato [SPU2](native/spu2/README.md) reutiliza DSP/DMA/estado do mesmo pin, sob a mesma GPL, em targets de validação e no build opt-in `--spu2 pcsx2`. Caminho padrão e pacote CLI qualificado permanecem separados. [Escopo](docs/evidence/gs-wgpu-assessment.json) |
| Shaderc — Shaderc Authors | Apache-2.0 | Compilação GLSL→SPIR-V no componente GS/Vulkan Linux; [fonte fixada](https://github.com/google/shaderc/tree/69aead488f9761c3bf478deda5999549ffec2c28). glslang (BSD) e SPIRV-Tools (Apache-2.0) participam da ligação; [escopo](docs/credits.md). |
| FreeType — David Turner, Robert Wilhelm, Werner Lemberg e contribuidores | FTL e notices complementares | Tipografia GS/ImGui; [projeto](https://freetype.org/), [termos FTL](licenses/freetype-2.15.0-FTL.txt), [avisos de subcomponentes](licenses/freetype-2.15.0-additional-NOTICES.txt) |
| libpng — contribuidores libpng | libpng-2.0 | Imagens no build GS experimental; [projeto](http://www.libpng.org/pub/png/libpng.html) |
| libjpeg-turbo — contribuidores libjpeg-turbo | IJG AND Zlib AND BSD-3-Clause | Imagens no build GS experimental; [projeto](https://libjpeg-turbo.org/) |
| Zstandard — Meta e contribuidores | BSD-3-Clause OR GPL-2.0-only | Compressão no build GS experimental; [projeto](https://facebook.github.io/zstd/) |
| libwebp — Google e contribuidores | BSD-3-Clause | Imagens no build GS experimental; [projeto](https://developers.google.com/speed/webp) |
| Brotli — Google e contribuidores | MIT | `libbrotlidec`/`libbrotlicommon`, dependências transitivas do FreeType no runtime macOS fixado; [projeto](https://github.com/google/brotli) |
| SharpYUV — Google e contribuidores libwebp | BSD-3-Clause | Dependência transitiva do libwebp; [fonte do projeto](https://chromium.googlesource.com/webm/libwebp/) |

O build GS usa versões pkg-config fixadas de FreeType, libpng, libjpeg-turbo,
Zstandard e libwebp em `pins.toml`; o comando não as instala.
A seção `gs_macos_runtime` fixa as oito dylibs e os avisos das seis famílias
instaladas, incluindo Brotli/SharpYUV. Novos artefatos GS/Metal recebem cópias
verificadas com caminhos/assinaturas adaptados, sem alterar suas instruções.
Os notices acompanham o conjunto privado gerado por `build-gs`.
[Preparação e escopo](docs/distribution.md#bibliotecas-do-gsmetal).
O modo `--gs-source-archive` do pacote inclui o archive original de fontes
PCSX2 fixado e três bibliotecas de shaders Metal correspondentes, sob a GPL
do GS. Revisão, origem e hashes acompanham `package.json.native_gs`; o archive
conserva as fontes e seus avisos. Headers/dylibs de build continuam locais.
O GS usa também zlib do SDK macOS (Zlib) e fmt (MIT), cpuinfo (BSD-2-Clause),
VIXL (BSD-3-Clause), ImGui (MIT), LZMA SDK (domínio público) e, nos helpers
x86_64, Xbyak — MITSUNARI Shigeo (BSD-3-Clause), incluídos na fonte PCSX2
fixada. Seus arquivos de licença permanecem na árvore preparada.

[third_party/pins.toml](third_party/pins.toml) fixa as fontes/artefatos usados.
O bootstrap obtém checkouts locais ignorados pelo Git; Cargo resolve o SDK
pela revisão Git. Ferramentas permanecem locais ao workspace.

A licença [MIT raiz](LICENSE) cobre nossas contribuições fora de componentes
com licença específica. `native/gs_wgpu/` e `native/ee_fpu/`, incluindo
suas adaptações, usam GPL-3.0-or-later. O runtime compilado com PS2Float
contém esse componente GPL; sua licença não se reduz à MIT do coordenador Rust. Os avisos/licenças dos
componentes continuam aplicáveis. O código IPU herdado mantém a exceção de
proveniência BSD identificada pelo próprio upstream. Os textos preservados
em `licenses/` conservam autoria, condições e avisos.

Esta publicação contém fontes do adaptador e adaptações do runtime, sem
ISO, BIOS, ELF/IRX, código gerado de jogos, saves ou assets comerciais.
O candidato M7 inclui notices das crates resolvidas para macOS ARM64; os
casos em que o upstream fornece apenas uma declaração conservam também os
termos MIT completos, metadados, README e proveniência fixada. SDL2, wgpu e
ferramentas nativas são obtidos pelo bootstrap local, sem seus binários no
ZIP. [Conteúdo, uso e limites do candidato](docs/distribution.md).
