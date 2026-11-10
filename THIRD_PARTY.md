# Componentes e licenças

**Português (Brasil)** · [English](THIRD_PARTY.en.md)

Fontes locais em `third_party/*/` são ignoradas pelo Git e obtidas pelas
revisões em `pins.toml`. Código comercial, código recompilado de jogo, BIOS e
assets não fazem parte do projeto. A licença MIT raiz cobre nosso adaptador;
as licenças próprias dos componentes continuam aplicáveis.
O aviso MIT do PS2 Web Recomp, cujos trechos aparecem nas adaptações,
está preservado em `licenses/ps2-web-recomp-MIT.txt`.

| Componente utilizado | Licença declarada | Uso |
|---|---|---|
| REA Launcher SDK, Akita | MIT OR Apache-2.0 (`LICENSE-MIT`, `LICENSE-APACHE`) | Dependência Cargo `rea-launcher` fixada por commit |
| PS2 Web Recomp, Samir Nuri | MIT (`LICENSE`) | Compilador/runtime/scripts no build local |
| SDL2 2.32.10 | zlib (`LICENSE.txt`) | Compilado estaticamente no prefixo local |
| wgpu-native v29.0.1.1 | MIT OR Apache-2.0 | Artefato ARM64 verificado por SHA-256; backend Metal |
| CMake 4.1.3 | BSD-3-Clause e notices próprios | Ferramenta local de build |
| Ninja 1.13.0 | Apache-2.0 | Ferramenta local de build |
| Gitleaks 8.30.1 | MIT | Scanner de CI do SDK; arquivo Linux fixado por SHA-256, sem linkagem ao jogo |
| anyhow, serde, serde_json, toml, clap, ctrlc, libc | MIT OR Apache-2.0 conforme cada pacote | Dependências Rust fixadas pelo Cargo.lock |

Fontes: [SDK](https://github.com/akitaonrails/rea-launcher-sdk),
[PS2 Web](https://github.com/snuri00/ps2-web-recomp),
[SDL2](https://github.com/libsdl-org/SDL/tree/release-2.32.10),
[wgpu-native](https://github.com/gfx-rs/wgpu-native/tree/v29.0.1.1),
[CMake](https://cmake.org/licensing/), [Ninja](https://github.com/ninja-build/ninja).

Outras dependências transitivas constam em Cargo.lock. Um pacote de distribuição
deverá reunir as licenças/notices de todas elas, fontes correspondentes quando
exigidas, licenças das bibliotecas estáticas e assinatura/notarização quando
aplicável. Esse pacote ainda não foi criado ou publicado.

PS2Recomp `c5a9d025...` / KIexster `2d3c91dc...` alimentaram somente o
probe privado de contexto, retirado da CLI e dos pins de build em 10/11.
Esses artefatos históricos mantêm GPL-3.0/notices, incluindo a origem
LightVelox `ac9efa070638ad3b3accd284de6f898d5ab271d1` de `gs_gl.cpp`.
Não são ligados à CLI ou a nenhum dos runners GoW I/II, que usam PS2 Web MIT.
[Decisão e evidência histórica](docs/gow1-m4.md).

Referências sem linkagem no produto atual: PCSX2 (GPL-3.0 e notices por arquivo), Play! (licença BSD declarada no
`License.txt`), N64Recomp (MIT), OpenCMR2 (GPL-3.0), Shipwright (nenhuma licença
raiz localizada nesta revisão; não reutilizar seu código), Ghidra (Apache-2.0),
LLVM (Apache-2.0 com exceções LLVM), morluto/rea (MIT), projetos do Akita
(MIT/Apache conforme arquivos). Waffle565 é referência auditada; a licença
do runtime derivado não autoriza sua incorporação; a integração GoW I usa
a mesma base PS2 Web MIT de GoW II. O segundo URL REA solicitado
retornou 404, sem licença verificável. Mais evidências em `docs/research.md`.

Fontes suplementares, sem código incorporado: Tobiichi-Port,
CodeAbhi826/God-Of-War-Recomp, Vnnc1/gow-native-pc e
cxldsakeb/GoW2-nativo-PS2 (GPL-3.0); Jakeschincariol/console-skill (MIT).
Waffle565 continua como referência com a ressalva de licença acima.
Revisões e fontes consultadas em `docs/additional-upstreams.md` e
`docs/evidence/additional-upstreams.json`.

Não há imagens, música, texturas, fontes de jogo ou arte oficial incorporadas.

Validação opcional de AA1: `scripts/aa1_reference.py` baixa PCSX2 na revisão
`1ccd6a8dc3574771c138849039d71951a3a1c175`, verifica o arquivo e compila
funções SW inalteradas com headers GSVector numa ferramenta privada separada.
Esse executável de teste segue as licenças GPL/notices do PCSX2; fontes e
binário ficam em `.work/`, sem linkagem ao produto ou distribuição aqui.
Fixtures públicos contêm entradas sintéticas próprias e fatos numéricos, com
proveniência em `tests/fixtures/aa1-reference.json`. O renderer do produto é
uma implementação própria sobre a base PS2 Web MIT.

Referência C16: o aplicativo oficial PCSX2 v2.8.2 já existente foi reutilizado,
sem instalar ou compilar outra cópia. Capturas do motor geraram 4.096 fatos
numéricos RGBA de entradas próprias. O gerador e a proveniência estão em
`tests/fixtures/texture-filter-reference.json`; [método](docs/gs-texture-filter.md).
Fontes GPL consultadas são apenas referências; não há código PCSX2 linkado
ao sampler CPU/Metal do produto.

Referência adicional de 9/11: `exoteric33/ps2-native-recomp`, revisão
`830c7c33f8fc82d23825c019716563602fe5afd9`, MIT (Samir Nuri/exoteric33).
Licença e fontes selecionados consultados para FPU, cards e SPU2; sem código
incorporado ou dependência adicionada. [Escopo e hashes](docs/additional-upstreams.md).

Referência C18: reutilizado o mesmo PCSX2 v2.8.2 instalado para replay GS
qualitativo. Não foi incorporado código PCSX2 ao produto. A correção de
VSync é própria sobre o PS2 Web Recomp MIT fixado; licenças e pins não mudam.
