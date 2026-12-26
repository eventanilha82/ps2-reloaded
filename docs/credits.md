# Créditos e origem do código

**Português (Brasil)** · [English](en/credits.md)

PS2 Reloaded integra e aprimora componentes existentes para executar GoW I
e GoW II nativamente. **O núcleo de recompilação e o runtime PS2 são do
PS2 Web Recomp, de Samir Nuri e seus contribuidores.** O launcher reutiliza
o núcleo portátil do REA Launcher SDK, de AkitaOnRails e contribuidores.
Os pacotes da prévia reutilizam o GS e os backends nativos do PCSX2.
[PS2 Web Recomp](https://github.com/snuri00/ps2-web-recomp) ·
[REA Launcher SDK](https://github.com/akitaonrails/rea-launcher-sdk) ·
[PCSX2](https://github.com/PCSX2/pcsx2).

## Componentes usados na execução

| Projeto e autoria | Responsabilidade neste projeto | Versão/revisão usada | Licença |
|---|---|---|---|
| [PS2 Web Recomp — Samir Nuri / snuri00](https://github.com/snuri00/ps2-web-recomp/tree/e026b971324068773eed88bf502437de9e581b6b) | `eerecomp`, `vurecomp`, pipeline de descoberta e build; runtime EE/VU, DMA, IOP, GS, SPU2 e IPU; host nativo existente | `e026b971324068773eed88bf502437de9e581b6b` | MIT, com o notice BSD das tabelas IPU abaixo |
| [GS do PCSX2 — PCSX2 Dev Team e contribuidores](https://github.com/PCSX2/pcsx2/tree/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3) | GS, cache de texturas, shaders e backends Metal, Vulkan e Direct3D 12 da prévia | PCSX2 2.8.2, `fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3` | GPL-3.0-or-later |
| [PS2Float — PCSX2 Dev Team, GitHubProUser67 e contribuidores](https://github.com/GitHubProUser67/pcsx2/tree/0392a64e992ac3fa5445dbe484933616cb204674) | Aritmética escalar EE/ACC, DIV.S/SQRT.S/RSQRT.S e operações EFU da VU1. Add/Sub, Booth, composição MAC, raiz/divisão e BitUtils originais | `0392a64e992ac3fa5445dbe484933616cb204674` | GPL-3.0-or-later |
| [microVU — PCSX2 Dev Team](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2/x86/microVU_Misc.h) | Coeficientes de `ESIN` e das três arctangentes na EFU da VU1 | `fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3` | GPL-3.0-or-later |
| [REA Launcher SDK — AkitaOnRails e contribuidores](https://github.com/akitaonrails/rea-launcher-sdk/tree/ff00ab96b04789c6b92a2a54c75ad58315da1f2c) | Hashes, operações de arquivo, caminhos, locks, logs e helpers de testes Rust | `ff00ab96b04789c6b92a2a54c75ad58315da1f2c` | MIT OR Apache-2.0 |
| [SDL2 — Sam Lantinga e contribuidores](https://github.com/libsdl-org/SDL/tree/5d249570393f7a37e037abf22cd6012a4cc56a71) | Janela, eventos, teclado/gamepad e saída de áudio; build estático local | 2.32.10, commit `5d249570393f7a37e037abf22cd6012a4cc56a71` | zlib |
| [wgpu-native — gfx-rs e contribuidores](https://github.com/gfx-rs/wgpu-native/tree/v29.0.1.1) | API gráfica do perfil PS2 Web legado e da integração GS/wgpu experimental | v29.0.1.1, artefato ARM64 verificado por SHA-256 | MIT OR Apache-2.0 |
| [Play! — Jean-Philip Desjardins e contribuidores](https://github.com/jpd002/Play-) | Tabelas VLC do decoder MPEG/IPU, já adaptadas e incluídas pelo PS2 Web Recomp | Proveniência do `runtime/src/ipu/NOTICE` na revisão PS2 Web fixada | BSD-2-Clause |

O crédito a Play! acompanha código efetivamente herdado pelo runtime: o
upstream identifica essa origem em `runtime/src/ipu/tables.hpp` e `NOTICE`.
O [notice completo](../licenses/ps2-web-recomp-Play-BSD-2-Clause.txt) está
preservado neste repositório, junto ao
[MIT de Samir Nuri](../licenses/ps2-web-recomp-MIT.txt).

As ferramentas EE/VU do PS2 Web traduzem a lógica original do jogo para C++.
O compilador do alvo gera o executável nativo, o runtime PS2 Web fornece os
dispositivos do PS2 e a integração liga seu host SDL2 ao GS do PCSX2. Rust
coordena o processo por meio da CLI e do SDK. GoW I e II têm código gerado,
recibos e saves próprios.

## Contribuições de PS2 Reloaded

- CLI Rust, manifests por jogo, integração e supervisão dos processos,
  receipts/integridade e caminhos persistentes de saves.
- Adaptações gerais e auditadas na base PS2 Web: AA1, composição PCRTC,
  precisão de texturas, fila/cadência no macOS, aritmética e transporte de
  áudio, input, persistência e apresentação sincronizada.
- Regressões e fixtures sintéticas próprias, documentação PT/EN e registro
  dos resultados e limites por título.

As adaptações versionadas em `patches/` são aplicadas à área privada de
build. Os pins identificam o código de origem.
O [registro de adaptações](CONTRIBUTIONS.md) descreve cada mudança local, inclusive
o experimento retirado. Essas contribuições ainda não foram enviadas ao upstream.

O componente experimental [`native/gs_wgpu`](../native/gs_wgpu/README.md)
reutiliza o **GS do PCSX2 2.8.2**, do PCSX2 Dev Team e contribuidores.
Frontend, cache, seletores e shaders são deles; o mapeamento da interface GS
para wgpu e a ponte de host são nossas adaptações, sob GPL-3.0-or-later.
O host C42 reutiliza serviços do GS e a política de device/superfície do
PS2 Web, conservando runtime, janela/áudio e AOT existente de cada jogo.
Rust/CMake organiza staging, link, proveniência e cache desse executável
experimental; não substitui os recompiladores nem o frontend GS.
O codec C44 e seu transporte de dimensões/MRU/idade são nossos; a política
e os dados do cache continuam sendo os do GS reutilizado.
O ensaio GS/wgpu usou o backend Metal original como controle independente.
A prévia seleciona os backends nativos do GS conforme a plataforma.
[Proveniência](../native/gs_wgpu/provenance.json) e
[escopo verificado](evidence/gs-wgpu-assessment.json).

O componente candidato [`native/spu2`](../native/spu2/README.md) reutiliza
mixer, ADSR, interpolação, reverb, DMA e Freeze/Thaw do mesmo PCSX2 2.8.2,
sob GPL-3.0-or-later. Os cálculos são originais; a ligação ao IOP PS2 Web,
o transporte do histórico ADPCM/PCM no estado e os gates Rust/CMake são nossos.
Só os targets de validação o selecionam; não é o DSP atual dos jogos.
[Pin e limites](evidence/spu2-runtime-bridge.json).

## Bibliotecas do build GS Windows

O preparador reutiliza fontes originais de zlib (1.3.2, zlib), libpng
(1.6.58, libpng-2.0), libjpeg-turbo (3.2.0, IJG/BSD), FreeType
(2.14.3, FTL/GPLv2 ou posterior), zstd (1.5.7, BSD/GPLv2), WebP
(1.6.0, BSD) e DirectX-Headers (1.619.1, MIT). Autoria e notices permanecem
nos arquivos originais de cada projeto, copiados ao prefixo de dependências.
Versões, URLs, hashes e notices específicos ficam em `gs_windows` no
[pins.toml](../third_party/pins.toml). São dependências do componente gráfico;
seu build isolado não homologa o GS ou jogos no Windows.

## Ferramentas de desenvolvimento

Rust/Cargo e LLVM/Clang compilam a CLI e os binários nativos. Python/Bash
coordenam o pipeline existente; CMake e Ninja organizam o build C++.
Gitleaks 8.30.1 verifica segredos antes do push e na CI. As dependências
Rust são creditadas por pacote no inventário do Cargo; Gitleaks e as
ferramentas de build têm papel de desenvolvimento.

O pacote nativo macOS redistribui CMake 4.1.3 e Ninja 1.13.0 das distribuições
[scikit-build](https://github.com/scikit-build), com os avisos originais.
CMake conserva BSD-3-Clause e os termos de seus componentes; a distribuição
Python acrescenta Apache-2.0. Ninja conserva Apache-2.0, com contribuições de
Ninja, Kitware e scikit-build; o binário instalado identifica a variante
`1.13.0.git.kitware.jobserver-pipe-1`. Recursos e licenças são verificados
pelos pins de `macos_build_tools`. Essas ferramentas preparam o build e não
são vinculadas ao executável do jogo.

O [ps2autotests — unknownbrackets e contribuidores](https://github.com/unknownbrackets/ps2autotests/tree/97469ffbed8631277b94e28d01dabd702aa97ef3)
fornece as observações de hardware usadas pelos oráculos de controle FPU
e MUL.S/MULA.S, DIV.S/SQRT.S/RSQRT.S e DMA/VIF. Os testes de CLIP, latência
de Q e EFU reutilizam programas VU e o assembler original para emitir os inputs no
host. Revisões e hashes
estão fixados em `pins.toml` e nos oráculos; programas/expectativas derivados
conservam o [notice ISC](../licenses/ps2autotests-ISC.txt). Esse código participa
somente dos testes; não é vinculado aos runners dos jogos.

O contrato de flags RSQRT usa o relato de hardware de
[pstef e a confirmação de GitHubProUser67 no PCSX2](https://github.com/PCSX2/pcsx2/pull/12001#issuecomment-5074203305).
Esse relato sustenta a fixture de flags C25. Para o resultado numérico,
C45 incorpora uma extração auditada do PS2Float original, sob GPL, em
[`native/ee_fpu/`](../native/ee_fpu/README.md). A matemática é do modelo
reutilizado; extração, interface, staging e vínculo AOT/headers são nossos.
O componente reutiliza também Add/Sub, o produto Booth, composição MAC e
auxiliares `common/BitUtils.h`, conservando seus avisos originais. Nosso
runtime transporta o histórico ACC pela CPU, contexto e snapshots. Builds novos e `refresh-runtime`
usam a unidade; runners antigos em cache continuam
executáveis até atualização explícita.

O yaps2 Dev Team fornece as observações publicadas de SCPH-90000 usadas
no gate numérico C47, pelas duas fontes fixadas no ARMSX2. Conservamos o
[notice GPL](../licenses/yaps2-divunit-NOTICE.txt); extração e transporte EE
são próprios. As capturas brutas citadas pelos autores não foram reauditadas.

Revisões/artefatos: [pins](../third_party/pins.toml) e [Cargo.lock](../Cargo.lock).
No GitHub, `third_party/` contém o manifest; o bootstrap obtém os checkouts
locais. [Mapa do código](development.md) · [Licenças](../THIRD_PARTY.md).

A licença MIT raiz cobre contribuições próprias fora dos componentes com
licença específica; `native/gs_wgpu/` e `native/ee_fpu/` usam GPL-3.0-or-later. Os avisos e as licenças
dos componentes preservam sua autoria e continuam aplicáveis. O candidato
macOS reúne os notices das crates Rust resolvidas para ARM64; os componentes
obtidos pelo bootstrap conservam suas licenças. Outros binários e plataformas
exigem inventário próprio.
Os jogos e seus assets permanecem de seus respectivos titulares; não são
incluídos neste repositório.

O componente Linux GS/Vulkan reutiliza também o backend Vulkan original.
A compilação GLSL→SPIR-V usa [Shaderc v2023.2](https://github.com/google/shaderc/tree/69aead488f9761c3bf478deda5999549ffec2c28),
dos Shaderc Authors (Apache-2.0), com glslang (BSD) e SPIRV-Tools (Apache-2.0)
instalados. A CAPI é compilada sem alteração; a escolha de fontes, ligação,
verificação e codec de host são integrações nossas. Fontes/GLSL e bibliotecas
participam do inventário do build. Isso não constitui um pacote Linux de jogo.

Os helpers GS x86_64 reutilizam Xbyak, de MITSUNARI Shigeo (BSD-3-Clause),
incluído na mesma fonte PCSX2 fixada. Seu aviso
`3rdparty/xbyak/xbyak/COPYRIGHT` permanece na árvore preparada.
