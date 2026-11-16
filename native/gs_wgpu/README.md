# GS sobre wgpu — experimental

**Português (Brasil)** · [English](README.en.md)

Backend de `GSDevice` para o GS do PCSX2 fixado em
[`third_party/pins.toml`](../../third_party/pins.toml). `GSState`,
`GSRendererHW`, cache, seletores e shaders continuam pertencendo ao GS.
Este componente traduz recursos e comandos para wgpu; os runners normais
dos jogos ainda usam o renderer do PS2 Web Recomp.

| Arquivo | Responsabilidade |
|---|---|
| `GSDeviceWGPU.h/.cpp` | Texturas, uploads, cópias, downloads, pipelines e submissão dos desenhos GS |
| `GSDeviceWGPUDisplay.cpp` | Composição PCRTC e entrelaçamento com shaders do GS |
| `GSDeviceWGPUEmbedded.cpp` | Construtor opt-in com os quatro shaders embutidos no executável |
| `Context.h` | Retém os handles de instance/device fornecidos pelo host; não cria adapter, janela, superfície ou áudio |
| `selector_macros.inc` | Mapeamento dos seletores GS para as variantes do shader Vulkan reutilizado |
| `tests/` | Entradas sintéticas, comparação com Metal original e caracterização SW |
| `provenance.json` | Revisão, hashes e transformações de interface dos recursos |

O host define os targets CMake `ps2_reloaded_gs_core` e
`ps2_reloaded_wgpu_native`, com includes, definições e dependências já
preparados. `PS2_RELOADED_PCSX2_SOURCE` aponta para a árvore fixada.
`add_subdirectory` cria a biblioteca estática `ps2_reloaded_gs_wgpu`.
O device do host precisa habilitar `Depth32FloatStencil8`,
`DualSourceBlending`, `TextureFormat16bitNorm` e
`TextureAdapterSpecificFormatFeatures`. As duas últimas são extensões nativas
do wgpu; o componente recusa devices sem essas capacidades.
O host mantém `gswgpu::Context` vivo até destruir o device.
Pode fornecer os shaders adaptados ao construtor ou embuti-los no build.

A preparação de recursos é uma ferramenta de desenvolvimento Rust:

```sh
scripts/cargo.sh run --locked -p runtime-bridge --example prepare_gs_wgpu -- . "$PCSX2_SOURCE"
```

`PCSX2_SOURCE` aponta para a fonte da revisão fixada. A ferramenta confere
os quatro originais e cada transformação contra `provenance.json`, sem
alterar a fonte. O diretório resultante em `.work/gs-wgpu/resources/` contém
GLSL, `gs_wgpu_resources.h` e `origin.json`. Preparações aquecidas preservam
os arquivos; conteúdo corrompido é refeito por substituição completa.

Passe esse diretório em `-DPS2_RELOADED_GS_WGPU_RESOURCES=...` ao CMake do
host. O build verifica os cinco outputs diretamente contra o manifesto
versionado e habilita `GSDeviceWGPU(context, api)`, sem leitura de GLSL em
execução. O header gerado incorpora código GPL do PCSX2 e mantém essa licença.
O build completo do componente em macOS ARM64 também tem uma entrada Rust:

```sh
scripts/cargo.sh run --locked -p ps2-reloaded --example build_gs_wgpu -- . "$PCSX2_ARCHIVE"
```

`PCSX2_ARCHIVE` é o arquivo de fontes do PCSX2 identificado em `pins.toml`.
O preparo confere os 2.934 arquivos contra a árvore fixada, sem aplicar
alterações. Sete auxiliares são extraídos com corpos idênticos aos originais.
`standalone/` compila GS/common, dependências incluídas na fonte, nosso device
e o host de teste. Não compila as CPUs guest EE/VU/IOP.

Esse build requer CMake/Ninja/Clang, pkg-config e as bibliotecas de
desenvolvimento nas versões fixadas em `third_party/pins.toml`; usa o zlib do
SDK macOS e o wgpu-native já preparado. Nenhum instalador é executado.
Os receipts registram bibliotecas ligadas, inputs e binários. O preparo
recusa fontes alteradas e links em destinos mutáveis; recompilações
aquecidas reutilizam objetos. O hash dos inputs invalida os objetos locais
mesmo quando seus timestamps são preservados. O comando não executa o teste nem abre janela.
A obtenção automática desses pré-requisitos e o uso nos runners dos jogos
continuam pendentes.

O TFX passa por cinco etapas verificadas. Além de adaptar interfaces e
bindings, o preparo normaliza dois casos do frontend GLSL do Naga: acesso
ao alfa de colunas de matriz por um vetor temporário e uso do built-in
`gl_FragDepth` sem redeclará-lo. O conversor recebe duas etapas: sampler separado
e o mesmo tratamento do built-in de profundidade. A aritmética é preservada.
Fixtures comparam seis conversores, valores/padrões próprios, bordas e um
desenho posterior com teste Z contra expectativas independentes e Metal.

O desenho executa a passagem principal e a segunda passagem de alfa na ordem
do GS, compartilhando geometria e texturas. Cada passagem conserva seletores,
máscara de cor, profundidade, referência de alfa e barreiras próprias. Buffers
de constantes separados impedem que o segundo AREF substitua o primeiro antes
da submissão. Cópias de feedback acompanham as escritas entre passagens e grupos.
Uma passagem `no_color` usa somente o attachment de profundidade. Quando
também não há DS, nenhum desenho é emitido.

Texturas de profundidade nativas e `R32F` usam bindings de leitura sem filtro;
texturas de cor mantêm os bindings com filtro. A classe do recurso participa
da identidade do pipeline e da escolha do sampler. Os caminhos de profundidade
e canal conservam o `texelFetch` e os cálculos originais do GS, sem conversão
extra. Uma leitura comum de `R32F` com filtro linear é recusada antes do desenho.
Fixtures próprias comparam formatos de profundidade 1/2/3, coordenadas,
AEM, clamp/wrap e alternância de classes com expectativas inteiras e Metal.

ColorClip usa `RGBA16Unorm`, conservando RGB no intervalo inteiro de 16 bits
e alfa normalizado de 8 bits. O device executa os conversores originais de
inicialização/resolução e mantém o target pelo contrato `Get/SetColorClipTexture`
do GS. A área acumulada, a resolução antecipada e a reciclagem seguem as
transições do frontend. Clears usam divisores float 65535/255. Fixtures próprias
conferem os words de 16 bits, wrapping, máscaras, feedback e lifecycle;
quatro controles com defeitos deliberados verificam esses contratos.

`PS2_RELOADED_GS_WGPU_TESTS=ON` acrescenta a fixture macOS
`ps2_reloaded_gs_wgpu_checks`; requer o target de serviços de teste
`ps2_reloaded_gs_test_host`. Ela recebe, nessa ordem, os caminhos do TFX
adaptado, `convert-wgpu.glsl` e os recursos Metal da versão fixada.
`merge-wgpu.glsl` e `interlace-wgpu.glsl` ficam ao lado do conversor.
Com recursos embutidos, o único argumento obrigatório é o diretório Metal;
a fixture não lê arquivos GLSL.
A fixture usa um diretório de trabalho privado com `tmp/`, além de
`HOME`, `TMPDIR` e `XDG_CACHE_HOME` apontando para a área do teste.
A execução deve ser supervisionada com prazo finito; os callbacks têm
prazo interno de dez segundos. `--strict-sw-points` acrescenta o diferencial
HW/SW que continua reprovado em 18 pixels; seu exit code é não zero.
O gate padrão materializa o clear do Metal antes da conversão ColorClip,
preservando os pixels iniciais e evitando a divergência de literais inteiros
da referência. O candidato ainda exercita seu clear adiado e oráculos inteiros.
`--strict-metal-colclip-clear` mantém o caminho Metal sem essa normalização e
retorna falha. [C36: causa e limite](../../docs/CONTRIBUTIONS.md#c36--rascunho-para-pcsx2).

Implementação parcial: operações ausentes são recusadas explicitamente.
EXTBUF/YUV e vários conversores têm código, mas não receberam aceite.
As comparações cobrem um conjunto finito em Metal/M4. A integração AOT privada
de GoW II exibiu o menu e a cinematic inicial até o frame EE 9.000, sem janela.
O save Rhodes Bathhouse carrega até EE 2.400 com personagem e feixe presentes.
Um frame RGB comparado ao GS/Metal difere em 40/229.376 pixels (máximo 5/255),
usando os mesmos arquivos AOT/runtime. Gameplay, fidelidade das demais cenas
e FPS nesse backend continuam abertos. Bootstrap completo, apresentação,
áudio, integração de produto e Windows/Linux permanecem pendentes.
[Componente](../../docs/evidence/gs-wgpu-assessment.json) e
[AOT, regressões GLSL e limites](../../docs/evidence/gs-wgpu-aot.json).

Código derivado do PCSX2 e este backend: **GPL-3.0-or-later**;
[termos completos](COPYING.GPLv3). Essa licença é específica deste componente.
