# Changelog

**Português (Brasil)** · [English](CHANGELOG.en.md)

## 0.1.0-preview.1

- **Prévia técnica:** guia PT/EN para o fluxo com ISO própria, pacotes Metal,
  Vulkan e Direct3D 12, com o escopo de validação por plataforma.
  [Instalação e escopo](docs/distribution.md#instalar-a-prévia-técnica).
- **Capturas em 4K:** gameplay em Atenas e Rhodes em saída Metal 3840 × 2160
  a 2× interno no M4. [Medições](docs/evidence/macos-metal-uhd-preview-c1276.json).
- **Pacotes:** macOS ARM64 como referência, Linux e Windows x86_64 experimentais.
  [Arquivos e verificações](docs/evidence/technical-preview-packages.json).

## Histórico da integração

- A extração do GS tem um limite de 180 s no Windows. A preparação tenta
  remover a pasta temporária após sucesso ou falha. A VM registrou o extrator
  ativo na marca de 75 s. [Medição](docs/evidence/windows-gs-source-extraction-c833.json).

- **Aquecimento GS/Metal:** o launcher reaproveita pipelines observados
  localmente, por jogo, escala e identidade do build. Os replays a 2× de
  GoW I e II preservam estado, PCM e imagens amostradas.
  [Verificação do perfil](docs/evidence/gs-metal-launcher-profile-c665-c666.json).

- **Validação de instalação no macOS:** o smoke usa o caminho Unicode
  retornado pelo volume para conferir a instalação extraída. O C668 passa
  inventário, reparo e execução sem janela em 1× e 2× dos dois GoWs.
  [Verificação do ZIP Metal](docs/evidence/macos-metal-delivery-c668.json).

- **Primeira abertura no Windows:** a CLI do ZIP passa a pedir o vínculo
  estático do runtime C do MSVC. O empacotador confere os imports PE.
  [Diagnóstico em VM limpa](docs/evidence/windows-clean-launch-2022.json).

- **DMA de entrada do IPU** agora percorre o contador de 16 bits ao iniciar
  uma transferência normal com `QWC=0`. GoW II volta ao gameplay após a
  cinemática de Prometeu. [Evidência](docs/evidence/ipu-dma-normal-zero.json).

- **Flags aritméticos EE:** overflow/underflow do modelo existente alimentam
  O/U e sticky SO/SU; ACC mantém seu histórico independente. ABS/NEG/MIN/MAX
  limpam as causas sem mudar resultados. Refresh regenera EE/AOT coerentes;
  DIV/SQRT/RSQRT, VU e formatos de snapshot preservados.

- **Descoberta no pacote Mac:** bibliotecas portáveis preparadas antes do link
  do GS/host e reutilizadas na finalização; elimina imports absolutos do
  Homebrew nas rodadas de descoberta, preservando os inputs fixados.

- **Ferramentas no pacote Mac:** CMake/Ninja fixados com recursos e licenças;
  o bootstrap prepara cópias privadas e preserva a CLI, sem instalá-los globalmente.

- **Dependências GS/Metal no pacote:** headers, oito dylibs e avisos nas
  versões fixadas, com importação CMake explícita e verificação Rust antes/depois
  do build. Prefixo incompleto/adulterado é recusado sem fallback instalado;
  ferramentas/SDK e instalação limpa completa mantêm critérios próprios.

- **Atualização ISO nativa:** `compile-vu` e `refresh-runtime` aceitam
  `--native-gs --source-archive`. Reutilizam os inputs de descoberta no
  pipeline original sem nova exploração, com stage separado e origem v3.
  Publicação ao fim conserva o perfil anterior durante falha/cancelamento.

- **Candidatos por alvo:** núcleo comum de inventário/notices, target Cargo
  explícito e inspeção ELF/PE. Linux usa TAR.GZ; Windows usa ZIP. O pacote
  macOS conserva schema1. Consumo extraído tem prova própria na CI; builds
  de jogos, fechamento de dependências e instalação limpa mantêm aceite separado.

- **Diagnóstico por alvo:** `doctor` usa os caches reais dos geradores e
  distingue bootstrap, preparo pendente, recibo verificado e revisão anterior.
  Confere os bytes registrados e a arquitetura sem reconstruir o cache.
  Código 0 indica diagnóstico concluído; dependências e prontidão permanecem explícitas.

- **Build ISO Windows:** a CLI direta reutiliza a descoberta/recompilação
  EE/VU e o GS/D3D12 com `--dependency-archives`. O perfil e os recursos
  registrados são verificados antes de executar; aberturas seguintes usam
  o build existente. O host preserva o nome ELF no boot guest e grava cards
  com temporário exclusivo, sincronização e substituição recuperável por retry.
  Qualificação por alvo/edição e pacotes mantêm critérios próprios.

- **Feedback Vulkan (C83):** configura anexos/subpass para framebuffer fetch
  mesmo sem barreiras explícitas. Corrige DATE/transparência sem desativar a
  capacidade ou alterar shaders/código dos jogos; regressão literal compartilhada.

- **Alinhamento GIF (C81):** a ponte fornece entradas alinhadas em 16 bytes
  ao GS original, com scratch reutilizado apenas quando necessário. Corrige
  falha de payload VIF no x86; decoder, shaders, AOT e formatos preservados.
  Regressão própria e replays Metal 2× dos dois jogos conferidos.

- **Capacidade de snapshots (C78):** Vulkan compartilha o teto nativo de
  576 MiB com Metal; formatos, compressão, validações e limites internos preservados.
  Regressão própria de estado grande e continuação em processo novo; ponte
  e replays 2× dos dois GoWs conferidos.

- **Pedidos de snapshot (C77):** save pendente atendido no ponto seguro ao
  encerrar; fila fechada, callbacks/cancelamentos explícitos e erros reais
  propagados. Codec, clocks e código dos jogos preservados. Controles próprios
  e retomadas 2× dos dois GoWs conferidos; campanhas e aceite AV separados.

- **Qualificação VU AOT (C76):** o fluxo existente de gravação/compilação
  conserva 500 entradas e acrescenta sete no candidato GoW I GS/Metal.
  Replays 2× preservam estado, PCM, ciclos e imagens; 601 frames zeram os
  15.626 fallbacks observados. Compilador/runtime e perfis diários preservados;
  desempenho e campanhas mantêm aceite próprio.

- **Build ISO nativo (C73):** `build-gs --iso` reutiliza descoberta EE/VU e
  host/GS compartilhado, sem build normal intermediário. Origem direta v2,
  bibliotecas/recursos verificados e bootstrap Linux com toolchains separadas.
  Vulkan recebe a janela antes de selecionar extensões/fila de apresentação,
  incluindo a abertura com aquecimento. O encerramento registra o resultado
  real após fechar o GS, no retorno ao wrapper ou antes do `_Exit` da janela.
  Fluxo próprio aprovado no Mac e na CI Linux x86_64/Vulkan por software,
  incluindo X11 virtual normal/com aquecimento e retomada integral. Regressão
  curta dos GoWs preservada; jogos Linux e experiência interativa em qualificação.

- **Host AOT nativo (C72):** driver CMake compartilhado por Metal/Vulkan,
  com archive importado ou fontes do recompilador existente. Preserva o
  host SDL/áudio, separa estados Vulkan por ISA/mixer e usa o SHA-256 da
  dependência existente. A orquestração Rust direta vem em C73.

- **Snapshots GS5 (C71):** Metal/Vulkan preservam os contadores do VSync
  anterior, mantendo a detecção de frames ociosos e a idade do cache após
  load. Leitores legados conservam seus limites; headers AOT e cards
  mantêm seus contratos.

- **GS/Vulkan (C70):** builder isolado Linux por ISA, shaders originais e
  snapshots vinculados ao layout físico D32/S8. Compilador GLSL original
  fixado; CI gráfica x86_64 separada. Host e orquestração vêm em C72/C73.

- **Execução macOS (C69):** um staging por jogo substitui cópias acumuladas
  por sessão. Cada abertura recebe arquivo novo assinado/verificado;
  bibliotecas são reutilizadas e a origem acompanha o log.

- **Estado EE (C68):** threads usam campos explícitos, sem padding ABI nos
  novos formatos. Leitura legada preservada por família de renderer/mixer;
  memory cards e headers AOT permanecem separados desse contrato.

- **MIN/MAX EE (C67):** seleção lógica conserva zeros, subnormais e expoente
  estendido sem flush de entrada. Flags, comparações e VU preservam seus
  caminhos existentes.

- **Coerência GS/Metal (C66):** crescimento preserva os campos GPU e os
  uploads CPU pendentes; margens são sincronizadas antes do mapeamento.
  Cobertura física conservadora, descarte por autoridade de escrita e
  regressão de transferências parciais em 1×–4×; integração segue opt-in.

- **Clear ColorClip Metal (C65):** divisores float conservam RGB e alfa
  na inicialização adiada. Regressão pelo frontend e replays dos GoWs
  conferidos; GS nativo permanece opt-in.

- **Uploads parciais GS (C64):** a invalidação acompanha os pixels entregues
  em cada fragmento, preservando o restante do target GPU. Mantém o swizzler
  original e fallbacks conservadores; regressão própria e replays 2× dos GoWs.

- **Regiões sujas GS (C63):** a união mantém o intervalo não escrito entre
  uploads, inclusive fora da área válida do target. Regressão própria no
  componente Metal e replays 2× dos dois GoWs; integração continua opt-in.

- **Inicialização Metal (C62):** o GS opt-in rastreia a dependência entre
  preencher os índices e seu primeiro uso GPU. Regressão com reversão e
  replays 2× dos GoWs conferidos; atraso artificial restrito ao alvo de teste.

- **Contrato de engenharia:** checks nativos e revisão em `main`; o SDK é
  dependência técnica. CI e cobertura de opções mantêm critérios próprios.

- **Histórico de uploads GS (C61):** o build opt-in mantém formatos e larguras
  de destino distintos em registros separados, sem alterar shaders ou o jogo.
  Cache vinculado à árvore efetiva; regressão própria e replays preservados.

- **Condição DMA (C60):** os desvios BC0 consultam as flags de conclusão
  selecionadas em vez de uma constante. Estado DMA e controle FCR preservados;
  seis observações publicadas, delay slots e contratos de estado têm gates nativos.

- **Crivo VIF da referência:** compara JIT e C++ originais, conservando
  componentes indeterminadas e sensibilidade à partição DMA. Expectativas
  e diagnóstico estrito mantidos; nenhuma candidata de runtime adotada.

- **Pacote macOS C60:** atualização manual no mesmo caminho preserva
  cards/AOT/artefatos antigos e recusa payloads adulterados. Novos GS reutilizam
  AOT e passam no programa de condição DMA; ambos os jogos conservam estado/PCM
  completos e 61 imagens pós-load em 2×. Ad hoc; sem aceite de release confiável.

- **Interrupções VIF (C59):** com ERR.MII=0, MARK(I) sinaliza INT sem parar.
  O comando ativa MRK e a escrita EE limpa a detecção; VPS distingue comando
  bloqueado. Decoder, clocks, ABI e estado conservam seus contratos.

- **Diagnóstico VIF por formato:** transporte próprio cobre formatos, ciclos
  e continuação contra o núcleo original; `--suite vif-formats` mantém as
  diferenças estritas e retorna falha. Nenhuma candidata de runtime adotada.

- **Atualização manual GS3→GS4:** preflight/inventário, recusa de pacote
  adulterado e preservação de cards/configuração adicional/AOT/artefatos
  anteriores. Nova CLI executa GS3; reconstrução GS4 reutiliza AOT e mantém
  imagens/PCM/ciclos nos trechos dos dois GoWs. Sem aceite de atomicidade
  ou recuperação de interrupção.

- **Pacote GS4/C57/C58:** consumidor macOS recompila AOT dos dois GoWs e
  preserva imagens/estado/PCM nas retomadas em 2×. Estados GS3 gráficos
  carregam e são regravados como GS4; assinatura ad hoc e dependências
  preparadas mantêm os limites de distribuição.

- **Diagnóstico de uploads GS:** controles GIF/FIFO, canais físicos e campo
  afim separam coerência de VRAM de alinhamento. A mudança global de fase
  foi rejeitada; runtime e shaders preservados.

- **Readback pontual (C58):** centros físicos explícitos em escalas pares,
  estabilizando RGBA32/Z32 entre recortes de tamanhos diferentes. Padrões
  próprios 1×–8× e replays 2× dos dois jogos conferidos; formatos de estado
  preservados e fidelidade geral ainda aberta.

- **Primitivas GS/Metal (C57):** GS4 conserva vértices pendentes, cursores e
  ring XY, com leitura GS1/2/3 e formato da máquina preservados. Montagem e
  raster continuam no frontend original. Transporte e replays 2× conferidos;
  a diferença estrita de Flush original mantém aceite separado e aberto.

- **Comparação funcional AOT:** duas rotinas reais por GoW com a mesma entrada
  original e archives normais intactos. Uma coincide integralmente por jogo;
  a outra mantém divergências numéricas. Breakpoints de operandos isolam SQRT/DIV;
  não há mudança de runtime nem aceite global de estado/timing.

- **Estado GS/Metal (C56):** envelope GS3 conserva pixels ampliados de cor,
  profundidade/stencil, metadados, épocas, transferências e cursores GIF.
  GS1/2 continuam legíveis; estado da máquina v12/v13 e cards preservados.
  Replays finitos dos dois GoWs mantêm todos os frames pós-load, estado final
  inteiro e PCM; o pacote ARM64 também passou com AOT novo dos dois jogos e
  atualização manual preservando dados/builds. Entrelaçamento, cenas prolongadas
  e aceite interativo permanecem abertos.

- **Verificação de instalação:** `--verify-installed` confere o payload
  declarado após o bootstrap, sem percorrer builds/saves. O modo de extração
  intacta continua estrito; metadados e diretórios ligados são recusados.
  Atualização manual no mesmo caminho qualificada com cards/configuração/AOT
  preservados e replays dos dois GoWs no pacote corrigido.

- **Identidade de boot GS (C55):** novos artefatos conservam o nome do ELF
  original, preservando `argv[0]`. Origem por hash e diretório confinado;
  receipts anteriores continuam legíveis e podem ser reconstruídos.

- **SPU2 no build nativo (C54):** opção experimental --spu2 pcsx2, identidade
  no cache/receipt/log e snapshots GS/Metal v13. O padrão web-recomp/v12 e
  receipts antigos permanecem aceitos; memory cards não mudam.

- **Finalização PCM (C53):** entrega do lote parcial do DSP candidato antes
  do EOF, sem novos ciclos ou mudança de ganho. Regressão em todos os resíduos
  de 32 amostras, com PCM original, WAV e transporte existente.

- **DICR/DICR2 (C52):** resumo, máscaras de conclusão DMA e reavaliação
  de IRQ corrigidos no IOP comum. Regressão com 792 escritas e 5.148 sequências
  de conclusão/ack/habilitação contra o núcleo original; clocks e estado preservados.

- **Componente SPU2 candidato (C51):** DSP/DMA originais ligados ao IOP real
  em targets de validação Rust/CMake. Estado conserva blocos ADPCM em consumo,
  IRQs e PCM pendentes; 20 entradas, 115 checks e retomadas independentes.
  Adoção, escuta e desempenho dos jogos continuam pendentes.

- **Diagnóstico SPU2:** amostras offline do mixer original e comparador estrito
  de roteamento/envelope. Diferenças atuais preservadas; nenhuma mudança no
  áudio do produto ou alegação de fidelidade DSP completa.

- **Oráculo de continuação VIF:** 80 streams/160 observações de registradores,
  ROW e memória VU, com expectativas de ambos os modos EE originais. Diagnóstico
  de reset abortado separado; decoder e comportamento do produto preservados.

- **Telemetria GS/Metal (C50):** tempo de comandos concluídos pela API original,
  com capacidade explícita e handoff SDL. Sem novas esperas GPU por frame;
  contador separado de snapshots e da utilização total do chip.

- **Pacote GS/Metal opt-in:** `--gs-source-archive` inclui fontes GS e três
  shaders por hash. Rust consome os recursos empacotados; a CLI pronta
  orquestra o build local com dependências fixadas, dispensando o toolchain Rust
  na instalação de consumo.

- **VIF NUM parcial (C49):** o contador considera o payload já recebido,
  preservando o decoder e o formato de estados. Oitenta casos contra o núcleo
  original: 48→0 divergências; gates VIF anteriores e estados parciais preservados.

- **Bibliotecas GS/Metal:** fechamento transitivo fixado, oito dylibs e avisos
  preservados em cópias próprias. Caminhos relativos e assinatura ad hoc
  permitem execução sem Homebrew/cache GS; receipts antigos continuam legíveis.

- **GS nativo na CLI (experimental):** `build-gs` importa o AOT e publica
  um recibo atômico com executável, ELF e shaders Metal próprios. `run/verify
  --native-gs` conferem origem/recursos; execução exige escala e teardown
  explícitos. Falhas preservam o artefato anterior; adoção, áudio e FPS abertos.

- **Cadência CRT (C48):** eventos EE respeitam o modo `SetGsCrt` e conservam
  o prazo agendado, sem acumular atraso de basic blocks. Seis modos comparados
  com o núcleo original; 30 execuções AOT e dois ciclos de snapshot verificam
  cadência/restauração. Clocks EE/IOP, AOT e layouts de estado preservados;
  fases completas, AV sync e comportamento dos jogos mantêm aceite separado.

- **Build GS por alvo (experimental):** Rust seleciona GS/Metal no macOS e
  confere bibliotecas GPU fixadas. Snapshots distinguem Metal/wgpu; builders
  Linux/Windows e aceite de jogos/janela permanecem pendentes.

- **Consistência de estados C47:** GoW I/II preservam snapshots normais v7
  inteiros, ciclos e capturas após retomada nos trechos medidos. Controle de
  input detecta diferenças; comparação independente e GS experimental separados.

- **Unidade numérica EE (C47):** DIV.S/SQRT.S reutilizam os corpos inteiros
  PS2Float já integrados. Novo gate de console: 359 casos/380 valores,
  77→0 casos divergentes; flags, VU e formatos de estado preservados.

- **Oráculo CLIP VU:** programas ISC reproduzíveis, 28 leituras VU0 publicadas
  e projeções VU1 em AOT/interpretadores. Controles de registro/seletor e
  9.280 bytes conferidos; transporte EE/DMA compartilhado preserva VIF.
  Sem mudança no runtime ou nova alegação de compatibilidade dos jogos.

- **Recursos GS/wgpu:** samplers com cache limitado e feedback RT/DS pelo pool
  existente do GS. Fixtures verificam mipmaps, limpeza com comandos pendentes
  e conteúdo sujo reutilizado; cadência/áudio em 2× mantêm aceite separado.
- **Referência de estado GS:** o controle Metal direto da fixture conserva o
  mesmo histórico nativo de dimensões de C44. Históricos ampliados continuam
  reprovados; runtime e shaders permanecem iguais.
- **Histórico GS (C44):** snapshots experimentais preservam dimensões nativas,
  ordem MRU e idade do cache. Formato de máquina 11/GS 2 lê 10/1; formatos
  normais permanecem inalterados. Uma árvore ativa auditada mantém fontes,
  includes e PCH coerentes. O replay GoW I 1× coincide após load; cobertura
  completa e a diferença curta GoW II continuam abertas.
- **Clear RTA (C43):** alfa do clear otimizado usa a quantização da escrita
  TFX; uma fonte GS derivada por hash mantém a árvore original intacta.
  Fixtures verificam clear/TFX/VRAM e o histórico em 1×; restore GoW I e
  históricos ampliados permanecem abertos.

- **Build GS/AOT (C42):** entrada Rust/CMake compila o host experimental
  com o AOT existente e os targets exportados do GS. Staging completo com
  preimages, identidade de SDL/headers/bibliotecas e conferência antes/depois
  do build; cache separado preserva runner, receipt e cards normais.
  GoW I/II conservam os replays amostrados; adoção e aceite AV permanecem abertos.
- **Sessão GS/AOT (C41):** biblioteca sobre o frontend reutilizado, com
  proprietário único, handoff, GIF/FIFO/registradores e Freeze/Defrost fixado.
  Valida envelope antes de restaurar e recusa o cache FIFO pendente omitido
  pelo formato original. Fixtures próprias e replays preservam a integração;
  adoção no produto e aceite de janela/áudio permanecem abertos.
- **Coordenadas AA1 no GS/wgpu (C40):** expansão de linhas no sistema
  original GS/Metal, com conversão de Y na saída. Duas adaptações hashadas
  preservam os demais seletores e fórmulas; fixture própria verifica RGBA,
  profundidade não escrita e visibilidade de linhas curtas.
- **Cópias de profundidade no GS/wgpu (C39):** regiões de `Depth32FloatStencil8`
  chegam a `R32F` por uma leitura GPU da fonte inteira e offset no buffer.
  Preserva bits, guardas do destino e clears; fixtures próprias/Metal cobrem
  padding, bordas e origens deslocadas.
- **Leituras inteiras no GS/wgpu (C38):** saturação inferior por eixo e
  retorno zero no limite superior real da imagem. Quatro pontos de leitura
  adaptados com hashes; filtragem e framebuffer fetch mantêm seus caminhos.
  Oráculos próprios/Metal cobrem regiões, canais e fontes de cor/depth/R32F.
- **Profundidade Apple no GS/wgpu (C37):** reutiliza o ajuste do Metal do
  PCSX2, com bias antes da expansão AA1 e compensação antes do floor.
  Seleção pela identidade do adapter; GLSL preparado com hashes. GoW I/II
  têm replays próprios em 2×; aceite de fluidez/áudio continua pendente.
- **Host GS/wgpu experimental:** apresentação COPY em target emprestado pelo
  host, com submissão única de desenho/apresentação e continuidade GS nos skips.
  Uploads agrupados em páginas reutilizadas; FIX dinâmico fora da chave do
  pipeline, cache de módulos VS/PS e reutilização de passes HW compatíveis.
  Fixtures de pixels, profundidade, ordem e lifecycle;
  cadência/áudio em 2× continuam sob avaliação contra o GS/Metal.
- **Processos:** SIGINT e SIGTERM usam o mesmo cancelamento supervisionado.
- **GS experimental:** `native/gs_wgpu` reutiliza o GS do PCSX2 sobre pipelines
  gráficos wgpu, com AA1/depth, PCRTC e entrelaçamento comparados ao Metal.
  Código, fixtures e proveniência próprios sob GPL-3.0-or-later. Os quatro
  shaders têm preparação Rust auditada e incorporação CMake opt-in.
  Build Rust/CMake do componente a partir da fonte original verificada,
  com pré-requisitos locais fixados e cache supervisionado. AEM e saída de
  profundidade GLSL normalizados para Naga, sem mudar os cálculos do GS.
  Segunda passagem de alfa com AREF, máscaras, Z e feedback próprios;
  `no_color` preserva a cor, inclusive sem target de cor. Fontes nativas de
  profundidade/`R32F` têm bindings, samplers e cache próprios à classe do
  recurso; leitura linear comum de `R32F` é recusada explicitamente.
  ColorClip em RGBA16Unorm conserva transições e área acumulada do GS;
  conversores também usam o built-in de profundidade. Load AOT privado de
  GoW II chega a Rhodes Bathhouse com personagem/feixe. Oráculos próprios,
  comparação Metal e controles estritos separados; integração de produto,
  gameplay completo, aceite de áudio/cadência e FPS sustentado pendentes.
- **Integração:** CLI Rust com SDK fixado; GoW I e II na mesma base PS2 Web
  Recomp → wgpu → Metal, com builds AOT, receipts e saves separados.
- **Gráficos:** AA1 geral, composição dos dois circuitos PCRTC, sampler com
  precisão GS, recuperação de superfície e apresentação sincronizada.
- **Raster GPU:** grupos 8×8 processam os mesmos bins 16×16; regressões de
  VRAM, máscaras, profundidade e fases de subpixel cobrem escalas 1–8×.
  O perfil GPU melhorou no M4; aceitação de FPS sustentado permanece aberta.
- **Formatos GS:** descritores de textura/frame/Z pré-calculados na CPU;
  regressões de VRAM e decode em 13 formatos e fases de 1–8×.
- **Cache GS:** marcação e invalidação por páginas físicas preservam
  subpixels em uploads, cópias e consultas com bases não alinhadas.
- **Cópias GS:** snapshots limitados à área reservada preservam o histórico
  de display em transferências grandes; formatos e fases de 1–8× verificados.
- **Ordem das cópias:** eleição por campo para destinos sobrepostos preserva
  a última escrita do contrato CPU. Destinos provados distintos mantêm o
  caminho direto; limites e criação de buffers/grupos têm falha explícita.
- **Uploads de VRAM:** campos sobrepostos preservam a ordem do stream em
  todas as fases; conflitos com desenhos pendentes consideram o wrap físico.
  O supervisor GS encerra e recolhe o processo de teste ao ser cancelado.
- **Filtro de targets:** proveniência por campo seleciona a grade física
  de fontes renderizadas no bilinear ampliado. Feedback e caminhos nativos
  conservam a amostragem; estados v7 persistem a classificação e leem v6.
  C34 não atingiu 60 FPS no trecho GoW II em 2× medido, com falhas de áudio;
  avaliação da arquitetura gráfica passa a preceder novas otimizações do compute.
- **Áudio e cadência:** mixer com intermediários largos, transporte PCM SPSC,
  prefill/drenagem, consumidor GS separado da UI e disponibilidade AppKit
  controlando novas aquisições de apresentação no macOS.
- **Input e persistência:** teclado completo, prioridade do gamepad,
  composição de scripts e commit completo de memory cards com retry.
- **Relógio CDVD:** conversão GMT+9 avança dia, mês e ano antes de codificar
  o calendário BCD, nas interfaces IOP e RPC.
- **Controle FPU:** aliases CFC1 e bits fixos/graváveis de FCR31; 77 casos
  contra observações de hardware publicadas/licenciadas do ps2autotests.
  Cobertura completa das operações aritméticas permanece aberta.
- **DIV.S EE:** causas I/D e acumuladores SI/SD corretos; conversão para o
  valor mais próximo no EE mantém a VU anterior. Gate com 76 casos e
  todos os 36 resultados de divisão publicados pelo ps2autotests.
- **SQRT.S EE / cache:** flags I/D/SI e nearest em helper próprio do runtime;
  46 casos com todos os 21 resultados SQRT publicados. Cache separado dos
  recompiladores existentes, revisão do gerador e regressão falha/rollback/retry.
- **DMA/VIF:** ciclo WL=0 tratado como 256, ROW atualizado em MODE=3 e registradores
  de UNPACK pendente visíveis; V4_5 ignora MODE. Fixture EE própria com 570
  observações publicadas e controles de estado/shadow, mantendo o decoder existente.
- **RSQRT.S EE:** resultado numérico pelo modelo inteiro PS2Float reutilizado
  sob GPL; 125 slots conferidos contra observações publicadas. Causas I/D
  independentes e SI/SD persistentes mantêm os 47 casos de flags. Build/refresh
  vinculam archive e headers; importação GS recusa AOT incoerente ou legado
  até refresh explícito, com rollback/retry e cache aquecido verificados.
- **Engenharia:** dependências fixadas, staging auditado, fixtures próprias,
  documentação técnica PT/EN e créditos/notices dos componentes utilizados.
  Oráculo EE de 52 casos compara 896 bytes com capturas do PCSX2 2.8.2;
  o gate nativo recusa resultado incompleto ou divergente.
- **Preparação:** launcher release por padrão no bootstrap/script, com a
  mesma verificação integral de integridade e testes CLI em ambos os perfis.

- **Resolução interna:** seleção experimental 1–8× no renderer existente,
  limites do adapter e confirmação da escala efetiva; padrão 1× preservado.
  Cópia de targets em resolução ampliada e desempenho sustentado ainda abertos.

- **Pacote macOS:** candidato ZIP com CLI ARM64, inventário SHA/modos e
  notices Rust; bootstrap de dependências sem recompilar a CLI. SDL2 usa
  staging CMake com VERBATIM para caminhos com apóstrofos; saída privada
  verificada antes de criar arquivos. Developer ID/notarização pendentes.

Estado por jogo e limitações: [compatibilidade](docs/compatibility.md).
