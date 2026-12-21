# Arquitetura implementada

**Português (Brasil)** · [English](en/architecture.md)

O núcleo de recompilação/runtime e o host nativo abaixo pertencem ao PS2 Web
Recomp; o núcleo portátil de utilitários pertence ao REA Launcher SDK.
PS2 Reloaded fornece a integração Rust e adaptações gerais sobre essa base.
[Autoria, componentes e responsabilidades](credits.md).

```mermaid
flowchart TD
  CLI[CLI Rust] --> SDK[REA Launcher SDK: hashes, paths, locks, atomic writes, logs]
  CLI --> Manifest[Manifest TOML por jogo]
  CLI --> Bridge[Runtime bridge]
  Bridge --> Inspect[Leitor ISO upstream com validação de limites]
  Bridge --> Port[port.sh upstream em staging privado]
  Port --> EE[eerecomp: R5900 para C++]
  Port --> VU[vurecomp: microprogramas capturados]
  EE --> Native[Clang: ps2run ARM64]
  VU --> Native
  Native --> Existing[Runtime existente: EE, VU, DMA, IOP, GS, SPU2]
  Existing --> Host[SDL2 e wgpu-native / Metal]
```

Há três crates: `game-manifest` contém conhecimento do jogo, `runtime-bridge`
prepara e executa ferramentas/processos, `launcher` fornece a CLI. Não há FFI
para uma ABI de CPU nova: o contrato com o runtime é a interface de processo
já existente. Na CLI Rust, o FFI local limita-se ao sinal POSIX ao grupo de
processos criado pelo adaptador, usado para cancelamento. Win32 e egui não
entram no build.

`inspect` usa a classe `Image` de `scripts/disc.py` do upstream, com um pequeno
adaptador de leitura limitada e resposta JSON. Não existe um segundo parser
ISO9660. Rust usa `rea_launcher::identify` para o hash completo da ISO e
`fsx`, `paths`, `instance` e `log` para as responsabilidades já cobertas.

Cada build usa staging privado com fontes fixadas e adaptações gerais de
portabilidade, GS, áudio, input e persistência. A ponte valida preimage e
resultado de cada edição, preserva o checkout upstream e reutiliza a mesma
preparação em build, VU incremental e refresh. O [mapa de adaptações](CONTRIBUTIONS.md)
identifica as responsabilidades; lógica/assets do jogo permanecem originais.

O pipeline upstream faz extração, descoberta de entradas indiretas, módulos
SNR2/XFF2, overlays e compilação VU. Python e Bash são dependências de
build/análise. O executável final é nativo, com C++/WGSL da base; Rust
coordena o processo.

O host macOS tem uma ponte Objective-C++ pequena para receber o ciclo de
vida AppKit e preservar os callbacks SDL. Ela publica disponibilidade ao
renderer existente; [áudio/cadência](audio-timing.md) descreve o contrato.

O receipt v1 guarda hashes ISO/ELF/runner, revisões SDK/runtime, SO, CPU,
caminhos e motivo da última exploração. Ele só é instalado atomicamente após
um build bem-sucedido. Um build que falha mantém o receipt anterior e os logs.
`verify` recalcula hashes e lê o cabeçalho Mach-O/ELF para conferir a CPU.

Saves ficam fora do staging, indexados por jogo e SHA-256 do ELF. Cada jogo
tem um lock compartilhado por build/run; o processo pai aguarda e recolhe o
runner. `run` é headless somente com um limite explícito de frames. Nenhum
worker detached é usado pelo adaptador. Os formatos/caminhos ainda são de
desenvolvimento; mudanças após uma release exigirão migração testada.

GoW I e II compartilham PS2 Web Recomp → wgpu → Metal. Código recompilado,
receipts, locks e cards são próprios de cada título; correções gerais do
runtime são compartilhadas. [Compatibilidade](compatibility.md).

A execução macOS renova um staging por jogo, mantendo o artefato original
e a proveniência por sessão. [Cópias, assinaturas e bibliotecas](development.md#staging-de-execução-no-macos).

## Snapshots e threads EE

O snapshot tem uma família por renderer, mixer e ABI. A política comum em
`native/state_format.hpp` e na CLI conserva conjuntos explícitos de leitura:

| Família | Escrita atual | Leitura legada |
|---|---|---|
| Runtime normal | 44 | 2–7, 14, 24, 34 |
| GS/wgpu, SPU2 Web Recomp | 45 | 10/11/15/25/35 |
| GS/Metal, SPU2 Web Recomp | 46 | 12/16/26/36 |
| GS/Metal, SPU2 PCSX2 | 47 | 13/17/27/37 |
| GS/Vulkan x86_64, Web Recomp / PCSX2 | 48 / 49 | 18/28/38 · 19/29/39 |
| GS/Vulkan ARM64, Web Recomp / PCSX2 | 50 / 51 | 20/30/40 · 21/31/41 |
| GS/D3D12 x86_64, Web Recomp / PCSX2 | 52 / 53 | 22/32/42 · 23/33/43 |

Desde as famílias 34–43, o snapshot registra o prazo do VSINT pendente no
vetor de eventos do EE. Um estado anterior já contém o CSR e o FIELD produzidos pelo
runtime da época. A leitura conserva esses valores e os eventos gravados,
e o próximo VBlank aplica a fase atual. [Regressão C365](evidence/video-phase.json).

As famílias 44–53 gravam a divisão entre a fila de entrada e o buffer
interno do IPU. `CTRL.IFC` e `BP.IFC` leem a mesma contagem da fila. O FDEC
aplica o avanço ao iniciar o comando e conserva a fase durante
a espera pela leitura. Ao carregar um estado legado, o runtime preserva
bytes e cursor e recupera o prefetch quando um FDEC concluído comprova a
leitura. Nos demais casos, os dados restantes começam na fila.
[Manual do Emotion Engine, §8.3](https://studylib.net/doc/25813272/emotion-engine-user-s-manual).

Fora de FDEC e VDEC, a leitura de `IPU_CMD` solicita 32 bits sem mover o
cursor e só atualiza o valor retido quando os dados estão completos.
FDEC e VDEC expõem o resultado do comando. O snapshot conserva o valor
retido no campo existente `g_result`. [Regressão C387](evidence/ipu-command-data-integrated.json).

Com um canal DMA ativo, a escrita em `CHCR` só pode mudar `STR`.
Limpar o bit interrompe a transferência. Com o canal parado, a próxima
escrita pode alterar direção, modo e tag. O formato de snapshot registra
o estado do canal nos mesmos campos. [Regressão C389](evidence/dmac-chcr-integrated.json).

O overflow oculto de ACC acompanha CPU e contexto de thread. No ABI ARM64
medido, ocupa padding da CPU de 1.440 bytes; a thread cresce de 768 para
784 bytes em memória. O registro por campos ocupa **760 bytes**, contra
756 nos formatos 14–23. O leitor POD legado consome o prefixo congelado
de 768 bytes, com offsets/tamanhos conferidos na compilação.

Estados anteriores a 24 inicializam o histórico ausente em zero, inclusive
quando o padding antigo contém outros bits. Isso não reconstrói o histórico
que o produtor antigo não salvava. Registros atuais recusam valores diferentes
de 0/1. CPU e thread são lidas em temporários; truncamento/flag inválida
preservam esses destinos, sem tornar o load inteiro transacional.

A preparação usa os mesmos headers/codec em build, refresh e GS; archive e
13 headers efetivos ficam vinculados no receipt. Executáveis antigos mantêm
seus leitores antigos. Memory cards são separados dos snapshots. Outros
PODs, ordem de bytes nativa e ABIs mantêm limites de portabilidade integral.
[Regressões e limites](evidence/ee-accumulator.json).

## Resolução e responsabilidade de cada camada

Rust coordena configuração, validação e execução. O backend GS/wgpu faz
rasterização, amostragem e apresentação. A escala interna `PS2_SCALE` 1–8 é
escolhida ao iniciar e não exige recompilar o jogo; a CLI padrão usa 1×.
Escala interna, tamanho da janela e HiDPI são configurações distintas.
4K requer ampliar/validar o backend e medir frame time, imagem e áudio;
configuração Rust mantém 1× como padrão e identifica a ampliação como experimental.

O resultado AOT fica salvo por build/revisão. `run` verifica e carrega esse
executável. `build` traduz/compila; `compile-vu` amplia cobertura e
`refresh-runtime` recompila dependências invalidadas e relinka no perfil
ordinário. Hashes,
carregamento e criação de pipelines GPU têm custo de inicialização próprio.
[Renderização](rendering.md) · [Áudio/cadência](audio-timing.md).

O cache do recompilador é separado do bootstrap. Uma revisão derivada do pin
e da adaptação de codegen acompanha os fontes gerados; no perfil ordinário,
refresh refaz EE somente quando essa revisão muda. Regeneração reutiliza ELF/entries originais,
mantém fontes VU e grava apenas conteúdo alterado. Falhas preservam runner e
receipt anteriores; o próximo link não confia no timestamp do binário restaurado.

No perfil ISO nativo, `gs_incremental.rs` verifica os inputs anteriores e usa
`port.sh --no-explore` em stage novo. EE/VU são recompilados pelo pipeline
original; a origem v3 separa descoberta inicial, AOT atual e linhagem. O receipt
é publicado ao fim, preservando o artefato selecionado e os saves durante
falha/cancelamento. [Fluxo e limites](development.md#continuação-do-perfil-nativo-direto).

## Backend gráfico por hardware — em avaliação

AOT e arquitetura gráfica resolvem custos diferentes. Traduzir EE/VU para
ARM64 preserva o trabalho de CPU; o GS atual rasteriza primitivas em compute
shaders. Metal compila esses shaders para a GPU, mas isso não transforma o
algoritmo em rasterização pelas unidades dedicadas da GPU.

A prioridade é estabilizar o GS/Metal do PCSX2 no macOS, preservando EE/VU
AOT e o host de janela/áudio PS2 Web. O caminho padrão continua PS2 Web
Recomp → wgpu → Metal; o GS por hardware tem fluxo opt-in reproduzível na CLI.
Rust seleciona o backend pelo sistema-alvo. O driver CMake compartilhado
aceita AOT importado ou gerado pelos tradutores existentes. `build-gs --iso`
orquestra descoberta EE/VU, GS, registro e execução no macOS/Metal e
Linux/Vulkan; origem direta e importação legada têm contratos distintos.
A implementação Linux ainda exige qualificação própria por jogo, GPU e
pacote. O componente Direct3D 12/Windows reutiliza `GSDevice12`, seus shaders e
as bibliotecas originais; seu gate nativo usa WARP com programas próprios.
O builder de jogo Windows, janela/áudio e GPU física mantêm aceite separado.
[Contrato do host](development.md#host-aot-nativo-compartilhado).
O build Metal experimental usa três bibliotecas GPU originais fixadas do PCSX2
instalado. Adoção exige aceite dos dois jogos, áudio e transições de janela.

| Componente mantido | Condição de retirada |
|---|---|
| GS/wgpu experimental | GS/Metal aprovado nos dois jogos, desempenho, áudio e transições; preservar um controle |
| Protótipos privados da ponte Metal | Build Rust/CMake reproduzido e validado; conservar referência útil e saves |
| Renderer compute vigente | Substituição e pacote independente validados; preservar EE/VU AOT e persistência |

wgpu também oferece pipelines gráficos com rasterização por hardware. O custo
medido do compute atual não demonstra um limite da API nem impossibilidade de
4×. Reutilizar o GS e seu backend Metal exige uma ponte de integração; manter
wgpu com esse mesmo GS exigiria implementar e manter outro backend de device.
Essa implementação adicional deve preservar o frontend GS e comprovar
feedback, shaders, desempenho e transições de janela antes da adoção.

| Alternativa | Benefício | Trabalho e limite |
|---|---|---|
| Compute GS existente | Preserva a integração, estados e backend wgpu atuais | C34 apresentou 47,9/47,8 FPS em um trecho de GoW II em 2×; não há evidência de paridade em 4× |
| Reutilizar GS por hardware do PCSX2 | Aproveita rasterização gráfica, cache de targets e pipelines especializados existentes | Protótipo GoW II executado em 2×/4×; precisa fechar áudio/apresentação, desempenho comparável, fidelidade e empacotamento |
| GS do PCSX2 com novo backend wgpu | Preservaria uma API gráfica portátil usando rasterização por hardware e o host atual | Device parcial com frontend GS e FIFO comparados no M4; implementação completa, cenas, FPS e demais plataformas pendentes |

O componente experimental [`native/gs_wgpu`](../native/gs_wgpu/README.md)
implementa a interface `GSDevice` sobre o **wgpu-native 29.0.1.1 fixado**.
`GSState`, `GSRendererHW`, cache, seletores e shaders são reutilizados.
O host fornece instance/device; o componente retém esses handles e não cria
outra janela, superfície, seleção de adapter ou saída de áudio. O device
precisa habilitar `Depth32FloatStencil8` e `DualSourceBlending`.

`AotSession` reúne a propriedade do frontend GS e o contrato GIF/FIFO/frames
sobre esse contexto emprestado. O host conserva filas e serviços. O codec usa
Freeze/Defrost fixado e recusa leitura FIFO pendente omitida pelo formato
original. [Fronteira C41](rendering.md#sessão-gs-e-snapshots-aot).

C42 torna o host experimental compilável por Rust/CMake: importa o AOT já
existente e o grafo exportado do GS, prepara adaptações no consumidor da fila
e reutiliza runtime, janela e áudio PS2 Web. No caminho wgpu, `runtime/HostGPU`
possui os handles de device/superfície; o device Metal original conserva a
apresentação Metal. `RuntimeBridge` possui a sessão e encerra o GS
na thread proprietária antes do host SDL. Os serviços de teste não são
vinculados ao runner. Inputs, headers e bibliotecas são verificados antes e
depois do build; o cache separado não substitui o runner/receipt normal.
[Build e fronteiras de escrita](development.md#build-experimental-do-runner-gs).

A CLI expõe `build-gs` e `run/verify --native-gs` para esse caminho opt-in.
Para homologar o fluxo ordinário, o empacotador pode ativar GS nativo no
manifesto do candidato. Esse modo usa os insumos incluídos nos builds e
nas atualizações. Os comandos de verificação e execução leem o mesmo
recibo. `--legacy-gs` volta ao recibo Web Recomp quando solicitado.
`gs_runtime.rs` registra artefatos por hash e publica o recibo depois de
copiar/verificar executável, ELF, origem e shaders. O diretório verificado
chega ao host por `PS2_GS_RESOURCES`; o cache de compilação não fornece
recursos ao processo lançado. O runner vinculado é independente de refreshes
AOT posteriores. Cards conservam a identidade por ELF.
`macos_libraries.rs` fecha as dependências dinâmicas contra os pins e prepara
oito dylibs/avisos com load paths relativos, em cópias assinadas e identificadas por hash.
Novos artefatos/launches carregam essas cópias; receipts antigos conservam
o contrato anterior. Preparo de consumo e adoção como padrão ainda têm
gates próprios. [Distribuição](distribution.md#bibliotecas-do-gsmetal).

Os shaders Vulkan do GS mantêm seus cálculos. A adaptação explicita varyings,
separa textura/sampler, remapeia constantes e ajusta as convenções de viewport.
Pontos expandidos são centralizados na posição do ponto de hardware. Os
hashes e as transformações estão no [manifesto do componente](../native/gs_wgpu/provenance.json).

Feedback segue `multidraw_fb_copy`: snapshots GPU e cópias entre grupos da
`drawlist`, na ordem original. Em AA1 ampliado, a área copiada inclui a borda
expandida em unidades de pixel nativo. A profundidade usa snapshots DS na GPU
e uma view do aspecto depth para o shader; o readback DS → R32F também fica
na GPU até o download solicitado. Uploads ordenam o trabalho já codificado,
clears continuam pendentes até o uso e downloads podem ser remapeados.

A matriz sintética compara cor física e FIFO nativo de cor/Z com o Metal
original em 1×/2×/4×. Cobre expansão, AA1, composição PCRTC e históricos de
weave/bob/blend/MAD. O triângulo nativo coincide com o rasterizador SW;
o diferencial estrito de pontos fracionários HW/SW conserva 18 diferenças.
Esse resultado continua reprovado e também ocorre com o Metal original.

A preparação Rust confere os quatro shaders e gera um header embutível;
o CMake verifica seus hashes contra o manifesto versionado.
O build Rust/CMake recompila o componente com a árvore GS original verificada;
usa pré-requisitos de desenvolvimento já disponíveis nas versões fixadas.
Ainda faltam aquisição automática dos pré-requisitos e cobertura completa
de conversores/hazards, profundidade, multipass e apresentação. EXTBUF/YUV
e os primeiros campos do histórico de entrelaçamento não têm aceite.
Os replays AOT dos dois jogos preservam as 57 capturas 2× da sessão C41;
diferenças residuais contra Metal e o restore GoW I continuam abertos.
FPS/áudio com foco e transições exigem aceitação própria antes da adoção.
[Build, medidas e limites](evidence/gs-wgpu-aot-build.json).

O ponto de integração candidato é o consumidor da fila GS, após a ordenação
dos pacotes GIF. EE/VU AOT, DMA/VIF, IOP, áudio, input e cards continuam no
runtime atual. A ponte precisa cobrir:

- Pacotes GIF com estado separado por path e os sinais observáveis pela CPU.
- Registradores privilegiados, campos entrelaçados e apresentação no VBlank original.
- Transferências/readback com fence somente quando o consumidor exige os dados.
- Reset e snapshots identificados por backend, com migração ou recusa explícita
  de estados incompatíveis; memory cards permanecem independentes.
- Janela SDL/AppKit e ciclo de vida do device Metal sob um único proprietário.

O fonte oferece essas operações em `GS.h`/`GSState`, mas o alvo
`pcsx2-gsrunner` liga ao núcleo `PCSX2` completo. Configuração, Host, ImGui e
recursos também participam do componente: não há uma biblioteca GS pronta
para substituir `wgpu-native` no pacote instalado. O código GS usa
`GPL-3.0+`; adotá-lo exige pin, fontes/notices e revisão do pacote resultante.
PCSX2 continua sendo somente referência na implementação vigente.

A primeira prova isolou o GS da versão **2.8.2**, correspondente ao PCSX2
instalado, e o ligou em ARM64 sem as implementações de CPU EE/VU/IOP do PCSX2.
Fontes GS, cache e backend Metal permanecem inalterados. Uma ponte privada
fornece os serviços de host; os shaders são lidos do aplicativo 2.8.2 existente.
O build isolado passou com as ferramentas já disponíveis, sem exigir SDL3.
Isso não entrega ainda um pacote independente do aplicativo instalado.

Comandos GIF sintéticos passaram por GS → Metal → readback em 1×/2×/4×:
184.320 comparações de pixels, incluindo texturas físicas ampliadas, e
restauração do estado GS após uma alteração. O slot de entrada 0 exige
um pacote completo encerrado por EOP por chamada; a ponte deve respeitar
esse contrato. A execução foi
sem janela e não usou código AOT de jogos.
[Identidades, método e limites](evidence/gs-hardware-proof.json).

O protótipo seguinte conectou essa fila ao AOT de GoW II. O path1 usa a entrada
genérica `Transfer<3>` de streaming, como o MTGS, preservando fragmentos e
múltiplos EOP; paths2/3 mantêm suas entradas independentes. O estado acrescenta
os bytes inicializados de um read FIFO ativo ao freeze/defrost original.
Fixtures passaram em 1×/2×/4× e um replay contínuo/retomado preservou o snapshot
inteiro. As sessões observadas em 2×/4× tiveram corte de áudio ao alternar
janelas: a aquisição Metal já iniciada bloqueou o GS e, depois, o produtor PCM.
A candidata de apresentação assíncrona ainda não passou pelo gate de desempenho.
[Resultados e limites](evidence/gs-aot-proof.json).

Feedback/alpha/PCRTC, subpixels, apresentação e gameplay com AOT próprio
exigem ampliar a validação, com medições comparáveis em 1×/2×/4× e áudio.
O teste sintético não fecha fidelidade ou desempenho sustentado. A adoção
depende de comportamento preservado, ganho no caminho real e revisão
independente; a autorização do proprietário não substitui esses critérios.
Os backends gráficos existentes do GS permitem estudar Windows/Linux depois;
suporte nessas plataformas depende de build e execução próprios.

[Medições e limites](performance.md) · Fontes PCSX2:
[interface GS](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2/GS/GS.h),
[build do GSRunner](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2-gsrunner/CMakeLists.txt).
A prova usa a [versão 2.8.2 fixada](https://github.com/PCSX2/pcsx2/tree/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3).

## SPU2 original como componente candidato

`native/spu2` compartilha a fonte PCSX2 fixada do GS. O DSP, DMA e
Freeze/Thaw originais recebem callbacks para RAM, registradores e jobs do IOP
PS2 Web existente. A fronteira entrega PCM ao sink atual; não importa CPUs
PCSX2 nem executa o jogo nos testes de componente.

O snapshot próprio conserva histórico ADPCM em consumo, IRQs e lote PCM.
Rust inclui os arquivos e a escolha do mixer na identidade do build. Em
GS/Metal, build-gs --spu2 pcsx2 seleciona a candidata pelo CMake, que retira as
duas unidades IOP substituídas e liga a ponte/DSP originais. O backend é
registrado no receipt e confirmado pelo executável; o padrão continua
web-recomp. Os targets de validação permanecem separados. O SPU2 vigente será retirado após aceitar o substituto
nos dois jogos, estado, MMIO/DMA, pacote, EOF, AV sync, áudio e desempenho.
A candidata permanece opt-in até esse aceite. As famílias por mixer ficam
na [tabela de snapshots](#snapshots-e-threads-ee). O cabeçalho recusa
combinações incompatíveis antes de ler CPU/RAM. Receipts antigos sem campo
SPU2 conservam o contrato original.
[Contrato e limites](audio-timing.md#componente-dsp-original-em-arm64).
