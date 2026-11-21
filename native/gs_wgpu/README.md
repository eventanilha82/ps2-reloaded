# GS nativo e wgpu experimental

**Português (Brasil)** · [English](README.en.md)

Backend de `GSDevice` para o GS do PCSX2 fixado em
[`third_party/pins.toml`](../../third_party/pins.toml). `GSState`,
`GSRendererHW`, cache, seletores e shaders continuam pertencendo ao GS.
Este componente traduz recursos e comandos para wgpu; os runners normais
dos jogos ainda usam o renderer do PS2 Web Recomp.

| Arquivo | Responsabilidade |
|---|---|
| `AotSession.h/.cpp` | Sessão de frontend GS para um host AOT: caminhos GIF, registradores, FIFO, propriedade de thread e codec Freeze/Defrost fixado |
| `GSDeviceWGPU.h/.cpp` | Texturas, uploads, cópias, downloads, pipelines e submissão dos desenhos GS |
| `GSDeviceWGPUDisplay.cpp` | Composição PCRTC, entrelaçamento e cópia para o target do host com shaders do GS |
| `GSDeviceWGPUEmbedded.cpp` | Construtor opt-in com os quatro shaders embutidos no executável |
| `Context.h` | Consulta a identidade do adapter emprestado e retém instance/device do host; não cria adapter, janela, superfície ou áudio |
| `selector_macros.inc` | Mapeamento dos seletores GS para as variantes do shader Vulkan reutilizado |
| `tests/` | Entradas sintéticas, comparação com Metal original e caracterização SW |
| `runtime/` | Host GS/AOT experimental: device/superfície, serviços, sessão e link do AOT existente pelo host SDL |
| `provenance.json` | Revisão, hashes e transformações de interface dos recursos |

O host define os targets CMake `ps2_reloaded_gs_core` e
`ps2_reloaded_wgpu_native`, com includes, definições e dependências já
preparados. `PS2_RELOADED_PCSX2_SOURCE` aponta para a árvore fixada.
`add_subdirectory` cria a biblioteca estática `ps2_reloaded_gs_wgpu`.
O device do host precisa habilitar `Depth32FloatStencil8`,
`DualSourceBlending`, `TextureFormat16bitNorm` e
`TextureAdapterSpecificFormatFeatures`. As duas últimas são extensões nativas
do wgpu; o componente recusa devices sem essas capacidades.
O host constrói `gswgpu::Context(instance, adapter, device)` com o adapter
que criou esse device. A consulta `wgpuAdapterGetInfo` ocorre no construtor;
o adapter não é retido. O host mantém o contexto vivo até destruir o device.
Pode fornecer os shaders adaptados ao construtor ou embuti-los no build.

Para apresentar, o host fornece `Context::presentation`, que implementa
`has_surface`, `acquire` e `finish`. Esse objeto também vive até a destruição
do device, e seus callbacks executam no proprietário do GS. O host conserva
a superfície, a janela e os handles de cada target; o GS recebe um empréstimo
com textura, view, formato e dimensões. Uma aquisição vazia é pulada;
um empréstimo parcial ou inválido é devolvido com `finish(false)`.

Em uma apresentação normal, comandos GS e `PresentRect(COPY)` compartilham
um encoder; `EndPresent` submete antes de `finish(true)`. A área do host é
limpa para preto, em `RGBA8Unorm`/`BGRA8Unorm`, com sampler point ou bilinear.
Skip explícito, ausência de superfície e aquisição vazia ainda submetem os
comandos GS pendentes. A destruição devolve qualquer empréstimo ativo antes
de liberar o device. O shader COPY é reutilizado; filtros adicionais e UI
própria do GS continuam fora do escopo.
Fixtures sintéticas verificam pixels e submissão por leitura externa ao GS,
além de skips, targets parciais, chamadas repetidas e cancelamento.

`UploadStream.h` mantém páginas de 1 MiB e faixas alinhadas aos limites de
uniform/storage buffers do device. Vértices, índices e constantes ocupam
faixas distintas durante uma submissão. A cópia CPU acontece na alocação;
`submit` agrupa o staging por página antes de enfileirar os comandos e só
então recicla os offsets. A ordem da fila protege submissões anteriores,
sem espera adicional pela GPU. Downloads e scratch de cópia permanecem
separados. A fixture verifica crescimento, padding e reutilização entre
submissões sem espera no CPU, além dos pixels/AREF dos testes GS.

Passes de desenho HW são reutilizados enquanto os attachments de cor e
profundidade coincidem. O device retém as views até encerrar o passe;
cópias, clears, utilitários, downloads e submissões encerram o passe antes
de continuar. Cada desenho reaplica seus bindings e estado dinâmico. As
fixtures conferem a ordem de cópia e os pixels/Z após trocas de RT/DS.
FIX fica fora da chave imutável de blending; módulos VS/PS são reutilizados
por seletor, conservando toda a chave do pixel shader.

## Sessão GS para AOT

`ps2_reloaded_gs_aot` oferece `gswgpu::AotSession` sobre o device existente.
O host empresta `Context`, contexto ImGui e serviços GS já inicializados;
conserva seleção de adapter, filas, janela e áudio. A sessão possui o frontend
GS e seu device. Uma reserva global impede duas sessões; todas as operações
exigem a thread proprietária. `releaseOwner` drena o GS antes da transferência
de propriedade. Fechamento precede a destruição dos objetos emprestados.

Transferências conservam os três caminhos GIF do runtime; FIFO usa as APIs
originais. Frames carregam 19 registradores privilegiados, campo e número;
um número repetido não apresenta novamente. Snapshots envelopam o Freeze v9
original com revisão, escala, metadados, comprimento e checksum. A leitura
valida identidade e tamanho antes de restaurar. O formato 2 transporta também
as dimensões nativas, MRU e idade do cache; o formato 1 continua legível sem
esse histórico. Como Freeze v9 omite o cache
de leitura FIFO, a sessão recusa snapshots enquanto essa leitura está pendente.
O formato também não inclui histórico de entrelaçamento/targets ampliados;
continuação de primitivas parcialmente montadas não está homologada.
[Contrato, cobertura e limites C41](../../docs/rendering.md#sessão-gs-e-snapshots-aot).

O target é habilitado por padrão com o pacote de shaders auditado.
`PS2_RELOADED_GS_AOT_SESSION=OFF` mantém o build do device isolado; forçar ON
sem esse pacote é recusado. O builder Rust habilita a sessão e devolve também
`ps2_reloaded_gs_aot_checks`. Essa fixture própria recebe o diretório dos
recursos Metal, usa o mesmo isolamento e prazo finito do teste do device,
e não inicia CPU guest. Nesse caminho GS/wgpu, somente macOS ARM64/M4 foi
executado; o mapeamento Vulkan da interface não certifica Linux/Windows.
O componente GS/Vulkan original tem [aceite próprio](../../docs/evidence/gs-vulkan-component.json).

A referência Metal usa Freeze/Defrost e uma lista tipada do histórico nativo
de dimensões, independente do envelope/parser `AotSession`. O controle estrito
de histórico ampliado continua falhando em ambos os devices.
[Estado da referência e limites](../../docs/evidence/gs-state-reference.json).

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
alterações nessa árvore. Uma árvore ativa completa conserva os mesmos arquivos,
com seis arquivos adaptados por hash de preimage/resultado: renderer
(cobertura, crescimento e RTA), cache (histórico/proteção de campos),
`GSState.h` (vértices), `GSState.cpp` (uploads) e device Metal
(inicialização e clear). As receitas C66 preservam os shaders e a geometria.
Fontes, includes relativos, PCH e consumidores usam essa árvore, cujo inventário
é conferido antes/depois do build. Conteúdo alterado, extra ou com links é
recusado; receipts registram `active_source_overrides = 6` e o hash da árvore.
Sete auxiliares são extraídos com corpos idênticos aos originais.
No Metal, a fixture interna `--metal-init-only` confere a primeira cópia
indexada. O alvo opcional `ps2_reloaded_gs_metal_init_checks` acrescenta uma
carga GPU para expor a dependência de inicialização; fica fora do build padrão.
A produção usa somente o rastreamento corrigido do buffer de índices.
[Contrato e reprodução C62](../../docs/rendering.md#inicialização-dos-índices-no-metal).
`standalone/` compila GS/common, dependências incluídas na fonte, nosso device
e o host de teste. Não compila as CPUs guest EE/VU/IOP.

Esse build requer CMake/Ninja/Clang, pkg-config e as bibliotecas de
desenvolvimento nas versões fixadas em `third_party/pins.toml`; usa o zlib do
SDK macOS e o wgpu-native já preparado. Nenhum instalador é executado.
Os receipts registram bibliotecas ligadas, inputs e binários. O preparo
recusa fontes alteradas e links em destinos mutáveis; recompilações
aquecidas reutilizam objetos. O hash dos inputs invalida os objetos locais
mesmo quando seus timestamps são preservados. O comando não executa o teste nem abre janela.
A obtenção automática desses pré-requisitos e a adoção nos runners normais
continuam pendentes. O componente exporta `GSComponentTargets.cmake`, com o
grafo real de bibliotecas, includes e definições, para o host experimental.

O builder Rust `gs_runner` liga o AOT já existente ao host em
`runtime/`, em cache separado. A fila/ordenação GIF, CPU, áudio, janela,
input e cards continuam no PS2 Web Recomp; o GS recebe os comandos pela
sessão C41. As oito adaptações de fonte são verificadas integralmente antes
de escrever o staging. Arquivos originais, receipt normal e saves são
somente leitura durante o build. [Comando e contrato C42](../../docs/development.md#build-experimental-do-runner-gs).
Esta entrada compila, mas não executa o jogo nem promove o backend.

O TFX passa por oito etapas verificadas. Além de adaptar interfaces e
bindings, o preparo normaliza dois casos do frontend GLSL do Naga: acesso
ao alfa de colunas de matriz por um vetor temporário e uso do built-in
`gl_FragDepth` sem redeclará-lo. O conversor recebe duas etapas: sampler separado
e o mesmo tratamento do built-in de profundidade. Essas normalizações
preservam a aritmética. A sexta etapa TFX porta o ajuste de profundidade
do Metal original para GPUs Apple: +2⁻³² nos dois loads de vértice, antes
da expansão AA1; −2⁻³² no fragment antes do floor. O device força o caminho
de profundidade por shader quando há teste ou escrita de Z. A seleção exige
backend Metal e identidade Apple, sem identificar jogos. A alteração fica
restrita aos intermediários de profundidade; cor e lógica guest permanecem
originais. [Origem, controles e limites](../../docs/evidence/gs-wgpu-apple-depth.json).
A sétima etapa explicita os endereços das quatro leituras inteiras de
`Texture`: cada eixo negativo satura em zero; no limite superior real da
imagem, a leitura devolve zero. A regra ocorre após wrap/região do GS e
preserva os ramos de framebuffer fetch e o sampling filtrado. Texturas de
cor, profundidade nativa e R32F têm testes próprios, incluindo padrões
não uniformes e coordenadas negativas.
[Contrato C38](../../docs/evidence/gs-wgpu-integer-loads.json).
Fixtures comparam seis conversores, valores/padrões próprios, bordas e um
desenho posterior com teste Z contra expectativas independentes e Metal.

C39 trata regiões de profundidade com uma leitura GPU da fonte inteira e
offset no buffer para a escrita `R32F`. Guardas, bits f32 e clear pendente
têm oráculos próprios/Metal; o scratch cresce com a fonte.
[Contrato de cópia](../../docs/evidence/gs-wgpu-depth-regions.json).

A oitava etapa TFX mantém `LineAA1` nas coordenadas originais durante a
expansão e converte Y somente na posição de saída. A grade própria compara
RGBA inteiro, visibilidade e Z não escrito, com cor constante/gradiente
interpolada; o seletor IIP permanece ligado. Os demais seletores conservam
seus caminhos. [Contrato C40](../../docs/evidence/gs-wgpu-aa1-coordinates.json).

A identidade do pipeline inclui estado imutável do descriptor; a constante
FIX continua no estado dinâmico de blending de cada desenho. Módulos VS/PS
são retidos por seletor e reutilizados entre pipelines, como no backend Metal.
A fixture varia FIX em 129 valores, verifica os pixels e distingue três
operações de blending com os mesmos módulos.

O desenho executa a passagem principal e a segunda passagem de alfa na ordem
do GS, compartilhando geometria e texturas. Cada passagem conserva seletores,
máscara de cor, profundidade, referência de alfa e barreiras próprias. Buffers
com faixas de upload distintas impedem que o segundo AREF substitua o primeiro
antes da submissão. Cópias de feedback acompanham as escritas entre passagens e grupos.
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
`TMPDIR` e `XDG_CACHE_HOME` apontando para a área do teste.
A execução deve ser supervisionada com prazo finito; os callbacks têm
prazo interno de dez segundos. `--strict-sw-points` acrescenta o diferencial
HW/SW que continua reprovado em 18 pixels; seu exit code é não zero.
O gate padrão materializa o clear do Metal antes da conversão ColorClip.
`--strict-metal-colclip-clear` conserva o clear adiado no controle Metal.
A falha C35/C36 pertence ao artefato arquivado com divisores inteiros; C65
aplica divisores float ao device reutilizado. O componente GS/wgpu precisa
de uma nova execução para qualificar seu resultado com essa fonte.
[C65: contrato e limites](../../docs/evidence/gs-metal-colorclip-clear.json).

O GS/Metal nativo inclui a coerência C66 e o gate `--partial-growth-only`:
80 cenários de uploads CT32/CT24/H8/H4 sobre CT32 e crescimento em 1×–4×.
O teste estrito de
Flush passa no conjunto nativo; o diagnóstico RTA legado continua separado.
Isso não qualifica a execução GS/wgpu ou FPS/áudio com janela.
[Contrato C66](../../docs/evidence/gs-target-coherence.json).

Samplers usam um cache de até 64 combinações normalizadas pelos defaults da
API fixada. Snapshots temporários RT/DS reutilizam o pool original do GS;
cópias e barreiras preservam a ordem de leitura e sobrescrita. Contadores
distinguem criação de recursos de passes e submissões.
[Contrato, controles e limites](../../docs/rendering.md#reutilização-de-recursos-no-gswgpu).

Implementação parcial: operações ausentes são recusadas explicitamente.
EXTBUF/YUV e vários conversores têm código, mas não receberam aceite.
As comparações cobrem um conjunto finito em Metal/M4. A integração AOT
privada usa código e saves próprios de GoW I/II pelo host SDL/áudio existente.
Em 2×/1024×896, 30 imagens de GoW I e 27 de GoW II têm delta máximo por canal
2 e 3 contra o Metal. Comandos GS coincidem; retornos FIFO não foram exercitados.
[Cenas e limites](../../docs/evidence/gs-wgpu-aa1-coordinates.json).
A avaliação do usuário em 2× continua reprovada: travadas/áudio picotado,
com 23 faltas de áudio na sessão de 4.500 frames. Parte da sessão perdeu foco;
ela não certifica desempenho sustentado. Novas medições em 4× aguardam 2×.
Bootstrap completo, fidelidade das demais cenas, áudio/cadência sustentados,
transições de janela, integração de produto e Windows/Linux permanecem abertos.
[Componente](../../docs/evidence/gs-wgpu-assessment.json),
[AOT/GLSL](../../docs/evidence/gs-wgpu-aot.json) e
[host, desempenho e limites](../../docs/evidence/gs-wgpu-host.json).

Código derivado do PCSX2 e este backend: **GPL-3.0-or-later**;
[termos completos](COPYING.GPLv3). Essa licença é específica deste componente.

## Devices nativos

`NativeDevice.h` seleciona `MetalDevice.mm` ou `VulkanDevice.cpp`.
Esses adaptadores reutilizam `GSDeviceMTL`/`GSDeviceVK`; conservam submissão,
drenagem e planos físicos de estado sem reimplementar o renderer.
O componente Vulkan Linux tem build/testes próprios; o runner de jogos
Linux ainda não está integrado. [Uso](../../docs/development.md#componente-gsvulkan-em-linux).
