# Plano mestre

**Português (Brasil)** · [English](en/master-plan.md)

| Marco | Estado | Escopo |
|---|---|---|
| M0 — Pesquisa/arquitetura | Concluído na fase inicial | Seleção de base/SDK, proveniência e contratos mínimos |
| M1 — Runtime nativo | Concluído no macOS ARM64 | Ferramentas e runner nativo existentes integrados |
| M2 — Launcher Rust | Concluído no escopo CLI | Inspect/build/run/verify, manifests, supervisão, integridade, VU incremental e refresh |
| M3 — GoW II | Integração funcional entregue; homologação parcial | Gameplay e três save points; progressão completa ainda aberta |
| M4 — GoW I | Concluído como integração funcional inicial | Mesma base PS2 Web, build ARM64, menu/cinematic e gameplay no navio |
| M5 — Validação diferencial | Parcial | Comparações com PCSX2, regressões e controle DualShock 4 aceito em GoW II. Campanhas, timing e divergências ainda em homologação |
| M6 — Otimização/qualidade | Parcial | AOT VU, correções gerais, launcher release medido e escala 1–8× opt-in; profiling sustentado e fidelidade ampliada abertos |
| M7 — Distribuição | Parcial | Prévia com ZIP ad hoc no macOS ARM64 e pacotes experimentais no Linux e Windows x86_64. A distribuição geral tem critérios próprios de CI, hardware e confiança. [Distribuição](distribution.md) |
| M8 — Generalização | Planejado | Terceiro título da ISO ao gameplay, save/load e cache. Ampliação da cobertura adiada no recorte da prévia |
| M9 — Interface e configuração automática | Planejado | Seleção da ISO, perfil gráfico medido por máquina e jogo, detecção e configuração dos controles |

M4 original exige integrar, reutilizar runtime e validar gameplay. A base
comum PS2 Web foi selecionada pelo proprietário para os dois títulos.
Fechar integração preserva os critérios completos de aceitação na
[matriz por jogo](compatibility.md).

## Recorte aprovado para a prévia técnica

A primeira entrega para jogadores tem macOS ARM64 como referência e inclui
pacotes experimentais Linux e Windows x86_64. Cada jogador fornece a ISO de
um jogo que possui. A tabela define o aceite da prévia. Os checklists de
engenharia abaixo preservam a cobertura que será ampliada na M8.

[Prévia v0.1.0-preview.1](https://github.com/eventanilha82/ps2-reloaded/releases/tag/v0.1.0-preview.1) · [Instalação](distribution.md#instalar-a-prévia-técnica).

| Marco | Essencial para a prévia | Evidência e pendência |
|---|---|---|
| M5 | GoW I (`SCUS_973.99`) e GoW II (`SCUS_974.81`) no Mac. Abrir pela própria ISO, jogar uma cena, conferir comandos, gravar/carregar e reabrir pelo cache. | Gameplay, comandos dos replays e persistência verificados nos dois jogos. [DualShock 4 físico em GoW II](evidence/macos-dualshock4-physical.json). Reaberturas de saves e cache em processos novos registradas no [C1260](evidence/macos-arm64-retail-save-reopens-c1260.json) e no [C1270](evidence/macos-metal-package-pacing-c1270.json). |
| M6 | Metal a 2× perto de 60 apresentações/s em cenas representativas no M4, 1× como opção segura e áudio ao alternar foco, minimizar, restaurar e usar tela cheia. | O [C1270](evidence/macos-metal-package-pacing-c1270.json) mede cerca de 60 apresentações/s nas duas cenas e zero faltas de áudio nas transições. A escuta na versão de entrega tem aceite separado. A matriz do ZIP de entrega mede 1× a 4× nas duas cenas a 3840 × 2160. [C1278](evidence/macos-metal-preview-scales-c1278.json). |
| M7 | Gerar os três pacotes da mesma revisão, conferir extração, CLI, inventário e SHA-256, incluir licenças e guias PT/EN e revisar o lote. No Mac, usar a assinatura local ad hoc. | Os três pacotes locais conferem na revisão `70de457`. Linux e Windows têm escopo experimental em VM. Developer ID e notarização ficam para o canal macOS que os exigir. [Recibo](evidence/technical-preview-packages.json). [Distribuição](distribution.md#instalar-a-prévia-técnica). |

### Divulgação da prévia

1. Usar o GitHub do PS2 Reloaded como endereço oficial da prévia. Apresentar
   a experiência com ISO própria, os dois jogos de referência e o nível de
   suporte de cada plataforma. Manter no mesmo endereço os pacotes, os
   hashes, as instruções PT/EN e os créditos. Receber problemas no GitHub
   Issues com jogo, edição, hardware e backend. Quando Discussions estiver
   habilitado, usar uma conversa própria para compartilhar resultados.
   Arquivos de jogos e BIOS ficam fora dos relatos.
   [GitHub Releases](https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases) ·
   [GitHub Discussions](https://docs.github.com/en/discussions/collaborating-with-your-community-using-discussions/about-discussions).
2. Em português, apresentar o projeto autoral no Reddit e publicar um relato
   de engenharia no TabNews sobre AOT, GS nativo e o reaproveitamento do
   build. Conferir as regras do canal antes de postar.
   [r/gamesEcultura](https://www.reddit.com/r/gamesEcultura/) ·
   [TabNews](https://www.tabnews.com.br/termos-de-uso).
3. Em inglês, começar pela comunidade de recompilação e pelo público Apple
   Silicon. Levar a análise técnica ao PSX-Place e ao Show HN quando os
   pacotes estiverem acessíveis. O r/emulation reserva espaço a avanços de
   bibliotecas e técnicas de recompilação. Um relato sobre uma técnica nova
   pode ser avaliado pela moderação desse canal.
   [r/recomps](https://www.reddit.com/r/recomps/comments/1vmo0bl/community_poll_results_new_subreddit_rules_and/) ·
   [r/macgaming](https://www.reddit.com/r/macgaming/) ·
   [Fórum PSX-Place](https://www.psx-place.com/forums/) ·
   [Show HN](https://news.ycombinator.com/showhn.html) ·
   [Regras de r/emulation](https://www.reddit.com/r/emulation/comments/1x6rvvz/rule_changes_static_recompilationbased_ports/).
4. Creditar os autores na apresentação e convidar colaboração nos canais que
   aceitarem o assunto. Enviar mudanças upstream em contribuições pequenas e
   reproduzíveis. Usar Discussions ou o Discord do projeto para temas
   pertinentes e consultar a moderação antes de divulgar.
   [Créditos](credits.md) ·
   [PCSX2 Discussions](https://github.com/PCSX2/pcsx2/discussions) ·
   [Discord oficial do PCSX2](https://pcsx2.net/discord/) ·
   [Fórum do PCSX2](https://forums.pcsx2.net/).

## Contrato do produto

A plataforma recebe uma ISO PS2 válida e percorre identificação, descoberta
EE/VU, build nativo por alvo, execução, save/load e abertura pelo cache. O
runtime é comum; cada jogo tem código AOT, identidade, receipts e saves próprios.
GoW I/II formam a base inicial de regressão. A expansão passa a escolher
motores e mecanismos diferentes, usando o mesmo fluxo público.

Imagem, áudio, input, física, colisões, IA, animações e timing são avaliados
em conjunto. A lógica dos jogos permanece original; diferenças de integração
viram correções gerais, acompanhadas de regressões nos títulos já verificados.
A compatibilidade de cada edição/backend cresce conforme essa execução é
observada. [Bancada e critérios](compatibility.md#bancada-de-generalização).

## Próxima sequência

A meta é concluir M5, M6 e M7 com evidência reproduzível e critérios próprios
por jogo e plataforma. Dependências externas ausentes mantêm o respectivo
critério pendente; build, gameplay, campanha e distribuição são estados distintos.

A prioridade gráfica é o GS/Metal reutilizado no macOS ARM64, preservando
EE/VU AOT e o host SDL/áudio. Rust seleciona Metal/macOS, Vulkan/Linux e
Direct3D 12/Windows. O componente GS/Vulkan isolado passou pelo builder
Rust e por testes próprios na CI Linux x86_64/Lavapipe. O fluxo direto
`build-gs --iso` passou de descoberta/AOT a registro, execução e retomada
com ISO própria no Mac e Linux x86_64, incluindo X11 virtual normal/com
aquecimento. Gameplay no Linux, GPU física, áudio e desempenho mantêm aceite próprio.
Os runners normais são preservados até o aceite do substituto. GS/wgpu
permanece experimental, com condição de retirada documentada na
[arquitetura](architecture.md#backend-gráfico-por-hardware--em-avaliação).

### Ordem de execução

A M7 tem precedência. Com os três candidatos verificados, a M5 avança
nos testes que independem dos ambientes de distribuição. A promoção do
backend ao pacote padrão depende do aceite desse backend.
A tabela organiza as dependências técnicas. Os checklists M5–M7 preservam o
escopo completo. Uma correção só entra no produto depois de comparar a
execução anterior e a candidata.
Depois da M7, a sequência segue com a M5, incluindo o controle físico,
e com a M6 para áudio, janela e desempenho. M5–M7 usam GoW I e II como
referências. A M8 homologa um terceiro título independente dos GoWs.
A M9 usa as medições da M6 e os jogos da M8 para qualificar a configuração
automática na interface.

| Ordem | Trabalho | Evidência exigida para avançar |
|---|---|---|
| 1 | Coerência e cobertura do GS/Metal | Desenho físico e VRAM, campos inteiros, coordenadas subpixel, AA1, formatos e escalas; controles de regressão e de alteração de entrada |
| 2 | Precisão EE/VU/VIF/IOP e DSP | Expectativas externas identificadas, diferenças aritméticas/transferências resolvidas e estados comparados em pontos equivalentes |
| 3 | Homologação dos GoWs | Ampliar a regressão de cenas, comportamento, campanhas e AV sync |
| 4 | Desempenho e host final | Sessões comparáveis com foco/áudio, frame times e CPU/GPU/VU em 1×/2×/3×/4× e saída 4K; minimizar/restaurar/fullscreen |
| 5 | Produto macOS | Backend aceito no fluxo padrão, pacote independente, instalação limpa e atualização recuperável; retirar componentes pelas condições da arquitetura |
| 6 | Distribuição em todos os alvos | Builds e jogos próprios em Linux/Vulkan e Windows/D3D12; assinatura Developer ID/notarização macOS quando houver credenciais |

Escala interna, resolução de saída e FPS são registrados separadamente.
As metas do Apple M4 continuam aproximadamente 60 FPS em 2×/4× e 8× próximo
de 50 FPS no trecho de referência; a saída 4K exige medição própria.
Widescreen 16:9 com projeção/HUD corretos permanece no radar, fora da
prioridade imediata do renderer.

### Critérios de fechamento

| Marco | Condição para concluir |
|---|---|
| M5 | Checklist diferencial e por jogo atendido, incluindo comportamento, timing, progressão/campanhas, persistência e input físico; divergências e limites dos oráculos tratados explicitamente |
| M6 | Fidelidade e coerência de estado aceitas, áudio/DSP e transições validados, desempenho medido no caminho final e integração padrão qualificada; preservar os critérios de retirada dos componentes |
| M7 | Pacotes, fontes, licenças e inventários verificáveis, instalação e atualização qualificadas, execução nos três alvos, confiança Apple quando aplicável, CI nativa e cobertura das opções |
| M8 | Um terceiro jogo validado pelo mesmo fluxo de distribuição, desde a ISO até gameplay, save/load e abertura pelo cache |
| M9 | A interface recomenda e aplica o perfil gráfico mais alto que sustenta a cadência original nas cenas medidas, mapeia o controle detectado e permite ajustar ou restaurar as preferências |

Programas próprios, boots, replays curtos e pacotes no mesmo Mac preparado
comprovam apenas seu escopo. Comparações conservam campos e bytes originais;
recortes, normalização de clocks ou alteração do oráculo não encerram falhas.
Cada entrega registra fontes/hashes, comandos, motivo real de parada,
processos encerrados, controles negativos, revisão independente e limites.

### Decisões e dependências

| Tema | Direção estabelecida |
|---|---|
| Execução | Reutilizar EE/VU AOT e o host SDL/áudio PS2 Web; Rust orquestra o build e o alvo |
| GPU | Priorizar GS/Metal no Mac; Vulkan/Linux e D3D12/Windows continuam alvos; GS/wgpu experimental até o aceite do substituto |
| Correções | Gerais e reproduzíveis, preservando lógica/inputs comerciais; reutilizar o GS, sem regras por jogo, tela ou asset |
| Manutenção | Somente `main`, commits focados, documentação PT/EN, ferramentas instaladas, saves persistentes e evidências preservadas |

| Dependência do proprietário | Tratamento |
|---|---|
| Controle físico funcional | DualShock 4 por Bluetooth aceito em GoW II no Mac. [C499](evidence/macos-dualshock4-physical.json) |
| Acompanhamento de janela/áudio | Combinar a rodada visível antes de abrir; probes automáticos continuam sem janela/áudio físico |
| Ambientes Linux e Windows | Acesso e execução próprios precisam ser confirmados quando a etapa exigir; seleção de alvo não os substitui |
| Credenciais Apple | Developer ID/notarização continuam pendentes enquanto não forem disponibilizadas |

Decisões técnicas rotineiras são resolvidas por investigação e testes.
Quando uma etapa depender do proprietário, apresentar evidência, opções,
recomendação e impacto antes da ação. Requisitos externos ausentes mantêm
o critério correspondente aberto e permitem continuar trabalho independente.

### M5 — Validação diferencial

- [x] Produto multiplicativo EE compartilhado por seis opcodes: 72 linhas
  publicadas em 148 contextos AOT, com aliases e quatro cancelamentos próprios.
  Diagnóstico C112: 34→16; a composição MAC vigente está no item seguinte.
  [Escopo do produto](evidence/fpu-mul.json).
- [x] Aritmética EE/ACC: 380 linhas publicadas em 430 contextos AOT;
  Resultados numéricos preservados no gate atual. Histórico persistente
  na CPU/contexto, registros atuais/legados em processos novos
  e snapshot inteiro próprio conferidos. Flags aritméticos completos, VU,
  timing e fidelidade independente dos jogos continuam abertos.
  [Escopo](evidence/ee-accumulator.json).

- [x] Flags EE: sete valores FCR31 publicados conferidos no mesmo ELF;
  O/U/SO/SU transportados pelo modelo existente, com 19 controles próprios
  de aliases/sequências e persistência inteira. Status próprios de ACC/MIN/MAX
  separados dos resultados numéricos publicados. Flags físicos completos e
  timing continuam abertos. [Escopo](evidence/ee-arithmetic-flags.json).

- [x] Pedidos de snapshot C77: ponto seguro e fila fechada no encerramento,
  erros reais e callbacks conferidos em 18 casos próprios no Mac. Nos dois
  GoWs em 2×, save na parada retoma com estado inteiro/PCM/ciclos/imagens
  iguais à continuação. Campanhas, persistência ampliada e input físico
  mantêm aceite próprio. [Escopo](evidence/state-request-lifecycle.json).
- [x] MIN/MAX EE: seleção lógica por codificação, 72 linhas publicadas em
  432 contextos AOT; chave relacional/VU preservada. Flags seguem o adaptador
  EE acima; dados numéricos publicados permanecem idênticos.
  AOT/GS novos dos GoWs e retomadas curtas em 2× conferidos; dados físicos
  adicionais e progressão ampliada continuam abertos. [C67](evidence/fpu-minmax.json).
- [x] Threads EE por campos com leitura legada: 10.784 controles próprios,
  matriz das quatro famílias e cadência normal conferidas. Os dois GoWs em
  2× retomam estados novos/antigos e igualam o estado bruto final contínuo,
  ciclos, amostras de imagem e PCM. Outros PODs/ABI e validação global
  permanecem abertos. [C68](evidence/kernel-thread-fields.json).

- [x] Condição de desvio DMA: seis observações publicadas e oito contratos
  BC0 de delay/annul, com 196.914 controles MMIO/estado próprios. Não homologa
  timing DMA completo. [C60](evidence/dma-condition.json).
- [x] Conjuntos finitos EE/FPU, VIF e VU com expectativas externas e controles
  separados: [método, fontes e limites](differential-testing.md).
- [x] Leitura NUM de UNPACK parcial contra o núcleo original: 80 casos,
  48→0 divergências e restauração de payload parcial em controles próprios.
  [C49](evidence/vif-partial-num.json).
- [x] Captura GPR/FPR/RAM no mesmo PC qualificada com programa próprio: dois
  pontos, todas as lanes e controle negativo. Primeiras observações TIMER0
  de GoW I preservam estados/intervalos distintos; o aceite global segue aberto.
  [Método e limites](evidence/ee-pc-alignment.json).
- [x] Continuação VIF V4_32: 80 streams/160 observações de registradores,
  ROW e memória VU contra ambos os modos EE originais. Reset abortado conserva
  diagnóstico separado; visibilidade física/timing abertos. [Escopo](evidence/vif-stream.json).
- [x] Cadência estável de seis modos CRT e prazos sem atraso acumulado;
  30 execuções AOT e dois ciclos de estado. [C48](evidence/video-timing.json).
- [x] Ordem de VBlank EE, GS VSINT/FIELD e fim EE em cinco modos CRT.
  Os intervalos ficam a até um tick de Timer0 dos dois modos EE do PCSX2.
  Um snapshot com VSINT pendente retoma com os mesmos ciclos e mailbox.
  [C365](evidence/video-phase.json).
- [x] Repetir os mesmos recortes da Hydra e de Prometheus em GS/Metal 2×
  antes e depois da correção. Os dois GoWs carregam checkpoints v27 e chegam
  ao limite programado. A candidata grava v37 e retoma em processo novo.
  Diferenças em PCM e capturas mantêm a fidelidade das cenas em aberto.
  [C366](evidence/video-phase-metal-gow.json).
- [x] Conferir o NTSC entrelaçado no trecho real da Hydra. A candidata
  agenda VSINT e fim do VBlank nos mesmos intervalos do PCSX2, com
  checkpoints independentes. A retomada v37 com VSINT pendente mantém o
  estado terminal, uma captura e o sufixo PCM. [C367](evidence/gow1-hydra-vblank-continuation.json).
- [x] Conferir o NTSC entrelaçado no trecho após Prometheus em GoW II.
  Os prazos agendados de VSINT e fim do VBlank coincidem com os intervalos
  do PCSX2. A retomada v37 mantém estado, ciclo, uma captura e o sufixo PCM.
  [C368](evidence/gow2-prometheus-vblank-continuation.json).
- [x] Segunda Hydra de GoW I e transição submersa revalidadas no C47 e na
  referência original, com checkpoints distintos. Não é igualdade de estado
  ou timing. [Progressão](evidence/gow1-hydra-c47.json).
- [x] Save/load reais dos dois jogos. GoW I qualifica três slots em
  Shipwrecked Vessel e a troca bidirecional no slot 4 em
  [The Hydra Attacks](evidence/gow1-pcsx2-continuous-hydra.json).
  GoW II qualifica três entre Bathhouse/Palace: a
  referência cria o terceiro, o nativo sobrescreve e ambos leem o card final
  por menus em boots novos. Eastern Ramparts acrescenta um terceiro ponto:
  gravação nativa em slot vazio e leitura do mesmo card por ambos em boots
  novos; os slots anteriores também carregam no nativo. Cards canônicos
  preservados; filesystem completo, interrupção de escrita, estado/timing
  e campanhas mantêm aceite próprio.
  [GoW I](evidence/gow1-save-slot-interop.json) · [Troca GoW II](evidence/gow2-save-slot-interop.json) · [Eastern Ramparts](evidence/gow2-eastern-ramparts-save.json).
- [x] Diferença de nove horas em GoW I isolada na configuração OSD, mantendo
  o mesmo card intacto e o padrão do produto. [Calendário](evidence/osd-calendar.json).
- [x] DICR/DICR2: 792 escritas e 5.148 sequências de conclusão/ack/habilitação
  contra os handlers originais; 24 casos DMA conferem prazos/registros/RAM.
  Carregamentos dos dois jogos rechecados; despacho HLE e casos adicionais abertos.
  [C52](evidence/iop-dma-irq.json).
- [ ] Comparar estados EE/FPU/RAM e comportamento de física, colisões, IA,
  animação, timing e AV sync dos dois jogos com referência independente.
  Em The Hydra Attacks, os dois replays de menu cancelam o save e chegam aos
  mesmos baús. Em 480 quadros, ambos contam 480 vblanks e 480 entradas do último
  job. Os intervalos diferem por dois ciclos de EE e por 35 ticks do timestamp pós-vblank.
  A RAM e a fase absoluta divergem. [Altar](evidence/gow1-hydra-altar-timing.json).
  A partir dos snapshots do slot 4, os dois runtimes passam pelos baús,
  sobem a rede e iniciam a cena do convés com os mesmos comandos relativos.
  As cópias do cartão permanecem intactas. [Convés](evidence/gow1-hydra-upper-deck.json).
  Os dois runtimes voltam ao controle e entram em combate contra a Hydra.
  A amostragem inicial teve zero rótulos no mesmo quadro relativo.
  Em três ensaios curtos no PCSX2, o último rótulo ficou um quadro antes
  da parada. Na coleta quadro a quadro, o Reloaded mostra `2 Hits` em
  60 recortes consecutivos. O PCSX2 apresenta zero contadores nos 75
  recortes inspecionados. [Combate](evidence/gow1-hydra-combat.json) ·
  [C312–C313](evidence/gow1-hydra-capture-phase.json).
  No C314, há zero contadores nos 75 recortes de HUD por centro do
  PCSX2 (127 e 128) e nos 73 do Reloaded sem Quadrado e Triângulo.
  Com centro 128, sete pares de snapshots conferem os 18 bytes nas duas
  áreas EE, as palavras digitais atual e anterior e os quatro eixos
  salvos pelo jogo.
  [C314–C316](evidence/gow1-hydra-input-controls.json).
  Em seis pontos até +540 quadros de combate, ambos avançam o mesmo número
  de vblanks e entradas da última tarefa. As contagens absolutas já diferem no
  primeiro checkpoint preservado após a carga do slot 4. No PCSX2, o mesmo
  estado e os mesmos comandos produzem zero contadores de golpes em 75
  recortes de HUD por renderer, software e Metal. No quadro relativo +425,
  o Reloaded mostra `2 Hits` e um trecho vermelho na barra inferior esquerda.
  Na captura do PCSX2 em software, o preenchimento dessa barra é verde.
  Na RAM do jogo, contador e medidor 2 já diferem nos estados +401/+405/+425
  (2/91 no Reloaded, 0/100 no PCSX2). Sem Quadrado e Triângulo, o Reloaded
  lê 0/100 em +425. A sonda nativa registra as escritas 0→2 e 100→91 com
  estado final, PCM, ciclos e cartão iguais aos do replay C320 com os mesmos
  ataques e sem a sonda. No PCSX2, o memcheck geral alterou a RAM. A sonda
  de três instruções `SW` preserva 13 dos 16 membros do estado C320, incluindo
  RAM EE/IOP e PAD. Em +204, o PCSX2 regrava zero no contador. As duas
  escritas do Reloaded, 0 e 2, compartilham o endereço de retorno da referência.
  Nos replays sem sonda, os medidores 2 e 3 chegam a 100 em +204 no PCSX2
  e +207 no Reloaded. Os controles sem Quadrado e Triângulo também leem 100
  nesses pontos. Entre +396 e +397, contador e medidor 2 mudam de 0/100 para
  2/91 no Reloaded. O PCSX2 lê 0/100 nos dois. Adiantar os ataques e o último
  analógico em três quadros mantém 0/100 no PCSX2 nas duas amostras alinhadas
  à ativação dos medidores. No Reloaded, a palavra do objeto que alimenta
  o contador muda de 0 para 1 e depois para 2. Quando o HUD recebe 2,
  a palavra tem o mesmo valor. No replay PCSX2, o HUD recebe zero e a
  palavra também está em zero. A sonda registra um evento na instrução
  que grava o contador e zero nos dois pontos ligados ao incremento.
  RAM EE/IOP, PAD, cartão e parada coincidem com o respectivo controle.
  Na rotina anterior, o mesmo endereço de retorno aparece nos dois replays.
  Na decisão em `0x00190770`, a palavra baixa de `a0` vale 1 em duas das
  30 observações do Reloaded e zero nas 28 do PCSX2. O Reloaded chega duas
  vezes à chamada de incremento em +395. O PCSX2 tem o primeiro registro
  da rotina em +396 e nenhum na chamada de incremento. Os estados iniciais
  diferem. No primeiro teste de colisão, os dois valores do Reloaded ficam
  abaixo dos limites 40/56. No PCSX2, ficam acima. Em cada runtime, o vetor
  que chega ao teste preserva os 16 bytes lidos do índice 8 da matriz
  em cache. Os vetores já diferem nessa leitura. Em um replay separado
  do Reloaded, duas escritas registram no mesmo quadro a primeira palavra
  que o teste recebeu. A gravação do índice 8 confirma as mesmas posições.
  A translação local desse índice coincide e a matriz do pai, índice 7,
  já difere. No índice 1, os dois runtimes copiam intactos os 16 bytes da
  translação local, com Y de −54,092514 e 0,840202 nos quadros observados.
  A divergência já existe na memória de origem dessa cópia. Os dois
  replays usam a mesma rotina de atualização do canal e recebem tempos
  diferentes antes da primeira instrução. A primeira atualização
  observada ocorre em +242 no Reloaded e +355 no PCSX2. No comparativo
  em ordem de emissão, as 88 atualizações do PCSX2 usam as mesmas amostras
  e canal que as 88 primeiras do Reloaded, com rótulos 112 ou 113 quadros
  depois. A primeira avaliação observada para o par contexto/descritor
  dessa sequência chega com fase zero em +207 no Reloaded e +320 no
  PCSX2, 35 rótulos antes da primeira atualização em ambos. Os bits do
  tempo permanecem iguais desde a entrada da rotina chamadora em todos
  os casos pareados. Os dois replays usam a mesma cadeia de criação e
  solicitam o clipe 7 em +206 no Reloaded e +319 no PCSX2. A transição
  `0x004af874` é lida na fila de ações e despachada no mesmo quadro
  de cada replay. No PCSX2, a fila também despacha `0x004af82c` em +204,
  que pede o clipe 31. Os três despachos observados passam pelo mesmo
  comparativo com fase e limite iguais a 1. A rotina que alimenta a fila
  já recebe chaves distintas na primeira ação. Nos três sorteios, as
  opções elegíveis são 6, 9 e 4, com pesos 45, 20 e 35. O primeiro valor
  sorteado leva à chave 6 no Reloaded e à chave 4 no PCSX2. Os estados
  iniciais do gerador já diferem nos checkpoints C307. Após 148 passos
  simulados a partir do checkpoint do PCSX2, os 412 bytes do gerador
  coincidem com os do checkpoint do Reloaded. O modelo reproduz os três
  sorteios observados. A diferença já corresponde a 96 passos no primeiro
  par de checkpoints preservados após carregar o slot 4. Os replays
  desde o boot observam a mesma semente e os mesmos 412 bytes antes do
  primeiro sorteio. O par com as entradas históricas registra 223
  sorteios no Reloaded e 127 no PCSX2. Com o centro do analógico em 128
  nos dois runtimes, as agendas com e sem Start registram 223 e 124.
  Os 124 pares iniciais coincidem em valor e chamador. O primeiro
  sorteio tem rótulos brutos de quadro 2.115 e 2.295. Até 825 rótulos
  após esse evento há 134 e 124 sorteios, e a defasagem muda no 17º par.
  Ao estender o replay até o limite de 3.721, os 222 valores pareados
  do gerador coincidem em ordem. Os chamadores passam a diferir no
  sorteio 135. A rotina que libera os três sorteios retorna 1 em
  21 chamadas no Reloaded, sempre com contador 31 e limite 30.
  No PCSX2, as 4.278 chamadas observadas retornam zero. Os dois
  atores que liberam a trinca têm pares com o mesmo endereço do ator,
  classe, configuração e retorno externo. Os ponteiros auxiliares
  diferem. No primeiro par, tanto na mesma invocação ordinal como
  no mesmo valor do contador do último job, os operandos antes da
  comparação flutuante já diferem. A leitura original mostra a posição
  do ator divergindo na segunda chamada pareada e o alvo na 61ª.
  Na primeira aceitação do Reloaded, a mesma rota seleciona 5 no nativo
  e 4 na referência. Os sete índices observados conservam o conteúdo
  da tabela nos dois runtimes. Na primeira chamada da série, os dois
  vetores são idênticos, a subtração em Z difere em 1 ULP e o
  limiar independente já difere. Ambos retornam antes do teste do
  contador. O controle com um bit de guarda explica o resultado do
  Reloaded. O vínculo com a escolha posterior requer evidência própria.
  O jogo deriva o fator de tempo do ator do intervalo entre a segunda
  leitura de TIMER0 da chamada anterior e a primeira da atual. No job 2
  do boot, antes do primeiro input agendado, o intervalo entre timestamps
  pós-espera é 5.247/6.709 ticks. A fase da leitura seguinte leva a
  4.673/6.512 ticks. No job 2.876, os dois fatores finais são iguais e os
  alvos diferem. A flag de FINISH já está em 2 nos dois pontos amostrados
  da espera dos 3.408 pares. No job 1.988,
  o intervalo de dois handlers de VBlank difere em 2.825 ciclos, e o de
  duas leituras pós-espera em 1.216.385. A variação de fase após o
  handler explica a maior parcela nesse par. O trabalho anterior à
  espera e a escolha do alvo seguem abertos. [C317–C364](evidence/gow1-hydra-cadence-renderers.json).
  Com o mesmo checkpoint v27, os pacotes ARM64 antes e depois da correção
  do VBlank repetem a transição do HUD de 0 golpes e medidor 100 em +396
  para 2 golpes e 91 em +397. Em +425, o PCSX2 e os controles sem ataques
  registram 0 e 100. No estado salvo pelo pacote atual, os prazos ficam
  a +65.601 ciclos para VSINT e +421.724 para o fim, a partir do início do
  VBlank. Esse ensaio usa o estado anterior como ponto de partida.
  [C373](evidence/gow1-hydra-combat-current.json).
  As rotas contínuas desde o menu chegam ao combate nos dois runtimes.
  No altar, os estados do gerador correspondem a 223 passos do modelo no
  pacote ARM64 atual e a 127 no PCSX2. Ao retirar Start da abertura, duas
  execuções do pacote atual chegam ao mesmo altar com 157 passos. O runner
  legado repete 223 com e sem Start. No combate, a leitura em f8104 dá
  2 golpes e medidor 91 no pacote atual, e a de f8108 dá 0 e 96 no PCSX2.
  Ao omitir Quadrado e Triângulo na arena, ambos registram 0 e 100 com a
  mesma cadência de captura.
  [C374](evidence/gow1-hydra-cold-combat.json).
  O rastreio confirma 223 chamadas ao gerador com as duas entradas no
  pacote anterior. No atual, confirma 223 com Start e 157 sem Start, com
  o primeiro chamador diferente na 135ª. As 157 chamadas sem Start
  coincidem em ordem e valor com o início da referência longa do PCSX2,
  com rótulos de quadro diferentes. A condição do primeiro desvio segue aberta.
  [C375](evidence/gow1-hydra-cold-rng-trace.json).
  Na amostra do combate, alternar Start preserva o HUD em cada runtime. O Reloaded
  registra 2 golpes e medidor 91 com 3.098/2.891 passos do modelo do gerador.
  O PCSX2 registra 0 e 96 com 3.272 passos nas duas variantes. O controle
  sem ataques e sem Start no Reloaded registra 0 e 100. A divergência de
  colisão e timing segue aberta. [C376](evidence/gow1-hydra-start-combat.json).
  Da abertura da Hydra, os runners v37 e v47 têm 24 imagens iguais até a
  amostra do quadro 2.160 e divergem a partir da amostra 2.250. No quadro
  2.700, a RAM EE é distinta e os clocks EE/IOP diferem por um ciclo.
  Os totais do IPU e os ciclos na parada em 2.701 coincidem.
  [C384](evidence/gow1-hydra-cold-sample-window.json).
  Com o mesmo AOT, o C385 troca apenas o objeto do IPU. O relink com o objeto
  atual repete o runner original. Restaurar em conjunto as leituras antigas
  de `IPU_CTRL`/`IPU_BP` repete as 30 imagens v37 e o PCM do IPU antigo.
  Restaurar só o FDEC preserva as imagens e o PCM atuais. A conformidade
  dessas leituras e o efeito de cada registrador conservam aceite próprio.
  [C385](evidence/gow1-hydra-ipu-registers.json).
  O C401 estende a comparação até o combate com o mesmo arquivo AOT. A
  leitura antiga de `IPU_BP` isolada reproduz as nove imagens amostradas
  do v37 e o HUD de 2 golpes e barra 91. A leitura antiga de `IPU_CTRL`
  sozinha conserva as imagens, o PCM e o HUD do v47, com RAM final distinta.
  A leitura atual confere os 16 casos isolados de FIFO da CPU em relação
  ao PCSX2. A antiga de `IPU_BP` diverge em oito, o que descarta a reversão.
  Com as duas barras ativas, os runtimes leem os mesmos 18 bytes do PAD
  durante o primeiro pulso de Quadrado, no quadro relativo +19. Na amostra
  final, a segunda barra tem 96 no Reloaded com ataques e 100 nos outros
  braços. A saúde de Kratos tem 51 nos controles e 48 com ataques nos dois
  runtimes. A borda do pulso e a geometria de contato mantêm validação própria.
  [C401](evidence/gow1-hydra-ipu-bp-combat.json).
  No C402, cortes consecutivos encontram a primeira borda consumida de
  Quadrado em +17 no Reloaded e +16 no PCSX2. Adiantar os doze eventos em
  um quadro reproduz a primeira borda da referência no Reloaded. A segunda
  barra inimiga passa de 96 para 100 e o HUD final confere os quatro valores
  medidos no PCSX2. A observação de memória registra a queda nominal de
  100 para 96 no contexto `0x001d04e8`. No C403, a sonda nativa confirma
  paridade com o replay nominal e registra zero passagens pelos quatro pontos
  de contato da rota histórica. A instrução exata e a geometria mantêm
  validação própria. [C402/C403](evidence/gow1-hydra-pad-edge.json).
  No C404, os dois replays derrubam a cabeça esquerda após restaurar
  checkpoints próprios. O PCSX2 também aciona a plataforma e mantém a
  barra esquerda em zero após 270 quadros sem comandos. O Reloaded ainda
  precisa concluir essa interação. O trecho nativo registra 1.021 chamadas
  VU1 interpretadas e seis gravações para ampliar o perfil AOT. Campanha
  contínua e equivalência temporal seguem abertas.
  [C404](evidence/gow1-hydra-left-head.json).
  No C405, o gerador original preserva as 514 entradas VU1 e acrescenta
  oito. Com os mesmos objetos fora da VU, o candidato reduz as 1.021
  chamadas interpretadas a zero. Estado final, PCM, cinco capturas, ciclo
  de parada e cartão coincidem. O candidato está isolado para validação.
  [C405](evidence/gow1-hydra-vu-incremental.json).
  No C406, a rota mais curta salva o ponto na caixa alta 130 quadros antes.
  Com o salto alinhado, os dois runners ARM64 prendem a cabeça esquerda e
  a barra cai de 52 a zero durante 270 quadros sem comandos. Os snapshots,
  dez capturas, ciclos de parada e cartão coincidem. O candidato C405
  reduz 1.564 chamadas VU1 interpretadas a zero nos dois trechos. No PCSX2,
  a cabeça direita cai com a esquerda ainda presa, e Kratos alcança a
  primeira caixa vermelha. [C406](evidence/gow1-hydra-platform-progression.json).
  No C407, os dois runtimes prendem a cabeça direita e chegam ao mastro.
  Os dois runners ARM64 repetem o acionamento e os 270 quadros neutros
  com snapshots, onze capturas e ciclos de parada iguais. O candidato
  reduz de 1.565 para zero as chamadas VU1 interpretadas nesses trechos.
  Os mesmos comandos programados para o combate no mastro levam a barra
  principal de 100 a 88 no Reloaded e de 100 a 97 no PCSX2. A partir dos
  checkpoints próprios, o combate principal e a campanha seguem abertos.
  [C407](evidence/gow1-hydra-main-fight-entry.json).
  No C408, pulsos de Círculo acionam o primeiro golpe contra o mastro no
  PCSX2. A rodada neutra a partir do mesmo estado deixa passar o aviso.
  A abertura até o golpe termina nos mesmos ciclos por retomadas e em um
  processo, com divergências nas cinco capturas comuns após o corte e na
  RAM final do EE. No Reloaded, a barra principal chega a 65. Dois runners
  ARM64 repetem um trecho de 1.152 quadros com estado, ciclo e 16 capturas
  iguais. O primeiro golpe no Reloaded e a vitória seguem abertos.
  [C408](evidence/gow1-hydra-mast-circle.json).
  No C409, o Reloaded também aciona o primeiro golpe com Círculo.
  A entrada neutra deixa o aviso expirar. Em processo único, alinhar o
  primeiro pulso após o quadro da retomada iguala cinco capturas, o
  snapshot final e o ciclo de parada. Um segundo controle reproduz o
  trecho de defesa e ataque ao aplicar a mesma fase ao analógico. As 14
  capturas desse trecho igualam, ante 0/14 sem o alinhamento. O segundo
  golpe e a vitória seguem abertos. [C409](evidence/gow1-hydra-mast-recovery.json).
  No C410, Círculo aciona o segundo impacto nos dois runtimes. Nos
  controles neutros o aviso expira e o combate segue. No Reloaded, o
  replay em processo único coincide com o retomado nas 20 capturas antes
  do corte e nas seis posteriores, além do snapshot final e da parada.
  No PCSX2, 1.162 linhas do filme de entrada e o ciclo final coincidem.
  Após a retomada, as 13 capturas comuns divergem e 144.514 bytes da RAM do
  EE diferem no estado final. No Reloaded, defender antes da rajada seguinte
  mantém Kratos na plataforma. Com o mesmo estado inicial e entrada neutra,
  ele cai ao convés. No PCSX2, o terceiro impacto quebra o mastro. A quebra
  no Reloaded e a vitória nos dois runtimes seguem abertas.
  [C410](evidence/gow1-hydra-second-strike.json).
  No C411, o terceiro impacto no Reloaded também quebra o mastro e expõe
  a ponta. Com entrada neutra, o mastro permanece alto. Ao alinhar o
  primeiro pulso, o Reloaded iguala 24 capturas antes do corte, seis após
  a retomada, o snapshot final e a parada. No Reloaded, o roteiro que cobre
  os dois avisos de Círculo aciona a finalização, zera a barra da Hydra e
  abre a cena de vitória. A repetição em processo único conserva 14
  capturas, a parada e a RAM do EE, com nove bytes do snapshot diferentes
  fora dessa RAM. Após a cena, os comandos levam Kratos à boca da Hydra.
  No controle neutro ele permanece no convés. No PCSX2, a descida e a
  subida mantêm os medidores da fase final. A vitória segue aberta.
  [C411](evidence/gow1-hydra-mast-break.json).
  No C412, a continuação em processo único desde a vitória até a boca e a
  aproximação até a revelação da chave repetem os respectivos replays
  retomados. Os pares igualam o estado final, o ciclo de parada e 20 e 22
  capturas comuns. No mesmo checkpoint do aviso R2, um toque aciona a cena
  e a entrada neutra mantém o aviso. O jogo confirma a chave, e Kratos
  volta ao convés. No PCSX2, o contra-ataque baixa a barra da Hydra de 41
  para 37 e a vida do jogador sobe de 40 a 55 nesse trecho. A vitória de
  referência e o próximo save no Reloaded seguem abertos.
  [C412](evidence/gow1-hydra-captain-key.json).
  No C413, duas janelas de Círculo no PCSX2 zeram a barra principal e
  acionam a cena de vitória. A entrada neutra do mesmo checkpoint
  conserva a barra em 50. A execução em processo único também vence,
  com seis de 15 capturas iguais após o corte, diferença de 11 ciclos de
  EE na parada e snapshots distintos. A referência volta ao controle,
  obtém a chave e sai para o convés com os comandos já testados no
  Reloaded. O Reloaded sobe as caixas e a rede até a plataforma da corda.
  [C413](evidence/gow1-hydra-reference-finish.json).
  No C414, os seis trechos da subida do Reloaded também levam o PCSX2 à
  plataforma da corda em uma execução de 2.256 quadros. Com os mesmos
  comandos relativos, dois ensaios de salto terminam no convés e nas
  caixas, respectivamente, em ambos. O terceiro volta à ponta da
  plataforma após um único salto. Essa sequência também termina na
  plataforma quando executada inteira. Entre processo único e retomadas,
  o Reloaded repete o snapshot, a parada e as cinco capturas comuns. Na
  referência, o ciclo final coincide e os hashes do snapshot e das cinco
  capturas diferem.
  [C414](evidence/gow1-hydra-rope-platform.json).
  No C415, o salto com o eixo vertical invertido durante a rotação
  da câmera pega a corda e leva ambos ao navio seguinte. O jogo grava
  Shipwrecked Vessel no quarto espaço vazio de duas cópias formatadas.
  Os dois runtimes carregam cada cartão pelo menu inicial e voltam ao
  mesmo altar. O trecho estabelece a travessia e a persistência nesse
  ponto. Equivalência de estado e timing e o restante da campanha
  mantêm critérios próprios.
  [C415](evidence/gow1-hydra-rope-save.json).
  No C416, ambos descem ao convés dos arqueiros, sobem pela rede, usam a
  chave com R2 e entram na cabine do capitão. Com a mesma caminhada e
  sem acionar R2, ambos ficam do lado de fora. A entrada também ocorre
  em um processo por runtime, em 5.040 quadros no Reloaded e 5.304 no
  PCSX2. A execução contínua do Reloaded repete o snapshot, a RAM do EE,
  a parada e as 20 capturas comuns das retomadas. No PCSX2, o ciclo de
  parada coincide, a RAM e o snapshot diferem e uma de 19 capturas é
  idêntica. As retomadas a partir do primeiro corredor chegam à segunda
  porta com os mesmos comandos. R2 aciona a cinemática nos dois e, quando
  o jogo devolve o controle, o mesmo direcional leva ao próximo altar.
  [C416](evidence/gow1-captains-cabin.json).
  No C417, cada runtime grava Docks of Athens no quarto espaço da sua
  cópia do cartão, substituindo Shipwrecked Vessel. O controle que cancela
  a sobrescrita mantém cada cópia byte a byte. Em quatro processos novos,
  os dois runtimes carregam as duas gravações pelo menu e voltam ao altar.
  Os cartões de origem e as cópias usadas para leitura ficam intactos.
  [C417](evidence/gow1-docks-of-athens-save.json).
  No C418, o mesmo cartão abre Docks of Athens no Reloaded e no PCSX2.
  R2 abre o baú de magia no porão e, no convés, o diálogo com Atena. Os
  controles sem R2 preservam o baú fechado e o aviso diante da estátua.
  Ambos sobem a escada e atravessam a prancha até o primeiro combate.
  A vida começa em 58 nos dois. Com L1 mantido, termina em 58 no Reloaded
  e 46 no PCSX2. Sem comandos, termina em 54 e 44. O primeiro grupo deixa
  resultados distintos com os mesmos ataques. Um replay por runtime, em
  processo único desde o menu, chega à barreira no cais no quadro 8.256.
  O Reloaded repete o snapshot, a RAM do EE e as 30 capturas comuns das
  retomadas. O PCSX2 conserva o ciclo de parada e diverge no snapshot,
  na RAM do EE e nas 26 capturas comuns.
  [C418](evidence/gow1-gates-of-athens-dock.json).
  O C470 retoma os estados do cais e chega ao topo do primeiro elevador nos
  dois runtimes. A sequência comum alcança a passarela em ambos e termina
  com uma queda na água no PCSX2. Ajustes de aproximação, salto e R2
  completam o percurso na referência. O controle nativo sem R2 permanece
  no piso inferior. As retomadas preservam o cartão.
  [C470](evidence/gow1-athens-first-lift.json).
  No C472, os dois runtimes finalizam o primeiro Minotauro e recuperam
  vida. O controle com apenas X perde dez pontos em cada runtime. A mesma
  agenda relativa em processo único repete a primeira finalização, com
  vida, RAM e capturas finais diferentes das retomadas. Após ajustar os
  comandos às posições do restante do combate, ambos chegam ao baú azul.
  [C472](evidence/gow1-athens-minotaur-encounter.json).
  Do baú ao pátio, C473 confirma a abertura e o segundo elevador com R2,
  a cena do portão e o retorno ao controle com retomadas e em processo único
  a partir dos checkpoints após o combate. [C473](evidence/gow1-athens-courtyard.json).
  No C474, ambos vencem os Cíclopes e entram no corredor. Os dois roteiros de
  combate divergem após os comandos iniciais comuns. O QTE do Reloaded em
  processo único conserva o estado final, ciclos e 11 capturas das retomadas.
  [C474](evidence/gow1-athens-cyclopes.json).
  O C518 confirma a chegada à sala de caixas e a queda de uma caixa após
  golpes no apoio, com controle neutro nos dois runtimes. Os checkpoints
  finais preservam a posição junto à borda.
  [C518](evidence/gow1-athens-crates.json).
  O C522 confirma a subida com X e preserva checkpoints no topo da
  primeira caixa.
  [C522](evidence/gow1-athens-first-crate.json).
  O C526 confirma que os golpes revelam os patamares nos dois runtimes e
  preserva o estado em cada um.
  [C526](evidence/gow1-athens-platform-support.json).
  O C531 parte desses estados e compara a subida das três caixas com os
  controles neutros. Os dois runtimes chegam à cornija acima da escada.
  [C531](evidence/gow1-athens-ladder-crest.json).
  O C535 verifica a chegada ao caixote adjacente, o salto para a rede e a
  subida ao topo com X nos dois runtimes. Os replays com os mesmos pulsos
  de X e o analógico para cima acabam em queda. [C535](evidence/gow1-athens-netting.json).
  O C540 confirma que os golpes no apoio junto à parede rebaixam a pilha
  e revelam a passagem nos dois runtimes. Os controles com os mesmos eixos
  e sem golpes conservam o apoio. O mesmo roteiro volta pela escada e pela
  rede, atravessa a porta e aciona a cena de Afrodite. Os dois chegam ao
  combate com Medusa e têm um checkpoint anterior à petrificação.
  [C540](evidence/gow1-athens-crate-doorway.json).
  No C541, a abertura comum mantém Kratos em combate no Reloaded e
  termina em morte por petrificação no PCSX2. Com rotas próprias, ambos
  finalizam Medusa, recebem a magia e quebram minotauros petrificados.
  [C541](evidence/gow1-athens-medusa.json).
  O C542 confirma que o Reloaded encerra o treino, passa pelo corredor e
  grava *Fortress of Athens* no slot 4 junto à balista. Rejeitar a confirmação
  conserva o cartão de controle. Os dois runtimes carregam essa gravação
  em processos novos e voltam ao altar. [C542](evidence/gow1-athens-fortress-save.json).
  O C543 compara a balista a partir desse cartão. Segurar R2 agarra a arma
  nos dois runtimes. Puxar o analógico até o disparo rompe a parede lateral.
  A alavanca gira a balista. O segundo disparo abre a primeira porta de
  madeira, e o roteiro comum alcança a escada do corredor.
  A rodada contínua de 4.344 quadros também chega à escada. Replays
  segmentado e contínuo registram o mesmo ciclo final em cada runtime. O
  estado do Reloaded coincide byte a byte. A divergência entre os estados
  do PCSX2 inclui a RAM do EE.
  [C543](evidence/gow1-athens-fortress-ballista.json).
  O C544 confirma a subida e a entrada no terraço com 69 de vida nos dois
  runtimes. A divergência de posição durante o combate aparece antes do
  primeiro golpe programado. Os replays segmentado e contínuo registram
  61 e 64 de vida no PCSX2. No Reloaded, o estado final coincide byte a byte.
  Um controle a partir de outro estado do PCSX2 no mesmo quadro segue para
  outro pátio. O Reloaded cruza o primeiro vão da parede. Na rota anterior
  do PCSX2, reiniciar após a derrota restaura o treino com 100 de vida e com
  o Olhar da Medusa. A referência conclui o combate e grava *Fortress of
  Athens* no slot 4 junto à balista. Confirmar altera a cópia e cancelar
  conserva o cartão de controle. Os dois runtimes carregam o save do PCSX2
  pelo menu e retornam ao altar em processos novos.
  [C544](evidence/gow1-athens-fortress-terrace.json).
  O C545 completa a travessia iniciada no C544. Ambos cruzam os três vãos
  e alcançam a plataforma inferior. No segundo vão, a mesma sequência de
  comandos funciona a partir de um estado próprio de cada runtime. Na
  descida do PCSX2, o roteiro com alternância
  horizontal do analógico escapa do agarrão. O controle sem alternância
  termina em queda e morte no mesmo quadro, com a mesma vida lida no HUD.
  A gravação VU1 da descida no Reloaded coleta sete blocos e preserva
  estado, ciclos e as 16 imagens. [C545](evidence/gow1-athens-fortress-wall.json).
  O C546 aplica a mesma sequência de R2 a partir de estados de aproximação
  próprios. Os dois derrubam a estátua, retomam o controle depois da cena
  e usam os mesmos comandos para descer ao pátio e ler o portão danificado.
  [C546](evidence/gow1-athens-fortress-statue.json).
  O C547 repete o trajeto de 1.776 quadros do portão ao terraço, pela
  cabeça da estátua e pelas duas escadas. A rodada contínua chega ao
  mesmo ponto jogável e conserva o estado final do Reloaded byte a
  byte. No PCSX2, ciclos e HUD coincidem e oito dos 16 componentes
  salvos divergem, incluindo a RAM EE.
  [C547](evidence/gow1-athens-fortress-high-ladder.json).
  No C548, os mesmos ataques rebaixam o segundo pilar. A subida ao
  primeiro pilar no PCSX2 usa uma espera e um ajuste de direção. Dali,
  os mesmos comandos levam ao telhado e ao R2 da segunda balista. Os replays contínuos de
  984 e 1.104 quadros também chegam ao telhado. O estado do Reloaded
  coincide byte a byte com o replay segmentado. No PCSX2, os ciclos
  finais coincidem, dez componentes salvos divergem e a vida é 13 e 11.
  A patrulha interrompeu a preparação da balista nessa rodada.
  [C548](evidence/gow1-athens-fortress-rooftop.json).
  No C549, o reinício após a derrota no telhado retorna à cabeça da estátua
  com 30 de vida no PCSX2. Os dois gastam 1.500 orbes no nível 2 das Lâminas
  do Caos e ativam a Fúria depois de fechar o tutorial. O roteiro de
  combate de 3.672 quadros vence a patrulha. Os mesmos comandos disparam a
  segunda balista, armam a corda e a agarram com um salto duplo com avanço.
  O roteiro contínuo comum de 2.244 quadros também chega ao combate
  suspenso e preserva o estado completo do Reloaded. No PCSX2, o ciclo
  final coincide, dez componentes do estado divergem e a vida é 31 no
  segmentado e 41 no contínuo. Pouso, porta e save seguem abertos.
  [C549](evidence/gow1-athens-second-ballista.json).
  No C550, controles de analógico aplicados após o início do agarrão
  terminam em queda nos dois perfis. Antecipar Quadrado e Círculo derruba
  um inimigo em cada um. Os estados dessa sequência reabrem para a tentativa
  de avançar à plataforma. Porta e save seguem abertos.
  [C550](evidence/gow1-athens-rope-combat.json).
  O C552 confere os 384 quadros de cada teste vertical e diagonal na
  resposta SIO2 do Reloaded e no filme ativo do PCSX2. Ambos mostram a
  derrota. Dois checkpoints mais adiantados reabrem nos respectivos
  runtimes para comparar a próxima aproximação.
  [C552](evidence/gow1-athens-rope-input.json).
  O C714 preserva estados após novos acertos na corda. Os dois reabrem
  por 240 quadros, com outro guarda à frente. A plataforma e o save
  seguinte seguem em homologação. [C714](evidence/gow1-athens-rope-frontier-c714.json).
  No C722, o PCSX2 chega à ponta da corda, desce a escada e reabre
  no piso junto ao baú verde. O Reloaded reabre na corda com o agarrão
  já em curso e o mantém durante a rodada com comandos neutros.
  A travessia no Reloaded e a próxima gravação seguem abertas.
  [C722](evidence/gow1-athens-ladder-c722.json).
  No C724, alternar o analógico horizontal solta o agarrão no Reloaded.
  Kratos avança até a ponta da corda, transfere para a escada com Cruz e
  chega ao piso. Os dois runtimes abrem o baú verde com a mesma sequência
  de aproximação e R2, e os dois chegam a 100 de vida na retomada em
  processos novos. Os controles sem R2 mantêm 58 no Reloaded e 30 no PCSX2.
  A próxima porta, um novo save e a comparação integral de estado continuam
  em homologação. [C724](evidence/gow1-athens-rope-response-c724.json).
  No C727, a mesma aproximação e R2 exibem nos dois runtimes o aviso da
  porta reforçada. Os controles com a mesma direção preservam a cena sem
  o aviso. O diálogo reaparece ao carregar o checkpoint e Cruz o fecha.
  [C727](evidence/gow1-athens-reinforced-door-c727.json).
  No C728, os dois runtimes erguem a grade lateral com os mesmos toques
  em R2, atravessam e voltam à primeira balista. Segurar R2 e puxar o
  analógico para baixo dispara contra a porta reforçada e inicia a cena
  dos minotauros. Com R2 sozinho, a porta fica intacta. Os checkpoints
  posteriores à cena reabrem junto à balista com os cartões intactos.
  A luta, um novo save no jogo e a equivalência de estado e timing seguem
  em homologação. [C728](evidence/gow1-athens-gate-ballista-c728.json).
  No C732, um segundo disparo produz orbes vermelhos junto aos minotauros
  nos dois runtimes. O terceiro termina com vida 100 no Reloaded e 95 no
  PCSX2. A mesma corrida com duas esquivas chega ao patamar da escada
  com vida 100 nos dois. Sem as esquivas, os dois ficam no corredor.
  Saltar com Cruz alcança a base da escada nos dois runtimes. As retomadas
  preservam vida 100 e os cartões. O mesmo avanço a partir da base chega
  aos soldados no corredor inferior. A saída e o próximo save seguem
  em homologação. [C732](evidence/gow1-athens-minotaur-passage-c732.json).
  O C737 retoma o ponto anterior à bifurcação. O analógico fica à esquerda
  por 31 quadros no Reloaded e 38 no PCSX2. Ambos entram no corredor
  principal com vida 100. A caminhada com os mesmos comandos chega à
  escada e ao baú verde no fim do corredor. Após o salto e o avanço
  à esquerda da escada, os dois checkpoints reabrem por 120 quadros com
  vida 100 e cartões intactos. A saída, a ponte e o próximo save seguem
  em homologação. [C737](evidence/gow1-athens-main-hall-c737.json).
  O C741 segue pelo corredor inferior. A caminhada com três esquivas leva
  à mesma grade com o comando R2 visível e vida 97/98. Os dois checkpoints
  reabrem por 120 quadros com os cartões intactos. A travessia da grade e
  o próximo save seguem em homologação. [C741](evidence/gow1-athens-exit-gate-c741.json).
  No C744, a sequência com pulsos de R2 durante o avanço e a primeira
  esquiva 174 quadros após a retomada leva Reloaded e PCSX2 ao pátio. Eles
  reabrem do lado externo por 120 quadros com os cartões preservados.
  A ponte e o próximo save seguem em homologação.
  [C744](evidence/gow1-athens-courtyard-crossing-c744.json).
  O C747 retoma o corredor principal do C737. Reloaded e PCSX2 descem pelo
  vão da segunda escada, seguem pelo corredor inferior e alcançam o terraço
  externo com os mesmos comandos. Os dois checkpoints reabrem. A cinemática
  começa na rodada com avanço ao centro nos dois runtimes. O controle neutro
  permanece no terraço por 120 quadros. Os cartões ficam intactos.
  Os replays do C747 terminam durante a cinemática.
  [C747](evidence/gow1-athens-lower-ladder-c747.json).
  O C748 termina a cinemática, atravessa a ponte e chega ao altar do
  mirante de *The Road to Athens* nos dois runtimes. Cada um grava o
  slot 4 de uma cópia do cartão. Os dois carregam ambas as gravações
  pelo menu em processos novos e voltam ao altar. As leituras e os
  controles de cancelamento preservam os cartões.
  [C748](evidence/gow1-road-to-athens-save-c748.json).
  O C753 retoma o mesmo save nos dois runtimes. Ambos concluem a cena
  de Ares, descem pela escada lateral e reproduzem o impacto que fecha
  o portão atrás de Kratos. Os checkpoints reabrem na sala dos Minotauros
  e avançam 360 quadros sem comandos, com os cartões intactos.
  [C753](evidence/gow1-athens-minotaur-room-c753.json).
  No C754, pisar na placa abre a grade nos dois runtimes. No Reloaded,
  o feixe acerta o Minotauro junto à placa. No PCSX2, acerta o da direita.
  Reloaded atravessa e retoma no corredor. O PCSX2 permanece na sala.
  A diferença também aparece em processo único por runtime. O controle
  sem o feitiço fica do lado da sala nos dois.
  [C754](evidence/gow1-athens-pressure-plate-c754.json).
  O C758 compara a aproximação com analógico e sem botões a partir do
  quadro 7906. Nos estados salvos dos quadros 8492 e 8493, a vida
  indicada vai de 100 a 98 no PCSX2 e permanece em 100 no Reloaded.
  Atrasar o movimento em 16 quadros deixa a vida em 100 nos dois no
  estado salvo do quadro 8506. A causa e a travessia com esse ajuste seguem
  abertas. [C758](evidence/gow1-athens-approach-c758.json).
  O C759 mantém o atraso de 16 quadros na sequência completa. Os
  dois replays terminam com 97 de vida indicada e permanecem na sala
  pelas capturas finais. Uma variação do PCSX2 mostra a grade aberta
  no quadro 8928 e fechada no 8976. A retomada com salto ou um
  segundo feitiço volta a encontrar a grade fechada.
  [C759](evidence/gow1-athens-gate-replay-c759.json).
  No C762, o PCSX2 despedaça um Minotauro e abre o baú de magia.
  Kratos volta à placa com o adversário em aproximação. O pouso
  observado no controle orienta as duas tentativas de petrificação
  com salto ou esquiva. Ambas terminam do lado da sala.
  O checkpoint junto à placa reabre com o cartão preservado.
  [C762](evidence/gow1-athens-minotaur-lure-c762.json).
  No C764, o PCSX2 despedaça o segundo Minotauro original e um
  substituto aparece perto da grade. Uma retomada completa a finalização
  com Círculo e preserva o cartão. [C764](evidence/gow1-athens-replacement-c764.json).
  O C766 retoma o PCSX2 depois da finalização, petrifica o Minotauro na
  placa e atravessa a grade em dois trajetos. No controle com os mesmos
  movimentos sem o feitiço, Kratos fica do lado da sala. O checkpoint
  reabre junto ao baú de vida, com o cartão preservado. O PCSX2 chega
  ao mesmo arco gravado pelo Reloaded no C754 e segue até a rua. A
  comparação de timing nessa passagem e o próximo save seguem abertos.
  [C766](evidence/gow1-athens-reference-crossing-c766.json).
  No C767, os mesmos comandos levam os dois runtimes do arco à
  colunata. O controle neutro fica no arco. Perto dos arqueiros, a vida
  termina em 100 no Reloaded e 93 no PCSX2. Acrescentar L1 conserva 100
  no Reloaded e eleva o resultado do PCSX2 a 98. Na rota pelo meio da
  rua, os dois chegam à primeira Górgona com 94. As capturas pareadas
  mostram ações diferentes da Górgona durante a aproximação e o combate.
  [C767](evidence/gow1-athens-paired-street-c767.json).
  Em dois testes do C771, alternar o analógico quebra a petrificação no
  Reloaded. Os dois runtimes chegam à porta arqueada. O PCSX2
  entra no edifício. No Reloaded, a variante com fuga conserva Kratos
  vivo na escada. [C771](evidence/gow1-athens-gorgon-recovery-c771.json).
  No C773, a mesma esquiva seguida de recuo leva os dois à rua. Os dois
  alcançam os Minotauros de armadura e retomam o combate em processos
  novos com a mesma sequência de recuo e defesa.
  [C773](evidence/gow1-athens-armored-minotaurs-c773.json).
  No C775, X confirma o mesmo aviso de imunidade da Górgona nos dois
  runtimes. Ambos avistam a barricada. O PCSX2 rompe as tábuas e retoma
  abaixo dela. O Reloaded preserva um checkpoint antes da morte no combate.
  [C775](evidence/gow1-athens-immunity-roadblock-c775.json).
  No C776, alternar o analógico solta Kratos da petrificação no Reloaded.
  Os golpes rompem as tábuas com a mesma sequência de esquivas do controle.
  Uma retomada independente chega ao rebaixo já observado no PCSX2.
  [C776](evidence/gow1-athens-roadblock-crossing-c776.json).
  No C777, o Reloaded agarra a primeira corda com dois pulsos de X,
  confirma o tutorial, balança com Círculo e chega à segunda corda.
  Novos processos retomam na segunda corda e na rua após a travessia.
  O jogo chega à rua diante da escadaria.
  [C777](evidence/gow1-athens-rope-crossing-c777.json).
  No C778, o PCSX2 rompe as tábuas pelo flanco direito e agarra a
  primeira corda com dois pulsos de X. Da primeira corda à entrada em
  Athens Town Square, os dois runtimes usam os mesmos comandos relativos
  aos checkpoints próprios. Ambos alcançam o primeiro Ciclope.
  Um replay encurtado da abertura no PCSX2 conserva oito das nove
  capturas. A outra difere em 26 pixels.
  [C778](evidence/gow1-athens-town-square-c778.json).
  No C781, os dois exibem o aviso de Círculo acima do primeiro Ciclope e
  reabrem em processos novos durante a luta. Na aproximação com um pulso
  de Círculo, o Reloaded agarra um personagem menor. As sete capturas
  desse par de replays coincidem no PCSX2.
  [C781](evidence/gow1-athens-cyclops-c781.json).
  No C782, a mesma sequência de 3.120 quadros, a partir de checkpoints
  próprios, leva os dois runtimes à onda com dois Ciclopes ativos. Os
  estados reabrem nessa onda em processos novos. Testes separados
  registram o feixe do Olhar da Medusa nos dois runtimes.
  [C782](evidence/gow1-athens-cyclops-wave-c782.json).
  No C783, os dois runtimes vencem a onda e o campo de fogo da saída
  desaparece. Ambos cruzam o corredor, sobem pela sala dos murais e chegam
  ao primeiro balcão externo. Os comandos no corredor coincidem a partir
  dos checkpoints próprios. A subida usa entradas específicas de cada rota.
  [C783](evidence/gow1-athens-square-exit-c783.json).
  No C787, os dois chegam ao pátio inferior após o salto e voltam ao
  mesmo balcão pela escada. A retomada de 276 quadros usa os mesmos
  comandos relativos e conserva o intervalo EE de 1.357.953.120 ciclos
  nos dois estados salvos.
  [C787](evidence/gow1-athens-balcony-recovery-c787.json).
  No C789, dez replays com comandos relativos iguais levam os dois
  runtimes do salto entre os balcões ao menu de save. Cada runtime grava
  *Athens Town Square* numa cópia do cartão. Em processos novos sem
  savestate, cada um carrega pelo menu o cartão gravado pelo outro e
  volta ao mesmo ponto de save.
  [C789](evidence/gow1-athens-balcony-save-c789.json).
  No C790, os dois descem à praça, aceitam a chave e voltam ao gameplay
  com os mesmos comandos. O controle neutro mantém a cena, e recusar
  fecha a pergunta e volta à praça. Em uma rota separada pelo balcão
  direito, R2 mostra a escotilha trancada antes da chave. Os checkpoints
  preservam a volta à praça e o teste da escotilha.
  [C790](evidence/gow1-athens-square-key-c790.json).
  No C793, os dois voltam pelo corredor com a chave e entram na luta
  com os guardas de escudo na sala dos murais. Em 560 quadros, os
  controles neutros terminam com vidas 94/88, e os ensaios com ataques
  terminam com 98/100 no Reloaded e no PCSX2. Após mais 780 quadros de
  ataques, os dois checkpoints ainda mostram combate. A escada e a
  escotilha com a chave ficam para a continuação.
  [C793](evidence/gow1-athens-mural-shields-c793.json).
  No C794, os mesmos comandos levam os dois ao patamar das górgonas.
  Após ajustar o alinhamento em cada runtime, a mesma sequência de dois
  saltos cruza o vão entre os balcões. A variante só com o analógico
  desce ao pátio inferior nos dois. A variante com saltos mais tardios e
  outra aproximação separa os resultados. A abertura da escotilha com a
  chave segue em validação a partir dos checkpoints preservados.
  [C794](evidence/gow1-athens-key-balcony-crossing-c794.json).
  No C796, ambos voltam ao balcão do save e chegam à escotilha. O
  controle com R2 exibe a confirmação da chave, e recusar conserva a
  trava. Depois de aceitar, a aproximação pelo fecho e os mesmos
  pulsos de R2 abrem a tampa. Caminhar para a abertura leva ambos à
  grade no corredor inferior. [C796](evidence/gow1-athens-key-hatch-c796.json).
  No C797, os pulsos de R2 abrem as duas grades nos dois runtimes. Os
  controles sem R2 conservam as grades fechadas. Os mesmos comandos
  atravessam a segunda grade e chegam à escada. Cada runtime grava
  *Tunnel Passage* em uma cópia, carrega o cartão do outro pelo menu em
  um processo novo e volta ao ponto de save. A escada fica preservada
  como ponto de retomada. [C797](evidence/gow1-athens-tunnel-passage-c797.json).
  No C799, ambos entram em *Rooftops of Athens*, escalam a hera e veem
  o tutorial do salto duplo. Um pulso de Cruz fecha o tutorial e deixa
  Kratos agarrado. Depois, os mesmos comandos de analógico e dois pulsos
  de Cruz atravessam o vão até a hera oposta nos dois runtimes. A
  variante com os pulsos mais próximos e o analógico mantido por mais
  tempo termina no pátio. A hera após a travessia é o ponto de retomada.
  [C799](evidence/gow1-athens-rooftops-c799.json).
  No C802, os dois sobem pela parede oposta. Com o mesmo analógico e
  primeiro pulso de Cruz, o segundo pulso alcança um ponto mais alto na
  parede direita. A retomada pela hera direita sobe em ambos os runtimes
  e preserva os cartões. [C802](evidence/gow1-athens-second-wall-jump-c802.json).
  No C804, o salto duplo desde a hera superior chega ao telhado dos
  baús nos dois runtimes. O controle com o mesmo analógico e um pulso
  de Cruz alcança a hera abaixo do telhado. Processos novos reabrem os
  checkpoints do patamar e entram na sala com os mesmos comandos. Os
  cartões de entrada ficam intactos. [C804](evidence/gow1-athens-upper-landing-c804.json).
  No C806, quatro sequências iguais de comandos nos dois runtimes cobrem
  a introdução do inimigo, a devolução do controle e o início da luta.
  A vida lida no retorno é 73 nos dois. Ao fim do trecho de combate, é
  62 no Reloaded e 63 no PCSX2. A barreira permanece nas capturas finais.
  [C806](evidence/gow1-athens-rooftop-encounter-c806.json).
  No C810, o Metal com a correção CRT repete a entrada no combate do C806
  com os mesmos ciclos, RAM do EE e valores do HUD. A partir dos estados de
  luta de cada runtime, três sequências iguais somam 1.990 quadros por lado.
  As esquivas aproximam Kratos do baú, ainda fechado nas amostras, que
  mostram o combate em andamento. Os estados finais registram vida 27
  no Reloaded e 42 no PCSX2. A vitória e o próximo save seguem abertos.
  [C810](evidence/gow1-athens-rooftop-fight-c810.json).
  No C811, os dois estados finais do C810 reabrem em processos novos.
  Após ajustar a aproximação em cada runtime, as capturas mostram Kratos
  junto ao baú fechado durante a luta. Os estados selecionados para a
  próxima retomada registram vida 23 no Reloaded e 41 no PCSX2. Os cartões
  preservam seus hashes. A abertura do baú e a saída continuam em validação.
  [C811](evidence/gow1-athens-rooftop-chest-c811.json).
  No C812, ambos voltam ao patamar externo do C804 antes da luta. A mesma
  aproximação e a pressão sustentada de R2 abrem primeiro o baú verde,
  elevando a vida de 73 a 100, e depois o azul, com reposição de magia
  visível no HUD. Os estados preservados ainda estão do lado de fora da
  sala. [C812](evidence/gow1-athens-rooftop-supplies-c812.json).
  No C813, os dois reabrem esses estados, entram na sala e passam pela
  cinemática com vida 100. As mesmas sequências somam 3.396 quadros de
  combate por runtime. A magia de Poseidon aparece nos dois, com 10
  golpes no Reloaded e 32 no PCSX2 ao fim do primeiro trecho de combate.
  Os estados finais registram vida 82 e 100, respectivamente. As
  capturas mostram inimigos ativos. A passagem e o próximo save seguem
  pendentes. [C813](evidence/gow1-athens-recharged-fight-c813.json).
  No C814, os dois estados reabrem durante o combate. No Reloaded,
  Kratos sai do canto junto à barreira e alcança a base da escada de
  madeira. Com a mesma sequência de subida aplicada a partir dos pontos
  de cada runtime, o PCSX2 mostra Kratos nos degraus e o Reloaded volta
  à base após o salto. Os checkpoints e cartões de teste são preservados.
  [C814](evidence/gow1-athens-wraith-grabs-c814.json).
  No C815, o Reloaded contorna a base e sobe a escada. O trecho seguinte
  repete 468 quadros de comandos a partir das posições de cada runtime.
  Os dois alcançam o patamar superior e seguem até a abertura junto à
  tocha em retomadas com direção ajustada. Os checkpoints de continuação
  registram vida 69 no Reloaded e 98 no PCSX2, com os cartões preservados.
  [C815](evidence/gow1-athens-stair-landing-c815.json).
  No C823, a sequência com salto duplo passa pelo parapeito junto à tocha
  e volta ao piso da arena nos dois runtimes. Na sequência a pé, Kratos
  permanece junto ao parapeito. A aproximação com R2 termina com o baú
  fechado e vida menor nos dois. Os checkpoints guardados precedem essa
  tentativa e preservam os cartões e a vida inicial de cada runtime.
  [C823](evidence/gow1-athens-torch-opening-c823.json).
  No C827, o PCSX2 chega à esquerda do baú com o roteiro comum de 415
  quadros. O Reloaded chega à direita após ajustar a direção. O baú
  continua fechado e a luta segue. Os checkpoints escolhidos mantêm vida
  47 no Reloaded e 93 no PCSX2, com os cartões preservados.
  [C827](evidence/gow1-athens-rooftop-route-c827.json).
  No C840, os dois checkpoints reabrem e recebem a mesma sequência de
  combate por 760 quadros. A vida termina em 26 no Reloaded e 84 no PCSX2.
  As capturas mostram a luta em andamento.
  [C840](evidence/gow1-athens-rooftop-combat-c840.json).
  Em C844/C845, os dois runtimes retomam os checkpoints do patamar do
  C815 e descem a escada com três sequências compartilhadas, até o piso
  inferior. Os estados preservados mantêm vida 63 e 97, com os cartões
  intactos. Liberar a saída e alcançar o próximo save seguem pendentes.
  [C844/C845](evidence/gow1-athens-rooftop-descent-c845.json).
  No C853, a mesma sequência rompe as tábuas do nicho ao lado da
  tocha nas duas execuções. O baú fica exposto e os inimigos continuam
  ativos. Os novos checkpoints preservam os cartões.
  [C853](evidence/gow1-athens-side-alcove-c853.json).
  No C857, a sequência compartilhada leva o Reloaded ao baú verde, perto
  da barreira ainda ativa. O PCSX2 permanece no nicho. Os dois cartões
  são preservados, e o estado do Reloaded fica guardado para a retomada.
  Liberar a saída e chegar ao próximo save seguem pendentes.
  [C857](evidence/gow1-athens-hall-gate-c857.json).
  No C859, uma rota comum alternativa sai do nicho e chega ao salão diante
  da barreira nos dois runtimes. O combate continua. Os dois checkpoints
  e os cartões ficam preservados. [C859](evidence/gow1-athens-niche-exit-c859.json).
  No C865, o Reloaded abre o baú verde e recupera a vida de 41 para 100.
  O PCSX2 chega perto do baú com inimigos ativos e termina com vida 74.
  Os dois estados ficam preservados. A abertura na referência, a barreira
  e o próximo save seguem pendentes. [C865](evidence/gow1-athens-green-chest-c865.json).
  No C869, o mesmo salto diagonal a partir dos checkpoints do C815 leva
  Kratos do patamar junto à tocha à arena superior nos dois runtimes.
  As capturas mostram o Ciclope cair no Reloaded. O PCSX2 ainda mostra
  inimigos ativos e a derrota do Ciclope segue sem confirmação na referência.
  Os checkpoints e os cartões foram preservados. A liberação da saída e o
  próximo save seguem pendentes. [C869](evidence/gow1-athens-upper-arena-c869.json).
  No C870, os dois runtimes retomam a luta com a mesma sequência de
  comandos e voltam da arena superior ao patamar da tocha com o mesmo
  salto diagonal. A retomada seguinte chega à escada em ambos. Os
  checkpoints durante a descida preservam os cartões. [C870](evidence/gow1-athens-rooftop-stairs-c870.json).
  No C871, a mesma descida leva os dois runtimes ao piso inferior, com
  inimigos ativos. O Reloaded chega à barreira ainda vermelha. No PCSX2, a
  barreira aparece antes da última investida, e a última captura mostra
  combate ao pé da escada. A abertura e o próximo save seguem pendentes.
  [C871](evidence/gow1-athens-lower-exit-c871.json).
  No C872, a mesma sequência de 610 quadros leva os dois runtimes ao
  arqueiro na escada. Em uma retomada posterior, o PCSX2 salva o quadro
  43.788 com a imagem da porta principal livre da barreira. O checkpoint
  do Reloaded preserva o combate na escada. A travessia e o próximo save
  seguem em validação.
  [C872](evidence/gow1-athens-archer-c872.json).
  No C873, o Reloaded repete os 610 quadros de combate que abriram a
  barreira no PCSX2 e também registra a porta livre. Com aproximações
  ajustadas, os dois atravessam o vão em gameplay e chegam à passagem
  externa. Os cartões e os checkpoints foram preservados. O próximo save
  segue pendente. [C873](evidence/gow1-athens-barrier-crossing-c873.json).
  No C874, os dois chegam à ponte externa, aplicam a mesma cadência de
  salto duplo e pousam na plataforma de pedra do outro lado do primeiro
  vão. Os checkpoints preservam os cartões. [C874](evidence/gow1-athens-first-bridge-gap-c874.json).
  No C875, manter o avanço por mais 52 quadros leva o Reloaded a se
  agarrar à trepadeira do primeiro pilar. Nos replays do PCSX2, o salto
  termina em queda. A próxima retomada tem um checkpoint na trepadeira
  no Reloaded e outro na plataforma de pedra no PCSX2. O próximo save
  segue pendente. [C875](evidence/gow1-athens-first-vines-c875.json).
  No C876, o PCSX2 avança até a borda e alcança a parte alta da
  trepadeira com um salto duplo. O Reloaded preserva a posição na parte
  baixa. [C876](evidence/gow1-athens-pillar-grip-c876.json).
  No C877, o Reloaded parte da plataforma do C874, ajusta a aproximação
  para a esquerda e alcança a mesma parte alta com 24 quadros entre os dois
  comandos de Cruz no salto da borda, como no PCSX2. Na referência, uma
  tentativa de ir à sacada retorna à trepadeira e outra termina em queda.
  Os dois checkpoints na parte alta preservam os cartões. A sacada e o
  próximo save seguem em validação.
  [C877](evidence/gow1-athens-upper-vines-c877.json).
  No C878, o mesmo comando contorna o primeiro pilar pela direita nos dois
  runtimes. O salto com início para trás termina em queda nos dois.
  [C878](evidence/gow1-athens-pillar-faces-c878.json).
  No C879, os dois chegam de perfil à borda. O salto duplo mantendo o
  analógico à direita leva ambos à trepadeira do segundo pilar, com
  22 quadros entre os comandos de Cruz. A retomada preserva os cartões.
  [C879](evidence/gow1-athens-second-pillar-c879.json).
  No C880, a subida e o contorno por cima mantêm os dois na face de
  chegada. A rota pela trepadeira mais baixa leva o PCSX2 ao lado que dá
  para a ponte. [C880](evidence/gow1-athens-second-pillar-rim-c880.json).
  No C881, o Reloaded repete a rota baixa e chega ao mesmo lado. O
  PCSX2 atravessa o vão, se agarra à borda e sobe na ponte. No Reloaded,
  o salto inicial termina em queda e o ensaio com atraso preserva a
  trepadeira. Os checkpoints mantêm os cartões.
  [C881](evidence/gow1-athens-broken-bridge-c881.json).
  No C882, o Reloaded encurta a subida, antecipa os comandos do salto em
  59 quadros, alcança a borda e sobe na ponte. O PCSX2 segue pela estrada e
  entra no edifício do ponto de gravação. Os cartões permanecem intactos.
  O percurso do Reloaded sobre a ponte registra 24 chamadas VU1 interpretadas.
  [C882](evidence/gow1-athens-east-road-c882.json).
  No C883, o Reloaded entra na mesma sala. No PCSX2, quebrar os barris
  libera o acesso ao ponto de gravação, R2 abre a confirmação e Cruz abre
  a seleção do cartão 1. O cartão conserva o hash de entrada.
  [C883](evidence/gow1-athens-rooftops-altar-c883.json).
  No C884, o PCSX2 grava no primeiro slot de uma cópia do cartão. Um
  processo novo do Reloaded carrega *Treasure Room* pelo menu e volta ao
  mesmo ponto de gravação. No C886, o Reloaded grava numa segunda cópia
  e um processo novo do PCSX2 reabre o save pelo menu e volta ao mesmo
  feixe. Os dois cartões gravados mantêm o hash durante a leitura.
  [C884](evidence/gow1-athens-treasure-room-save-c884.json) ·
  [C885](evidence/gow1-athens-native-save-approach-c885.json) ·
  [C886](evidence/gow1-athens-treasure-room-reciprocal-c886.json).
  A partir desse cartão, o Reloaded fecha a confirmação de save com Cruz
  e quebra os vasos para alcançar a escada. O PCSX2 contorna os vasos e
  se alinha pela direita. Em C898, os dois sobem pela mesma abertura e
  chegam ao telhado. Os checkpoints preservam o cartão de teste.
  [C897/C898](evidence/gow1-athens-treasure-ladder-c898.json).
  Em C899, os dois atacam no telhado com os mesmos comandos. A vida ao
  final do ensaio difere. Em replays separados do mesmo ponto de partida,
  os dois voltam ao pé da escada e mantêm o cartão intacto.
  [C899](evidence/gow1-athens-treasure-roof-return-c899.json).
  Em C900, os dois atravessam a sala com os mesmos comandos. O Reloaded
  volta para fora pela porta que serviu de entrada no C882. O PCSX2 para
  junto aos vasos, do lado de dentro. Os checkpoints preservam o cartão.
  [C900](evidence/gow1-athens-treasure-room-entrance-c900.json).
  Em C901, o PCSX2 quebra os vasos e sai pela mesma porta. Ambos alcançam
  o alto da ponte sob disparos. O Reloaded mantém o checkpoint na ponte e
  o PCSX2 segue para o pátio. Os cartões mantêm o hash.
  [C901](evidence/gow1-athens-archers-bridge-c901.json).
  Em C902, o Reloaded chega ao mesmo pátio. A mesma sequência de R2 faz
  os dois segurarem e soltarem a balista. O checkpoint de cada runtime
  fica junto ao objeto.
  [C902](evidence/gow1-athens-ballista-grip-c902.json).
  Em C903, as mesmas sequências de R2 e analógico levam a balista pelo
  pátio até a entrada do corredor. Os checkpoints mantêm o cartão.
  [C903](evidence/gow1-athens-ballista-transport-c903.json).
  Em C904, a passagem pela porta aciona o tutorial do chute. Com R2 e
  Cruz, os dois mandam a balista rampa abaixo e preservam checkpoints ao lado dela.
  [C904](evidence/gow1-athens-ballista-corridor-c904.json).
  Em C905, o PCSX2 passa pela abertura à direita e chega à porta lateral
  sobre a plataforma. O Reloaded passa pelo barril, cruza a mesma
  abertura e alcança o corredor central da sala. Nessa rodada, o
  carrinho fica no corredor.
  [C905](evidence/gow1-athens-rotation-chamber-c905.json).
  Em C906, 20 toques de R2 a cada sete quadros erguem parcialmente a porta
  lateral nos dois runtimes. A porta desce quando a sequência termina.
  [C906](evidence/gow1-athens-helmet-door-lift-c906.json).
  Em C907, a sequência de 80 toques a cada seis quadros abre a porta e
  libera a primeira onda nos dois runtimes. O replay de combate mostra
  a derrota no PCSX2 e o Reloaded ainda em combate. Os checkpoints da
  abertura preservam o cartão. A vitória e a rotação seguem em validação.
  [C907](evidence/gow1-athens-helmet-door-encounter-c907.json).
  Em C908, os mesmos comandos de recuo mantêm Kratos vivo nos dois
  runtimes. Em outro replay a partir dos puxadores, os dois
  voltam a abrir a porta, saltam para dentro da sala e veem o aviso de R2.
  Os dois checkpoints preservam os valores iniciais de vida e o cartão.
  [C908](evidence/gow1-athens-helmet-side-room-c908.json).
  C909 testa R2 logo após retomar na sala e C910 antecipa o comando para
  a entrada. Os inimigos continuam ativos nos dois casos. Uma sequência
  de combate do C909 mostra a tela escurecer em vermelho no Reloaded,
  enquanto o PCSX2 segue lutando. O acionamento da alavanca e a rotação
  continuam abertos. [C909/C910](evidence/gow1-athens-helmet-lever-probes-c910.json).
  No C912, os dois retomam da entrada do corredor e levam a balista
  à curva da rampa mantendo R2 pressionado. O mesmo ajuste à esquerda,
  avanço e tentativa de virar à direita terminam junto à parede do
  corredor. [C911/C912](evidence/gow1-athens-ballista-corner-c912.json).
  No C913, os mesmos comandos de recuo e alinhamento tiram a balista da
  parede e a centralizam no patamar diante da abertura nos dois runtimes.
  O replay de ataque mostra Kratos entrando a pé, com o carrinho ainda
  do lado do corredor. [C913](evidence/gow1-athens-ballista-central-landing-c913.json).
  No C914, os dois recuam novamente e deslocam a balista lateralmente
  pelo batente. As capturas com o comando prolongado mostram o carrinho
  pelo lado da sala, junto à entrada. [C914](evidence/gow1-athens-ballista-doorway-c914.json).
  No C915, as capturas internas mostram a balista dentro da sala de
  rotação nos dois runtimes. O C916 aproxima o carrinho da placa pela
  faixa esquerda. Os checkpoints finais param antes do disco, que
  continua visível vazio. [C915/C916](evidence/gow1-athens-ballista-chamber-c916.json).
  No C917, o ajuste lateral e o avanço colocam a base da balista sobre
  o disco nos dois runtimes. A balista permanece sobre a placa depois
  de soltá-la. Acionar a alavanca e girar a placa seguem em validação.
  [C917](evidence/gow1-athens-ballista-on-plate-c917.json).
  Nos quadros de C918/C919, a abertura com a balista sobre a placa
  permanece sem confirmação. C920 recomeça na maçaneta com a placa
  vazia, reproduz a Fúria de Poseidon e conserva o combate em andamento.
  [C918–C920](evidence/gow1-athens-helmet-wave-c920.json).
  No C921, o baú verde da Sala do Tesouro recupera a vida de 24 para 100
  nos dois runtimes. Os checkpoints permitem refazer o acesso à sala
  de rotação com vida cheia e com os cartões de teste preservados.
  [C921](evidence/gow1-athens-treasure-refill-c921.json).
  O C922 atravessa a ponte dos arqueiros com os mesmos comandos e
  guarda a retomada junto à primeira balista, com vida 100 no Reloaded
  e 98 no PCSX2. [C922](evidence/gow1-athens-refilled-bridge-c922.json).
  O C923 reproduz o transporte, a instrução de chute e a descida da
  balista pela rampa, preservando esses valores de vida.
  [C923](evidence/gow1-athens-refilled-ramp-c923.json).
  O C924 conserva a vida ao entrar na sala de rotação. Os checkpoints
  ficam no corredor central no Reloaded e na maçaneta no PCSX2, com a
  placa vazia nos dois. [C924](evidence/gow1-athens-refilled-chamber-c924.json).
  O C925 abre a porta e retoma o combate a partir de estados intermediários.
  O último par conserva vida 76 no Reloaded e 89 no PCSX2, com inimigos
  ativos. Vitória e giro continuam em validação.
  [C925](evidence/gow1-athens-refilled-combat-c925.json).
  O C926 retoma esses estados e executa duas sequências iguais de combate
  nos dois runtimes. As últimas amostras mostram a área em volta de Kratos
  livre de inimigos, com vida 80 no Reloaded e 90 no PCSX2.
  [C926](evidence/gow1-athens-legionnaire-waves-c926.json).
  O C927 preserva o acesso à porta aberta. O Reloaded chega junto da
  alavanca com aviso R2 durante a passagem e o PCSX2 fica junto do batente.
  [C927](evidence/gow1-athens-post-combat-door-c927.json).
  O C928 confirma a entrada dos dois no compartimento. A alavanca fica na
  posição anterior nas amostras do ajuste com R2.
  [C928](evidence/gow1-athens-side-room-switch-c928.json).
  No C929, o R2 executado durante a aproximação gira a placa vazia e
  baixa a escada no Reloaded. A alavanca permanece na posição inicial
  nas amostras do PCSX2. As duas aproximações repetidas no PCSX2 têm
  paradas, capturas em comum e 32 MiB de RAM EE iguais entre C927 e C929.
  Os membros GS, SPU2 e de estruturas internas do estado diferem.
  [C929](evidence/gow1-athens-empty-turntable-c929.json).
  O C930 centraliza Kratos entre as correntes no PCSX2. O R2 gira a placa
  vazia e baixa a escada. Os dois runtimes guardam pontos de retomada
  com a escada baixada. [C930](evidence/gow1-athens-turntable-reference-c930.json).
  Com um segundo R2, o C931 reproduz o giro de volta da placa vazia e
  o recolhimento da escada. [C931](evidence/gow1-athens-turntable-reset-c931.json).
  Com os mesmos comandos, os dois runtimes voltam à balista no corredor,
  atravessam o batente com ela e a trazem até a borda da placa. A vida
  permanece em 80 no Reloaded e 90 no PCSX2.
  [C932](evidence/gow1-athens-return-to-ramp-c932.json) ·
  [C933](evidence/gow1-athens-ballista-return-c933.json) ·
  [C934](evidence/gow1-athens-ballista-near-reset-disc-c934.json).
  O C935 avança a balista sobre o anel e preserva Kratos ao lado da
  alavanca nos dois runtimes. As amostras mantêm a alavanca em repouso.
  [C935](evidence/gow1-athens-loaded-disc-lever-approach-c935.json).
  Após os ajustes laterais do C936, a aproximação pelo lado da entrada
  aciona a alavanca no C937. A placa gira com a balista e a escada desce
  nos dois runtimes. Os checkpoints retomam após o primeiro giro carregado.
  [C936](evidence/gow1-athens-loaded-lever-alignment-c936.json) ·
  [C937](evidence/gow1-athens-first-loaded-turn-c937.json).
  O C938 preserva a aproximação à balista virada. No C939, o R2 no primeiro
  aviso permite estacioná-la no corredor, com espaço visível entre a base
  e o disco. O C940 gira a placa vazia de volta e recolhe a escada nos dois
  runtimes.
  [C938](evidence/gow1-athens-turned-ballista-approach-c938.json) ·
  [C939](evidence/gow1-athens-ballista-off-disc-c939.json) ·
  [C940](evidence/gow1-athens-empty-disc-with-cart-parked-c940.json).
  O C941 aproxima a balista do centro da placa com a orientação do
  primeiro giro. No C942, a placa gira e a escada desce nos dois runtimes.
  No Reloaded, a balista passa a apontar ao longo do corredor. No PCSX2,
  ela permanece transversal com esse posicionamento.
  [C941](evidence/gow1-athens-ballista-reloaded-c941.json) ·
  [C942](evidence/gow1-athens-second-loaded-turn-c942.json).
  O C943 registra o projétil transversal no PCSX2 com a porta ao fundo
  e alinha a balista do Reloaded no corredor.
  [C943](evidence/gow1-athens-ballista-alignment-probe-c943.json).
  No C944, o disparo do Reloaded abre a porta reforçada e revela a escada.
  O controle no PCSX2 recua ao C941 e avança a base da balista sobre o
  disco. Esse checkpoint fica preservado para repetir o acionamento.
  [C944](evidence/gow1-athens-reloaded-door-and-reference-seat-c944.json).
  No C945, o acionamento frontal a partir da base reposicionada faz a
  balista virar com a placa no PCSX2. Os quadros no corredor confirmam
  a direção do projétil. O Reloaded chega ao pé da escada da porta aberta.
  [C945](evidence/gow1-athens-reference-turn-after-reseat-c945.json).
  No C946, o PCSX2 alinha a balista e abre a mesma porta com um disparo.
  O Reloaded atravessa o arco e chega ao corredor iluminado à direita.
  [C946](evidence/gow1-athens-ballista-door-both-runtimes-c946.json).
  No C947, o PCSX2 atravessa o arco aberto e chega à passagem interna.
  O Reloaded prossegue pelo corredor iluminado. Os dois estados de
  retomada ficam depois da porta.
  [C947](evidence/gow1-athens-paired-arch-crossing-c947.json).
  No C948, o PCSX2 alcança a extremidade do corredor iluminado e o
  Reloaded contorna a curva interna até avistar a sala azul.
  [C948](evidence/gow1-athens-inner-corridors-c948.json).
  No C949, os dois chegam à sala e abrem a inscrição do mural central com R2.
  No C950, os mesmos comandos fecham a inscrição e acionam a cena de Zeus.
  No C951, os dois recebem a Fúria de Zeus e chegam ao tutorial após
  confirmar com X. Os estados de retomada ficam no tutorial, com 80 de vida
  no Reloaded e 90 no PCSX2.
  [C949](evidence/gow1-athens-zeus-mural-c949.json) ·
  [C950](evidence/gow1-athens-zeus-scene-c950.json) ·
  [C951](evidence/gow1-athens-zeus-fury-award-c951.json).
  No C954, o fim da cena abre a passagem e devolve o controle nos dois
  runtimes. Com o analógico mantido durante a mudança de câmera, ambos
  atravessam a porta e voltam. No C956, encurtar o comando vertical de
  83 para 47 quadros mantém os dois do lado de fora. O tutorial de mira
  aparece em ambos e fica preservado nos estados de retomada.
  [C954](evidence/gow1-athens-zeus-door-control-c954.json) ·
  [C956](evidence/gow1-athens-zeus-aim-tutorial-c956.json).
  No C957, com o tutorial aberto, L2 sozinho e L2 com Quadrado produzem
  seis capturas iguais em cada runtime. No C958, após confirmar com X,
  L2 inicia a mira e acrescentar Quadrado produz um raio visível e reduz
  a barra azul nos dois. Os checkpoints preservam o estado após o disparo
  com o contador de golpes em zero. O combate na ponte continua aberto.
  [C957](evidence/gow1-athens-zeus-aim-confirm-c957.json) ·
  [C958](evidence/gow1-athens-zeus-first-cast-c958.json).
  No C959, os dois saem do pátio pela porta iluminada e chegam ao
  corredor descendente. No C961, essa rota volta à sala da balista.
  No C962, a exploração do outro lado do pátio encontra a barreira
  vermelha. Os dois pulam os escombros pela frente e chegam à ponte,
  com os arqueiros à vista e a instrução de combate na tela.
  [C959](evidence/gow1-athens-zeus-exterior-c959.json) ·
  [C961](evidence/gow1-athens-ballista-hall-return-c961.json) ·
  [C962](evidence/gow1-athens-zeus-archer-bridge-c962.json).
  No C963, os controles de mira mantêm o contador em zero. Com a mesma
  sequência de disparos, o contador termina em seis no Reloaded e dois
  no PCSX2. A vida fica em 80 no Reloaded e passa de 90 para 88 no
  PCSX2. A continuação C964 aciona a transição de câmera nos dois.
  No C965, os dois veem a barreira desaparecer e retornam à ponte com
  o HUD. Os estados de retomada ficam antes da passagem pela porta aberta.
  [C963](evidence/gow1-athens-rooftop-archer-hits-c963.json) ·
  [C964](evidence/gow1-athens-archer-transition-c964.json) ·
  [C965](evidence/gow1-athens-archer-gate-cleared-c965.json).
  No C966, os dois retornam pelo pátio, saltam os escombros e chegam à
  porta da sala de Zeus, com o piso azul. O PCSX2 entra. No C968, o
  Reloaded alinha o analógico com o centro da porta e entra na mesma
  sala. O PCSX2 retoma dentro dela. Os cartões de entrada ficam intactos.
  A passagem liberada na cena fica à direita da sala de Zeus.
  [C962](evidence/gow1-athens-zeus-archer-bridge-c962.json) ·
  [C966](evidence/gow1-athens-archer-bridge-return-c966.json) ·
  [C968](evidence/gow1-athens-courtyard-door-c968.json).
  No C970, os dois chegam à porta mostrada na cena, com os vasos à
  esquerda e a coluna à direita. No C971, os dois cruzam a soleira e
  avançam pelo corredor interno.
  [C970](evidence/gow1-athens-cleared-gate-c970.json) ·
  [C971](evidence/gow1-athens-cleared-passage-c971.json).
  No C973, o PCSX2 derruba a parede rachada. O Reloaded termina com a
  parede de pé após uma aproximação diferente. A comparação precisa
  alinhar posição e tempo dos golpes.
  [C973](evidence/gow1-athens-chamber-wall-c973.json).
  Na outra ponta da ponte, C975 e C976 chegam ao feixe e abrem a lista
  de slots. No C977, os dois gravam em *Treasure Room* em cópias do cartão
  e carregam a gravação um do outro a partir do menu inicial.
  [C975](evidence/gow1-athens-save-fork-c975.json) ·
  [C976](evidence/gow1-athens-save-beam-c976.json) ·
  [C977](evidence/gow1-athens-post-archer-save-c977.json).
  No C981, os dois saem desse save, sobem a escada e chegam ao telhado
  com inimigos ativos. Os inputs relativos coincidem e os estados finais
  ficam preservados separadamente, com posições distintas dos inimigos.
  [C981](evidence/gow1-athens-treasury-exit-c981.json).
  No C983, a defesa inicial e os saltos mais tarde levam os dois runtimes
  ao segundo telhado. A mesma sequência de ataques quebra a barricada,
  com cartões e estados finais preservados.
  [C983](evidence/gow1-athens-next-roof-c983.json).
  No C987, a nova aproximação e os tempos de salto levam o PCSX2 ao
  terceiro telhado e deixam o Reloaded pendurado na borda. Com o comando
  seguinte de subida, ambos ficam no telhado com o Minotauro ativo e
  preservam os dois estados e cartões. [C987](evidence/gow1-athens-third-roof-c987.json).
  No C988, os dois petrificam e quebram a estátua de um Minotauro. O
  Reloaded chega ao resultado com um disparo mais longo e ajustes na
  aproximação antes dos golpes. Os dois cartões se mantêm intactos.
  [C988](evidence/gow1-athens-minotaur-shatter-c988.json).
  No C989, os dois quebram a barreira de pedra e revelam as trepadeiras.
  Os saltos seguintes terminam em queda. As retomadas ficam na abertura,
  com os cartões de teste preservados.
  [C989](evidence/gow1-athens-stone-barrier-c989.json).
  No C990, os mesmos comandos levam os dois à borda na parede de
  trepadeiras e, na retomada, ao telhado oposto. Os checkpoints ficam
  no caminho do baú azul e da escada. [C990](evidence/gow1-athens-opposite-roof-c990.json).
  No C991, abrem o baú azul, recuperam magia e sobem a rampa até o
  indicador R2 da ponte. O diálogo, a travessia e a próxima gravação
  continuam abertos. [C991](evidence/gow1-athens-drawbridge-approach-c991.json).
  No C992, R2 aciona a cena do guarda e o disparo da Fúria de Zeus
  abre a porta e inicia a descida da ponte nos dois runtimes. As retomadas
  ficam durante essa cena, antes da travessia. [C992](evidence/gow1-athens-drawbridge-guard-c992.json).
  No C993, a ponte baixa, os dois atravessam e entram no salão dos dois
  baús com o mesmo ajuste lateral e salto duplo. Os cartões e checkpoints
  ficam preservados. [C993](evidence/gow1-athens-drawbridge-crossing-c993.json).
  No C994, os dois chegam ao corredor seguinte. O PCSX2 registra ataques
  e perda de vida. O Reloaded chega à água sem inimigos nas capturas e
  com vida constante. A ativação do encontro permanece em investigação.
  [C994](evidence/gow1-athens-corridor-encounter-c994.json).
  O C995 junta os 1.512 quadros, a partir dos mesmos estados no salão.
  O Reloaded repete o snapshot e três capturas. No PCSX2, o combate
  continua com vida final 64, ante 55 no ensaio por etapas. O estado de
  ativação vindo de antes da entrada segue aberto.
  [C995](evidence/gow1-athens-corridor-continuous-c995.json).
  O C996 junta 2.760 quadros desde a descida da ponte. Com uma única
  retomada na ponte, o Reloaded repete o snapshot na água. O PCSX2
  registra os ataques e termina com 63 de vida. A causa permanece aberta.
  [C996](evidence/gow1-athens-bridge-to-corridor-c996.json).
  No C997, a curva antecipada leva ambos ao combate. Um controle retira
  só o movimento lateral inicial e mantém o encontro no Reloaded. Os
  dois usam a Fúria de Poseidon e conservam checkpoints com luta ativa.
  A diferença na rota original ainda requer explicação.
  [C997](evidence/gow1-athens-corridor-encounter-route-c997.json).
  No C998, os dois chegam à água após retomar a luta e repetir a sequência
  de esquiva, salto e avanço. Na sequência lateral, o Reloaded volta à
  entrada do corredor e o PCSX2 permanece na água. Os cartões de teste
  ficam intactos. A diferença de dano e perseguição, o fim do encontro e
  a próxima gravação continuam abertos.
  [C998](evidence/gow1-athens-water-room-c998.json).
  No C999, reduzir apenas a duração da curva à direita de 277 para 90
  quadros na rota C995 muda o estado final dos dois runtimes. As paradas
  e os ciclos de cada runtime coincidem com C995. O Reloaded chega à água
  e o PCSX2 termina sob ataque. [C999](evidence/gow1-athens-right-turn-duration-c999.json).
  No C1001, um avanço de 214 quadros após a curva curta mantém a diferença.
  A vida final coincide em 58. O Reloaded chega à água e o PCSX2 mostra
  perseguição no corredor. A parada do Reloaded difere em um ciclo de EE
  do C999. A condição de ativação segue aberta.
  [C1001](evidence/gow1-athens-post-turn-advance-c1001.json).
  No C1002, antecipar para 241 o início da primeira curva da agenda C1001
  mantém o comando por 90 quadros e cria uma sobreposição de 35 quadros
  com o avanço inicial. Os dois chegam à água com vida 58. As capturas do
  PCSX2 mantêm a perseguição no corredor. O Reloaded para três ciclos de
  EE depois do C1001. A ativação do encontro segue aberta.
  [C1002](evidence/gow1-athens-turn-onset-c1002.json).
  Nos C1013 e C1015, os dois percorrem o trecho inferior do elevador com
  as mesmas entradas e chegam ao corredor curvo. Os 960 quadros do
  primeiro trecho mantêm a mesma contagem de ciclos de EE. A manobra
  pelo arco expõe uma diferença de quatro ciclos em 630 quadros.
  [C1013](evidence/gow1-athens-lower-corridor-c1013.json) ·
  [C1015](evidence/gow1-athens-curved-passage-c1015.json).
  C1017 e C1018 chegam à ponte e repetem a cena do Oráculo. Com as mesmas
  entradas, o Reloaded avança 456 ciclos de EE a menos no trecho de 1.440
  quadros com a cena e 197 a menos nos 540 quadros neutros. Ambos preservam
  os cartões e retomam a vista da ponte.
  [C1017](evidence/gow1-athens-bridge-entrance-c1017.json) ·
  [C1018](evidence/gow1-athens-oracle-scene-c1018.json).
  No C1030, os dois sobem da trave para a plataforma acima da praça de
  Atenas e abrem a lista de saves com a mesma sequência de comandos.
  No C1031, cada um grava *Return to Town Square* em sua cópia do cartão
  e carrega pelo menu a gravação do outro em um processo novo. Os dois
  voltam ao ponto de save, com os cartões de origem intactos.
  [C1030](evidence/gow1-athens-save-platform-c1030.json) ·
  [C1031](evidence/gow1-athens-return-to-town-square-save-c1031.json).
  Em C1039, os dois retomam o mesmo agarrão na passagem acima da escadaria.
  A alternância horizontal do analógico esquerdo encerra o agarrão em ambos.
  Na amostra do quadro 3.750, os controles neutro e circular ainda exibem
  o agarrão. As diferenças de vida na entrada e na saída ficam registradas.
  [C1039](evidence/gow1-athens-upper-stair-grab-c1039.json).
  No C1040, prolongar o movimento para a esquerda passa pela tocha e
  leva ambos à segunda escadaria. Os mesmos saltos e a mesma diagonal
  de subida levam à entrada do Templo do Oráculo no quadro 4.792,
  com os cartões intactos. [C1040](evidence/gow1-athens-temple-approach-c1040.json).
  O C1041 confirma o letreiro do templo e a retomada junto ao baú
  verde. As tentativas de aproximação com R2 mantêm a vida em 21/28
  e o baú fechado. [C1041](evidence/gow1-athens-temple-entrance-c1041.json).
  No C1043, os dois alinham a entrada da ponte separadamente e seguem
  com as mesmas entradas até o pátio. A cinemática aparece em fases
  diferentes nos quadros amostrados. Os dois estados no quadro 6.497
  preservam a vida e os cartões. [C1043](evidence/gow1-athens-temple-bridge-c1043.json).
  No C1044, ambos retomam a cinemática e respondem aos comandos no
  combate com as harpias. A mesma sequência parte de reservas de magia
  de 19 e 85. Nas amostras, o PCSX2 exibe o efeito de relâmpagos. O
  combate segue ativo no quadro 8.747, com magia em 19 nos dois.
  [C1044](evidence/gow1-athens-temple-courtyard-c1044.json).
  No C1045, os dois enfrentam a Górgona com a mesma reserva inicial
  de magia. A sequência reproduz petrificação, morte e retorno à luta
  pelo menu. Os ensaios de alternância tardia partem de imagens da
  petrificação idênticas às do controle em cada runtime e também
  exibem a morte. Os checkpoints no quadro 9.827 preservam o combate
  antes do raio. [C1045](evidence/gow1-athens-temple-gorgon-c1045.json).
  No C1046, antecipar a alternância em 104 quadros recupera o controle
  nos dois runtimes. Dois trechos com entradas iguais completam o
  combate e acionam a cinemática seguinte. Os cartões ficam íntegros.
  [C1046](evidence/gow1-athens-temple-gaze-timing-c1046.json).
  No C1047, ambos retomam a cena do coveiro e contornam o muro até
  a escadaria. No C1048, as mesmas entradas sobem à luz de gravação,
  acionam R2 e Cruz e abrem a lista de arquivos no cartão de memória.
  [C1047](evidence/gow1-athens-temple-stair-base-c1047.json) · [C1048](evidence/gow1-athens-temple-save-menu-c1048.json).
  No C1049, cada runtime grava *Temple of the Oracle* em sua cópia.
  Em processos novos, ambos carregam pelo menu a gravação do outro
  e voltam à luz do templo. Os cartões de origem ficam íntegros.
  [C1049](evidence/gow1-athens-temple-save-roundtrip-c1049.json).
  No C1050, os estados da carga cruzada seguem com as mesmas entradas
  até a cinemática do salão das harpias. No C1051, os dois voltam ao
  controle e cruzam a piscina com harpias ativas. Os estados retidos
  ficam junto à parede lateral. No C1052, os dois passam pelo centro da
  piscina e cruzam os degraus abaixo das estátuas. No C1053, eles sobem
  à plataforma e puxam a estátua da direita para a frente. Os cartões
  ficam íntegros. No C1060, os mesmos 180 quadros de comandos levam
  Kratos e a estátua direita abaixo da borda no Reloaded. No PCSX2,
  Kratos desce e a estátua fica na plataforma, inclusive nos três
  ensaios de retomada do R2. O contador EE avança 885.621.600 ciclos
  em cada replay de 180 quadros, a partir de seu próprio checkpoint.
  No C1061, o PCSX2 retoma a aproximação anterior e usa outra sequência
  para levar a estátua direita abaixo da borda. O estado do quadro 8.030
  conserva o cartão. No C1062, os dois voltam aos degraus da estátua
  direita por roteiros próprios. O Reloaded mostra R2 no quadro 7.992,
  e o PCSX2 chega ao lado esquerdo da estátua com dois saltos. No C1066,
  o Reloaded sobe pela plataforma lateral e alcança a parede atrás das
  estátuas, com checkpoint no quadro 8.339. O PCSX2 mantém um checkpoint
  junto à frente da estátua direita nos degraus, no quadro 9.219.
  Na entrada do salão, os dois abrem o baú em fases distintas. Em
  retomadas de 168 quadros, os orbes verdes elevam a vida de 23 a 100
  no Reloaded, e os azuis elevam a magia de 19 a 100 no PCSX2. Os
  cartões ficam íntegros. [C1073](evidence/gow1-athens-harpy-hall-chest-collection-c1073.json).
  No C1076, os mesmos comandos por 144 quadros levam Kratos na direção
  da piscina nos dois runtimes e deixam a estátua direita nos degraus.
  No PCSX2, o aviso R2 volta após um golpe de harpia durante a pressão
  contínua do botão. O último ensaio mostra a tela de morte. O encaixe
  das estátuas e a saída do salão seguem pendentes.
  [C1076](evidence/gow1-athens-harpy-hall-grip-c1076.json).
  O C1077 retoma os checkpoints do baú. A mesma sequência cruza a piscina,
  chega à abertura direita e sobe à plataforma das estátuas nos dois
  runtimes. O Reloaded guarda o quadro 7.136, com 98 de vida. O PCSX2
  guarda o quadro 7.292, com 22 de vida e 100 de magia. Os cartões de
  teste conservam os hashes. [C1077](evidence/gow1-athens-harpy-hall-replenished-crossing-c1077.json).
  No C1078, os dois puxam a estátua direita para a frente na plataforma. As
  puxadas contínuas terminam com Kratos no piso e a peça acima dos
  degraus. O PCSX2 lança a magia e passa de 100 a 67. O Reloaded mantém
  19 e o aviso R2 reaparece durante a pressão contínua. Os checkpoints
  retidos ficam junto à peça. [C1078](evidence/gow1-athens-harpy-hall-right-statue-pull-c1078.json).
  No C1079, o chute do Reloaded desloca a estátua para a esquerda e
  expõe o baú do nicho direito. Os orbes azuis levam a magia de 19 a
  100. O ensaio seguinte confirma o uso da magia e guarda 89 de vida e
  67 de magia. No PCSX2, o checkpoint após duas conjurações guarda 31
  de vida e 34 de magia. A estátua continua na plataforma nos ensaios
  dos dois runtimes. [C1079](evidence/gow1-athens-harpy-hall-right-recess-c1079.json).
  No C1080, o Reloaded contorna a estátua direita, leva a peça à borda
  com um chute por trás e a empurra abaixo da plataforma. O checkpoint
  preserva 86 de vida e 67 de magia. No PCSX2, as novas tentativas deixam a
  peça na plataforma junto de Kratos. A descida anterior do C1061 está
  preservada. Os dois encaixes e a saída do salão permanecem abertos.
  [C1080](evidence/gow1-athens-harpy-hall-rear-kick-c1080.json).
  No C1081, dois chutes levam a estátua direita dos degraus circulares ao
  piso principal no Reloaded. A puxada seguinte desloca a peça para a
  direita. No PCSX2, Kratos chega ao lado direito da estátua, que continua
  nos degraus após os golpes das harpias. Os cartões conservam os hashes.
  Os encaixes e a saída ainda exigem validação.
  [C1081](evidence/gow1-athens-harpy-hall-step-kick-c1081.json).
  No C1082, o PCSX2 chega por trás da estátua direita nos degraus e a
  derruba com um segundo chute. A captura do quadro 9.436 mostra a base
  no piso principal. No Reloaded, o escudo chega diante da abertura
  direita. A vedação segue em validação.
  [C1082](evidence/gow1-athens-harpy-hall-right-opening-c1082.json).
  No C1083, a tentativa pelo outro lado da estátua mostra parte da
  abertura direita livre no Reloaded. No PCSX2, Kratos volta ao nicho e
  abre o baú na fase verde. A coleta eleva a vida de 3 a 100, com a peça
  já no piso e o cartão preservado.
  [C1083](evidence/gow1-athens-harpy-hall-opening-check-c1083.json).
  No C1084, o PCSX2 desce do nicho com 98 de vida e leva a estátua até
  a abertura direita. O Reloaded ajusta o alinhamento e avança em
  profundidade. As posições retidas diferem em 2,66 unidades no eixo X
  e 1,54 no eixo Z. A abertura permanece visível nos dois runtimes.
  [C1084](evidence/gow1-athens-harpy-hall-statue-position-c1084.json).
  No C1085, a aproximação pelo lado da piscina leva o escudo a ocultar a
  maior parte da abertura direita no PCSX2, com uma fresta escura na borda.
  O pedestal fica imóvel quando Kratos se afasta. O Reloaded ainda para
  39,84 unidades antes no eixo Z. A vedação e a saída seguem abertas.
  [C1085](evidence/gow1-athens-harpy-hall-statue-depth-c1085.json).
  No C1086, duas pegadas pela face voltada para a piscina levam a estátua
  do Reloaded de Z −1723,29 a −1767,92. Cada peça preserva a posição
  enquanto a mesma sequência de 633 quadros leva os dois runtimes pela
  piscina e pelos degraus à plataforma da estátua esquerda. A colocação
  da segunda peça e a saída do salão seguem abertas.
  [C1086](evidence/gow1-athens-harpy-hall-centered-push-c1086.json).
  No C1087, os dois puxam a peça esquerda e a chutam até a borda da
  plataforma. Os checkpoints após o chute conservam Kratos a menos de
  0,03 unidade de distância entre os runtimes. Nos dois reensaios com
  entradas iguais, a estátua ainda termina no nível da plataforma.
  [C1087](evidence/gow1-athens-harpy-hall-left-statue-pull-c1087.json).
  No C1088, o aviso de R2 aparece nos dois runtimes. No PCSX2, dois
  chutes levam a estátua esquerda aos degraus e ao piso. No Reloaded,
  a combinação de magia antes da aproximação, ajuste do analógico e
  chute leva a peça ao mesmo nível, Y 736. A peça direita fica imóvel.
  O encaixe do segundo escudo e a saída do salão seguem abertos.
  [C1088](evidence/gow1-athens-harpy-hall-left-statue-grip-c1088.json).
  No C1089, o Reloaded leva a estátua esquerda a X −3200,33 e Z −1397,65
  e preserva Kratos junto à peça. O PCSX2 a aproxima da abertura e ajusta
  o alinhamento lateral até X −3138,57 e Z −1334,77. A abertura ainda
  aparece na captura e as duas estátuas ficam no piso.
  [C1089](evidence/gow1-athens-harpy-hall-left-statue-floor-route-c1089.json).
  No C1090, o Reloaded recupera a pegada pelo lado oposto da peça e
  o PCSX2 testa os dois sentidos de alinhamento lateral. O comando
  diagonal final desloca as peças no eixo Z em 22,53 e 51,12 unidades,
  respectivamente, a partir de poses distintas. A interrupção de novos
  surgimentos de harpias e a saída do salão seguem abertas.
  [C1090](evidence/gow1-athens-harpy-hall-left-opening-c1090.json).
  No C1091, a diagonal a partir de Z −1358,87 leva o pedestal do
  PCSX2 ao ponto onde o Reloaded parou, a 0,00055 unidade. As posições
  dos pedestais coincidem na entrada e na saída de cada replay de 1.320
  quadros de combate. As harpias continuam visíveis nesses ensaios.
  [C1091](evidence/gow1-athens-harpy-hall-left-contact-c1091.json).
  No C1092, os dois sobem pelos degraus curvos e chegam à plataforma
  em Y 792. Em outro trajeto, alcançam a grade junto à entrada. O
  Reloaded para ao lado do puxador e o PCSX2 junto ao baú. A grade
  permanece abaixada nas capturas desse ensaio.
  [C1092](evidence/gow1-athens-harpy-hall-gate-c1092.json).
  No C1093, os dois levantam a grade com R2 e passam para a escada.
  No fim da subida, ambos têm os caibros à vista, em Y 992 no Reloaded
  e Y 983,85 no PCSX2. A travessia dos caibros e o comportamento de
  surgimento das harpias seguem em validação.
  [C1093](evidence/gow1-athens-harpy-hall-gate-lift-c1093.json).
  No C1094, os mesmos comandos de 142 quadros levam os dois à abertura
  no corrimão. As aproximações com defesa e ajuste lateral preservam a
  vida e deixam Kratos equilibrado no primeiro caibro em Y 992,006.
  O controle com avanço após a entrada termina no piso no Reloaded.
  O primeiro cruzamento e a rota após ele seguem abertos.
  [C1094](evidence/gow1-athens-rafters-entry-c1094.json).
  No C1095, o avanço no primeiro caibro mantém a altura e a vida nos
  checkpoints selecionados, com ajustes de analógico próprios em cada
  runtime. No Reloaded, dois toques de Cruz mantêm Kratos mais alto que o
  controle neutro, ainda agarrado abaixo do topo do caibro. O PCSX2 perde
  cinco pontos de vida na tentativa seguinte perto do primeiro cruzamento.
  [C1095](evidence/gow1-athens-first-rafter-control-c1095.json).
  No C1096, os dois avançam até a aproximação do cruzamento com os
  medidores de vida intactos. Os saltos antecipados preservam a vida e
  terminam abaixo da viga transversal. Os checkpoints anteriores
  às tentativas de travessia preservam a altura de 992,006.
  [C1096](evidence/gow1-athens-junction-approach-c1096.json).
  No C1098, os marcadores das duas aberturas têm as mesmas coordenadas
  nos estados de Reloaded e PCSX2. O pedestal esquerdo termina a menos
  de três unidades do X do marcador com vida preservada nos dois
  replays. Um ajuste lateral no PCSX2 encobre a parte escura do vão na
  captura. [C1098](evidence/gow1-athens-shield-markers-c1098.json).
  O C1100 repete o ajuste no Reloaded e mantém os pedestais a cerca de
  2,83 unidades um do outro. As tentativas de combate preservam a vida e
  a posição das duas estátuas em cada runtime. Harpias continuam visíveis.
  A vedação funcional e a travessia seguem em validação.
  [C1100](evidence/gow1-athens-harpy-combat-vu-c1100.json).
  No C1102, os dois retomam a aproximação em Y 992,006. Os primeiros
  avanços registram dano ainda na altura da viga. As capturas mostram o
  golpe nos dois runtimes e a queda no Reloaded. O Reloaded termina em
  Y 895,245 e o PCSX2 em Y 965,315, ambos com o cartão íntegro. A
  travessia após controlar as harpias e o próximo save seguem em
  validação.
  [C1102](evidence/gow1-athens-rafter-strike-c1102.json).
  No C1103, o recuo permite deslocar o pedestal esquerdo além da
  saliência nos dois runtimes. O PCSX2 retorna à posição junto à
  abertura a menos de 0,004 unidade do C1098. O Reloaded preserva
  o checkpoint do contorno para retomar a pegada.
  [C1103](evidence/gow1-athens-harpy-hall-left-wall-route-c1103.json).
  No C1104, os estados anteriores e posteriores ao posicionamento
  confirmam a entrada no sensor direito nos dois runtimes. O Reloaded
  recupera a pegada esquerda e repete a posição do PCSX2 junto à
  parede com diferença menor que 0,01 unidade. Os sensores de entrada
  esquerda permanecem sem registro nas tentativas seguintes.
  [C1104](evidence/gow1-athens-harpy-sensors-c1104.json).
  O C1105 mede o mesmo volume esférico esquerdo de raio 32 nos dois
  runtimes. O controle da direita passa de fora para dentro do raio
  junto com o registro do evento. As tentativas pela face oposta do
  pedestal esquerdo terminam a cerca de 53 a 56 unidades do centro,
  com o campo de entrada vazio.
  [C1105](evidence/gow1-athens-harpy-left-volume-c1105.json).
  No C1107, os dois recuperam a pegada pela face interna e repetem o
  empurrão frontal. Os pedestais terminam 22,12 unidades do centro do
  sensor esquerdo, com diferença menor que 0,001 unidade. Ambos registram
  o evento esquerdo e preservam o evento direito. Os chutes de controle
  terminam fora da esfera. Os checkpoints ficam antes da limpeza do salão.
  [C1107](evidence/gow1-athens-harpy-frontal-seat-c1107.json).
  A partir dos checkpoints na escada após a grade, o C1109 mantém os
  dois eventos de entrada e chega ao primeiro cruzamento nos dois
  runtimes a Y 992,006, preservando a vida de cada retomada. As posições
  ficam a 0,14 unidade. Uma aproximação mais longa e a tentativa de virar
  à esquerda terminam abaixo da viga nos dois. Os checkpoints ficam no
  cruzamento antes da curva.
  [C1109](evidence/gow1-athens-rafters-sealed-route-c1109.json).
  O C1110 parte do cruzamento e reproduz a curva para a viga transversal
  nos dois runtimes. A altura fica em Y 992,006 e cada um preserva a vida
  de entrada durante a curva. Os avanços mais longos terminam pendurados
  ou no piso, com perda de vida nos controles centrais. Os nove pares
  diferem em até cinco ciclos EE decorridos entre estados salvos. Os
  cartões e os dois eventos de entrada foram preservados.
  [C1110](evidence/gow1-athens-rafter-turn-c1110.json).
  O C1111 recupera a altura a partir de bordas opostas e alcança o
  segundo cruzamento nos dois runtimes, a Y 992,006. Ao continuar pela
  viga transversal, o Reloaded permanece sobre a viga e o PCSX2
  termina no piso. O controle contínuo do Reloaded reproduz o snapshot
  segmentado do C1110 byte a byte. No PCSX2, os mesmos registros de
  controle e o mesmo quadro e ciclo finais coexistem com diferenças na
  RAM EE e em outros membros do snapshot após a retomada intermediária.
  [C1111](evidence/gow1-athens-transverse-beam-c1111.json).
  No C1112, o PCSX2 parte do segundo cruzamento e volta à altura da viga
  após dois saltos, 111,64 unidades à esquerda e com a vida preservada.
  A rodada seguinte deixa um checkpoint sobre a viga a 149,61 unidades do
  cruzamento, com 86 de vida. O Reloaded parte de um ponto mais adiante e
  avança 24,31 unidades no percurso curto, com a mesma altura e vida.
  A travessia e o save seguinte continuam em validação.
  [C1112](evidence/gow1-athens-rafter-advances-c1112.json).
  No C1113, o PCSX2 avança mais 116,45 unidades na viga com os mesmos
  86 pontos de vida. Dois ensaios a partir de um ponto intermediário
  chegam à plataforma lateral com altura Y 800, também com 86 de vida.
  No Reloaded, a retomada registra três pontos de dano e queda de altura
  nos primeiros 15 quadros. Quatro tentativas de avanço pela viga
  terminam no piso, a Y 736.
  Os dois runtimes partem de estados distintos.
  [C1113](evidence/gow1-athens-rafter-west-span-c1113.json).
  O C1117 recompila o perfil do salão com GS/Metal 2×, estado v47 e o SPU2
  do PCSX2. O mesmo salto de 42 quadros produz snapshots, capturas, ciclos
  e cartão idênticos nas duas versões do Reloaded. Em replays separados,
  o Reloaded se estabiliza numa borda inferior a Y 816 e o PCSX2 retorna
  à plataforma lateral a Y 800. A travessia e o save seguinte seguem abertos.
  [C1117](evidence/gow1-athens-harpy-west-c1117.json).
  No C1118, ambos retomam os próprios checkpoints do salão com as duas
  aberturas vedadas. A rodada neutra de 240 quadros mantém os campos dos
  geradores e de destruição. A sequência de ataques pesados muda o campo
  de destruição direito nos dois runtimes. No PCSX2, uma harpia ainda
  aparece após a espera e o avanço pelo salão. Uma segunda sequência de
  ataques na referência muda também o campo de destruição esquerdo.
  As capturas após o último combate de cada runtime ficam sem harpias
  visíveis. O Reloaded levanta a grade e chega à parte alta da escada.
  O PCSX2 subiu os degraus no ramo anterior e preserva outro checkpoint
  diante da grade após o segundo combate.
  [C1118](evidence/gow1-athens-harpy-sealed-combat-c1118.json).
  No C1119, o PCSX2 levanta a grade após o segundo combate. Os dois
  runtimes chegam ao primeiro cruzamento com vida preservada e posições
  a menos de 0,28 unidade. A caminhada pela travessa registra dano em
  ambos. O salto adiantado termina com Kratos pendurado nos dois e
  posições a menos de 0,003 unidade, com a vida preservada. O Reloaded
  recupera Y 990,94, próximo à altura da viga. Um salto com outra
  sincronização retém o PCSX2 sobre a viga a Y 992,006. Os avanços
  seguintes ainda terminam em queda. [C1119](evidence/gow1-athens-post-combat-rafters-c1119.json).
  No C1120, dois ajustes curtos e um controle neutro deixam o Reloaded
  apoiado a Y 992,006 com 71 de vida. Um salto duplo avança 113,31
  unidades a oeste com a mesma altura e vida. A tentativa seguinte
  deixa um checkpoint na travessa a X −3159,69 com 70 de vida. No
  PCSX2, um ensaio neutro no ponto histórico oeste termina pendurado
  com a vida preservada. A curva para o corredor e o save seguinte
  seguem abertos. [C1120](evidence/gow1-athens-west-rafter-turn-c1120.json).
  No C1121, o PCSX2 preserva um ponto na plataforma lateral a Y 800
  e outro sobre a viga a Y 992,006. Os ensaios de abertura do baú e
  travessia deixam o próximo save em aberto. A sonda do Reloaded no
  sandbox para no quadro zero ao inicializar Metal.
  [C1121](evidence/gow1-athens-rafter-corridor-c1121.json).
  O C1133 retoma os checkpoints preservados e confere nove replays em
  Metal 2× e três no PCSX2. O Reloaded avança mais 69,11 unidades a oeste
  mantendo a altura da viga e 70 de vida. Nas tentativas seguintes, as
  capturas mostram dano antes da queda. O salto alcança a borda da fonte
  e a retomada neutra termina no piso. O balcão e o save seguinte seguem
  abertos. [C1133](evidence/gow1-athens-west-resume-c1133.json).
  O C1138 compara oito replays a partir dos pontos preservados. No
  Reloaded, as três sequências a oeste terminam abaixo da viga. As três
  a leste terminam no piso com vida preservada. O PCSX2 volta a alcançar
  a plataforma lateral. O balcão e o próximo save seguem abertos.
  [C1138](evidence/gow1-athens-junction-controls-c1138.json).
  No C1142, os dois runtimes aterrissam sobre a junção oeste a partir de
  posições separadas por 2,76 unidades, com estados iniciais distintos.
  Com o ajuste diagonal, o PCSX2 avança 102,72 unidades pelo caibro e
  preserva outro checkpoint à altura da viga. O mesmo comando no Reloaded
  termina no piso. O runner Metal atualizado reproduz integralmente o
  controle de 86 quadros do runner anterior, incluindo ciclos, estado e
  quatro hashes de captura. O balcão e o próximo save seguem abertos.
  [C1142](evidence/gow1-athens-outer-junction-c1142.json).
  No C1143, o Reloaded recupera a altura da viga com 70 de vida após
  quatro toques de Cruz na borda. O controle iniciado no mesmo checkpoint
  chega ao mesmo quadro no piso. No PCSX2, a passagem pelo cruzamento
  central preserva 85 de vida, e o salto seguinte chega à entrada do
  caibro do balcão com 83. As duas tentativas de seguir desse ponto acabam
  no piso com a mesma vida. A travessia e o save seguem abertos.
  [C1143](evidence/gow1-athens-far-rafters-c1143.json).
  O C1144 reproduz no PCSX2 o caibro que se solta e cai, com as seis
  capturas e o ciclo final do C1143. O desvio por salto e a retomada
  na borda levam a um checkpoint mais a leste com 83 de vida. No
  Reloaded, dois replays da mesma borda diferem apenas pelos toques de
  Cruz. Ambos conservam 70 de vida e terminam no mesmo quadro, em Y
  990,62 com os toques e Y 736 com entrada neutra. O balcão e o save
  seguem abertos. [C1144](evidence/gow1-athens-outer-plank-c1144.json).
  No C1147, oito toques de Cruz recuperam Y 991,87 a partir de uma borda
  mais adiante. O controle neutro termina no piso no mesmo quadro, com
  os mesmos 65 pontos de vida. O Reloaded avança sobre a viga até Z
  −1572,50 e preserva esse ponto de retomada. No PCSX2, a seção oeste
  que aponta para o balcão desaparece tanto com entrada neutra quanto
  com a diagonal. Pelo trecho leste da travessa, o PCSX2 avança 13,21
  unidades em X com 83 pontos de vida. O próximo save segue aberto.
  [C1147](evidence/gow1-athens-blue-crossbeam-c1147.json).
  No C1148, oito toques de Cruz recuperam a altura da viga no PCSX2. A entrada
  neutra termina no piso no mesmo quadro e ciclo, com 83 de vida nos dois
  replays. O PCSX2 atravessa o caibro, grava no balcão e carrega o cartão em
  processo novo. O Reloaded conserva um checkpoint a X −3012,16 e Y 992,01,
  na junção do caibro de saída. [C1148](evidence/gow1-athens-harpy-hall-c1148.json).
  No C1149, o Reloaded atravessa o caibro e aterrissa no balcão com 56 de
  vida em duas sequências de salto. Cada runtime abre pelo menu inicial, em um processo
  novo, o save *The Path to the Oracle* gravado pelo outro. Ambos voltam ao
  balcão e preservam o hash do cartão carregado. [C1149](evidence/gow1-athens-balcony-roundtrip-c1149.json).
  No C1153, os dois usam o cartão do balcão e atravessam o corredor
  com guardas até a escada. O PCSX2 entra na galeria com o roteiro
  comum. O Reloaded chega após realinhar a subida. Os dois voltam a
  avançar e preservam checkpoints no pórtico do jardim, a 15,42
  unidades de distância entre si, com o cartão intacto. [C1153](evidence/gow1-athens-oracle-garden-c1153.json).
  No C1155, os mesmos comandos passam pela cinemática do jardim, tiram a
  primeira estátua do pedestal e descem com ela no elevador nos dois
  runtimes. O controle com o mesmo analógico e sem R2 deixa a estátua
  imóvel. Os checkpoints preservam a descida e o cartão de entrada.
  [C1155](evidence/gow1-athens-oracle-lift-c1155.json).
  No C1156, o salto duplo retorna Kratos ao terraço enquanto a primeira
  estátua desce. A mesma aproximação desloca a segunda estátua com R2
  nos dois runtimes. Os checkpoints preservam a primeira no elevador
  embaixo e a segunda já afastada da base. [C1156](evidence/gow1-athens-oracle-second-statue-c1156.json).
  No C1157, o mesmo chute carregado empilha as duas estátuas em ambos.
  Kratos desce e o elevador começa a subir com as duas peças alinhadas.
  Os checkpoints preservam o empilhamento. O resgate cronometrado e o
  próximo save seguem abertos. [C1157](evidence/gow1-athens-oracle-statue-stack-c1157.json).
  No C1158, os mesmos comandos retiram a pilha do elevador e deslocam
  as duas estátuas juntas pelo piso do pátio nos dois runtimes. Os cartões
  de entrada continuam intactos. [C1158](evidence/gow1-athens-oracle-garden-floor-c1158.json).
  No C1159, ambos levam a pilha até a fonte e sobem ao pavilhão pelo
  telhado baixo. Os checkpoints deixam a pilha posicionada e Kratos na
  cobertura. A travessia cronometrada segue aberta.
  [C1159](evidence/gow1-athens-oracle-pavilion-c1159.json).
  No C1160, os ensaios segmentados repetem duas posições. Em execução
  contínua por 1.428 quadros, os dois runtimes chegam à borda da cobertura,
  com distância de 0,192 unidade entre as posições finais.
  [C1160](evidence/gow1-athens-oracle-pavilion-edge-c1160.json).
  No C1161, ambos passam pelo topo da pilha, alcançam a borda das
  trepadeiras e sobem até acionar a cena que antecede o resgate. As
  posições ficam a menos de 0,29 unidade nos quatro pontos medidos.
  A travessia cronometrada e o próximo save seguem abertos.
  [C1161](evidence/gow1-athens-oracle-vine-climb-c1161.json).
  No C1162, os dois runtimes exibem o tutorial, iniciam o cronômetro e
  cruzam a primeira roda. As capturas registram 62, 58 e 54 segundos
  nos mesmos marcos. Os dois chegam à borda da segunda roda, com
  diferença vertical de 0,94 unidade na parada. O resgate segue aberto.
  [C1162](evidence/gow1-athens-oracle-timed-first-wheel-c1162.json).
  No C1163, as posições à borda da segunda roda ficam a 0,27 unidade.
  Com a mesma sequência, Kratos se agarra à trepadeira seguinte no
  Reloaded e cai no PCSX2. Uma tentativa de controle derruba Kratos nos
  dois runtimes. Quatro variações de tempo no PCSX2 também terminam em
  queda. A divergência segue aberta.
  [C1163](evidence/gow1-athens-oracle-second-wheel-c1163.json).
  No C1164, aos 24 quadros os runtimes têm 20,24 unidades de separação
  lateral e 0,014 de diferença de altura. Aos 45, o PCSX2 mantém a
  posição lateral da amostra anterior e perde altura. A execução
  contínua de 242 quadros reproduz a diferença no ponto final do salto.
  [C1164](evidence/gow1-athens-oracle-wheel-jump-onset-c1164.json).
  No C1165, o jogo recebe os mesmos valores do controle nas amostras de
  8, 12 e 16 quadros. A separação lateral passa de 0,11 unidade aos
  12 para 4,22 aos 16. O interpretador e o recompilador EE do PCSX2
  terminam no piso com posições a menos de 0,008 unidade entre si.
  [C1165](evidence/gow1-athens-oracle-wheel-input-ee-c1165.json).
  No C1166, as três aproximações usam 260 quadros e a mesma agenda de
  salto. A descida reduz a altura na borda em cerca de 40 unidades.
  A subida inicial leva à mesma altura da rota neutra na borda.
  Os dois runtimes caem nas três rotas testadas.
  [C1166](evidence/gow1-athens-oracle-wheel-height-c1166.json).
  No C1167, o PCSX2 passa pela segunda roda com esperas de 54 e
  60 quadros antes do salto. O Reloaded cai com essas mesmas esperas
  e já havia passado com a entrada do C1163. A partir de checkpoints
  próprios, ambos passam pelo conjunto largo com 60 quadros de espera
  e sobem as trepadeiras seguintes.
  [C1167](evidence/gow1-athens-oracle-wheel-crossings-c1167.json).
  No C1168, ambos cruzam a plataforma de espinhos, sobem a parede
  seguinte e chegam à trepadeira em frente à corda. Os três últimos
  marcos ficam a menos de 0,1 unidade. As capturas finais mostram
  21 segundos nos dois runtimes.
  [C1168](evidence/gow1-athens-oracle-rope-approach-c1168.json).
  No C1169, ambos agarram a primeira corda com a mesma sequência de
  comandos e pousam na plataforma de pedra em frente às vigas. Os
  pontos de chegada ficam a 0,69 unidade entre si. Há checkpoints nos
  dois runtimes para retomar a aproximação das vigas.
  [C1169](evidence/gow1-athens-oracle-first-rope-c1169.json).
  No C1170, ambos cruzam até a plataforma circular e seguem pela
  segunda viga. As capturas finais mostram Kratos na borda antes do
  patamar de pedra, com 1 segundo no cronômetro. A distância entre
  as posições aumenta para 8,1 unidades nesse ponto.
  [C1170](evidence/gow1-athens-oracle-beams-c1170.json).
  No C1171, a subida encurtada e o salto corrigido na segunda viga
  levam ambos ao patamar de pedra 108 quadros antes da parada do
  C1170. As últimas capturas mostram 3 segundos no cronômetro.
  A variante com a direção anterior cai nos dois runtimes.
  [C1171](evidence/gow1-athens-oracle-fast-rope-c1171.json).
  No C1172, seis sequências partem do patamar. No salto único,
  as posições finais ficam a 0,31 unidade uma da outra. As capturas
  mostram Kratos junto da segunda corda com 1 segundo restante.
  A captura da corda segue sem confirmação.
  [C1172](evidence/gow1-athens-oracle-second-rope-c1172.json).
  No C1173, avançar mais pelo patamar antes do salto permite
  agarrar a segunda corda nos dois runtimes. O salto seguinte
  leva à bacia e aciona a cena da Oráculo. Há checkpoints na
  corda e durante a cena para verificar o desfecho.
  [C1173](evidence/gow1-athens-oracle-rope-followup-c1173.json).
  No C1174, a cena termina no menu de falha nos dois runtimes. O
  reinício volta às trepadeiras com 69 segundos nas capturas. Os
  comandos do C1162 cruzam a primeira roda de novo. As capturas
  após o salto mostram 62 segundos no Reloaded e 63 no PCSX2,
  ante 58 nos dois no C1162.
  [C1174](evidence/gow1-athens-oracle-timeout-retry-c1174.json).
  No C1175, o salto imediato passa pela segunda roda nos dois
  runtimes. Esperar 60 quadros leva à queda. No conjunto largo,
  os dois passam com dois saltos depois de esperar 42 quadros.
  As capturas ao final mostram 51 segundos nos dois.
  [C1175](evidence/gow1-athens-oracle-retry-wheels-c1175.json).
  No C1176, ambos sobem pelas trepadeiras em 206 quadros, ante
  254 no C1167. O Reloaded chega ao patamar da segunda corda
  com 9 segundos na captura. No PCSX2, o salto mais rente à
  parede a partir do piso passa pelos espinhos com 33 segundos.
  [C1176](evidence/gow1-athens-oracle-retry-vines-c1176.json).
  No C1177, ambos aterrissam na bacia com o cronômetro ativo.
  As capturas mostram 4 segundos no Reloaded e 5 no PCSX2.
  A aproximação até a borda aciona a cena de sucesso, com a
  Oráculo em segurança, conversando com Kratos.
  [C1177](evidence/gow1-athens-oracle-retry-rescue-c1177.json).
  No C1178, o flashback e a abertura da passagem avançam nos
  dois runtimes. O jogo retoma diante da porta aberta, com a
  Oráculo ao lado e a indicação de R2 na tela.
  [C1178](evidence/gow1-athens-oracle-after-rescue-c1178.json).
  No C1179, os dois atravessam a porta, descem a escadaria
  e chegam à saída com o próximo ponto de save visível. Os
  checkpoints preservados ficam na entrada do terraço.
  [C1179](evidence/gow1-athens-oracle-exit-save-c1179.json).
  No C1180, cada runtime grava *Suicide Bluff* no primeiro arquivo
  do slot 1 de uma cópia do cartão. Dois processos novos carregam
  pelo menu o save gravado pelo outro runtime e retornam ao
  marcador. Os cartões de origem preservam os hashes.
  [C1180](evidence/gow1-athens-oracle-next-save-c1180.json).
  No C1182, ambos cruzam a ponte da estátua com os mesmos comandos,
  entram pela porta e descem a escada em espiral. A altura final
  é −24 no piso alagado, com cartões preservados nos dois runtimes.
  [C1182](evidence/gow1-suicide-bluff-sewer-entry-c1182.json).
  No C1184, ambos atravessam o começo dos esgotos e chegam à galeria
  acima da grade. Os checkpoints preservam o avanço pela galeria com
  posições e vida distintas. O registro mantém os comandos originais
  da primeira tentativa e o ajuste de aproximação usado no PCSX2.
  [C1184](evidence/gow1-sewers-upper-gallery-c1184.json).
  No C1188, os dois passam pelo arco, descem ao canal e chegam à
  segunda plataforma dos esgotos. O Reloaded inicia a retomada no
  topo. No PCSX2, Kratos parte da posição pendurada e chega à plataforma
  na sequência com Cruz. Os dois checkpoints preservam os cartões.
  [C1188](evidence/gow1-sewers-lower-reach-c1188.json).
  No C1192, os intervalos de três recortes com comandos iguais diferem
  em 0, 1 e 2 ciclos EE, em valor absoluto. Os dois entram na sala dos ciclopes
  e recebem dano diferente. O PCSX2 sobe junto à queda d’água e o
  Reloaded sobe pela escada do fundo. Os checkpoints preservam as duas
  chegadas ao alto. [C1192](evidence/gow1-sewer-cyclops-ladders-c1192.json).
  Os dois checkpoints reabrem. Em 292 quadros com comandos iguais, os
  intervalos EE somam 1.436.675.040 ciclos em cada runtime. Os dois
  voltam ao piso do canal por rotas distintas. O combate e a saída dos
  esgotos seguem abertos. [C1194](evidence/gow1-sewer-cyclops-floor-c1194.json).
  Em 630 quadros com comandos iguais, o intervalo difere por um ciclo EE.
  A vida cai de 17 para 1 no Reloaded e de 23 para 21 no PCSX2. Nas
  rotas seguintes, o Reloaded retoma após morrer e o PCSX2 chega à grade.
  A saída dos esgotos segue em validação. [C1195](evidence/gow1-sewer-cyclops-retry-c1195.json).
  O PCSX2 passa pela grade com Cruz e sobe até o poço de saída.
  O Reloaded retoma no canal inferior perto dos baús. Os checkpoints
  preservam as posições e os cartões. [C1197](evidence/gow1-sewer-grate-shaft-c1197.json).
  O PCSX2 termina de subir pelo poço e avança na escada em espiral.
  O Reloaded chega ao lado do baú fechado no canal inferior. A
  alavanca e a saída para o exterior são os próximos pontos na referência. [C1198](evidence/gow1-sewer-spiral-staircase-c1198.json).
  Na retomada nativa, o baú recupera a magia de 1 a 100. O Reloaded
  sobe a barreira, passa pela cachoeira e preserva um checkpoint no
  canal diante da segunda escada, com vida 16 e magia 100. [C1205](evidence/gow1-sewer-magic-upper-canal-c1205.json).
  Em retomadas separadas, o Reloaded sobe a segunda escada e atravessa
  a grade de saída. No canal, os mesmos comandos ao longo de 285 quadros
  partem de estados distintos e levam as posições de 28,88 a 2,26 unidades
  de distância. Na grade, a sequência com novo alinhamento do analógico e
  saltos em outros quadros alcança o corredor da escada de saída. [C1207](evidence/gow1-sewer-exit-grate-c1207.json).
  Reloaded e PCSX2 sobem o poço, acionam a alavanca com R2 e saem
  em *The Road to Athens*. Os 13 trechos comparados usam os mesmos
  comandos relativos desde o corredor além da grade.
  [Saída no PCSX2](evidence/gow1-sewer-exterior-reference-c1200.json). [Saída no Reloaded](evidence/gow1-sewer-exterior-native-c1211.json). Depois,
  os dois runtimes carregam pelo menu o save *Athens Battleground* gravado
  pelo PCSX2. A posição no mirante difere em 0,0047 unidades, com vida e
  magia iguais.
  [Gravação e reabertura](evidence/gow1-athens-battleground-save-c1202.json).
  O Reloaded repete os comandos da subida, abre o ponto de save e
  grava *Athens Battleground* em outra cópia do cartão. Os dois runtimes
  carregam essa gravação em processos novos e retornam ao mirante.
  [Gravação pelo Reloaded](evidence/gow1-athens-battleground-native-card-c1213.json).
  A partir das retomadas de `Athens Battleground` do C1202, os dois
  runtimes repetem 2.480 quadros com os mesmos comandos de analógico.
  Ambos descem do mirante, cruzam o portão aberto e preservam um
  checkpoint jogável na entrada do Deserto das Almas Perdidas.
  [C1217](evidence/gow1-desert-gate-c1217.json).
  O C1225 abre o baú logo após o portão nos dois runtimes. Na fase verde,
  a vida sobe de 15 a 100. Na fase azul, a magia sobe de 1 a 100. Os dois
  checkpoints da fase azul preservam a magia cheia antes da cena de Atena.
  [C1225](evidence/gow1-desert-gate-supply-c1225.json).
  No C1218, ambos retomam durante a cena de Atena e voltam ao
  gameplay. Os mesmos comandos ao longo de 12.910 quadros levam
  à apresentação da primeira Sirene. As posições finais ficam a
  0,38 unidade de distância. O combate segue em validação.
  [C1218](evidence/gow1-desert-siren-c1218.json).
  No C1219, os mesmos comandos abrem o baú e restauram a magia de 1 a 100
  nos dois runtimes. A primeira conjuração registra 13 golpes em ambos.
  No quadro 19.200, o contador diverge em 26 no Reloaded e 19 no PCSX2,
  com vida e magia iguais. Os checkpoints continuam em combate.
  [C1219](evidence/gow1-desert-siren-combat-c1219.json).
  No C1220, ambos reabrem a luta. Os mesmos disparos de Zeus somam 15 acertos
  nos dois runtimes. Percursos ajustados à posição da Sirene liberam e
  acionam Círculo. As duas capturas mostram a primeira alma sendo liberada
  e os checkpoints preservam esse ponto. Restam as outras duas Sirenes.
  [C1220](evidence/gow1-desert-siren-first-soul-c1220.json).
  No C1221, os dois retomam a cena, veem o aviso das duas Sirenes restantes
  e voltam ao controle. Os dois acertam o primeiro golpe na Sirene seguinte
  e exibem um minotauro na emboscada. Os checkpoints mantêm a luta aberta.
  [C1221](evidence/gow1-desert-second-siren-ambush-c1221.json).
  No C1223, ambos retomam pelo menu de derrota, voltam à escadaria
  e recuperam a magia de 1 a 100 com o mesmo comando de abertura do baú.
  Os 2.733 quadros de retorno às ruínas usam os mesmos comandos e deixam
  as posições a 1,13 unidade. A reentrada na luta segue aberta.
  [C1223](evidence/gow1-desert-siren-restart-c1223.json).
  O C1227 retoma a cena de Atena com a magia do baú do portão. Os dois
  chegam à primeira Sirene com 100 de magia, liberam a alma com Círculo
  e preservam o baú do templo fechado. Os mesmos comandos de raio
  registram 15 e 16 acertos. As aproximações finais usam os checkpoints
  de cada runtime. [C1227](evidence/gow1-desert-siren-sealed-chest-c1227.json).
  No C1228, os dois retomam da primeira alma, voltam ao baú do templo
  com a magia zerada e a recarregam a 100 na fase azul. A vida permanece
  em 9 no Reloaded e 15 no PCSX2. Ambos preservam o estado no baú aberto.
  [C1228](evidence/gow1-desert-temple-refill-c1228.json).
  O C1229 parte desses estados e repete 2.353 quadros de comandos iguais
  até a segunda emboscada. No combate, cada runtime segue a posição da sua
  Sirene. Os dois acionam Círculo, mostram a segunda alma liberada e preservam
  o estado. Restam a terceira Sirene e a entrada do templo.
  [C1229](evidence/gow1-desert-second-soul-c1229.json).
  O C1230 confirma o aviso da última Sirene e a volta ao controle nos
  dois runtimes com 900 quadros de comandos iguais. Os checkpoints
  preservam vida 3 no Reloaded e 1 no PCSX2.
  [C1230](evidence/gow1-desert-final-siren-start-c1230.json).
  O C1231 reproduz o reinício após a derrota nos dois runtimes. O jogo
  devolve 25 de vida e 100 de magia. Após outra vitória, o aviso volta a
  indicar duas Sirenes restantes. Na rota que preserva as duas almas,
  os checkpoints ficam a 59 e 55 unidades da última Sirene.
  [C1231](evidence/gow1-desert-restart-counter-c1231.json).
  O C1233 agrupa 55 trechos já registrados em seis execuções. No Reloaded,
  os três pontos de verificação conservam os hashes do estado e da imagem.
  No PCSX2, o último bloco diverge no combate. Com a aproximação ajustada,
  o jogo volta ao aviso de duas Sirenes restantes, com 70 de vida.
  [C1233](evidence/gow1-desert-compact-recovery-c1233.json).
  O C1234 retoma essa rota e confirma a segunda e a terceira almas nos
  dois runtimes. Os mesmos comandos nos quatro trechos da entrada levam
  ambos à sala interna do templo, com 21 e 19 de vida. No Reloaded, quatro
  blocos agrupam 68 trechos de comandos e conservam os hashes de estado e
  imagem ao fim de cada bloco. [C1234](evidence/gow1-desert-recovered-last-siren-c1234.json).
  No C1237, ambos gravam *Desert of Lost Souls* no primeiro espaço de
  uma cópia isolada do cartão. Cada runtime carrega pelo menu, em processo
  novo, a gravação do outro. Os dois voltam ao ponto de save do templo com
  a vida e a magia gravadas. A leitura conserva os hashes dos cartões.
  [C1237](evidence/gow1-desert-temple-card-roundtrip-c1237.json).
  O C1241 parte desses dois carregamentos. Com os mesmos comandos, os
  runtimes descem ao nível da esteira, abrem a grade com R2, puxam o bloco
  e escapam do agarrão. O PCSX2 entra primeiro na alcova do baú. No trecho
  seguinte, as posições junto ao baú ficam a menos de 0,001 unidade uma
  da outra, com a vida e a magia da entrada. A recarga segue em aberto.
  [C1241](evidence/gow1-desert-temple-conveyor-c1241.json).
  O C1248 retoma os dois estados da alcova e volta à esteira com
  comandos iguais. O bloco chega ao piso da esteira no Reloaded e fica
  na posição da alcova nas amostras do PCSX2. Os checkpoints preservam
  esse estágio para a próxima tentativa de subida ao patamar.
  [C1248](evidence/gow1-desert-temple-conveyor-return-c1248.json).
  O C1254 parte do save do templo e chega ao rolo nos dois runtimes.
  A sequência longa de golpes leva à derrota em ambos. Uma sequência
  com esquiva imediata conserva a vida da entrada. Em 75 quadros
  neutros, a esteira ainda desloca Kratos cerca de 9,3 unidades no eixo X.
  [C1254](evidence/gow1-desert-temple-roller-control-c1254.json).
  O C1266 abre a grade, puxa o bloco para a esteira e repete um empurrão
  de 210 quadros com os mesmos comandos. O bloco avança 30,88 unidades
  no Reloaded e 26,03 no PCSX2. Os dois checkpoints ficam no piso da esteira.
  [C1266](evidence/gow1-desert-temple-block-push-c1266.json).
  O C1267 leva os dois runtimes à base do patamar com a mesma sequência de
  380 quadros. O salto duplo termina no piso. Após a sequência de golpes
  aéreos junto ao rolo, a esteira ainda desloca Kratos cerca de 16 unidades
  em 75 quadros neutros.
  A subida com o bloco segue em validação. [C1267](evidence/gow1-desert-temple-ledge-control-c1267.json).
  No C1279, ambos passam para trás do bloco e voltam com ele parado.
  Dois puxões com comandos iguais recuam o bloco. Depois do contorno, os
  checkpoints preservam a reentrada na alcova. Em uma tentativa anterior,
  o PCSX2 eleva a magia de 1 a 100 e o Reloaded mantém 1. As duas
  tentativas dessa rota começam em posições diferentes.
  [C1279](evidence/gow1-desert-temple-gate-reentry-c1279.json).
  [C1050](evidence/gow1-athens-temple-interior-c1050.json) · [C1051](evidence/gow1-athens-harpy-hall-pool-c1051.json) · [C1052](evidence/gow1-athens-harpy-hall-altar-c1052.json) · [C1053](evidence/gow1-athens-harpy-hall-statue-c1053.json).
  [C1060](evidence/gow1-athens-harpy-hall-edge-c1060.json) · [C1061](evidence/gow1-athens-harpy-hall-reference-drop-c1061.json) · [C1062](evidence/gow1-athens-harpy-hall-statue-reapproach-c1062.json) · [C1066](evidence/gow1-athens-harpy-hall-chest-approach-c1066.json).
  Eastern Ramparts reproduz escada/corrente e grade até a ponte. A cópia de
  entrada é observada no mesmo PC, com transiente inicial distinto; memória
  e estado LCG já divergem antes do combate. Cinco/quatro golpes,
  1.849/1.848 orbs e a fase dos PNGs permanecem explícitos, sem equivalência
  de estado ou timing.
  Na amostra neutra do quadro 320, o nativo já mostra o menu de GoW II e o
  PCSX2 ainda está na abertura. Esperar 120 quadros antes dos comandos de
  menu muda o estado do gerador em ambos, ao chegar ao altar do slot 3.
  Em seis boots independentes pelo mesmo slot, a rodada-base da sala dos
  guardas mostra 5 golpes no combate e 1.849 orbs na amostra tardia em ambos. Com 120
  quadros extras antes do menu, os totais tardios ficam em 1.848 no nativo
  e 1.837 na referência, com um guarda visível na referência. Sem os ataques,
  ambos ficam em 1.795. A agenda relativa de gameplay é a mesma em cada par.
  [Combate](evidence/gow2-eastern-behavior.json) ·
  [Fase do boot e gerador](evidence/gow2-boot-rng-phase.json) ·
  [Controle de espera no combate](evidence/gow2-guard-menu-wait.json).
- [ ] Ampliar flags aritméticos e limites numéricos além dos conjuntos
  cobertos; ampliar instruções/flags VU, preservando o vínculo AOT/runtime.
  C190 incorpora 27 sequências publicadas de latência de Q em VU0 e suas
  projeções VU1, com controle de entrada e despacho AOT/interpretado.
  C191 a C213 validam 192 leituras de doze operações da EFU em VU1.
  Na matriz de 208 resultados, as arctangentes vetoriais reduziram as
  divergências de 56 para 25. A forma escalar reduz de 25 para 10.
  A sequência documentada de `EEXP` resolve as dez restantes e integra
  os 208 resultados à suíte nativa. Flags de exceção, mais operandos e
  timing geral seguem abertos. [EEXP](evidence/vu-efu-exp.json).
  [Q da VU](evidence/vu-fdiv-delay.json) · [EFU escalar](evidence/vu-efu-scalar.json) ·
  [EFU vetorial](evidence/vu-efu-vector.json) · [ESIN](evidence/vu-efu-sine.json) ·
  [Arctangente vetorial](evidence/vu-efu-vector-atan.json) ·
  [Arctangente escalar](evidence/vu-efu-scalar-atan.json).
  C234 integra a visibilidade de P na VU1 em AOT e nos intérpretes.
  Sete sequências conferem latência de `ESQRT`, `WAITP`, salto dinâmico
  e `MSCNT` com PCSX2. O cache recompila VU pela própria revisão do
  gerador. A confirmação em console físico da latência e o timing
  global do jogo continuam abertos. [C234](evidence/vu-p-timing.json).
- [x] Interrupções VIF/MARK: seis observações de console, oito palavras
  divergentes corrigidas e 360 controles de estado/papéis ASan/UBSan.
  FIFO, chain e timing continuam abertos. [C59](evidence/vif-interrupts.json).
- [ ] Resolver as diferenças de formatos/preenchimento VIF: diagnóstico de
  3.984 fluxos mantém 2.652 observações divergentes, sem promover candidatas.
  O crivo C++/JIT conserva todas as falhas e explicita limites do oráculo.
  [Matriz](evidence/vif-formats.json) · [Crivo](evidence/vif-reference-engines.json).
  Reprodução mínima V4-32 isola o seletor 0 e a dependência da referência
  em bytes do comando seguinte; latch físico e correção permanecem abertos.
  [Limite do oráculo](evidence/vif-fill-selection.json).

- [x] Continuar UNPACK V4_32 entre tags de DMA com TTE nos dois VIFs.
  C381 passa de 18 palavras divergentes em seis casos para zero. A fixture
  cobre END sem qwords de payload e a parada por IRQ de tag com TIE.
  [C381](evidence/vif-dma-tag.json).
  C382 compara o caminho anterior e a correção em Metal 2×, na Hydra e em
  Prometeu. Coincidem 30 capturas, PCM, snapshots v47, ciclos e cartões.
  Com a agenda do C374, os dois builds v47 registram 0 golpes e medidor
  100 na Hydra. O histórico v37 registra 2 e 91. A causa dessa
  diferença ainda precisa de validação. [C382](evidence/vif-dma-tag-retail.json).
  O C571 recompila as fixtures de VIF e latência da VU1 pela CLI release. As
  duas param no limite de dois quadros e todas as palavras conferem com as
  referências fixadas. [C571](evidence/m5-m7-c571-local-gates.json).
- [ ] Ampliar VIF sem máscara, execução parcial além do subconjunto V4_32,
  formatos e ciclos. Conferir as demais cadeias DMA, IRQ, MFIFO, stalls e
  concorrência, além de fases CRT, hsync/blanking e timers.
  O C574 qualifica no AOT doze pares de `UNPACK` V4-16, V4-8 e V4-5 em
  tags DMA. O C575 observa a parada por IRQ da tag CNT e a retomada pelo
  END em ambos os VIFs. O C576 carrega em processo novo um snapshot com
  a tag END pendente nos dois canais. O ensaio conserva os ciclos e o
  estado final byte a byte. [C574](evidence/vif-tag-packed-c574.json) ·
  [C575](evidence/vif-tag-irq-resume-c575.json) · [C576](evidence/vif-tag-state-resume-c576.json).
  O C577 executa o buffer original do PCSX2 isoladamente. Os doze pares
  confirmam `NUM` e a entrega dos dois fragmentos juntos ao decoder.
  [C577](evidence/vif-tag-pcsx2-component-c577.json).
  No C583, os dois modos EE do PCSX2 reproduzem todos os bytes dos
  mailboxes C574 e C575. No C584, ambos confirmam 20 palavras por VU
  durante a pausa e após a conclusão. Nas primeiras leituras após `STR`,
  o AOT já registra a conclusão e o PCSX2 ainda registra o canal ativo.
  O tempo de conclusão em console segue em aberto.
  [C583](evidence/vif-tag-full-pcsx2-c583.json) · [C584](evidence/vif-tag-paused-pcsx2-c584.json).
  O C585 aguarda `STR=0` antes de observar o resultado. As contagens
  de leitura são 1/1 no AOT e no recompilador do PCSX2 e 2/2 no
  interpretador. Os 312 bytes dos demais campos coincidem.
  [C585](evidence/vif-tag-str-poll-c585.json).
  C587–C589 corrigem a espera do VIF1 por dados ainda pendentes no anel
  MFIFO. O primeiro teste passa de 59 bytes divergentes a zero. A matriz
  de CNT, END e fila vazia confere 864 bytes nos dois modos do PCSX2 e no
  AOT. A retomada em processo novo com um qword pendente conserva o
  estado final, o mailbox e os ciclos. As demais cadeias, concorrência,
  timing físico e regressões dos jogos mantêm validação própria.
  [C587–C589](evidence/vif1-mfifo-producer.json).
  O C616 cobre os seis casos do dispatcher do EE, com dois despachos
  de causa 14, máscara, reconhecimento e rearmamento. A entrega da
  interrupção no PCSX2 e o timing físico seguem abertos.
  [C616](evidence/vif1-mfifo-irq-c616.json).
  O C1115 verifica TOP/XTOP do VIF1 e XITOP da VU0. As dez sequências
  cobrem a alternância dos buffers, o limite de endereço e UNPACK
  relativo. As dez palavras divergentes conferem após a correção.
  [C1115](evidence/vif-buffer-pointers-c1115.json).
  O C1116 atualiza os runners da Hydra e de Rhodes com a correção e
  repete os dois trechos em Metal 2×. Controles e candidatas conservam
  ciclos, GS, RAM, PCM, capturas e snapshots finais.
  [C1116](evidence/gow-retail-vif-regression-c1116.json).
  O C1124 faz `FBRST.STP` parar os dois VIFs entre comandos e
  `FBRST.STC` liberar a fila. As 14 observações próprias conferem 800
  bytes. O timing físico de FIFO/DMA segue aberto.
  [C1124](evidence/vif-software-stop-c1124.json).
  O C1125 atualiza os dois perfis comerciais e repete Hydra e Rhodes em
  GS/Metal 2×. Os 8.100 quadros conservam ciclos, imagens, PCM, RAM,
  snapshots finais e cartões frente ao C1116.
  [C1125](evidence/gow-retail-vif-stop-c1125.json).
  O C1129 separa formatos `UNPACK` reservados e observa `ER1`, a máscara
  `ME1` e a retomada com `STC` nos dois VIFs. As 46 observações conferem
  os 1.600 bytes com as expectativas do manual. A comparação com PCSX2
  conserva 100 palavras divergentes. [C1129](evidence/vif-command-errors-c1129.json).
  Após atualizar os runners, o C1130 repete 8.100 quadros dos GoWs em
  Metal 2× com ciclos, imagens, PCM, RAM, snapshots e cartões iguais
  ao C1125. [C1130](evidence/gow-retail-vif-errors-c1130.json).
  O C1215 rejeita sete comandos exclusivos do VIF1 ao recebê-los no VIF0.
  Com `ME1` ou após `STC`, o decodificador retoma pela palavra seguinte.
  A atualização do runtime preserva o AOT e resolve as 16 divergências
  nas 74 observações. A suíte de 570 casos e os 427 controles de estado
  passam. [C1215](evidence/vif-unit-commands-c1215.json).
  O C1216 compara a versão anterior e a corrigida no boot e na retomada
  de checkpoints de GoW I e II em Metal 2×. Os 12.304 quadros por
  variante preservam ciclos, RAM, PCM, estado final e imagens amostradas.
  [C1216](evidence/gow-retail-vif-unit-c1216.json).
  O C1139 cobre REF, REFS e REFE no MFIFO do VIF1. Quando o consumidor
  alcança o produtor logo após a tag, a carga fica pendente sem marcar
  MEIS, conforme o manual. O teste confere os 784 bytes e o estado
  após retomada. Os dois modos do PCSX2 ainda leem a carga adiantada
  nessa condição. Os replays de 8.100 quadros da Hydra e de Rhodes em
  Metal 2× preservam ciclos, RAM, PCM, capturas e cartões.
  [C1139](evidence/vif1-mfifo-reference-tags-c1139.json).
- [ ] Ampliar pontos de save/progressão e combinações de interoperabilidade.
  Em GoW I, o nativo e o núcleo original do PCSX2 chegam a The Hydra Attacks
  em replays contínuos desde o slot 3. A composição do replay de referência
  usa o quadro em que cada entrada é aplicada. Cada runtime grava o slot 4
  em sua cópia do cartão e ambos carregam as duas gravações pelo menu.
  [Nativo](evidence/gow1-the-hydra-attacks.json) · [Referência](evidence/gow1-pcsx2-continuous-hydra.json).
  Em GoW II, replays contínuos do slot 3 cruzam a ponte de Eastern Ramparts
  e chegam à arena nos dois runtimes. Após uma derrota, ambos reiniciam
  na escadaria do lado da arena. [Comparação](evidence/gow2-pcsx2-arena-restart.json).
  A referência volta à arena e drena os orbs na primeira carga da espada.
  [Primeira carga](evidence/gow2-pcsx2-blade-transfer.json).
  Um replay contínuo separado abre os baús da grade e chega à arena com
  vida e magia recuperadas. [Rota](evidence/gow2-pcsx2-refilled-arena.json).
  Nessa rota, as retomadas no PCSX2 drenam os orbs com magia disponível.
  O filme recomposto desde o boot conserva a mão na arena no mesmo
  quadro e ciclo. [Comparação](evidence/gow2-pcsx2-refilled-first-charge.json).
  Com a aproximação ajustada, um único processo desde o boot chega à
  primeira carga com zero orbs e magia restante. [Rota contínua](evidence/gow2-pcsx2-cold-first-charge.json).
  Retomadas desse estado acionam a segunda carga e esvaziam a magia.
  O replay contínuo também chega à segunda carga. PNGs e estados brutos
  divergem após a fronteira das retomadas.
  [Retomadas](evidence/gow2-pcsx2-second-blade-charge.json) · [Execução contínua](evidence/gow2-pcsx2-cold-second-charge.json).
  Da retomada no quadro 19.380, adiantar o R1 da espada em 21 linhas
  do filme inicia `R1 Hold`. A pancada interrompe a animação com R1
  mantido. Um salto duplo atravessa a onda seguinte e reabre o aviso
  junto à espada.
  [Janela de R1](evidence/gow2-pcsx2-third-charge-window.json).
  As retomadas seguintes acertam o flanco do Colosso e completam a
  transferência de vida. A referência confirma a aquisição da Lâmina do
  Olimpo. A rota contínua até a aquisição e a vitória seguem abertas.
  [Terceira carga](evidence/gow2-pcsx2-third-blade-charge.json).
  O filme contínuo composto repete a segunda carga e chega ao mesmo
  quadro e ciclo do positivo por retomadas, com a espada ainda cravada.
  [Comparação](evidence/gow2-pcsx2-cold-third-charge.json).
  No C186, a comparação diverge em pixels e estado com os controles
  neutros na primeira emenda. O carregamento direto do checkpoint
  reproduz as quatro capturas da retomada por filme.
  [Controle neutro](evidence/gow2-pcsx2-splice-neutral.json).
  A partir da aquisição por retomadas, a referência registra o aviso de
  Círculo e entra no interior do Colosso.
  [Entrada no interior](evidence/gow2-pcsx2-colossus-interior.json).
  Um ajuste no analógico durante o segundo salto permite pousar e retomar
  o combate. Na plataforma seguinte, X tira Kratos da borda.
  [Controles de salto e borda](evidence/gow2-pcsx2-colossus-platforms.json).
  O salto duplo durante a aproximação supera a viga azul e o estado final
  retoma a caminhada do outro lado.
  [Viga azul](evidence/gow2-pcsx2-colossus-blue-beam.json).
  R1 desativa o primeiro mecanismo. Uma retomada exibe a mensagem de
  drenagem e confirma a resposta ao analógico.
  [Primeiro mecanismo](evidence/gow2-pcsx2-colossus-first-mechanism.json).
  Um salto duplo alcança a plataforma da grade. A subida e a travessia
  lateral chegam à borda sobre a passarela superior. R1 completa a soltura.
  [Grade e passarela](evidence/gow2-pcsx2-colossus-mesh.json).
  As retomadas alcançam a corda, cruzam o vão e usam R1 para pousar no
  andaime oposto.
  [Travessia da corda](evidence/gow2-pcsx2-colossus-rope.json).
  A rota passa pelos guardas, cruza a bifurcação na viga e usa R1 para drenar
  o segundo mecanismo.
  [Segundo mecanismo](evidence/gow2-pcsx2-colossus-second-mechanism.json).
  O retorno pela viga leva à grade superior. Kratos contorna a viga
  energizada pendurado, sobe e drena o terceiro mecanismo. A corda vertical
  está visível no fim.
  [Terceiro mecanismo](evidence/gow2-pcsx2-colossus-third-mechanism.json).
  As retomadas sobem pela corda, cruzam o pêndulo, desativam o núcleo e
  passam pela boca do Colosso. A referência volta à arena de Rhodes e
  responde ao analógico.
  [Fuga e retorno a Rhodes](evidence/gow2-pcsx2-colossus-escape.json).
  A partir de Rhodes, retomadas no PCSX2 atravessam Hades e gravam o slot 4
  no altar. PCSX2 e Reloaded leem esse card em boots novos e retornam ao
  altar. A rota contínua do menu até o altar segue aberta na referência.
  [Save da referência](evidence/gow2-pcsx2-return-from-hades.json).
  O candidato vence o Colosso e grava/carrega o slot 4 em Return from Hades.
  O núcleo original também carrega o slot 4 pelo menu e chega ao altar.
  [Return from Hades](evidence/gow2-return-from-hades.json).
  Do slot 4, o Reloaded pousa na caverna do Titã em 26.481 quadros contínuos.
  Os dois runtimes alcançam a primeira parede por retomadas. A recompilação de 58
  programas VU elimina as chamadas interpretadas até o pouso e preserva
  estado, PCM, cartão e capturas. O PCSX2 chega ao início do primeiro combate
  em boot contínuo e ao pouso por retomadas. A tentativa contínua até o pouso
  termina em derrota.
  [Voo de Rhodes](evidence/gow2-rhodes-flight.json).
  Reloaded e PCSX2 atravessam as paredes e os tetos até The Hand Cavern por
  retomadas. Cada runtime grava o slot 5 em sua cópia do cartão. Os dois
  carregam ambas as gravações pelo menu em processos novos e voltam ao
  altar. Sem confirmação, as cópias mantêm o hash original. O Reloaded
  repete a gravação desde Return from Hades em 48.676 quadros contínuos,
  com 42 capturas em comum idênticas, e carrega a nova gravação pelo menu.
  [The Hand Cavern](evidence/gow2-hand-cavern-save.json).
  Do slot 5, os dois runtimes passam pelo minotauro e pelas harpias,
  quebram a gaiola e descem a tirolesa em boots contínuos. Na descida
  por retomadas, os 460 quadros somam 2.263.255.200 ciclos de EE nos dois.
  No Reloaded, o boot contínuo coincide com o segmentado nas 99 capturas
  comuns e no estado final. No PCSX2, 15 de 73 capturas coincidem e o
  estado final diverge. Esse replay termina antes do próximo save.
  [Tirolesa](evidence/gow2-hand-cavern-zipline.json).
  Do mesmo slot, ambos atravessam a porta em forma de capacete e chegam ao
  combate no pátio nevado em boots contínuos. Depois da tirolesa, o
  Reloaded conserva o estado final e 25/25 capturas em comum com as
  retomadas. No PCSX2, nenhuma das 25 capturas coincide e o estado final
  diverge. Ambos voltam ao pátio pelo menu de derrota e preservam o cartão.
  [Pátio nevado](evidence/gow2-snow-yard.json).
  Em 240 quadros com controle neutro após a tirolesa, o Reloaded
  conserva as quatro capturas amostradas e o estado integral ao retomar.
  No PCSX2, duas execuções contínuas e duas retomadas terminam no
  mesmo quadro e ciclo. As repetições do mesmo modo conservam capturas
  e RAM do EE. Entre os modos, as quatro capturas e 61.011 bytes de RAM
  do EE divergem. A origem da diferença na retomada de referência segue
  em investigação. [Controle neutro](evidence/gow2-zipline-neutral-restore.json).
  Uma nova rota abre o baú de vida antes da tirolesa e volta ao pátio no
  Reloaded. Dois boots do slot 5 repetem as 96 capturas e o estado final.
  Na primeira montagem contínua, 26 de 65 capturas coincidem com as
  retomadas. O estado final diverge e o contador EE difere em um ciclo.
  A versão por retomadas atravessa a faixa estreita e chega ao topo. A
  rota recuperada no PCSX2 segue aberta.
  [Rota do penhasco](evidence/gow2-healed-cliff-route.json).
  Depois do topo, o Reloaded passa por Prometeu e pelo paredão por retomadas.
  Em Fire of Olympus, o menu original grava no slot vazio 6 de uma cópia
  do cartão. Ambos os runtimes carregam esse save em processos novos e
  voltam ao altar. O slot 5 permanece utilizável no Reloaded.
  [Fire of Olympus](evidence/gow2-fire-of-olympus-save.json).
  Ao montar a execução contínua, o botão X começa no primeiro vblank
  após a retomada, 5.561, e conserva a soltura em 5.568. O replay
  corrigido coincide com o segmentado nas 65 capturas, estado inteiro e
  ciclos no pátio. Até gravar Fire of Olympus, coincidem 215 capturas
  em comum e os ciclos. As gravações diferem em seis bytes do cartão e
  26 bytes dos estados finais. Ambos leem o save contínuo em processos
  novos. [Replay contínuo](evidence/gow2-fire-of-olympus-continuous.json).
  O PCSX2 também chega a Fire of Olympus por retomadas do slot 5, com
  retorno ao pátio pelo menu de derrota. Após passar por Prometeu, grava no
  slot vazio 6. Ambos carregam essa gravação e o slot 5 anterior pelo
  menu em processos novos. R1 reabre o diálogo do altar após a carga.
  Com entrada neutra, os guardas derrotam Kratos. A rota contínua do
  PCSX2 segue aberta. [Save da referência](evidence/gow2-pcsx2-fire-of-olympus-save.json).
  Do slot 6, ambos escalam a parede, passam pelo primeiro balanço de
  Typhon e saem da primeira petrificação em rotas com retomadas. Os boots
  contínuos também chegam ao tutorial. No Reloaded, coincidem as 53
  capturas em comum, o estado inteiro e os ciclos com a rota retomada.
  Na referência, coincidem as 31 capturas iniciais e os ciclos até a parada.
  As 57 capturas após a primeira retomada e o estado final divergem.
  [C208](evidence/gow2-typhon-gorgon-entry.json). A referência limpa a sala
  por retomadas, quebra a rocha e grava no slot vazio 7 pelo menu original.
  PCSX2 e Reloaded recarregam esse cartão desde o boot e chegam ao altar de
  Typhon's Cavernous Prison. A gravação própria do Reloaded nessa primeira
  chegada e a rota contínua até o altar seguem abertas.
  [C216](evidence/gow2-typhon-slot7-reference-save.json).
  A montagem fria dos 41 trechos chega aos mesmos 25.877 quadros e ciclos da
  gravação retomada. Passa pela tela de derrota no quadro 24.800 e atinge o
  limite com o cartão intacto. O replay ajustado ao aviso de petrificação
  da execução fria chega ao aviso de finalização da primeira Górgona.
  Com os mesmos bytes de controle neutro entre os quadros 3.400 e 3.800, os pares
  repetem imagens e RAM dentro de cada modo. Entre boot contínuo e retomada,
  divergem as nove capturas comuns e 156.087 bytes da RAM do EE.
  [Replay e controle](evidence/gow2-typhon-cold-replay-phase.json).
  Após carregar esse slot 7 desde o boot, os dois runtimes abrem o baú verde
  e recuperam vida com a mesma sequência relativa de comandos. No Reloaded,
  as 20 capturas em comum e o estado final coincidem com a retomada final
  que abre o baú.
  No PCSX2, os dois modos abrem o baú e divergem nas 41 capturas comuns e em
  82.431 bytes da RAM do EE. As retomadas após o baú chegam à legenda
  Typhon's Cavern nos dois runtimes.
  [C220](evidence/gow2-typhon-slot7-health-chest.json).
  Do menu do slot 7, replays contínuos reproduzem a queda na primeira rajada
  de Typhon e a recuperação com analógico para cima e pulsos de ✕. Para cada
  desfecho, o Reloaded conserva as 13 capturas em comum, todo o snapshot e
  os ciclos da retomada. No PCSX2, os dois modos chegam ao mesmo desfecho
  com os mesmos ciclos e divergem nas 13 capturas e na RAM do EE. Um replay
  separado do Reloaded alcança o segundo abrigo e sobrevive à rajada.
  [C244](evidence/gow2-typhon-ledges.json).
  O Reloaded cruza a última passarela e chega à plataforma ampla desde o
  menu do slot 7. A montagem de 11 trechos ajusta oito comandos para o
  primeiro vblank após cada corte, mantendo o quadro de soltura. O replay
  contínuo conserva 38/38 capturas em comum, snapshot inteiro e ciclos.
  O controle sem ajuste conserva 27/38 capturas e termina em derrota. O
  PCSX2 chega à terceira rocha e agarra uma harpia por retomadas. No Reloaded,
  outra retomada abre as rachaduras e mostra R1 na rocha.
  [C247](evidence/gow2-typhon-platform.json).
  O PCSX2 também chega à plataforma por retomadas, com os mesmos comandos
  relativos do Reloaded na curva e na última passarela. Duas montagens
  contínuas terminam em derrota e coincidem com 10/24 capturas da cadeia de
  retomadas. A primeira divergência amostrada precede os quatro cortes
  alterados no filme. No Reloaded, 121 pulsos de Círculo baixam a ponte em
  duas execuções com 16/16 capturas em comum, snapshot inteiro e ciclos
  idênticos. Com 31 pulsos, a rocha continua de pé.
  [C250–C251](evidence/gow2-typhon-platform-bridge.json).
  O PCSX2 também baixa a ponte com 121 pulsos. Cada runtime confirma
  Typhon's Bane em um processo de 2.560 quadros desde seu snapshot da ponte,
  com os mesmos comandos relativos. No Reloaded, a execução conserva 24/24
  capturas, snapshot inteiro, ciclos e cartão da cadeia por retomadas. Com
  os mesmos comandos de retorno, o ensaio com disparos chega à base da
  rampa e o controle com mira permanece no topo sob a rajada.
  [C253–C256](evidence/gow2-typhon-bane.json).
  O PCSX2 também dispara o arco e desce a rampa com a sequência recomposta.
  Os mesmos comandos relativos fazem surgir os guardas nos dois runtimes.
  Em 1.075 quadros com os mesmos comandos de combate a partir dos estados
  próprios, o Reloaded termina em derrota e o PCSX2 permanece vivo. Após
  as respectivas derrotas, o reinício do jogo retorna ao tutorial do arco
  nos dois. Uma rota separada do Reloaded chega à plataforma de madeira
  e executa o primeiro balanço.
  [C258–C262](evidence/gow2-typhon-guard-encounter.json).
  A partir da plataforma, o Reloaded passa pelos três pontos de balanço
  em um único trecho de 315 quadros e pousa do outro lado. As retomadas
  seguintes quebram os rochedos, chegam ao altar e gravam no slot vazio 8.
  Reloaded e PCSX2 leem a gravação desde o boot e voltam ao altar com o
  cartão intacto. Os menus exibem o mesmo tempo de jogo e uma diferença de
  nove horas no horário da gravação. A travessia do vão após o arco no
  núcleo de referência segue aberta.
  [C265–C268](evidence/gow2-typhon-slot8-reloaded-save.json).
  Um replay do Reloaded grava no slot 8 em um processo de 10.107 quadros
  desde o snapshot da rampa. O ajuste de 15 comandos de eixo preserva as
  solturas e reproduz as 10 capturas em comum e os ciclos das retomadas.
  A composição direta coincide em 2/10 capturas e termina na plataforma
  de madeira com o cartão intacto. O estado final e o cartão da nova
  gravação diferem dos da execução por retomadas.
  [C269](evidence/gow2-typhon-slot8-continuous.json).
  No retorno após o slot 8, cada runtime atravessa pela corrente com uma
  aproximação diagonal de 42 quadros e os mesmos comandos de ✕ e R1. Com
  65 quadros na mesma direção, ambos mostram a derrota. Os replays desde
  o menu do slot 8 chegam aos dois baús com o cartão intacto. Contra as
  retomadas, o Reloaded mantém as dez capturas em comum, o estado inteiro
  e os ciclos. No PCSX2, os ciclos coincidem e divergem 10/10 capturas em
  comum e 133.892 bytes de RAM do EE. [C270–C275](evidence/gow2-typhon-slot8-return-chain.json).
  No PCSX2, duas repetições em cada modo usam controle neutro após o
  quadro 3.400. Os pixels do boot contínuo e da retomada já divergem na
  primeira amostra, no quadro 3.420. Ao final de 120 quadros, diferem
  29.950 bytes de RAM do EE e os ciclos coincidem. Dentro de cada modo,
  as capturas e a RAM do EE se repetem, com variação de bytes no SPU2.
  [C278](evidence/gow2-slot8-reference-neutral-restore.json).
  Depois do baú vermelho, ambos saem na neve, usam o arco e o balanço e
  chegam à cena de Prometeu com a mesma sequência relativa. Na base, o
  Reloaded ficava no close de Kratos com o FDEC ocupado e o jogo reiniciava
  DMA normal com `QWC=0`. O contador de 16 bits do DMA de entrada do IPU
  agora inicia uma volta a partir de zero. O replay do Reloaded desde a
  roldana volta ao gameplay e recebe Rage of the Titans, como no PCSX2.
  Três casos sintéticos conferem a semântica do canal 4.
  [Parada](evidence/gow2-prometheus-cutscene-ipu.json) · [Correção](evidence/ipu-dma-normal-zero.json).
  Após a concessão, ✕ abre o tutorial, L3 + R3 ativa Rage of the Titans e
  18 trios de Quadrado, Quadrado e Triângulo levam ao combate nos dois
  runtimes. Comparando um processo com a cadeia de retomadas, o Reloaded
  repete as nove capturas em comum, o snapshot inteiro e os ciclos. No
  PCSX2, os dois roteiros gravam as mesmas 1.710 linhas de controle e os
  ciclos coincidem. Duas das nove capturas se repetem e 792.218 bytes de
  RAM do EE divergem no estado final. [C296–C300](evidence/gow2-post-prometheus-rage.json).
  O C475 confirma o reinício no tutorial após derrota e uma finalização de
  Minotauro com pulsos de Círculo nos dois runtimes. O controle sem botões
  derruba Kratos. A onda completa mantém seu aceite próprio.
  [C475](evidence/gow2-prometheus-restart-finisher.json).
  O C477 carrega o checkpoint de combate v27 no runner do pacote Metal
  `c4ed8b1`. O corte em v47 repete o estado final, os ciclos na parada e
  o trecho PCM do replay contínuo. Com os mesmos comandos, os runners v27
  e v47 divergem em duas de quatro capturas e no PCM.
  [C477](evidence/gow2-prometheus-metal-package-resume.json).
  No C479, ambos gastam 2.500 orbes no nível 2 do arco de Typhon, vencem o
  combate por roteiros próprios, cruzam a passagem e alcançam o mesmo
  braseiro. Os cartões mantêm o hash ao final dos trechos.
  [C479](evidence/gow2-prometheus-arena-clear.json).
  No C481, os dois sobem os patamares, abrem o baú de vida e alcançam a
  base da corda a partir de checkpoints próprios no Fogo do Olimpo.
  [C481](evidence/gow2-prometheus-rope-base.json).
  O C484 usa os mesmos comandos relativos nos dois runtimes. Após recuar
  até o baú, os replays saltam em movimento, sobem a corda e pousam na
  plataforma de pedra acima. Os cartões mantêm o hash.
  [C484](evidence/gow2-prometheus-rope-ascent.json).
  No C485, os dois sobem os degraus, contornam o andaime, combatem
  durante a travessia e descem na área da porta de Rage.
  [C485](evidence/gow2-prometheus-rage-door.json).
  No C486, os dois quebram a porta com Rage, atravessam a caverna pelo
  gancho com os mesmos comandos e chegam perto do altar. Há um checkpoint
  por runtime.
  [C486](evidence/gow2-prometheus-hand-cavern.json).
  No C487, o Reloaded grava The Hand Cavern no slot 9 vazio de uma cópia
  do cartão. Metal e PCSX2 partem do menu inicial em processos novos,
  leem o slot e retomam o gameplay no altar.
  [C487](evidence/gow2-hand-cavern-card.json).
  No C512, o PCSX2 grava o slot 10 vazio e os dois runtimes reabrem esse
  slot pelo menu em processos novos. O controle sem confirmação e as
  leituras mantêm o hash dos cartões. A campanha conserva seu critério
  de aceite. [C512](evidence/gow2-hand-cavern-slot-ten.json).
  No C513, os mesmos comandos levam os dois runtimes à parede e registram
  uma finalização durante a escalada. Ambos chegam às estalactites e
  voltam ao altar por reinício após derrotas em pontos diferentes. Há
  um checkpoint de retomada na parte alta por runtime.
  [C513](evidence/gow2-hand-cavern-wall.json).
  No C553, o controle pareado no PCSX2 mostra queda sem R1 e descida à
  parede com R1. A referência finaliza o sentinela, cruza o vão e
  desembarca sob a mão do Titã. Cada runtime parte de um checkpoint próprio.
  [C553](evidence/gow2-hand-cavern-crossing.json).
  No C554, o Reloaded entrega R1 nas 76 leituras previstas e a
  instrumentação conserva os resultados dos replays anteriores. No PCSX2,
  acrescentar apenas L3+R3 aos mesmos comandos faz dois dedos se erguerem.
  Uma segunda passagem ergue um terceiro. O salto duplo pela borda e a
  escalada das saliências chegam à plataforma do polegar.
  [C554](evidence/gow2-hand-puzzle.json).
  No C555, manter o analógico para cima passa do teto à parede no
  Reloaded. R1 desce a parede e os mesmos dois pulsos de X do C553
  cruzam o vão. As duas rotas que pousam sob a mão incluem entrada para
  baixo. A retomada desde o teto em processo único conserva a parada,
  o estado final, o cartão, nove capturas e o PCM da última etapa.
  [C555](evidence/gow2-hand-cavern-native.json).
  No C556, o par com L3+R3 ergue dois dedos no Reloaded. A continuação
  ergue cada um dos demais em etapas próprias. No PCSX2, o polegar só
  sobe no braço com X do par. Os dois primeiros dedos voltam a baixar
  entre as amostras dos quadros 16.884 e 16.964 em repouso. A referência
  liberta Pégaso, retoma o controle e chega aos degraus da saliência.
  [C556](evidence/gow2-pegasus-release.json).
  No C563, os dois replays neutros completam 1.810 quadros. O dedo mais à
  direita aparece retraído em +1.605 e baixando em +1.803 nos dois. O dedo
  vizinho à esquerda baixa mais cedo no Reloaded. Os estados de partida
  têm posições e fases de Fúria distintas, e a equivalência do timer exato
  permanece em aberto.
  [C563](evidence/m5-m7-c563-local-resume.json).
  No runner Metal 2× de `c4ed8b1`, o C570 retoma do quadro 18.143 e
  acrescenta X ao mesmo ataque. As duas capturas anteriores coincidem e
  as cinco posteriores diferem. O C582 retoma do quadro 18.352 e testa
  L3+R3 no mesmo movimento. O indicador ganha preenchimento após os
  ataques dos dois braços. O dedo segue baixado nas amostras.
  [C570](evidence/gow2-pegasus-floor-hit.json) · [C582](evidence/gow2-pegasus-rage-chord.json).
  O C586 retoma o checkpoint de 22.195 no PCSX2. As variantes com X
  sobem acima dos degraus. A continuação volta aos degraus com e sem
  outro X.
  [C586](evidence/gow2-pegasus-ledge-c586.json).
  No C599, antecipar X leva Kratos à plataforma em duas variantes. Com
  a mesma aproximação, R1 aciona montagem e decolagem. Reaplicar as
  mesmas 700 linhas de entrada em um processo chega à decolagem no mesmo
  quadro e ciclo. As cinco capturas em comum e oito seções do snapshot
  diferem em hash. A retomada do voo distingue os dois extremos do eixo
  horizontal.
  [C599](evidence/gow2-pegasus-flight-c599.json).
  No C600, `refresh-runtime` pela CLI do ZIP C590 usa o perfil AOT C566
  em uma cópia isolada. Os 161 membros da biblioteca AOT preservam seu
  conteúdo. Com as fontes MFIFO de C589, a retomada de 15.027 a 16.837
  preserva ciclos, estado final, PCM, dez capturas e cartão. As chamadas
  interpretadas de VU1 seguem em zero. [C600](evidence/gow2-hand-cavern-metal-refresh-c600.json).
  O C603 confirma que L3+R3 desativa a Fúria durante a descida e que o
  mesmo acorde perto do dedo retrai o alvo em um ataque controlado. A
  rota curta chega sob o dedo da esquerda antes de outro dedo baixar.
  Nos pares finais do C603, o dedo da esquerda permanece baixado.
  Os 21 replays conservam os cartões.
  [C603](evidence/gow2-pegasus-current-route-c603.json).
  O C605 carrega mais Fúria com golpes aéreos e retrai o dedo da esquerda.
  Antecipar a carga abre tempo para voltar à direita e erguer o último
  dedo. No Metal 2×, a mão se retrai em 17.748 e Pégaso aparece livre em
  17.832. Após a cena, os saltos levam Kratos à plataforma. R1 aciona a
  montagem e a decolagem. Sem R1, o aviso permanece visível. Os extremos
  do analógico horizontal deslocam Pégaso em sentidos opostos, com as
  quatro primeiras capturas iguais e a primeira diferença em 19.800.
  Um processo do quadro 16.614 ao limite de 20.082 repete a rota até o
  voo à direita com estado final, ciclos, cartão, seis capturas em comum
  e o trecho final do PCM idênticos à execução segmentada. Os 43 replays
  preservam os cartões. O combate aéreo e as campanhas seguem abertos.
  [C605](evidence/gow2-pegasus-native-flight-c605.json).
  O C607 confirma a investida com X, a cena dos cavaleiros e a redução da
  barra de magia após L2 e Quadrado no Reloaded e no PCSX2. No Metal, a
  execução do quadro 20.081 ao 24.096 em processo único iguala ciclos,
  cartão, duas capturas e 1.153.268 bytes finais de PCM da rota segmentada.
  Os snapshots diferem em um byte do contador de primitivas do GS e oito
  do checksum. Após retomar ambos por 360 quadros, a diferença de 34 no
  contador permanece e as seis capturas, o PCM e os ciclos coincidem. A
  derrota dos inimigos e o timing entre runtimes continuam abertos.
  [C607](evidence/gow2-pegasus-air-combat-c607.json).
  No C609, os dois runtimes derrotam o primeiro corvo e o cavaleiro que
  salta para Pégaso. A entrada neutra termina em queda, e o botão errado
  no PCSX2 interrompe a montagem no corvo. Os disparos atingem as harpias
  e os controles sem disparo permanecem na onda. Em Metal 2×, o replay
  alinhado de 4.856 quadros conserva estado final, cartão, ciclos, 17
  capturas em comum e o PCM final em relação às retomadas. Os grifos
  restantes e a gravação no próximo altar seguem em validação.
  No PCSX2, o filme único também passa pela remoção do cavaleiro. O
  quadro, o ciclo de parada e o cartão coincidem com as retomadas. O
  estado difere em oito seções, e as capturas após o corvo divergem.
  [C609](evidence/gow2-pegasus-first-wave-c609.json).
  No C611, as investidas laterais aproximam Pégaso dos grifos e o
  primeiro aviso de Círculo permite a montagem nos dois runtimes.
  A confirmação rende 25 orbes. O Metal aceita Triângulo na rota
  principal e Círculo em uma rota alternativa, conforme o aviso da
  execução. O PCSX2 aceita X na rota do primeiro grifo e Triângulo na
  do segundo. O Reloaded derrota o segundo com golpes. Nos dois, a
  rota verificada contra o segundo corvo usa Triângulo e pulsos de
  Círculo. O jogo concede 25 orbes e volta ao voo.
  A rota principal do primeiro grifo em Metal roda 2.681 quadros em
  processo único. O estado final, os ciclos, o cartão, as 18 capturas
  em comum e 1.153.212 bytes finais de PCM coincidem com as retomadas.
  No PCSX2, o filme único de 2.525 quadros também rende 25 orbes e
  volta a Pégaso. Coincidem os ciclos, o cartão e três das 16 capturas
  em comum. Dez membros do snapshot divergem. O timing entre runtimes
  segue em validação.
  [C611](evidence/gow2-pegasus-griffins-c611.json).
  O C612 conclui o voo nos dois runtimes. As quatro respostas do Dark
  Rider seguem os avisos de cada execução. X prende Kratos à parede na
  queda, e a escalada chega à varanda. Cada runtime grava The Cliffs
  of Lahkesis no slot 10, antes ocupado por The Hand Cavern, em sua
  própria cópia do cartão. A confirmação altera 11.256 bytes no Metal
  e 11.283 no PCSX2. Selecionar Yes e aguardar conserva todos os bytes
  nas duas cópias de controle. Os dois runtimes carregam os dois cartões
  pelo menu em processos novos e voltam ao altar. Os cartões de entrada
  das quatro recargas mantêm seus hashes.
  [C612](evidence/gow2-island-flight-c612.json).
  O C614 parte das duas recargas próprias no altar e leva os dois runtimes
  pela escada e pelo teto até a borda quebrada. Em cada par, X leva
  Kratos à varanda dos guardiões e o controle permanece pendurado.
  Os seis checkpoints incluem a borda, a entrada na luta e o combate
  ainda em andamento. Os cartões mantêm seus hashes.
  [C614](evidence/gow2-lahkesis-walkway-c614.json).
  O C615 chega à base da escada no Reloaded. No PCSX2, a mesma sequência
  de combate acaba em derrota, e o reinício volta ao altar.
  [C615](evidence/gow2-lahkesis-guardians-c615.json).
  O C627 chega ao pátio dos cães no runner C610 (Metal 2×, mixer PCSX2) e
  na referência PCSX2. No Metal, o controle neutro permanece na escada.
  No PCSX2, as duas tentativas partem da mesma borda com X e avanço iguais.
  No quadro 11.837, a tentativa com 22 quadros para a esquerda está no
  pátio e o controle de 12 está na varanda inferior.
  Os cartões preservam seus hashes. No Metal, a execução contínua e a
  segmentada chegam ao pátio com a mesma agenda absoluta de comandos.
  Divergem o estado final, cinco capturas em comum e o PCM final.
  Os dois ensaios param no quadro 13.323, com diferença de seis ciclos EE.
  A paridade das retomadas e o restante da campanha seguem em aberto.
  [C627](evidence/gow2-lahkesis-ladder-c627.json).
  No C628, o runner `bae1ffe` em Metal 2× com `web-recomp` carrega pelo
  menu o save 10 gravado pelo PCSX2 no cartão da porta 1. A retomada v46
  chega à varanda dos guardiões. Com o mesmo analógico, o controle sem o X
  final fica suspenso na borda. As cinco capturas anteriores ao botão coincidem. Em replays
  separados, o C610 e o PCSX2 prosseguem do pátio ao salão dos corpos
  suspensos. Os cartões mantêm seus hashes. [C628](evidence/gow2-lahkesis-release-card-c628.json).
  O C629 confirma o combate na mesma varanda em `bae1ffe` com uma rodada
  sem ataques e o mesmo analógico como controle. A tentativa chega junto à
  escada e o último quadro capturado, 10.382, mostra Kratos na varanda
  inferior.
  [C629](evidence/gow2-lahkesis-release-guards-c629.json).
  O C649 parte do mesmo checkpoint de `bae1ffe` em Metal 2× com
  `web-recomp`. As quatro capturas anteriores ao primeiro ✕ adicional
  coincidem nos dois ensaios. No controle, Kratos volta à varanda inferior.
  Com o botão, ele sobe à plataforma e alcança a escada. O replay estendido
  chega ao pátio dos cães e grava o estado v46 no quadro 10.221. Outro processo
  retoma o estado até o quadro 10.656, com o cartão intacto.
  [C649](evidence/gow2-lahkesis-release-ladder-c649.json).
  O C650 retoma do pátio no mesmo runner e chega à galeria dos corpos
  suspensos. Duas execuções do trajeto coincidem nos ciclos EE e nas seis
  capturas. O delta Zstandard de 6,4 MB reconstrói o estado v46 do quadro
  10.964 com o mesmo SHA-256. Uma rodada carrega o arquivo reconstruído e
  reproduz as duas primeiras capturas da retomada. A retomada segue até o
  quadro 11.331 com o cartão intacto. O transporte do corpo e o elevador
  seguem em aberto.
  [C650](evidence/gow2-lahkesis-release-hall-c650.json).
  O C652 recompõe o mesmo estado da galeria e repete a aproximação ao
  corpo. Quatro capturas coincidem antes de introduzir o R1. O botão inicia
  a coleta, e o replay estendido mostra o tutorial de manuseio. A partir
  do estado v46 do quadro 11.953, o ✕
  fecha a mensagem até o quadro 11.990. O analógico desloca Kratos com o
  corpo no ombro, enquanto o controle de analógico mantém o tutorial
  aberto. O cartão preserva o SHA-256.
  [C652](evidence/gow2-lahkesis-body-tutorial-c652.json).
  No C654, Kratos carrega o corpo até os degraus e depois sobe à
  plataforma circular. Seis capturas coincidem antes do R1 adicional.
  As capturas após os comandos mostram o elevador no nível superior, com
  cães ativos. A posição final do corpo e a descida seguem em aberto.
  [C654](evidence/gow2-lahkesis-lift-platform-c654.json).
  No C655, três replays de agarrões avançam o combate e deixam checkpoints
  v46 encadeados nos quadros 13.679, 15.848 e 18.197. As capturas posteriores
  do pátio, dos baús e da plataforma já não mostram cães. O delta de
  18.197 reabre em processo novo com cinco quadros iguais antes do ajuste de
  movimento. O quadro 19.250 também é preservado. Após Kratos se afastar,
  o corpo aparece no piso nas duas variantes de R1. Coleta e descida
  seguem abertas.
  [C655](evidence/gow2-lahkesis-hounds-checkpoint-c655.json).
  No C656, o R1 recolhe o corpo após o combate. O replay fecha o tutorial
  com o ✕, leva o corpo aos degraus e o deposita na plataforma. Com a mesma
  entrada de movimento, o R1 aciona o elevador e leva Kratos e o corpo ao
  piso inferior. O controle fica no piso superior. A cadeia de deltas v46
  chega ao quadro 21.571. A retomada do delta de 20.817 repete as seis
  capturas da descida. A sequência do piso inferior e a comparação com o
  PCSX2 seguem abertas.
  [C656](evidence/gow2-lahkesis-lift-descent-c656.json).
  No C657, Kratos recolhe o corpo no piso inferior e o deposita sobre a
  placa. A primeira grade continua aberta depois que ele se afasta. O
  controle que mantém o corpo no ombro deixa a grade fechar. A manivela
  abre a segunda grade com R1 e analógico para baixo. O controle com R1
  mantém a grade fechada. A espera no checkpoint da liberação confirma
  o fechamento automático. A correção do analógico no corredor leva Kratos ao pátio. O
  checkpoint 23.673 reabre no pátio.
  O PCSX2 mostra outra leva de cães no quadro 15.762 e salva o checkpoint
  no quadro 15.851. O comparativo das
  grades entre os dois runtimes segue aberto.
  [C657](evidence/gow2-lahkesis-crank-c657.json).
  No C658, o PCSX2 retoma do quadro 15.851 e chega aos baús e ao
  elevador. Nas capturas posteriores do salão, já não aparecem cães.
  O controle com o mesmo movimento fica no piso superior. O R1 aciona a
  descida do elevador vazio. No piso inferior, o peso de Kratos abre a
  primeira grade. Ao sair da placa, a grade fecha, como no controle do
  Reloaded em C657. Os quadros 24.260 e 24.362 preservam os pontos
  de retomada perto dos baús e no piso inferior.
  [C658](evidence/gow2-lahkesis-reference-c658.json).
  No C659, o PCSX2 recolhe o corpo com R1 e o leva ao piso inferior.
  O corpo na placa mantém a primeira grade aberta depois que Kratos se
  afasta. O R1 e o analógico para baixo acionam a manivela. A segunda grade
  fecha quando Kratos espera. O roteiro de movimento de C657 atravessa
  as duas grades, e o quadro 29.390 reabre no pátio. A campanha segue em
  validação a partir desse ponto. [C659](evidence/gow2-lahkesis-reference-gates-c659.json).
  No C669, R1 baixa a ponte levadiça nos dois runtimes. O avanço pela ponte
  aciona a cinemática, que chega ao fim após retomadas. Durante a cena,
  as seis capturas coincidem dentro de cada runtime com ou sem analógico.
  Em processos novos após a cena, Kratos recua com o analógico e permanece
  na ponta com a entrada neutra. O cartão preserva o hash nas 38 execuções.
  [C669](evidence/gow2-lahkesis-bridge-c669.json).
  O C670 verifica o baú lateral, cruza a passagem que desmorona com dois
  saltos e chega ao pátio de Cérbero. O controle com o mesmo analógico
  termina em queda. Os dois processos retomam na arena e respondem à mesma
  sequência de ataque. As 24 execuções registradas preservam o cartão.
  Os checkpoints 37.414 e 43.150 ficam no início da luta.
  [C670](evidence/gow2-lahkesis-cerberus-c670.json).
  No C673, Círculo produz agarrões e arremessos nos dois runtimes. Depois
  da morte, X retoma na ponte e a mesma sequência de seis trechos cruza
  novamente a passagem e chega à arena. No Reloaded, cinco capturas brutas
  do agarrão de Cérbero coincidem antes de alternar o analógico esquerdo.
  A captura seguinte muda. A mesma aproximação e o R1 abrem o baú verde
  nos dois runtimes. Os checkpoints 44.217 e 48.628 retomam o combate com
  o cartão intacto. [C673](evidence/gow2-cerberus-retry-c673.json).
  No C674, os dois runtimes abrem o baú azul e derrotam Cérbero com as
  três finalizações de Círculo. Em cada runtime, o par que varia apenas
  o analógico esquerdo tem capturas iguais antes do comando e mostra
  a saída mais cedo do agarrão. Os estados após a vitória reabrem em
  processos novos com o cartão intacto. Os dois runtimes chegam à parede
  das estátuas.
  [C674](evidence/gow2-cerberus-takedown-c674.json).
  No C675, o nicho vizinho ao da estátua decorativa libera o pedestal
  no Reloaded e no PCSX2 após a vitória. No Reloaded, o teste que varia
  só um golpe de Triângulo verifica a quebra da estátua decorativa.
  O par que varia só o segundo R1 verifica o deslocamento do pedestal.
  Os checkpoints 52.803 e 55.450 reabrem junto ao pedestal com o cartão
  intacto. O save no altar e o carregamento pelo menu conservam aceite próprio.
  [C675](evidence/gow2-garden-pedestal-c675.json).
  No C676, o PCSX2 também tira o pedestal do nicho. No par que varia
  o segundo R1, três capturas coincidem antes do comando e as três
  seguintes divergem. O controle mantém o bloco no nicho. O Reloaded
  desloca o pedestal pelo lado direito. Os checkpoints 53.239 e 55.928
  reabrem junto ao bloco e respondem novamente ao controle, com o cartão
  intacto. A subida até o altar segue em homologação.
  [C676](evidence/gow2-pedestal-movement-c676.json).
  No C678, a morte no pátio seguida de reinício volta à ponte anterior à
  arena nos dois runtimes. A partir do mesmo checkpoint em cada runtime,
  acrescentar dez comandos de Círculo permite derrotar cães e continuar.
  As rodadas sem esses comandos terminam no menu de morte. Os checkpoints
  53.947 e 56.639 reabrem no pátio com resposta ao controle e cartão intacto.
  [C678](evidence/gow2-lahkesis-hound-control-c678.json).
  No C682, os dois runtimes limpam o pátio, deslocam o pedestal ao redor dos
  baús e sobem nele junto à borda de Cérbero. O par que omite dois acionamentos
  de Cruz mantém Kratos no chão em cada runtime. Os checkpoints sobre o bloco
  reabrem em processos novos com o cartão intacto.
  [C682](evidence/gow2-lahkesis-pedestal-route-c682.json).
  No C684, os dois runtimes alcançam o altar do Jardim de Lahkesis. Kratos
  permanece pendurado no replay neutro e sobe com um toque de Cruz. Os
  checkpoints 64.564 e 67.777 chegam ao altar. O menu original confirma
  a gravação do slot 10 nas duas cópias do cartão. Sem o último Cruz, a
  confirmação permanece aberta e o cartão mantém o hash. Quatro boots
  pelo menu inicial carregam as gravações próprias e cruzadas de volta ao
  altar. Na primeira tentativa com o cartão gravado pelo PCSX2, o menu
  destaca o slot 9. O replay corrigido seleciona o slot 10 explicitamente.
  [C684](evidence/gow2-lahkesis-altar-save-c684.json).
  No C685, os dois runtimes saem do altar pela varanda externa, descem a
  parede e sobem a escada entre os baús da passarela inferior. O par que
  omite o movimento lateral na parede retorna à varanda superior. Em cada
  runtime, as capturas brutas coincidem antes da primeira diferença de
  comando. A rota preserva o hash do cartão em todas as retomadas.
  Após nove pulsos de Quadrado contra as sentinelas no teto, o Reloaded
  permanece pendurado durante a retomada neutra. O PCSX2 chega ao menu de
  morte. Com a sequência que antecipa os agarrões, os dois mantêm Kratos no
  teto e as capturas mostram contadores de quatro e dois golpes. Na
  continuação, os dois registram eliminações, alcançam dez golpes no
  contador e voltam a avançar pelo teto. A causa da diferença na primeira
  sequência permanece aberta.
  No arco rachado, o controle usa os mesmos movimentos sem os seis pulsos
  de Quadrado e fica do lado inicial. Nas variantes, os dois runtimes
  quebram o arco e passam pela abertura. Os checkpoints 71.138 e 74.367
  preservam a nova posição e a próxima leva de sentinelas.
  As duas tentativas de retomada terminam em queda nos dois runtimes.
  O reinício pelo menu devolve Kratos à ponte anterior à arena de Cérbero,
  a mesma localização registrada no C678.
  [C685](evidence/gow2-lahkesis-wall-ceiling-c685.json).
  No C686, a reconstrução até o arco repete os ciclos de parada e as
  177 capturas brutas dos 30 replays do C685. Os 15 estados do Reloaded
  conservam os hashes. Os arquivos de estado do PCSX2 têm novos hashes.
  Dois ensaios da referência com a mesma entrada e o mesmo checkpoint
  conservam ciclos, seis capturas e 14 das 16 seções do P2S, incluindo a
  RAM do EE. Diferem oito bytes na estrutura interna, 36 no SPU2 e os
  horários das entradas do ZIP.
  Os agarrões durante a segunda leva permitem continuar o combate. Com
  os mesmos botões, manter o analógico neutro ou avançar termina em queda.
  Virar mantém Kratos no teto. A sequência seguinte derrota a última
  sentinela nos dois runtimes. Os mesmos comandos de movimento levam os dois
  à borda pela parede lateral. Um toque de Cruz durante a subida leva
  Kratos à parte superior da ponte quebrada. Os checkpoints reabrem na
  ponte por 97 quadros em processos novos. As primeiras capturas após a
  retomada mostram o cão em posições distintas, no quadro +19 do Reloaded
  e +2 do PCSX2. O timing da próxima luta continua em aberto.
  [C686](evidence/gow2-lahkesis-second-sentries-c686.json).
  No C687, a retomada neutra repete os ciclos de parada do C686 em cada
  runtime e alinha as capturas nos quadros relativos +6, +45 e +84. Já no
  primeiro par, o cão aparece em posições distintas. Na rodada com
  esquivas, os mesmos comandos levam os dois à extremidade da ponte.
  As sequências para alcançar a borda diferem. A mesma entrada de
  analógico e Cruz faz os dois cruzarem até a passarela dos arqueiros.
  Ao reabrir em processo novo, o Reloaded alcança o piso da passarela e
  morre sob os disparos. O PCSX2 bloqueia disparos e continua recebendo
  comandos até o limite do trecho.
  Acrescentar um comando para cima durante o salto leva o Reloaded à
  extremidade da passarela. A variante com o mesmo comando cai no PCSX2.
  As capturas de controle coincidem antes desse comando em cada runtime.
  Com as duas aterrissagens que chegam à extremidade, o teste de defesa
  reabre em processos novos. L1 mantém Kratos em pé nas últimas amostras
  dos dois ensaios de 111 quadros. As sequências seguintes repetem
  esquivas, agarrões e ataques até a recompensa pela primeira finalização
  na passarela nos dois runtimes. As mesmas entradas de combate levam
  Kratos até os escombros, e os mesmos saltos sobem ao terraço superior.
  Sem os quatro pulsos de Cruz, a mesma caminhada termina abaixo do
  terraço. Os checkpoints da subida reabrem no terraço por 103 quadros
  em processos novos. O cartão em cópia mantém o hash.
  [C687](evidence/gow2-lahkesis-broken-bridge-c687.json).
  No C688, os checkpoints do terraço reabrem pelo delta nativo e pelo
  arquivo P2S. Os dois runtimes chegam ao baú de recuperação. A rodada
  que só caminha mantém o baú fechado. Segurar R1 libera orbes verdes
  nos dois, e a barra de vida reaparece cheia no corredor das sentinelas.
  A primeira tentativa de alcançar diretamente a alavanca termina ao
  lado dos inimigos na parede. O combate com Fúria leva Kratos para
  junto do mecanismo nos dois runtimes. Após os agarrões e ataques, o
  PCSX2 aciona a alavanca com um pulso de R1. O Reloaded aciona após
  reposicionar Kratos e aplicar quatro pulsos. Em cada runtime, a rodada
  de controle percorre os mesmos movimentos e fica no piso superior sem R1.
  As duas retomadas da descida chegam à sala da corrente. As mesmas
  entradas seguintes acionam a cena da primeira Sirene, que continua
  em processos novos por 221 quadros. O cartão em cópia mantém o hash.
  [C688](evidence/gow2-lahkesis-terrace-c688.json).
  No C689, os mesmos comandos avançam da cena até o grito da primeira
  Sirene, com desfoque e aviso do analógico nos dois runtimes. Cada par
  de ensaios retoma do mesmo checkpoint durante o grito e difere apenas
  em doze entradas do analógico esquerdo. As capturas de cada par
  coincidem antes da primeira entrada e divergem depois. O controle
  com o analógico em repouso também volta ao combate. A duração do
  atordoamento segue em avaliação. A morte ocorre em etapas distintas
  dos replays. Em cada menu, Cruz reinicia na entrada da sala da
  corrente. A rodada sem Cruz fica no menu. As duas retomadas na
  entrada preservam o hash do cartão de teste. A vitória segue em
  homologação.
  [C689](evidence/gow2-lahkesis-sirens-c689.json).
  No C690, os dois checkpoints da entrada abrem o menu com Start.
  Segurar Cruz gasta 2.750 orbes e libera o nível 2 das Lâminas de
  Atena. Os controles preservam o saldo e o nível 1. Os dois retornam
  ao combate, com contatos de L1 + Círculo e contadores de acertos
  visíveis. A primeira Sirene cai e libera orbes nos dois runtimes,
  após sequências próprias de combate. No PCSX2, a queda acontece
  nas duas rodadas a partir do aviso de finalização, com e sem um
  pulso adicional de Círculo. Os checkpoints do combate seguinte
  reabrem em processos novos com o mesmo hash do cartão de teste.
  A saída da sala inteira continua em homologação.
  [C690](evidence/gow2-lahkesis-siren-takedown-c690.json).
  No C691, os dois reabrem o combate e derrotam outra Sirene.
  O Reloaded termina a sequência inicial com a queda e os orbes.
  No PCSX2, a queda e a recompensa aparecem na sequência seguinte.
  Depois da queda, o Reloaded aproveita o intervalo para chegar ao
  baú. As rodadas variam só o R1 e separam abrir o baú de chegar a ele.
  Os orbes verdes restauram a vida. O combate seguinte mostra uma
  finalização seguida da cena da parede rachando e a volta à arena
  com duas Sirenes. As retomadas dos dois pontos preservam o cartão
  de teste. A saída final da sala mantém aceite próprio.
  [C691](evidence/gow2-lahkesis-chain-chamber-c691.json).
  No C692, os dois chegam ao aviso de finalização e acionam o agarrão
  e a cena da parede rachando. Cada runtime repete a rodada a partir
  do mesmo checkpoint. Os comandos variam só nos pulsos de Círculo.
  As rodadas sem Círculo conservam o combate na arena durante as janelas
  observadas. No PCSX2, outra finalização rompe o painel de pedra.
  Kratos atravessa o corredor e chega ao altar da plataforma externa.
  R1 abre a confirmação de salvamento e o controle fica na plataforma.
  Os checkpoints reabrem em processos novos com o cartão intacto. A
  abertura e a travessia da saída no Reloaded mantêm aceite próprio.
  [C692](evidence/gow2-lahkesis-siren-finalizers-c692.json).
  No C693, o Reloaded recupera o controle após o grito com movimentos
  alternados do analógico esquerdo. A rodada que só mantém L1 ainda
  mostra atordoamento no mesmo quadro. No PCSX2, o altar externo conclui
  o salvamento em uma cópia isolada. Em um processo novo, o slot 10
  *Pathway to the Steeds* volta ao mesmo altar. O slot 9 abre a caverna
  e o controle sem confirmação de gravação preserva o cartão de origem.
  O Reloaded termina esse ensaio na arena.
  [C693](evidence/gow2-lahkesis-pathway-save-c693.json).
  No C694, um pulso de Círculo diante da Sirene faz o painel cair no
  Reloaded, enquanto o controle repete a aproximação e fica na arena.
  Kratos cruza a passagem, chega ao altar e grava o slot 10 em uma
  cópia isolada. O menu inicial dos dois runtimes carrega *Pathway to
  the Steeds* a partir das duas gravações e volta ao altar externo.
  No PCSX2, a correção de direção
  após a mudança da câmera leva Kratos pela corrente até a plataforma
  de *The Steeds of Time*. A execução contínua de 4.390 quadros
  confirma a chegada e os ciclos finais da segmentada. Os hashes da
  captura bruta em comum diferem. [C694](evidence/gow2-lahkesis-chain-crossing-c694.json).
  No C696, o Reloaded alinha a aproximação ao primeiro elo e corrige a
  direção após a virada da câmera. As duas rodadas partem do mesmo
  checkpoint e têm uma captura bruta igual antes da mudança de comando.
  Manter a direção faz Kratos voltar. Corrigir a direção leva à
  plataforma de *The Steeds of Time*, onde os dois runtimes retomam em
  processos novos com os cartões intactos. No Reloaded, o replay contínuo
  de 4.303 quadros repete os ciclos finais, uma captura bruta e o
  checkpoint inteiro do replay segmentado. O build desse ensaio
  registra 6.436.599 chamadas interpretadas da VU1 na rodada contínua.
  [C696](evidence/gow2-steeds-platform-c696.json).
  No C700, os mesmos comandos relativos levam o Reloaded com a revisão
  C699 e o PCSX2 ao topo da parede, ao baú verde e à porta trancada.
  Os dois baixam a corda com R1 e retomam em processos novos ao pé da
  escada.
  [C700](evidence/gow2-steeds-rope-c700.json).
  No C701, os dois atravessam com o mesmo salto e entram no combate com
  Teseu. O controle espera 368 quadros a mais antes de aplicar os mesmos
  comandos, depois que a corda volta para cima. Os três trechos contínuos
  da subida até a alavanca repetem os checkpoints do C700 no Reloaded.
  O PCSX2 repete as paradas e os ciclos, com hashes de checkpoint distintos.
  A vitória e as campanhas completas seguem em homologação.
  [C701](evidence/gow2-steeds-theseus-c701.json).
  No C702, os dois ativam a Fúria dos Titãs e retomam em guarda com o
  mesmo hash do cartão. O semicírculo à esquerda resolve o agarrão
  observado no Reloaded. O mesmo ensaio no PCSX2 registra movimento
  durante o combate. [C702](evidence/gow2-theseus-duel-c702.json).
  No C703, o PCSX2 exibe a seta no lado direito. O gesto correspondente
  derruba Teseu com o restante dos comandos preservado. Os dois retornam
  pelo menu de derrota e ativam a Fúria com os mesmos comandos relativos.
  Os dois registram acertos com o arco de Tífon. A fase seguinte continua
  em homologação.
  [C703](evidence/gow2-theseus-ice-c703.json).
  O C706 compara três entradas no mesmo checkpoint do gelo. No Reloaded,
  Kratos segue em combate no quadro 131.208 quando a esquiva começa pela
  direita. Os controles neutro e à esquerda mostram a derrota nesse quadro.
  Em outro checkpoint do Reloaded, o semicírculo indicado à direita
  aciona o contra-ataque. Os dois runtimes preservam checkpoints em
  combate e cartões intactos. [C706](evidence/gow2-theseus-defense-c706.json).
  No C712, a seta pede um semicírculo pela esquerda no Reloaded e pela
  direita no PCSX2. O gesto correto resolve o agarrão nesses estados.
  Um segundo gesto mantém o Reloaded em combate, e duas esquivas mudam a
  resposta ao gelo no PCSX2. Os dois retomam na arena sem alterar os
  cartões. [C712](evidence/gow2-theseus-counter-flow-c712.json).
  O C718 parte desses checkpoints e confirma Teseu sobre o telhado no
  Reloaded. As duas retomadas independentes completam 120 quadros com
  cartões intactos. O PCSX2 segue no combate no piso.
  [C718](evidence/gow2-theseus-roof-c718.json).
  O C719 avança até a primeira onda de minotauros no Reloaded. O replay
  mais curto repete quatro capturas brutas da mesma sequência de entrada.
  No PCSX2, o reinício pelo menu de derrota restaura a vida e retoma o
  duelo no piso. As duas retomadas completam 120 quadros e preservam os
  cartões. [C719](evidence/gow2-theseus-minotaurs-c719.json).
  O C720 parte dos menus de derrota alcançados em cada runtime. Quatro
  replays repetem os comandos e cobrem 3.720 quadros por lado. A vida
  volta após o reinício, e as amostras do duelo no piso mostram 13
  acertos no Reloaded e 14 no PCSX2. A última retomada preserva os
  cartões. [C720](evidence/gow2-theseus-matched-retry-c720.json).
  Em fixture própria, o FDEC fica ocupado nos dois núcleos até a chegada
  do próximo qword e então devolve o mesmo valor. O Reloaded mostra
  `CTRL.IFC=1` nas leituras antes da espera e após o DMA, com `IFC=0` no
  PCSX2. Após o DMA, `BP` mostra `IFC=1/FP=0` no Reloaded e `IFC=0/FP=1`
  no PCSX2. [C285](evidence/ipu-fdec-fifo-registers.json).
  O C377 separa a fila e o buffer interno e mantém a fase do avanço do
  FDEC durante a espera. O build público passa de 13 a zero casos divergentes
  na fixture de 17 casos e preserva a regressão de DMA. Passam duas retomadas
  da seção IPU durante espera e a leitura do formato anterior. A validação
  comercial, os outros comandos e o timing físico conservam aceite próprio.
  [C377](evidence/ipu-fifo-window.json).
  O C386 amplia o ensaio para 39 casos. Os dois modos EE do PCSX2 produzem
  os mesmos 1.312 bytes. A candidata de `IPU_CMD` preserva o valor até ter
  32 bits completos e atualiza o prefetch nas leituras de 32 e 64 bits.
  A troca do objeto reduz as divergências de 13 para três. Os casos de
  `IPU_TOP`, recarga DMA e replays comerciais mantêm validação própria.
  [C386](evidence/ipu-command-data-read.json).
  O C387 integra a leitura de `IPU_CMD`. O build nativo confere 1.024
  bytes em 30 casos do registrador e 208 bytes em três casos de DMA. Um
  teste de snapshot confirma a restauração do valor retido. O ensaio de
  39 casos mantém três desvios em `IPU_TOP` e recarga DMA. Em Metal 2×
  sem janela e com o mesmo AOT por jogo, os replays preservam as nove
  capturas da Hydra em GoW I e as 21 de Prometeu em GoW II, além do PCM,
  dos ciclos, da RAM do EE, do snapshot v47 e do cartão de cada jogo.
  [C387](evidence/ipu-command-data-integrated.json).
  No C388, as candidatas de retenção de TOP e recarga sob demanda
  eliminam os três desvios nos 39 casos anteriores. Nos 72 casos
  ampliados, restam 11 leituras em que o bit de direção de CHCR
  difere após interromper uma transferência ativa. Os outros comandos
  do IPU, os estados e as regressões dos jogos mantêm aceite próprio.
  [C388](evidence/ipu-top-dma-refill.json).
  O C389 integra a escrita de `CHCR` durante DMA ativo. Em 14 casos
  nos canais de entrada e saída do IPU, sete leituras divergentes passam
  a zero. `STR` pode parar o canal e os demais campos são conservados
  até nova escrita com o canal parado. As regressões de tags VIF e IPU
  passam. Os replays 2× da Hydra e de Prometeu preservam as 30 capturas,
  PCM, ciclos, RAM do EE, snapshots v47 e cartões. TOP e recarga DMA
  mantêm aceite próprio. [C389](evidence/dmac-chcr-integrated.json).
  No C390, o relink experimental coincide com o PCSX2 nos 21 casos de
  fase de TOP e nos 72 casos de recarga DMA. VDEC pode decodificar antes
  de receber os 32 bits de TOP. BDEC e IDEC podem transferir a saída
  enquanto TOP ainda indica espera. O teste isolado restaura as esperas
  de VDEC e BDEC e o pedido de recarga. Integração, snapshots
  completos e replays de jogos têm aceite próprio.
  [C390](evidence/ipu-top-command-phases.json).
  A candidata C391 passa nos 6.176 bytes de seis suítes da CLI e
  restaura isoladamente as fases do IPU, inclusive a saída parcial
  gravada em v44. No replay da Hydra, o HUD e o cartão coincidem, e sete
  de nove imagens e o PCM diferem do build anterior. Em Prometeu, sete
  de 21 imagens e o PCM diferem. A retomada carrega v27, grava v57 e
  conserva a contagem de quadwords de saída do IPU. O aceite da candidata
  depende de atribuir as diferenças e confrontá-las com a referência.
  [C391](evidence/ipu-pipeline-retail-comparison.json).
  C392, C393 e C395 mantêm AOT, GS e entradas fixos desde o boot da Hydra.
  A recarga isolada do DMA preserva as 30 capturas, o PCM e o traço.
  As fases de comando reproduzem as seis diferenças de imagem e o PCM
  do relink que aplica a candidata inteira, nesse mesmo replay. Voltar
  a busca antiga do marcador ou o corpo antigo do BDEC
  preserva a divergência de imagem e áudio. Limitar a execução do EE no
  início do IPU repete a mídia da candidata e muda o traço.
  Na fixture própria C394/C396, os dois modos EE do PCSX2 escrevem no
  novo endereço após a troca imediata do destino DMA e no antigo após a
  espera. O nativo atual usa o endereço antigo nos quatro casos.
  Limitar o orçamento do EE ao prazo do IPU reproduz os destinos e zera
  as quatro contagens DMA. Publicar o CBP do IDEC ao passar para a busca do marcador
  faz os 384 bytes coincidirem com a referência no C398.
  [C392–C396/C398](evidence/ipu-bdec-deadline.json).
  O C399 grava BDEC e IDEC com o evento de início ainda pendente e
  restabelece seu prazo na fila do EE. No mesmo runner v57, os quatro
  checkpoints próprios reproduzem o snapshot final e a saída da
  execução contínua. Os controles removem apenas o evento salvo e
  deixam o DMA sem saída nos dois casos pendentes. Reset e substituição
  por BCLR cancelam o evento. A abertura de um v47 antes da primeira
  decodificação reproduz a saída e o snapshot final v57.
  [C399](evidence/ipu-event-restore.json).
  O C400 compara os marcos das rotas comerciais. Na Hydra, a candidata e
  o produto registram 100 na barra do inimigo. O braço de ataque do PCSX2
  registra 96 em seu próprio ponto de parada. Em Prometeu, ambos os runtimes
  voltam ao gameplay e mostram a tela de Rage of the Titans. Quatro replays
  do PCSX2 repetem as 24 capturas, a RAM do EE e as paradas de cada trecho.
  O PCM e a RAM finais divergem nas comparações entre builds nativos.
  Os insumos AOT gerados coincidem por título e os arquivos compilados têm
  hashes diferentes. A referência headless usa saída de áudio nula.
  A integração da candidata segue pendente de equivalência comercial.
  [C400](evidence/ipu-retail-reference-comparison.json).
  Em GoW II, o C378 repete a rota da roldana até a concessão de Rage of the
  Titans em Metal 2×. As contagens do IPU e o cartão coincidem entre os
  builds. As primeiras 14 de 21 capturas coincidem e o PCM diverge.
  A retomada v47 com o IPU ocioso preserva o snapshot final, os ciclos,
  as sete capturas em comum e o sufixo PCM. [C378](evidence/gow2-prometheus-ipu-fifo.json).
  Perfil regional e API OSD moderna completa exigem implementação própria.
- [ ] Homologar campanhas e sessões prolongadas de GoW I/II nas edições
  identificadas, revalidando a progressão após alterações EE.
- [x] Validar o controle físico substituto. DualShock 4 por Bluetooth em
  GoW II no Mac, com painel SDL2, respostas SIO2 e confirmação no jogo.
  [C499](evidence/macos-dualshock4-physical.json).

A comparação local cobre duas rotinas por jogo, com o archive normal próprio
e a mesma entrada original. Uma coincide em todas as 171 palavras/32 MiB
por título; a outra diverge em 13 palavras/oito bytes em GoW I e nove
palavras/seis bytes em GoW II. As diferenças SQRT/DIV entre os modelos
SSE/PS2Float permanecem sem expectativa de hardware para esses novos
operandos. Os critérios globais acima continuam abertos.
[GoW I](evidence/gow1-leaf-state.json) · [GoW II](evidence/gow2-leaf-state.json).

As observações de console publicadas e as execuções de núcleo original são
fontes diferentes. Normalização de clocks, imagens ou bytes para forçar
igualdade não atende ao gate. A [matriz por jogo](compatibility.md) conserva
a homologação parcial e a campanha completa como critérios explícitos.

### M6 — GPU, desempenho e qualidade

- [x] O Metal em 1×/2×/4× conserva a cobertura nativa das bordas fracionárias
  e as lacunas nas cópias 1:1 do GS. As linhas de Hades
  somem no replay em 2×/4×. Janela, AV/FPS e fidelidade ampliada
  continuam com aceite próprio. [Evidência](evidence/gs-sprite-copy-coverage.json).

- [x] Feedback Vulkan C83: conservar configuração de anexos quando o frontend
  dispensa barreiras com fetch. Casos próprios DATE/transparência literais em
  Metal/Vulkan e controle finito de menu GoW I; fidelidade, profundidade,
  segunda passagem alfa e aceite Linux completos continuam abertos.
  [Escopo](evidence/gs-vulkan-feedback.json).

- [x] Fronteira GIF C81: entradas VIF desalinhadas recebem o alinhamento
  SIMD original sem alterar bytes ou decoder. 96 casos em Metal/Linux x86
  traduzido, estados anteriores e regressão 2× dos dois GoWs conferidos;
  cenas Linux e AV/FPS mantêm aceite próprio. [Escopo](evidence/gs-transfer-alignment.json).

- [x] Capacidade de estado nativo C78: teto Metal/Vulkan de 576 MiB com
  limites internos preservados. Casos próprios 1×/4×, resave/continuação
  integrais e recusas conferidos no Mac e Linux ARM64 por software;
  regressão 2× dos GoWs preservada. Máquina inteira grande, jogos Linux e
  aceite AV/FPS continuam abertos. [Escopo](evidence/native-state-capacity.json).
- [x] Histórico ocioso GS5: preservar os dois contadores do VSync anterior,
  com desenho/IMAGE separados em Metal e Vulkan. Retomadas curtas dos dois
  GoWs em 2× conservam estado GS5 inteiro, ciclos, duas imagens amostradas e
  WAV/PCM nas execuções comparáveis. Janela, FPS e campanhas seguem abertos.
  [C71](evidence/gs-idle-frame-history.json).

- [x] Readback direto de oito layouts CT/Z em 1×–4×: 768 recortes,
  RGB5A1/Z literal, máscara de 24 bits e exterior da VRAM inteira.
  Regressão legada preservada; controle de entrada e builder Rust conferidos.
  Crescimento/dirty/aliases e fidelidade de cenas mantêm aceite próprio.
  [Escopo](evidence/gs-native-readback.json).

- [x] Campos CT24/H8 sobre targets CT32: 32 cenários físicos adicionais
  em 1×–4×, com complemento GPU, crescimento, consumidor e FIFO.
  Regressão permanente ampliada para 80 cenários; builder Rust, suíte
  estrita e compatibilidade dos checkpoints conferidos. Targets nativos
  de 16 bits/profundidade e demais aliases mantêm aceite próprio.
  [Escopo](evidence/gs-layout-fields.json).
- [x] Targets CT16/CT16S com nearest em 1×–4×: 16 cenários de IMAGE
  parcial/completa, crescimento de 64 para 128 linhas e cópia para CT32.
  CPU, pixels físicos, encoding de alfa e FIFOs verificados.
  [Escopo](evidence/gs-ct16-growth.json).
- [x] Retomadas C66 em processos novos, nos dois GoWs em 2×: 61/61 imagens
  pós-load, estado final inteiro, ciclos e PCM iguais à continuação.
  Fronteira PCM observada e controle de input conferidos; não é um novo
  save point ou comparação independente de PS2.
  [Escopo](evidence/gs-target-coherence.json).
- [x] Coerência GS/Metal C66: cobertura conservadora, margens sincronizadas
  antes de Map, campos CPU/GPU preservados e descarte por escrita atual.
  Regressão de payload/crescimento em 1×–4×, Flush estrito e replays 2× dos
  GoWs conferidos; demais formatos/interações mantêm aceite próprio.
  [Contrato e limites](evidence/gs-target-coherence.json).

- [x] Build Rust/CMake do GS/Metal com AOT coerente dos dois jogos e teardown
  no owner; componente em 1×/2×/4× e loads reais em 2×.
  [Build](evidence/gs-metal-build.json) · [C48](evidence/video-timing.json).
- [x] Ampliar VU AOT no candidato GS/Metal de GoW I pelo compilador existente:
  408 gravações/507 entradas, conservando as 500 anteriores. Retomadas curtas
  e 601 frames em 2× zeram fallbacks VU1 e preservam estado inteiro, áudio,
  ciclos e imagens amostradas. [C76](evidence/vu-aot-gow1.json).
  Em Atenas, o C419 vincula as 554 entradas geradas em C418. Em Metal 2×,
  o replay contínuo cai de 66.218 chamadas interpretadas para zero com
  estado inteiro, ciclos, PCM, cartão e 43 capturas iguais. A regressão
  da Hydra preserva cinco capturas e o estado original. A série ABBA sem
  captura mede 1,68% a menos de CPU. O binário do ensaio é recuperável
  por delta verificado. O C420 qualifica a atualização de Atenas com
  `compile-vu` no pacote ARM64. O aceite interativo permanece aberto.
  [C419](evidence/gow1-athens-vu-aot.json) ·
  [C420](evidence/macos-athens-vu-package.json).
- [x] Ampliar VU AOT de GoW II no Palace pelo compilador existente: 627
  gravações/704 entradas, preservando todas as 700 funções anteriores. Duas
  grades, elevador, olho do Colosso e transição para Eastern Ramparts em 2×:
  quatro intervalos, controle de input e rota fria pelo menu até o snapshot
  25.740 conservam estado inteiro, PCM, ciclos e 45 capturas pareadas, com
  chamadas VU1 interpretadas de 299 para zero. Não acrescenta save point;
  campanhas, comparação independente e AV/FPS mantêm aceite próprio.
  [Escopo](evidence/vu-aot-gow2.json).
  A revisão EE atual também passa por boot/menu até o combate do piso superior
  (snapshot 31.620): retomada desde 25.740 conserva estado inteiro, ciclos e
  seis capturas, com controle de input. [Retomada](evidence/gow2-ramparts-traversal.json).
- [x] Ampliar VU AOT em GoW II de Fire of Olympus ao tutorial da Górgona.
  `compile-vu` incorpora 293 gravações em estado isolado. No replay frio
  em Metal 2×, 8.249.318 chamadas interpretadas chegam a zero, preservando
  o estado inteiro, PCM, ciclos, cartão e 89 capturas. [C210](evidence/gow2-typhon-vu-aot.json).
- [ ] Ampliar cobertura VU durante progressão e medir o custo no caminho final;
  o aceite observado de AOT não encerra fidelidade, campanhas ou desempenho.
  No ZIP `5e4574b`, o C1035 retoma Hydra e Rhodes em Metal 2× e 4× sem
  janela. Ciclos, contadores do GS, RAM e PCM coincidem entre escalas.
  Rhodes processa 37,35 e 35,75 quadros/s, com 2.298.998 chamadas VU1
  interpretadas em cada escala. O C1037 acrescenta 206 entradas VU1 e
  zera a interpretação nos dois replays de Rhodes. O controle usa os
  mesmos insumos SDL e GS da candidata. A taxa sem janela passa de 36,10
  para 96,25 quadros/s em 2× e de 34,63 para 102,12 em 4×, com igualdade
  de ciclos, GS, RAM e PCM. A adoção no fluxo padrão e o aceite em
  janela seguem abertos. [C1035](evidence/metal-delivery-offscreen-c1035.json) · [C1037](evidence/gow2-rhodes-delivery-vu-c1037.json).
  O C1038 aplica a mesma cobertura em uma extração nova do ZIP ARM64.
  O runner registrado retoma Rhodes de 1× a 4× sem janela, com zero
  chamadas VU1 interpretadas, ciclos, tráfego GIF, RAM e PCM preservados.
  [C1038](evidence/macos-rhodes-native-package-c1038.json).
  O C1069 usa a CLI padrão do ZIP ARM64 `677d06f` para reabrir os dois
  GoWs em 2×, 3× e 4×. Para cada jogo, os três boots sem janela de 1.500
  quadros mantêm ciclos, contadores do GS, RAM e PCM idênticos.
  [C1069](evidence/macos-retail-default-scales-c1069.json).
  O C1075 aplica 130 entradas VU1 da Hydra com `compile-vu` no fluxo
  padrão do mesmo ZIP. O controle e o runner atualizado usam o mesmo
  componente Metal. Os replays em 2× e 4× preservam ciclos, GS, RAM, PCM
  e cartão, com zero interpretação no runner atualizado. A medição em
  janela com esses runners segue aberta.
  [C1075](evidence/gow1-hydra-native-default-vu-aot-c1075.json).
  No C762, a luta junto à placa de Atenas registra 76 chamadas VU1
  interpretadas em Metal 2×. Uma repetição grava um programa VU1
  e conserva o estado final, os ciclos, 17 capturas e o cartão.
  [C762](evidence/gow1-athens-minotaur-lure-c762.json).
  O C763 incorpora esse programa com `compile-vu --native-gs`.
  As 76 chamadas interpretadas caem a zero no mesmo replay 2× sem
  janela. Estado completo, ciclos, contadores do GS, PCM, cartão
  e 17 capturas coincidem. A cadência em janela segue em validação.
  [C763](evidence/gow1-athens-fight-vu-aot-c763.json).
  O C769 incorpora 28 entradas VU1 observadas nos replays de rua do
  C767. Para 14 nomes com gravações diferentes, o recompilador fixado
  gera o mesmo código. Em Metal 2× sem janela, as três sequências
  passam de 408, 1.324 e 5.131 chamadas interpretadas para zero.
  Ciclos, estado salvo, contadores do GS, capturas, PCM e cartões coincidem.
  O replay do combate do C763 também conserva esses resultados.
  [C769](evidence/gow1-athens-street-vu-aot-c769.json).
  Na escadaria de Athens Town Square, o C778 registra 695 e 212
  chamadas interpretadas em duas rotas. As gravações preservam estado,
  ciclos e capturas. O compilador fixado gera o mesmo código para as duas
  variantes de cada uma das 14 entradas. O C780 incorpora essas entradas
  pelo `compile-vu --native-gs` e zera as chamadas interpretadas nas duas
  rotas em Metal 2× sem janela. Estado integral, ciclos, contadores do GS,
  capturas, PCM e cartão coincidem, inclusive no controle do primeiro
  Ciclope. Falta medir o perfil em janela.
  [C778](evidence/gow1-athens-town-square-c778.json) ·
  [C780](evidence/gow1-athens-stair-vu-aot-c780.json).
  No balcão de Atenas, o C788 incorpora duas entradas VU1 gravadas com
  o mesmo conteúdo. O salto frontal passa de uma chamada interpretada
  para zero, e o salto diagonal permanece em zero. Os dois pares em
  Metal 2× preservam o snapshot integral, os ciclos, o GS, as capturas,
  o PCM e o cartão de teste. [C788](evidence/gow1-athens-balcony-vu-aot-c788.json).
  No túnel de Atenas, o C797 registra 1.998 chamadas interpretadas na
  aproximação reta e 7.178 na travessia da segunda grade, em Metal 2×
  sem janela. O C800 incorpora 14 entradas VU1 ao perfil C788. Ao repetir
  cinco trechos do túnel, as 43.549 chamadas interpretadas caem a zero.
  Os seis pares, incluindo o controle sem interpretação, preservam estado,
  ciclos, GS, imagens, PCM e cartão. Em três medições sem captura por perfil,
  a mediana de CPU na abertura da segunda grade cai de 4,85 s para 4,31 s.
  O desempenho em janela segue aberto.
  [C797](evidence/gow1-athens-tunnel-passage-c797.json) · [C800](evidence/gow1-athens-tunnel-vu-aot-c800.json).
  Em Lahkesis, o C856 recompila nove entradas da VU1 pelo `compile-vu --native-gs`.
  De 201 chamadas interpretadas, o replay de 3.600 quadros em Metal 2× passa
  a zero. Ciclos, GS, estado integral, cartão, PCM e três capturas coincidem.
  A cadência em janela segue em validação. [C856](evidence/gow2-lahkesis-vu-aot-c856.json).
  Nos telhados, o C799 registra 10.767 chamadas interpretadas no salto
  que cruza o vão, usando o perfil C788. O checkpoint após confirmar o
  tutorial permite repetir o trecho com o perfil ampliado.
  [C799](evidence/gow1-athens-rooftops-c799.json).
  No C803, o runner preservado do C800 repete o segundo salto e a subida
  seguinte do C802. As 31.746 chamadas interpretadas dos dois trechos
  caem a zero. Estado, ciclos, contadores do GS, capturas, PCM e cartão
  coincidem em Metal 2× sem janela. [C803](evidence/gow1-athens-rooftop-profile-c803.json).
  No C887/C888, a CLI acrescenta duas entradas VU1 ao perfil local de
  GoW I. As 24 chamadas interpretadas da estrada caem a zero em Metal 2×
  sem janela. O salto de controle mantém zero. Estado integral, ciclos,
  contadores do GS, capturas, PCM e cartão coincidem nos dois replays.
  [C888](evidence/gow1-athens-east-road-vu-aot-c888.json).
  Na sala de Zeus, o C952 registra 21 entradas VU1 em três replays
  de GoW I em Metal 2× sem janela. O perfil C888 já cobre duas delas.
  Em relação à base C808, as contagens de chamadas interpretadas vão de
  32, 19.536 e 9.576 para 32, 16.728 e 8.184 no C888. Os estados,
  ciclos, contadores do GS, capturas amostradas, PCM e cartão coincidem.
  [C952](evidence/gow1-athens-zeus-vu-record-c952.json).
  O C953 usa `compile-vu --native-gs` para ampliar o perfil local de
  515 para 534 entradas. As 29.144 chamadas interpretadas da base C808
  caem a zero nos três replays. Os estados integrais, ciclos, contadores
  do GS, 26 capturas amostradas, PCM e cartão coincidem com a base.
  O desempenho sustentado e o áudio em janela permanecem em validação.
  [C953](evidence/gow1-athens-zeus-vu-aot-c953.json).
  O C1101 amplia o perfil C953 de 534 para 548 entradas VU1. No replay
  de 940 quadros do salão das harpias em Metal 2× sem janela, as
  13.174 chamadas interpretadas caem a zero. Estado integral, ciclos,
  contadores GS, capturas amostradas, PCM e cartão coincidem.
  [C1101](evidence/gow1-athens-harpy-hall-vu-aot-c1101.json).
  O C681 recompila 18 programas da Hydra com `compile-vu --native-gs`
  pela CLI do ZIP Metal `7d01324`. No replay C679 de 5.460 quadros em
  Metal 2× sem janela, as 51.204 chamadas interpretadas caem a zero.
  Ciclos, seis capturas, estado integral, PCM e cartão permanecem iguais.
  A medição em janela com o perfil ampliado segue aberta.
  [C681](evidence/gow1-hydra-long-route-aot-c681.json).
  No C683, o mesmo percurso em escala interna 4× parte do checkpoint próprio
  de 2048×1792. As chamadas VU1 interpretadas caem de 51.204 para zero. Ciclos,
  contadores do GS, estado, PCM, cartão e seis capturas coincidem. A apresentação
  UHD sustentada e a escuta ainda exigem a rodada em janela.
  [C683](evidence/gow1-hydra-4x-aot-c683.json).
  Em Lahkesis, `bae1ffe` executa 1.440 quadros de combate em Metal 2× sem
  janela, com 2.185.480 chamadas VU1 interpretadas. A repetição grava 285
  chaves e preserva estado final, sete capturas, ciclos e cartão.
  [C629](evidence/gow2-lahkesis-release-guards-c629.json).
  O C631 recompila as 285 chaves e zera as chamadas interpretadas no
  combate e no controle sem ataques. O estado de combate e as capturas
  conferem com C629. O PCM coincide com uma nova execução do runner
  original. Em quatro replays de 480 quadros sem janela, o tempo médio de
  CPU cai de 17,33 s para 4,76 s. A medição em janela tem
  aceite próprio. [C631](evidence/gow2-lahkesis-vu-aot-c631.json).
  No C697, `compile-vu` recompila 349 programas da travessia dos
  corcéis no perfil `bae1ffe`. No replay Metal 2× sem janela, as chamadas
  interpretadas caem de 1.440.400 a zero. Ciclos, seis capturas, PCM e
  cartão conferem. O checkpoint difere em dois bytes nos registradores
  MAC e STATUS da VU1. Forçar o interpretador no binário ampliado
  reproduz o estado integral de referência. A equivalência e o desempenho
  em janela seguem abertos. [C697](evidence/gow2-steeds-vu-aot-c697.json).
  No C699, a atualização do runtime conserva MAC e STATUS da VU1 e
  transporta o pipeline nos saltos internos. Os 495 quadros dos corcéis
  passam com zero chamadas interpretadas no AOT e com estado integral,
  ciclos, seis capturas e PCM iguais ao interpretador. O cartão permanece
  intacto. A cadência e o áudio em janela têm aceite próprio para esse
  perfil. [C699](evidence/vu1-mac-status-c699.json).
  No C726, `compile-vu` incorpora 26 programas gravados na primeira onda
  de minotauros de Teseu. Em duas rodadas de 480 quadros por perfil, em
  Metal 2× sem janela, as chamadas interpretadas caem de 17.445 a zero e
  o tempo médio de CPU de 15,94 s para 14,65 s. O estado integral, os
  ciclos, o PCM, as seis capturas, os contadores do GS e o cartão conferem.
  O aceite em janela continua aberto. [C726](evidence/gow2-theseus-vu-aot-c726.json).
  O C632 compara os runners em janela Metal 2× durante 1.440 quadros de
  combate. Com saída 1920×1440, a cadência medida sobe de 24,27 para 59,96
  apresentações/s. O CoreAudio passa de 264 faltas de amostras a zero.
  A escuta e as transições de janela seguem abertas.
  [C632](evidence/gow2-lahkesis-metal-window-c632.json).
  Na mão do Titã, o C604 acrescenta um programa via `compile-vu` da CLI
  C590. Os seis replays passam de 923 chamadas interpretadas a zero e
  preservam estados integrais, 69 capturas, ciclos, PCM e cartões.
  [C604](evidence/gow2-pegasus-contact-vu-c604.json).
  No início do combate aéreo, o C608 acrescenta um programa ao perfil C604
  e zera 984 chamadas interpretadas em três replays de 360 quadros. Os
  pares conservam estados integrais, 30 capturas, ciclos, PCM e cartões.
  [C608](evidence/gow2-pegasus-combat-vu-c608.json).
  Na rota do corvo ao cavaleiro, o C610 recompila cinco programas VU1.
  O processo único de 4.856 quadros e quatro replays de controle passam
  de 6.049 chamadas interpretadas a zero. Estado integral, PCM, ciclos,
  81 capturas no conjunto e cartões coincidem antes e depois por replay.
  [C610](evidence/gow2-pegasus-wave-vu-c610.json).
  O C611 usa o mesmo runner e registra zero chamadas interpretadas de
  VU1 nos 29 replays Metal sem janela, incluindo as rotas que passam pelos
  grifos e pelo segundo corvo. [C611](evidence/gow2-pegasus-griffins-c611.json).
  O C613 usa `compile-vu` em uma cópia do perfil C610. Na chegada do
  Dark Rider, no duelo e na perseguição, 34 novas gravações eliminam
  137.396 chamadas interpretadas em quatro replays. Estado, PCM, ciclos,
  91 capturas e cartões coincidem dentro de cada par. Em 30 chaves com
  imagens distintas da memória VU1, a rotina fixada do runtime confirma
  os mesmos endereços e bytes alcançáveis desde a entrada.
  [C613](evidence/gow2-dark-rider-vu-c613.json).
  O runner do C210 também carrega o slot 7 em Metal 2× sem janela. Na mesma
  sequência de 2.700 quadros, as chamadas interpretadas passam de 1.608.578
  a zero e as saídas coincidem. [C217](evidence/gow2-typhon-slot7-vu-aot.json).
  No replay da Hydra de GoW I, o SDK acrescenta quatorze gravações à
  VU1. O C524 zera 44.880 chamadas interpretadas e preserva estado completo,
  PCM, ciclos, cartão e quatro capturas. [C524](evidence/metal-hydra-vu-window-span.json).
  Na Fortaleza de GoW I, sete blocos VU1 ampliam a tabela de 522 para 529
  entradas. Os replays sem janela em Metal 2× zeram 172 chamadas na descida
  e 6.960 na estátua, preservando estado, ciclos, contadores do GS, PCM,
  cartão e 37 capturas. [C546](evidence/gow1-athens-fortress-statue.json).
  Na entrada de Typhon's Cavern após o baú, 14 novas gravações ampliam o
  conjunto do C210 para 307 e zeram 107 chamadas interpretadas. O replay de 520
  quadros e o controle desde o boot do slot 7 preservam estado inteiro,
  PCM, ciclos, cartão e 62 capturas em Metal 2× sem janela.
  [C221](evidence/gow2-typhon-cavern-vu-aot.json).
  A revisão `3d972fa` carrega o snapshot antigo após o refresh e repete
  os 520 quadros com estado, PCM, ciclos, cartão e 26 capturas idênticos.
  [C242](evidence/gow2-typhon-cavern-refresh.json).
  Antes e depois da gravação do slot 8, `compile-vu` amplia o conjunto de
  387 para 410 gravações. Os replays de 9.528 e 420 quadros em Metal 2×
  passam de 7.562 e 786 chamadas interpretadas de VU1 a zero. Estado
  inteiro, PCM, cartão, ciclos e as 33 capturas coincidem nos pares.
  [C272](evidence/gow2-typhon-post-bane-vu-aot.json).
  Após Prometeu, as mesmas 23 gravações entram no runtime com a correção
  DMA pelo `compile-vu` da CLI extraída do ZIP C295. Elas cobrem os 19
  programas observados segundo as instruções alcançáveis de cada entrada.
  O replay de 1.708 quadros em Metal 2× passa de 10.808 chamadas
  interpretadas a zero e repete as nove capturas, o snapshot inteiro, os
  ciclos e o cartão. [C300](evidence/gow2-post-prometheus-rage.json).
  A ponte de Eastern Ramparts acrescenta um programa pelo compilador
  existente: 628 gravações/705 funções, preservando as 704 anteriores.
  Dois pares em 2× conservam estado/PCM/ciclos/imagem/card, com VU 59→0 no
  positivo e controle sem R1. A arena acrescenta três entradas, chegando a
  631 gravações e 708 funções. Duas rotas conservam estado inteiro, PCM,
  ciclos, imagem e card, com chamadas interpretadas de 753 e 853 para zero.
  [Ponte](evidence/gow2-eastern-behavior.json) · [Arena](evidence/vu-aot-gow2.json).
  Na sala dos guardas, o fluxo incremental direto acrescenta 24 gravações
  e passa de 597 a 623 funções VU. Os três pares em 2× zeram 64.892, 35.917
  e 3.136 chamadas interpretadas de VU1, com estado inteiro, PCM, ciclos, capturas
  e cards iguais em cada par. A CLI do ZIP reabre o build pelo cache.
  [Sala dos guardas](evidence/gow2-guard-vu-aot.json).
  A compilação dos 58 programas do voo de Rhodes também cobre os 48.676
  quadros até The Hand Cavern em 2×. As chamadas interpretadas passam de
  2.259.945 a zero. Ciclos, PCM e 202 capturas coincidem. O novo save
  carrega pelo menu. O cartão difere em dez bytes de horário e ECC. Os
  mesmos 26 offsets do snapshot variam no controle com o build base.
  [The Hand Cavern](evidence/gow2-hand-cavern-vu.json).
  A rota contínua do slot 5 até o pátio nevado acrescenta 24 gravações VU
  ao arquivo de 590. A CLI recém-compilada confirma zero chamadas
  interpretadas em 10.951 quadros, antes 53.299. Ciclos, estado final, PCM,
  cartão e as 181 capturas coincidem. A CLI anterior às correções EFU
  produz diferenças e fica excluída da qualificação.
  [Pátio nevado](evidence/gow2-snow-yard.json).
  O candidato GoW I conserva as 435 gravações e acrescenta 26. As duas rotas
  2× do convés zeram 50.894 e 75.072 chamadas interpretadas, com igualdade
  de estado, PCM, ciclos, imagens e card. [GoW I](evidence/gow1-archer-deck.json).
  Na rota ampliada por Poseidon, o candidato com 514 gravações zera 390.743
  chamadas interpretadas antes do save em The Hydra Attacks. Estado inteiro,
  PCM, ciclos, dez capturas e card coincidem. O mesmo candidato zera 14.501
  chamadas na carga do slot 4 pelo menu, com estado inteiro, PCM, ciclos,
  26 capturas e card iguais. [VU](evidence/gow1-vu-poseidon.json).
  Em Atenas, a CLI acrescenta 27 gravações. Nos dois pares de replay em
  Metal 2× sem janela, as chamadas interpretadas caem de 64.224 e 25.459
  a zero. Estado, ciclos, PCM, cartão e contadores do GS coincidem em
  cada par, assim como as 13 capturas ao todo.
  [Atenas](evidence/gow1-athens-vu-aot-c750.json).
  Na ponte de Suicide Bluff, a CLI do ZIP C1150 acrescenta um programa
  VU1. O replay Metal 2× sem janela passa de 26 chamadas interpretadas
  a zero. Os 454 quadros conservam ciclos, estado, cartão e cinco capturas.
  [C1183](evidence/gow1-suicide-bluff-metal-vu-aot-c1183.json).
  No retorno ao deserto após a primeira alma, o C1221 registra 400 chamadas
  interpretadas e sete programas VU1. A gravação preserva os hashes do
  estado e da captura. [C1221](evidence/gow1-desert-second-siren-ambush-c1221.json).
  O C1222 recompila os sete programas pela CLI atual. Em 420 quadros
  sem janela, com o VIF corrigido nos dois perfis, as chamadas interpretadas
  caem de 400 a zero. Estado, ciclos, RAM do EE, PCM, cartão e as três
  imagens coincidem. [C1222](evidence/gow1-desert-metal-vu-aot-c1222.json).
- [x] Preservar a superfície GS/Metal durante suspensão temporária, evitando
  detach/attach a cada transição. Teste com `NSView` sem janela conserva
  camada e desenhos/VRAM enquanto a fila principal espera. O teste cobre
  resize e primeiro quadro após restaurar em 1×/2×/4×.
  Retomadas curtas 2× dos GoWs, sem janela, conservam estado completo,
  PCM, ciclos e imagens. A validação interativa abaixo permanece aberta.
  [Mecanismo](evidence/metal-surface-lifecycle.json) · [Jogos](evidence/metal-surface-games.json).
- [ ] Validar o aplicativo atual em 2× nos dois títulos com foco, áudio real
  e transições de janela; confirmar recuperação de minimização/fullscreen.
  As medições dos dois títulos estão preparadas. [Controles](evidence/metal-attended-preparation.json).
  O ensaio conjunto Metal/SDL dummy conserva PCM sob suspensão em 1×/2×/4×.
  O controle de pausa exige medir a cadência do callback, além de underruns.
  [C224](evidence/metal-surface-audio-callback.json).
  Em GoW II 2×, o C520 mede os callbacks do CoreAudio durante tela cheia e minimização.
  Na tentativa de alternar aplicativos, a janela permanece em segundo plano.
  [C520](evidence/metal-window-audio-live.json).
  O C521 confirma as perdas e os retornos de foco em GoW II de 1× a 4×,
  com zero faltas no CoreAudio. A escuta segue aberta. [C521](evidence/metal-rhodes-live-scales.json).
  O C523 faz o controle de foco, tela cheia e minimizar/restaurar em
  GoW I 2× com zero faltas no CoreAudio. O teste usa um bundle de diagnóstico.
  [C523](evidence/metal-hydra-window-focus.json).
  O C534 confirma foco, tela cheia do macOS, minimizar/restaurar e F11 nos
  runners gerados pelo ZIP `4890034`. Quatro rodadas na saída integrada
  registram zero faltas na fila de áudio. [C534](evidence/metal-package-window-coreaudio.json).
  No C537, os dois jogos voltam a apresentar quadros após cada retorno e
  registram zero faltas no CoreAudio. A escuta permanece pendente.
  [C537](evidence/metal-package-presentation.json).
  Em Lahkesis, o C633 confirma as transições de foco, tela cheia e
  minimização do C631 com escala interna 2×. O CoreAudio registra zero
  faltas. Uma rodada separada em janela UHD apresenta 59,95 quadros/s por
  20,93 s. A escuta acompanhada segue aberta.
  [C633](evidence/gow2-lahkesis-metal-transitions-c633.json).
  Na Hydra em GoW I, o C634 confirma as seis transições do runner
  `bae1ffe`. O CoreAudio registra 67 faltas em foco contínuo e 114 na
  rodada com transições. Cada rodada executa 312.604 chamadas VU1
  interpretadas. O replay sem janela grava as 112 chaves ausentes para
  recompilação e reteste. [C634](evidence/gow1-hydra-metal-transitions-c634.json).
  O C635 recompila essas chaves e repete o mesmo checkpoint em Metal 2×.
  O controle em foco contínuo apresenta 59,74 quadros/s, e o CoreAudio
  registra zero faltas nesse controle e na rodada com as seis transições.
  A tela cheia em 4480×2520 mede 55,69 quadros/s numa amostra de 3,02 s.
  Aceite sustentado e escuta acompanhada seguem abertos.
  [C635](evidence/gow1-hydra-vu-aot-c635.json).
  O C636 cobre o mesmo trecho em 1× a 4× em janela. Em 4× e saída UHD,
  mede 59,68 apresentações/s e p99 de 16,67 ms. Em tela cheia nativa de
  4480×2520, mede 56,62 em 2× e 55,72 em 4×, com p99 de 33,33 ms nas
  duas rodadas. O CoreAudio registra zero faltas nas sete rodadas.
  [C636](evidence/gow1-hydra-metal-scale-c636.json).
  O C637 repete o mesmo trecho em 2× e isola o modo de envio em tela cheia.
  O p99 fica em 33,33 ms com os dois modos. O p50 de aquisição de
  `nextDrawable` sobe de 6,99 ms em janela para 13,96–14,49 ms em tela
  cheia. A causa dos intervalos longos entre apresentações segue em aberto.
  [C637](evidence/gow1-hydra-fullscreen-drawable-c637.json).
  O C638 registra 242 tentativas sem drawable que esgotam o limite de
  8 ms do GS nos trechos estáveis em foco em tela cheia. Em 213 casos, o
  worker retorna até 4 ms depois do registro da expiração. O pedido
  antecipado em `BeginPresent` mantém p99 de 33,33 ms no ensaio.
  [C638](evidence/gow1-hydra-fullscreen-prefetch-c638.json).
  O C640 confere detach, suspensão e resize com esperas de 8 e 13 ms
  no fixture ARM64. Com o worker programado para 12 ms, o primeiro
  `take()` recebe 4/12 drawables em 8 ms e 12/12 em 13 ms. O tempo
  efetivo pode passar do valor nominal.
  [C640](evidence/metal-drawable-wait-fixture-c640.json).
  O C639 testa a espera de 13 ms no replay da Hydra, em Metal 2× e
  tela cheia nativa. As duas rodadas de 13 ms medem 59,45–59,70
  apresentações/s e p99 de 16,67 ms. As duas de 8 ms medem
  57,87–58,66 apresentações/s e p99 de 33,33 ms. O CoreAudio
  registra zero faltas nas cinco rodadas.
  [C639](evidence/gow1-hydra-fullscreen-wait-c639.json).
  C641 e C642 confirmam os estados das seis ações de janela por rodada
  em GoW I/II com esperas de 8 e 13 ms. As quatro rodadas em Metal 2×
  registram zero faltas no CoreAudio. Em GoW II a 13 ms, a ação
  roteirizada encontra o jogo já fora de foco.
  [C641/C642](evidence/metal-drawable-wait-transitions-c642.json).
  O C643 repete GoW II com a ordem invertida e o foco confirmado.
  No trecho estável em tela cheia, 13 ms mede 60 apresentações/s
  e zero expirações, e 8 ms mede 53,04 apresentações/s e 21 expirações.
  A sessão de 13 ms registra uma falta no CoreAudio. A adoção da
  candidata exige localizar a falta na linha do tempo, validar a
  escuta e conferir o pacote. [C643](evidence/gow2-lahkesis-controlled-focus-c643.json).
  O C644 confirma a captura dos 1.127 callbacks de cada rodada
  completa. Ambas registram zero faltas. Uma perda de foco fora do
  roteiro na de 8 ms invalida o pareamento. A falta do C643 segue
  aberta para reprodução em uma sessão instrumentada mais longa.
  [C644](evidence/gow2-lahkesis-audio-timeline-c644.json).
  O C645 para antes de confirmar as transições e registra uma falta
  em janela cerca de 597 ms após o primeiro callback. O C646 reproduz
  o episódio em uma das duas partidas a 13 ms. As duas de 8 ms
  registram zero faltas. Os dois episódios instrumentados coincidem
  com chamadas de 74–76 ms a `post_present`. Falta localizar a operação
  que prolonga a chamada e validar as transições e a escuta no pacote.
  [C645/C646](evidence/gow2-lahkesis-startup-audio-c646.json).
  O C648 mede um intervalo de 66,67 ms entre quadros exibidos
  em ambos os episódios. Cada chamada de `post_present` contém
  uma aquisição bem-sucedida e zero expirações do handoff registradas.
  [C648](evidence/gow2-lahkesis-drawable-gap-c648.json).
  O C660 mede 4.510 callbacks sem faltas em seis aberturas e duas
  rodadas com transições. Em uma abertura a 13 ms, a espera de 69,93 ms
  em `post_present` concentra 69,84 ms entre o envio e o início do
  consumidor. O C661 repete o episódio na mesma sequência de pedidos.
  Oito transferências GIF cobrem 68,57 dos 68,66 ms dessa espera e somam
  1,09 ms de CPU na thread.
  [C660/C661](evidence/gow2-lahkesis-render-queue-c660-c661.json).
  O C662 localiza 68,60 dos 68,945 ms antes do consumidor em 16 chamadas
  síncronas de especialização de shaders e criação de pipelines Metal.
  Seis aberturas somam 2.256 callbacks sem faltas.
  [C662](evidence/gow2-lahkesis-metal-compiler-c662.json).
  O C664 antecipa 67 pipelines do GS em um replay de 480 quadros a 2×.
  Os dois controles criam essas variantes durante o desenho. Com aquecimento,
  o cache em memória atende todos os seletores instrumentados. O estado no
  quadro 5810 é idêntico nas três rodadas.
  [C664](evidence/gow2-lahkesis-metal-warmup-c664.json).
  O C665 valida descoberta, reabertura e recuperação do perfil pela CLI
  nativa no Mac. O C666 confirma o efeito nos replays sem janela dos dois
  GoWs em 2×. Hydra e Lahkesis antecipam 37 e 67 pipelines com estado,
  PCM e imagem amostrada idênticos ao runner anterior. A integração no
  pacote e a escuta nas transições seguem abertas.
  [C665/C666](evidence/gs-metal-launcher-profile-c665-c666.json).
  No C667, duas rodadas em Lahkesis a 2× confirmam seis transições AppKit
  por rodada e somam 2.254 callbacks do CoreAudio integrado sem faltas.
  O perfil antecipa 67 das 77 variantes usadas. As dez adicionais são
  criadas durante o desenho. A escuta acompanhada, o desempenho sustentado
  e o aceite do pacote final continuam em validação.
  [C667](evidence/gow2-lahkesis-metal-coreaudio-c667.json).
  No C818, os runners com a correção CRT fazem as seis transições em
  Metal 2× nos dois jogos. GoW I registra zero faltas. Em GoW II a
  primeira rodada registra uma falta, e o controle em janela fixa
  e a repetição registram zero com os mesmos ciclos e contadores GS.
  A escuta e a localização temporal da falta seguem abertas.
  [C818](evidence/metal-crt-coreaudio-transitions-c818.json).
  O C819 mede o callback e a entrega de amostras em GoW II no mesmo
  relógio. Uma pré-rodada registra falta após perda de foco imprevista,
  durante uma chamada a `post_present`. Um controle em foco e duas rodadas
  com as seis transições somam 3.942 callbacks sem faltas. A localização
  da falta do C818 e a escuta na revisão de entrega seguem abertas.
  [C819](evidence/gow2-crt-coreaudio-callback-timeline-c819.json).
  Na pré-rodada do C819, o C824 cruza os relógios já gravados. A falta de
  96 quadros PCM estéreo ocorre num intervalo de 87,27 ms entre aquisições
  bem-sucedidas de drawable e de 83,33 ms entre quadros exibidos. Os
  intervalos se sobrepõem a `post_present` e a origem da espera segue aberta.
  [C824](evidence/gow2-crt-coreaudio-drawable-c824.json).
  O C825 usa o mesmo runner de diagnóstico em quatro rodadas com trocas de
  janela em Metal 2×. Os dois controles frios criam 80 pipelines durante
  o replay. As duas rodadas com o perfil preparam os pipelines na abertura
  e registram zero criações durante o replay. A primeira rodada fria
  registra uma falta de 96 quadros PCM durante `post_present`, sem uma
  chamada a `nextDrawable` em andamento naquele instante. As outras
  três rodadas registram zero faltas.
  [C825](evidence/gow2-metal-pipeline-coreaudio-c825.json).
  O C850 reproduz a falta de 96 quadros PCM. No ensaio compilado, retornar
  com um bloco reduz de 3.168 a 2.144 os quadros preenchidos durante a falta. Na
  reprodução dos 20 traços, os critérios de um e dois blocos elevam
  os underruns de 85 a 121 e 101, respectivamente. A validação reprova
  a adoção dessas políticas.
  [C850](evidence/macos-audio-short-gap-recovery-c850.json).
  O C847 instrumenta nove operações do Metal no mesmo relógio usado pelo
  runtime. O controle em 2× repete os mesmos ciclos e contadores do GS ao
  longo de 240 quadros sem janela. As transições com áudio real seguem
  abertas. [C847](evidence/gow2-metal-phase-instrumentation-c847.json).
  O C855 registra 2.816 callbacks CoreAudio sem falta de amostras. A sonda
  rejeita o identificador do aplicativo de teste e a coleta de drawables
  fica vazia. Em C858, o teste isolado confirma o filtro com o identificador
  corrigido. O ensaio em janela exige uma janela observada e callbacks de
  apresentação. Transições e escuta seguem em validação.
  [C858](evidence/macos-metal-window-observer-c858.json).
  O C863 cruza as seis mudanças de janela com os callbacks CoreAudio e os
  quadros exibidos. A reanálise confere as quatro rodadas C825, conserva
  a falta da primeira rodada fria e registra cobertura incompleta no C855.
  A escuta na revisão de entrega segue aberta.
  [C863](evidence/macos-transition-coverage-c863.json).
  O C1135 elimina a espera repetida do GS por um drawable invalidado
  durante suspensão ou resize. O teste mantém o pedido antigo bloqueado
  e confere a aquisição serial e o descarte do resultado antigo. A
  superfície de teste reproduz os snapshots de 1×, 2× e 4×. Hydra e
  Rhodes repetem 8.100 quadros em Metal 2× sem janela com o mesmo estado
  final e PCM do C1130.
  [C1135](evidence/metal-stale-drawable-wait-c1135.json).
  O C1151 confirma perda e retorno de foco, tela cheia e restauração em
  Metal 2× com os executáveis do ZIP ARM64 C1150. Por jogo, a fila de
  áudio registra 2.488 callbacks do runtime e zero faltas. O intervalo
  máximo medido na fila CoreAudio fica abaixo de 21,63 ms. Após restaurar,
  o primeiro quadro aparece em 73,9 ms em GoW I e 124,4 ms em GoW II,
  contados após a confirmação do AppKit. Em tela cheia de 4480×2520, os trechos
  medem 53,82 e 60,00 apresentações/s por 6,15 e 5,37 s. A escuta e a
  cadência sustentada em tela cheia seguem abertas.
  [C1151](evidence/macos-metal-window-coreaudio-c1151.json).
  A reanálise C1189 localiza 29 dos 38 intervalos de dois períodos de
  GoW I na segunda metade da amostra estável em tela cheia. O recibo
  confere o ZIP, os estados e os cartões preservados para um novo ensaio.
  [C1189](evidence/macos-fullscreen-trace-recheck-c1189.json).
  O C1191 recompila os dois runners pelo ZIP e verifica a retomada dos
  checkpoints após remover os intermediários da área de teste. Cada
  retomada conserva cartão, ciclos e 121 quadros em Metal 2× sem janela.
  [C1191](evidence/macos-package-window-runners-restore-c1191.json).
  O C1193 mede 57,26 e 57,64 apresentações/s em tela cheia a 2× e
  4480×2520, por 48,23 s em cada jogo. Persistem intervalos de dois
  períodos do monitor, com p99 de 33,33 ms. O CoreAudio integrado
  registra zero faltas. A meta de 60 FPS sustentados e a escuta
  acompanhada seguem abertas. [C1193](evidence/macos-metal-sustained-fullscreen-c1193.json).
  Os runners de diagnóstico C1196 alternam entre 8 e 13 ms de espera pelo
  drawable. Ambos reproduzem os checkpoints em 2× sem janela com os mesmos
  ciclos e cartões. A comparação ao vivo exige a VM Windows desligada. [C1196](evidence/macos-metal-drawable-wait-preparation-c1196.json).
  O C1212 compara os dois tempos de espera em tela cheia a 2× nos dois
  jogos. Com 13 ms, a taxa sobe para 59,32–59,52 apresentações/s, com
  zero faltas no CoreAudio em todas as rodadas. Um intervalo de 83,33 ms
  em GoW I mantém abertos a cadência de 60 FPS e o aceite de produção.
  [C1212](evidence/macos-metal-drawable-wait-live-c1212.json).
  O C1239 confirma que o próximo drawable exibido já estava adquirido
  no primeiro refresh esperado a 60 Hz nos 114 intervalos tardios da candidata.
  Falta medir o envio e a conclusão do comando desse drawable.
  [C1239](evidence/macos-fullscreen-drawable-phase-c1239.json).
  O C1242 liga o comando ao mesmo drawable em 3.591 apresentações.
  Na rodada em janela, o comando do próximo drawable já havia terminado
  na GPU nos quatro intervalos longos. Tela cheia em foco e escuta mantêm aceite
  próprio. [C1242](evidence/macos-metal-present-command-phase-c1242.json).
  O C1246 confirma foco e tela cheia em GoW I a 2×. A amostra de 48,23 s
  mede 59,67 apresentações/s, com zero faltas de amostras no CoreAudio.
  Nos 16 intervalos de dois períodos, o comando do próximo drawable
  já havia terminado antes do primeiro refresh esperado.
  [C1246](evidence/macos-metal-focused-command-phase-c1246.json).
  Em GoW II, o C1247 confirma foco e tela cheia em Metal 2×. O teste
  mede 59,42 apresentações/s em 48,23 s e zero faltas no CoreAudio.
  O comando do próximo drawable já havia terminado nos 28 intervalos
  de dois períodos. A escuta e a causa dos atrasos seguem em aberto.
  [C1247](evidence/macos-metal-rhodes-focused-command-phase-c1247.json).
  Nos dois rastros, a reanálise C1249 encontra cerca de 16,7 ms entre
  a aquisição e `presentDrawable:` nos intervalos de dois períodos,
  pela mediana de cada jogo. O momento da entrega à thread gráfica e
  a causa da espera seguem em aberto.
  [C1249](evidence/macos-metal-drawable-bind-timing-c1249.json).
  Em GoW II, o C1250 mede 16,856 ms de mediana da aquisição à rotulagem
  do encoder `Present` nos intervalos de dois períodos. Da rotulagem
  a `presentDrawable:`, a mediana é 0,004 ms nos dois grupos.
  [C1250](evidence/macos-metal-present-encoder-phase-c1250.json).
  Nos 19 intervalos longos do C1251 em GoW II, o drawable já estava
  adquirido havia 17,166 ms na mediana ao entrar em `BeginPresent`.
  A chamada `take` leva até 0,333 µs nesses intervalos. O envio do frame,
  a fila do GS e o escalonamento antes dessa entrada seguem em estudo.
  [C1251](evidence/macos-metal-drawable-handoff-phase-c1251.json).
  O C1252 liga o mesmo frame às filas EE → VU → GS. Em 27 dos 28
  intervalos longos, `CAMetalLayer.nextDrawable` já havia retornado
  quando o EE enviou o frame. O intervalo de 50 ms registra 58,186 ms entre
  o envio no EE e o repasse pela VU. [C1252](evidence/macos-metal-present-queue-phase-c1252.json).
  O C1256 compara callbacks de 1.024 e 512 quadros de áudio com o mesmo
  runner reconstruído. Em 512, a taxa sobe de 59,52 para 59,73 apresentações/s.
  Dois intervalos de cinco períodos do monitor, com máximo de 83,336 ms,
  e 84 chamadas VU1 interpretadas deixam essa
  candidata fora do aceite. Os contadores de áudio registram zero faltas nas
  duas rodadas. [C1256](evidence/macos-metal-coreaudio-period-pair-c1256.json).
  O C1260 confirma seis transições de janela por jogo em Metal 2×,
  com 2.488 callbacks do runtime e zero faltas em cada sessão. Após entrar
  em tela cheia de 4480×2520, os trechos de cerca de cinco segundos medem
  60,00 apresentações/s em GoW I e 55,46 em GoW II. Escuta e cadência
  sustentada seguem em aceite. [C1260](evidence/macos-arm64-retail-save-reopens-c1260.json).
  Em Rhodes a 2×, o C1268 compara dois pares em ordens opostas. Os
  intervalos de apresentação acima de um período caem de 31 e 26 no
  controle para 3 em cada rodada da candidata. As quatro rodadas chegam
  ao quadro 6.001 com os mesmos ciclos e contadores do GS e sem faltas
  de áudio. Uma rodada da candidata ainda tem um intervalo de 83,33 ms,
  com 56,54 ms do envio pelo EE ao repasse pela VU. A promoção depende do
  diagnóstico dessa cauda e dos aceites do pacote. [C1268](evidence/macos-metal-coreaudio-pacing-c1268.json).
  Em duas repetições da candidata a 2× em Rhodes, o C1269 mede 59,90 e
  59,96 apresentações/s, com intervalo máximo de 33,33 ms. Nos sete
  intervalos acima de um período, o repasse EE→VU leva até 6,78 ms. O
  par de transições confirma perda e retorno de foco, entrada e saída da
  tela cheia, minimização e restauração com 2.488 callbacks do runtime e
  zero faltas por modo. A origem da pausa de 83,33 ms e o aceite por escuta
  no pacote de entrega seguem abertos. [C1269](evidence/macos-metal-vu-relay-trace-c1269.json).
  O C1270 leva o relógio de áudio ao host Metal no ZIP macOS local.
  A CLI extraída gera os executáveis usados nas medições e reabre GoW I
  e II em 1× e 2×. Nos dois jogos, o executável confirma a seleção pelo callback
  SDL no CoreAudio e completa as seis transições do AppKit com zero faltas.
  Em tela cheia de 4480×2520, o Metal 2× mede 59,96 apresentações/s em
  GoW I e 59,94 em GoW II durante 48,23 s por jogo. O intervalo máximo
  é 33,33 ms e cada rodada registra zero faltas. A escuta e a qualificação
  da revisão de entrega seguem pendentes.
  [C1270](evidence/macos-metal-package-pacing-c1270.json).
  No C1154, em 4× e saída de 3840×2160 em janela, o ZIP C1150
  sustenta 59,90 apresentações/s por 48,67 s em GoW I e 59,93
  por 40,58 s em GoW II, nos trechos em foco. O p99 é 16,67 ms
  e cada rodada registra 2.347 callbacks CoreAudio sem faltas e
  zero chamadas VU1 interpretadas. [C1154](evidence/macos-metal-current-uhd-c1154.json).
  O C679 mede 5.460 quadros de GoW I entre o altar e o combate da Hydra.
  Em janela de 1920×1440, 1× e 3× mantêm 59,94 e 59,72 apresentações/s
  por cerca de 86 s em foco. As janelas 2× e 4× produzem amostras mais
  curtas após perda de foco. O traço 4× com saída 3840×2160 registra 94
  apresentações. A perda de foco ocorre durante o aquecimento.
  As cinco execuções chegam ao limite de quadros e somam 21.355 callbacks
  CoreAudio sem faltas. O trecho em 2× ainda registra 51.204 chamadas VU1
  interpretadas.
  [C679](evidence/gow1-hydra-sustained-metal-c679.json).
  O C735 repete os casos em janela 2× e 4× com saída 3840×2160 no Apple M4.
  Em cerca de 86 s contínuos em foco, o Metal apresenta 59,83 e 59,70
  quadros/s. Os maiores intervalos foram 33,33 e 83,33 ms. Cada sessão
  registra 4.271 callbacks CoreAudio sem faltas.
  [C735](evidence/gow1-hydra-sustained-metal-c735.json).
  O C736 usa o runner com os 18 programas VU1 compilados no C681. No
  mesmo trecho, mede 59,92 apresentações/s em janela 2× e 59,74 em 4×
  com saída 3840×2160, com cerca de 86 s contínuos em foco por rodada.
  As duas execuções têm zero chamadas VU1 interpretadas e zero faltas em
  4.271 callbacks CoreAudio por rodada. O percentil 99 fica em 16,67 ms,
  com máximos de 33,33 ms em 2× e 83,33 ms em 4×. Escuta, fidelidade e
  desempenho do pacote no fluxo padrão continuam em homologação.
  [C736](evidence/gow1-hydra-expanded-display-c736.json).
  O C738 usa o mesmo runner em 4× com tela cheia nativa de 4480×2520.
  Em 86,43 s contínuos em foco, mede 56,91 apresentações/s, p99 de 33,33 ms
  e máximo de 100,00 ms. A VU1 tem zero chamadas interpretadas e o
  CoreAudio registra zero faltas em 4.271 callbacks. A cadência de tela
  cheia nessa resolução segue abaixo da meta de aproximadamente 60.
  [C738](evidence/gow1-hydra-native-fullscreen-c738.json).
  O C742 compara dois prazos de espera por drawable no mesmo executável
  de diagnóstico e na mesma rota em tela cheia nativa. As rodadas de 8 e
  13 ms medem 56,03 e 58,76 apresentações/s, com 346 e 85 expirações no
  teste completo. O CoreAudio registra zero faltas em ambas. O aceite
  requer repetição nos dois jogos e escuta durante as transições do pacote.
  [C742](evidence/gow1-hydra-fullscreen-wait-c742.json).
- [x] Fluxo GS nativo opt-in na CLI: `build-gs`, `verify/run --native-gs`,
  publicação atômica e recursos independentes do cache; programa próprio em
  1×/2×/4× e controles de recusa. [Contrato](development.md#build-experimental-do-runner-gs).
- [ ] Promover o backend aceito ao fluxo padrão de build/run da CLI, com
  origem, cache e estado verificados; preservar os runners anteriores até o aceite.
  O empacotador pode selecionar esse fluxo em um candidato para homologação.
  A CLI usa o mesmo perfil em build, verificação, execução e atualização.
  Os candidatos ARM64 e Linux x86_64 passam com ISO sintética em Metal
  e Vulkan/Lavapipe. O ZIP Windows da mesma revisão passa abertura e
  reparo. A CLI Windows passa também build, execução e atualização com
  ISO sintética em Direct3D 12/WARP. Fidelidade e desempenho no caminho
  final mantêm aceite próprio.
  [Seleção no pacote](distribution.md#candidato-com-gs-nativo-como-padrão) · [Mac](evidence/macos-native-default-cli-c1054.json) · [Linux](evidence/linux-native-default-cli-c1055.json) · [Windows](evidence/windows-native-default-package-c1057.json) · [WARP](evidence/windows-native-default-warm-c1063.json).
- [x] Histórico EE→GS separa destinos por DBP/DBW/DPSM no GS opt-in.
  Regressão IMAGE/HWREG com 94 checks e replays 2× dos dois jogos conferidos;
  cobertura física ampliada mantém aceite próprio; C66 confere o gate
  estrito de Flush no conjunto qualificado.
  [C61](evidence/gs-upload-history.json).
- [x] Ordenar a inicialização dos índices Metal com o primeiro consumidor GPU.
  Regressão de cópia indexada com reversão, três controles de produção e
  replays 2× dos dois jogos conferidos; fidelidade geral e aceite interativo
  permanecem abertos. [C62](evidence/gs-metal-initialization.json).
- [x] Encerrar no quadro zero quando o Metal está indisponível. O runner
  devolve código 2 e a CLI propaga a falha. A ISO própria conserva estado,
  ciclos, pixels de FIFO e 24 capturas em 1×/2×/4× com GPU disponível.
  [C170](evidence/gs-metal-unavailable.json).
- [x] Normalizar o clear ColorClip do Metal por divisores float. Regressão
  pelo frontend com RGB módulo256/alfa mascarado em 1×–4× e replays dos
  dois jogos; demais equações, formatos e aceite geral permanecem abertos.
  [C65](evidence/gs-metal-colorclip-clear.json).
- [x] Invalidar apenas pixels efetivamente entregues em uploads parciais
  admitidos. Ledger próprio de 13 formatos, RGBA físico CT32 em 1×–4×,
  reversão e replays 2×; demais contratos de coerência continuam separados.
  [C64](evidence/gs-upload-spans.json).
- [x] Coalescer regiões sujas no domínio original, conservando intervalos
  não escritos. Regressão escalar própria, reversão e replays 2× dos GoWs;
  aliases, filtragem e coerência geral mantêm gates próprios.
  [C63](evidence/gs-dirty-union.json).
- [ ] Corrigir e validar os limites de cobertura de pontos, linhas, triângulos
  e sprites; comparar desenho físico e retorno à VRAM em 1×, escalas e AA1,
  ampliando programas próprios para cenas reais.
- [ ] Ampliar fidelidade de cenas/efeitos, feedback, alpha/PCRTC e reconstrução
  de estado. C56/C57 cobrem os intervalos 2× medidos e o transporte de
  primitivas pendentes. C66 confere invariância de Flush no conjunto próprio;
  entrelaçamento e cenas prolongadas continuam abertos.
  [Targets](evidence/gs-metal-target-state.json) · [Primitivas](evidence/gs-primitive-state.json).
  O C1003 repete o teste estrito de Flush no componente Metal gerado pelo
  ZIP `5e4574b`. Os 18.525 casos incluem leitura de pixels em oito formatos.
  O teste confirma 24 casos de alfa de destino com framebuffer fetch e
  continuação byte a byte após a retomada em 1× e 4×. No histórico RTA
  ampliado, a sessão AOT mantém zero diferenças e o Freeze bruto repete as
  95.876 diferenças conhecidas em 2× e 4×.
  [C1003](evidence/metal-delivery-component-gates-c1003.json).
  O C1146 corrige o Z gravado pelo segundo passe do teste de alfa no Metal.
  Os modos de falha `KEEP`, `FB_ONLY`, `ZB_ONLY` e `RGB_ONLY` passam em
  1×, 2× e 4×, com comparação exata de cor e profundidade na VRAM.
  [C1146](evidence/metal-alpha-test-depth-c1146.json).
  O componente recompilado pela extração ARM64 do C1150 confirma os 24
  casos de cor e Z e a retomada integral de estado em 1× e 4×. [C1150](evidence/macos-metal-alpha-package-c1150.json).
  No C806, repetir a cinemática de Atenas com o valor de `SMODE1` da
  referência numa cópia do checkpoint muda a captura de 1280×960 para
  1280×896 e elimina a faixa inferior na amostra. Os dois ensaios nativos
  param no mesmo quadro e ciclo. O resultado cobre a captura sem janela.
  [C806](evidence/gow1-athens-rooftop-encounter-c806.json).
  O C807 mantém o mesmo intervalo de captura nos três replays. Ajustar
  apenas `SMODE1` ou toda a configuração CRT NTSC medida produz a mesma
  imagem de 1280×896, com os mesmos ciclos e RAM do EE. A referência
  preserva até uma escrita explícita de zero após `SetGsCrt`.
  [C807](evidence/gs-crt-register-reference-c807.json).
  O C808 programa o registrador nessa chamada e preserva as escritas
  seguintes pelo caminho normal do GS. O runner Metal confere 24 seletores
  e cinco controles próprios. O replay comercial sai de um checkpoint
  intacto, passa pela chamada do jogo e reproduz a captura de 1280×896.
  O estado gerado reabre com o registro correto.
  [C808](evidence/gs-native-crt-smode1-c808.json).
  O C809 verifica o mesmo registro na abertura de GoW II em Metal 2×, sem
  janela. O `refresh-runtime` reutiliza 157 arquivos AOT e 457 de
  descoberta. Ao completar 1.200 quadros, os ciclos, a RAM do EE, o PCM
  e as quatro capturas coincidem. Ambos os runners retomam o estado
  anterior e produzem o mesmo estado 120 quadros depois, sem nova chamada
  CRT. Falta validar a apresentação em janela e outras cenas de GoW II.
  [C809](evidence/gow2-native-crt-c809.json).
- [x] Isolar a perda de histórico de cor em 2×: contrafactual privado recupera
  o primeiro frame dos dois jogos e 96 históricos próprios em 1×/2×/4×;
  controle de subpixels mantém binário/estado/metadados e volta a falhar.
  [Prova e limites](evidence/gs-target-pixels.json).
- [x] Integrar estado GS3 tipado no GS/Metal: cor, profundidade/stencil,
  metadados, épocas, transferências e GIF; limites e recusas antes de Defrost.
  Ambos os jogos preservam 61/61 imagens pós-load, estado final inteiro e PCM
  em processos novos. Históricos próprios 1×/2×/4× e capacidade >16 MiB
  conferidos; não encerra fidelidade geral ou aceite interativo.
  [C56](evidence/gs-metal-target-state.json).
- [x] Transportar vértices/cursores pendentes no GS4 e manter leitura GS1/2/3.
  918 casos próprios, crescimento de buffers e replays dos dois GoWs em 2×
  conferidos. C66 complementa o transporte com coerência de cache e passa
  no conjunto estrito de Flush; fidelidade geral mantém aceite próprio. [C57](evidence/gs-primitive-state.json) ·
  [Diagnóstico](evidence/gs-freeze-boundary.json).
- [x] Expor o tempo de comandos do GS/Metal pela API original, sem novas
  esperas GPU; controles próprios 1×/2×/4× e replays dos dois jogos preservados.
  [Métrica e limites](evidence/gs-metal-timing.json).
- [x] Estabilizar a fase do readback pontual RGBA32/Z32: 576 comparações
  próprias em 1×–8× e replays dos dois jogos em 2×. Outros formatos e
  interações ampliadas continuam em validação; Flush estrito é conferido em C66. [C58](evidence/gs-readback-center.json).
  Deslocar o upload filtrado recupera valores, mas piora o registro físico;
  a candidata não foi adotada. [Diagnóstico](evidence/gs-preload-phase.json).
- [x] Medir CPU, GPU, VU e intervalos entre quadros exibidos no GS/Metal do
  pacote `4890034`. A sonda `MTLDrawable` dos bundles de medição do C537
  cobre Hydra e Rhodes em 1×/2×/3×/4× com saída de 1920×1440, e ambos em 4×
  com saída de 3840×2160 por 5.280 quadros convidados
  cada. Os dados registram a escala interna, a resolução dos checkpoints,
  as dimensões do drawable e os contadores do CoreAudio.
  [C537](evidence/metal-package-presentation.json) · [Protocolo](performance.md).
- [x] Diagnosticar SPU2 offline com entradas próprias e referência original:
  diferenças estritas de roteamento/envelope preservadas, sem alterar o mixer.
  [Método e falhas](evidence/spu2-routing.json).
- [x] Qualificar a candidata DSP original em ARM64 no IOP real: targets
  Rust/CMake explícitos, 24 entradas/144 arquivos iguais à referência,
  136 checks DMA/IRQ/estado e três retomadas em processos novos.
  [Roteamento](evidence/spu2-core1-routing.json) ·
  [Retomada](evidence/spu2-core1-restore.json).
- [x] Seleção SPU2 no Rust/CLI/CMake: candidata opt-in, identidade de cache,
  receipt e log; formatos v26/v27 separados e leitores legados preservados. CLI com programa próprio,
  compatibilidade de receipt antigo e loads dos dois jogos conferidos.
  Replays v13/GS3 C56 conservam todos os 61 frames pós-load, estado final
  inteiro e PCM por jogo. O pacote C56 reproduz esse gate com AOT novo;
  padrão e escuta/AV sync mantêm aceite próprio.
  [Build C54](evidence/spu2-build-selection.json) · [Pacote C56](evidence/macos-gs3-package.json).
- [x] Finalização PCM da candidata antes do EOF: 64 contagens próprias,
  todos os resíduos de 32, WAV e transporte existente contra PCM original.
  Sem novos ciclos; não constitui escuta/AV sync. [C53](evidence/spu2-producer-eof.json).
- [ ] Corrigir e validar roteamento seco/molhado, passagem entre núcleos e
  reverb SPU2, reutilizando DSP original. O teste ARM64 cobre quatro casos
  do núcleo 1 com variações de entrada externa, voz local e reverb. A
  retomada preserva estado e clock IOP e confere o PCM com a captura do PCSX2.
  O build ARM64 atual repete o gate do componente e confere o PCM do núcleo 1
  em processo novo. [C571](evidence/m5-m7-c571-local-gates.json).
  O C573 compara as mesmas 24 entradas no mixer padrão e na candidata.
  `web-recomp` coincide em 1 de 24 fluxos de PCM final. `pcsx2` coincide nos
  24 e reproduz o silêncio no controle sem reverb do núcleo 1. O teste
  também observa o ciclo de entrega do último lote. [C573](evidence/spu2-mixer-comparison-c573.json).
  O C580 confere quatro fluxos AutoDMA e duas retomadas em processo novo
  no teste nativo do SPU2. O C581 verifica quatro estados dos GoWs e a
  fase dos clocks emulados em dois intervalos. Faltam ampliar a cobertura
  nos jogos, avaliar interpolação e envelope e conferir escuta e AV sync
  na saída física. [C580](evidence/spu2-autodma-c580.json) ·
  [C581](evidence/spu2-retail-clock-state-c581.json).
  O C982 verifica a serialização da seção SPU2 de sete checkpoints e a
  fase dos clocks em cinco intervalos dos dois jogos com o SPU2 original
  opt-in. Os pares de GoW II conservam a contagem de PCM sob inputs distintos.
  [C982](evidence/spu2-treasury-pegasus-clock-c982.json).
- [x] Corrigir a amostragem pontual de triângulos em 3× no PS2 Web Recomp.
  Identidade UV/STQ e perspectiva STQ com e sem AA1 passam em 2–8× no M4.
  O controle original e a perspectiva também passam em 1×.
  [Evidência](evidence/gs-point-triangle.json).
- [x] Limitar contagem e alocação das listas de bins no PS2 Web Recomp.
  O renderer recusa lotes acima do limite antes de empacotar e mantém a
  ordem original dos desenhos aceitos. Limites exatos, falha de alocação
  e pixels de sobreposição conferidos no M4. [Evidência](evidence/gs-bin-capacity.json).
- [x] Tratar a recusa de capacidade do Web Recomp. O worker libera pedidos
  pendentes com MTVU ligado e desligado. O runtime recusa o snapshot
  incompleto e retorna erro. O host SDL com drivers de teste drena o PCM
  pendente e grava uma vez o cartão sintético. A importação legada para
  GS/Metal roda em 1×/2×/4× e mantém o recibo e o executável AOT originais.
  [C166](evidence/gs-capacity-stop.json).
- [ ] Retirar componentes substituídos após aceitação, mantendo o projeto
  enxuto e as evidências/histórico recuperáveis.

Metas comparáveis no Apple M4: aproximadamente 60 FPS em 2×/4× e 8× próximo
de 50 FPS no trecho de referência. São alvos, ainda sem aceite sustentado.
Não foi estabelecido limite de desempenho da API wgpu. Widescreen permanece
no radar: proporções, HUD e enquadramento/projeção exigem validação própria;
esticar a saída não atende ao critério.

### M7 — Distribuição

- [x] Extrair o ZIP ARM64 `1c055c0` fora do checkout, usar o bootstrap
  público, executar ISO própria em 1×/2× e conferir retomadas integrais. Teste
  da CLI incluído no ZIP passa quadros, escalas, descoberta e timeout.
  CLI, compiladores originais e inventário preservados. O ZIP anterior
  verifica a recusa de caches adaptados preexistentes. Mesmo Mac preparado,
  assinatura ad hoc.
  No ZIP `77ce2b8`, a extração nova repete a prova sintética com boots
  em 1×/2× e retomada integral em 1×.
  Outra extração verifica o deadline real da CLI e o reparo manual preserva
  nove entradas de cache e dados.
  O ZIP `82fa7a2` repete o bootstrap e a prova Metal em extração nova,
  executa os oito controles de encerramento do Web Recomp e confirma o
  timeout da CLI. A mesma CLI reabre os caches dos dois GoWs em 2× sem janela.
  O ZIP `aeb6436` passa bootstrap em extração nova, build da ISO própria,
  boots em 1×/2×, retomadas em 1× e a recusa limpa quando o Metal está indisponível.
  O observador de timeout usa o host com a mesma CLI e o mesmo runner extraídos.
  [Bootstrap anterior](evidence/macos-stock-bootstrap-consumer.json) ·
  [Reparo no C165](evidence/macos-c165-consumer.json) ·
  [C166](evidence/macos-c166-consumer.json) ·
  [C170](evidence/macos-c170-consumer.json).
  No C180, o produtor comum gera o ZIP GS/Metal de `eea833a` e o retém após
  qualificar uma extração nova. A CLI extraída passa os boots em 1×/2×, as
  retomadas integrais em 1× e o deadline com o grupo encerrado.
  [Candidato ARM64](evidence/macos-metal-producer.json).
  No C189, o produtor usa `--gs-input-package` para repetir a prova com
  4.008 insumos verificados de uma extração anterior. O isolamento bloqueia
  os caminhos locais no produtor, e a CLI extraída confirma a execução e
  o encerramento no host. Assinatura ad hoc no mesmo Mac preparado.
  [Produção com insumos do pacote](evidence/macos-metal-pinned-inputs.json).
  O ZIP `5803cab` repete a prova e valida as 144 leituras da EFU pela
  CLI extraída em Metal 1×/2×. [Candidato C193](evidence/macos-c193-consumer.json).
  O ZIP `da975cd` repete a extração e qualifica as 176 leituras do C206
  nas mesmas escalas. [Candidato C207](evidence/macos-da975cd-candidate.json).
  A CLI extraída desse ZIP também constrói GoW I e II a partir das ISOs
  em diretórios de estado novos. `verify` passa e as aberturas em Metal
  1×/2×, sem janela, completam 1.500 quadros por escala. Para cada título,
  a contagem EE coincide entre escalas. O cartão copiado de GoW II conserva
  hash e mtime.
  [Boots C209](evidence/macos-da975cd-retail.json).
  O ZIP `5526f6f` confirma as 192 leituras da EFU e repete os quatro boots
  comerciais em estados novos fora do checkout, com checkout e rede bloqueados.
  Mesmo Mac preparado, com assinatura ad hoc. A revisão encontrou o caminho
  do checkout no binário, então a prova fica local. [Candidato C214](evidence/macos-5526f6f-candidate.json).
  O ZIP `e198d62` repete as provas com o caminho remapeado. A auditoria
  confirma zero ocorrências dos prefixos privados em todo o ZIP e no archive
  GS incluído. Mesmo escopo de execução em Mac preparado.
  [Candidato C215](evidence/macos-e198d62-candidate.json).
  O ZIP `3d972fa` passa nas 208 leituras de EFU e sete sequências de P,
  em 1×/2× e após refresh em 2×. A extração repete os quatro boots
  comerciais, com a mesma aceitação local e assinatura ad hoc.
  [Candidato C240](evidence/macos-3d972fa-candidate.json).
  O ZIP ARM64 `433b238` inclui a correção DMA do IPU. Em extração nova,
  a CLI passa o build e a execução de ISO própria em Metal e confere os
  208 bytes do DMA em 1×/2× com checkout e rede bloqueados. Inventário e
  assinatura ad hoc verificados no Mac preparado. [Candidato C295](evidence/macos-433b238-candidate.json).
  A mesma CLI gera um runner novo para GoW I fora do checkout e o verifica
  antes de dois boots sem janela em Metal 1×/2×. Cada escala completa 1.500
  quadros com 7.383.114.367 ciclos EE e zero chamadas VU1 interpretadas.
  [Boots C301](evidence/macos-433b238-gow1-retail.json).
  No ensaio de GoW II, a extração e o preparo offline em RAM passam. Após
  a primeira exploração, o Bash 3.2 falha ao criar o temporário da mesclagem
  de entradas. A chamada Python sem here-document passa no controle próprio.
  O build do ZIP C295 para GoW II para nesse ponto. [C306](evidence/macos-bash-discovery-enospc.json).
  A CLI recompilada com C310 conclui o build de GoW II, passa `verify`
  e executa 1.500 quadros em Metal 1× e 2× com os mesmos ciclos EE nas
  duas escalas. A suíte padrão passa. [C310](evidence/macos-discovery-portability.json).
  O ZIP ARM64 `338dd28` passa na extração, auditoria do conteúdo e bootstrap
  offline. A CLI empacotada recompila GoW I e II em estados novos, passa
  `verify` e executa 1.500 quadros por título e escala em Metal 1×/2× sem
  janela. A fixture própria do DMA do IPU confere 208 bytes por escala.
  A prova usa o mesmo Mac preparado e assinatura ad hoc.
  [C311](evidence/macos-338dd28-candidate.json).
  A CLI exata do ZIP também verifica e abre em Metal 3× o cache criado
  pelo pacote `433b238` para a ISO própria. Nas duas versões, oito
  quadros atingem os mesmos ciclos, quatro pixels FIFO e os resultados
  EE/VU esperados. O cache conserva 287 entradas entre arquivos e
  links. [C356](evidence/macos-338dd28-candidate.json).
  O formato padrão do recibo passa com o mesmo ZIP. Uma nova extração
  repete o bootstrap offline e o build da ISO própria com os insumos
  fixados, com o acesso à instalação C295 bloqueado. O IPU DMA passa
  em Metal 1×/2× com 208 bytes conferidos por escala.
  [C360](evidence/macos-338dd28-candidate.json).
  O ZIP ARM64 da `main` em `311863c` passa na instalação nova com os insumos
  fixados em um Mac preparado. GoW I e II recompilam das ISOs e completam
  1.500 quadros em Metal 1×/2× sem janela. Os recibos de origem indicam
  snapshot v37. Os 4.882 arquivos permanecem íntegros após os testes, e
  o verificador rejeita uma alteração de conteúdo. Os onze binários
  têm ARM64 e passam pela verificação estrita de assinatura. A fixture
  própria do IPU DMA confere três casos e 208 bytes em cada escala.
  O pacote tem assinatura local ad hoc. Homologação interativa,
  instalação em outro Mac e notarização seguem abertas.
  [C369](evidence/macos-311863c-candidate.json).
  O ZIP ARM64 `1f90a74` inclui a correção do FIFO do IPU. A extração nova
  recompila os dois GoWs das ISOs e completa 1.500 quadros em Metal 1×/2×,
  com os mesmos ciclos EE do C369. A origem dos runners indica v47.
  As fixtures próprias conferem 208 bytes de DMA e 608 de FIFO por escala.
  Os 4.896 arquivos permanecem íntegros e os onze binários passam na
  verificação estrita. Os testes Rust e a suíte Python com a CLI do ZIP
  passam. Instalação em outro Mac e notarização conservam critérios próprios.
  [C379](evidence/macos-1f90a74-candidate.json).
  A atualização manual de `311863c` para `1f90a74` no mesmo caminho
  preserva 16.251 entradas privadas e reabre os caches v37 de GoW I e II.
  Os oito boots em Metal 1×/2× conservam os runners, ciclos e cartões.
  O reparo de um payload misto simulado mantém os dados da instalação.
  O refresh explícito dos dois runners carrega v37 e grava v47 após
  300 quadros em Metal 2×, com ciclos iguais aos do controle de cada
  título. [C380](evidence/macos-1f90a74-update.json).
  O ZIP ARM64 `a39a28c` inclui a correção das tags DMA/VIF. A extração nova
  passa no bootstrap offline, confere os 704 bytes da fixture em Metal
  1×/2× e recompila os dois GoWs a partir das ISOs. Os quatro boots de
  1.500 quadros mantêm os cartões e não acionam o intérprete VU1.
  Os 4.903 arquivos continuam íntegros. Aceite interativo, instalação em
  outro host e notarização seguem com critérios próprios.
  [C383](evidence/macos-a39a28c-candidate.json).
  O ZIP ARM64 `7746dc8` inclui as correções de `IPU_CMD` e `CHCR`.
  Na extração nova, o bootstrap offline e as fixtures conferem 30 casos
  de leitura de `IPU_CMD` e 14 de DMA em Metal 1×/2×. GoW I e II
  recompilam das ISOs e completam 1.500 quadros por jogo e escala, com
  cartões intactos. A CLI do ZIP passa nas verificações de execução da
  suíte padrão. Notarização e instalação em outro Mac mantêm aceite próprio.
  [C397](evidence/macos-7746dc8-candidate.json).
  Na extração isolada do mesmo ZIP, o C420 registra GoW I após 12.000
  quadros de descoberta. `compile-vu` incorpora as gravações de Atenas,
  preserva o cartão e os vínculos anteriores e elimina 68.573 chamadas
  VU1 interpretadas no replay em 2×. As 43 capturas, o estado inteiro,
  os ciclos e o PCM coincidem. `run --native-gs` reabre o cache de 1× a 4×.
  [C420](evidence/macos-athens-vu-package.json).
  A atualização manual `311863c` → `a39a28c` preserva as 1.163 entradas
  inventariadas do perfil de GoW I, incluindo seu cartão. A CLI atual
  verifica o cache v37 e faz o refresh explícito para v47. A prova cobre
  um título no Mac preparado. [C384](evidence/gow1-hydra-cold-sample-window.json).
  A atualização manual de `338dd28` para `311863c` no mesmo caminho
  preserva 16.248 entradas privadas e os runners dos dois GoWs. Após a
  sobreposição, ambos reabrem os caches v27 em Metal 1×/2× sem recompilar:
  mesmos ciclos EE em 1.500 quadros sem janela, com cartões intactos.
  A verificação anterior à cópia recusa alteração em cada lado.
  Carregamento de save pelo jogo, recuperação de cópia interrompida nesse
  par e instalação em outra máquina seguem com aceite próprio.
  [C370](evidence/macos-311863c-update.json).
  A CLI do ZIP `311863c` preserva a descoberta ao renovar dois perfis
  históricos com `refresh-runtime`. Em Metal 2×, os runners renovados
  carregam pelo menu o quarto save de The Hydra Attacks e Return from Hades.
  Ao omitir a confirmação, cada jogo mantém o mesmo save destacado no menu.
  As cópias dos cartões ficam intactas e os runners escrevem snapshots v37.
  Nas comparações com os runners v27, os ciclos coincidem no GoW I e diferem
  em dois no GoW II. As capturas e o PCM divergem nos dois jogos. A CLI faz
  boots separados nos mesmos artefatos após a renovação.
  [C371](evidence/macos-311863c-slot4-menu-load.json).
  A CLI extraída do mesmo ZIP renova os dois perfis. Os runners gravam em
  slots vazios de cartões de teste, o quarto em Shipwrecked Vessel (GoW I) e
  o quinto em Return from Hades (GoW II). Cada jogo mostra `Save Complete`,
  carrega o novo arquivo em um processo independente e volta ao altar. Os
  controles sem a confirmação e as recargas mantêm os cartões byte a byte.
  A prova usa Metal 2× sem janela e áudio dummy. GoW I aciona o intérprete
  VU1 nesse trecho. O aceite interativo segue aberto.
  [C372](evidence/macos-311863c-card-roundtrip.json).
- [x] Preparar o primeiro build pelo pacote Mac: ZIP de origem limpa, bootstrap
  público e builds GoW II→GoW I sem AOT anterior de cada título. Descoberta
  de 12.000 frames por jogo, registro e cache 1×/2× com checkout/Homebrew/rede
  negados no build; GoW II reabre após o build de GoW I. As 2.879 entradas
  verificadas ficam intactas nas aberturas. Dados existentes de GoW II e 410
  binários compartilhados são preservados; deltas CMake ficam explícitos.
  Nenhum `card.ps2` foi materializado no consumidor; cards originais externos
  ficam íntegros. Controles anteriores de refresh
  e recusa de bibliotecas conservam proveniência própria. Outra máquina,
  AV/FPS e confiança Apple permanecem abertos.
  [Escopo](evidence/macos-fresh-install.json).
  O C425 repete o caminho a partir dos insumos públicos fixados com o
  ZIP `d2651f4`. Os dois caches reabrem com Homebrew bloqueado.
  [C425](evidence/macos-d2651f4-candidate.json).

- [x] Fechar os inputs de desenvolvimento do GS/Metal no pacote: 82 headers,
  oito dylibs e avisos fixados. GoW II reconstrói GS/host sem Homebrew,
  `pkg-config`, checkout ou rede, com EE/VU recompilados a partir da
  descoberta/fontes anteriores; boots 1×/2× preservam cards e fontes AOT. Compilador/SDK e ferramentas instaladas continuam
  necessários; instalação limpa completa permanece aberta.
  [Escopo](evidence/macos-gs-build-dependencies.json).
- [x] Candidatos base de CLI nos três hosts: inventário/notices por target,
  extração fora do checkout, fontes preparadas ali, doctor/inspect e controles
  de integridade/persistência. Consumo ISO→AOT pelo pacote e instalação limpa
  mantêm critérios próprios. Mac inclui ZIP/recibo retidos, cópia externa,
  verificação nativa e execução da CLI. O upload/download privado da CLI base
  macOS ARM64 passa no candidato `4d7ff89`.
  [Escopo](evidence/framework-packages.json) ·
  [Transporte C432](evidence/macos-hosted-candidate-4d7ff89.json).
- [x] Consumir o pacote GS/Metal macOS a partir da ISO de GoW I: SDL/recompiladores
  e AOT novos na cópia externa, sem Rust e com checkout negado aos processos.
  Duas sequências conservam estado inteiro/PCM/ciclos/imagens; VU incremental,
  refresh e cache 1×/2× preservam card/marcador. ZIP/recibo retidos e cópia recebida
  conferidos. Host preparado, sem aceite físico ou instalação limpa.
  [Escopo Mac](evidence/macos-native-consumer.json).
- [x] Consumir o pacote macOS atual com GoW II: descoberta de 12.000 frames,
  AOT novo e três fontes numéricas fixadas, sem acesso ao checkout. Duas
  sequências conservam estado/PCM/ciclos/imagens; 18 VUs registradas zeram
  283/334 chamadas interpretadas. Refresh, retomada própria v27 e cache
  1×/2× preservam cards/artefatos. Host preparado; AV/FPS, instalação limpa
  e confiança Apple continuam abertos. [Escopo](evidence/macos-gow2-consumer.json).
- [x] Consumir o pacote Linux x86_64 fora do checkout: dependências novas pelo
  bootstrap público, ISO própria sem perfil→EE/VU AOT→Vulkan em 1×/2×,
  X11 virtual e retomada integral. Cinco arquivos em cache mantêm SHA/mtime;
  seis estados GS e ciclos coincidem com o controle. Ferramentas instaladas,
  Lavapipe/áudio dummy; jogos e instalação limpa mantêm aceite separado.
  O TAR.GZ de `c4ed8b1` passou em CI com recuperação do mesmo archive e
  atualização incremental. O download passou em SHA-256, recibo e inventário
  de 935 arquivos. [Pacote Linux](evidence/linux-x86-package-c4ed8b1.json).
  Em VM local no M4, o mesmo TAR.GZ recompila GoW I e II offline das ISOs
  em leitura e abre cada cache em Vulkan/Lavapipe 1×/2×. O Debian x86_64
  roda por tradução de CPU. [Prova local](evidence/linux-x86-retail-local-vm.json).
  A CLI do TAR.GZ `f96a410` passa o inventário em extração nova e reabre
  os dois jogos em 1×/2×, com 120 quadros por escala. O runner, o ELF,
  a origem e o `build-gs.json` de cada jogo conservam SHA-256 e mtime.
  A VM ARM64 usa 4 GiB, ambiente Debian x86_64 via Rosetta,
  Vulkan/Lavapipe e áudio de teste.
  [Prova de cache](evidence/host-memory-observations.json).

- [x] Qualificar o fluxo público ISO→EE/VU AOT→GS/D3D12 no Windows
  x86_64/WARP: registro/run/verify, ambos os mixers, Win32/áudio dummy,
  estados integrais e nove casos SIO2/card por mixer. Três controles de
  integridade, rebuild interrompido e cache SHA/mtime conferidos; hardware
  físico e jogos comerciais mantêm aceite próprio. [Escopo](evidence/windows-aot-host.json).

- [x] Consumir o ZIP Windows x86_64 fora do checkout em D3D12/WARP. A CLI
  de `c4ed8b1` gera o runner da ISO própria com as fontes distribuídas, passa
  as opções testadas e retoma o estado integral nos dois mixers. O
  incremental com `pcsx2` preserva RAM e ciclos. A reaplicação do mesmo
  ZIP conserva 13 itens. SHA-256, PE32+ AMD64 e inventário de 942 arquivos
  conferidos na cópia recebida. [ZIP e CI](evidence/windows-x86-package-c4ed8b1.json).

- [x] Qualificar `build-gs --iso` com ISO própria no Mac e na CI Linux
  x86_64/Lavapipe: descoberta EE/VU, origem direta v2, publicação, execução,
  efeito VU37/controle0, FIFO e retomada integral. Linux acrescenta 172 checks
  GS e X11 virtual normal/com aquecimento. Importação legada dos GoWs conserva
  replays 2×. Os dois GoWs no Mac acrescentam ciclos diretos/incrementais,
  refresh e cache, com comparações estritas de trechos contra AOT importado;
  GoW I inclui duas sequências de input. Cobertura ampliada e jogos Linux
  continuam abertos. [Fluxo próprio](evidence/native-iso-build.json) ·
  [GoW I/escopo](evidence/gow1-native-iso-lifecycle.json) ·
  [GoW II/escopo](evidence/gow2-native-iso-lifecycle.json).

- [x] Compartilhar o driver nativo CMake Metal/Vulkan, com AOT gerado ou
  importado. Programa próprio Linux ARM64 exerce GIF/FIFO e retomada GS5
  com estado inteiro igual; conserva os contratos Mac e separa famílias
  por ISA/mixer. O pipeline Rust x86_64 com ISO própria está qualificado
  separadamente; jogos e distribuição mantêm aceite próprio. [C72](evidence/native-aot-host.json).

- [x] Compilar pelo Rust e executar o GS/Vulkan original isolado na CI Linux
  x86_64: 64 checks próprios de desenho/FIFO, planos e estado em 1×/2×.
  Vulkan por software; o fluxo ISO acima complementa o host EE/VU AOT.
  Jogos e GPU física mantêm aceite separado. [C70](evidence/gs-vulkan-component.json).

- [x] Limitar o payload de execução macOS por jogo: novo arquivo assinado a
  cada abertura, bundle reutilizado por identidade e origem por log. Seis
  lançamentos reais em executáveis existentes, recusa de links/concorrência,
  falhas e timeout conferidos. Não homologa recuperação após morte da CLI.
  [C69](evidence/launch-staging.json).
- [x] Preservar a identidade de boot nos novos artefatos GS. `argv[0]`
  observado por MIPS próprio, origem/nome confinados e leitura do layout
  legado. ZIP corrigido/rebuilds dos dois jogos qualificados localmente.
  [C55](evidence/native-gs-boot-identity.json) · [Pacote](evidence/macos-native-gs-update.json).
- [x] Candidato CLI macOS ARM64 de `main` limpa: inventário/notices, assinatura
  ad hoc, extração e consumo local com dependências em cache, sem rede/Rust;
  teste GPU sintético aprovado. [Pacote e limites](distribution.md).
- [x] Dylibs transitivas GS/Metal e avisos fixados/copiados por hash, com
  caminhos relativos. Prova própria fora do projeto e boots dos dois jogos
  com Homebrew/cache GS negados. [Escopo](evidence/macos-gs-libraries.json).
- [x] Pacote GS4/C57/C58 opt-in de `main` limpa: fontes/shaders por hash,
  bootstrap/build sem Rust/Cargo no consumidor e gates do componente.
  AOT novo dos dois GoWs preserva 61/61 imagens pós-load, estado inteiro,
  ciclos e PCM em 2×. GS3 gráfico anterior carrega e pode ser regravado
  como GS4; cinco frames/PCM conferidos por jogo. Dependências preparadas;
  sem aceite de janela/FPS ou instalação limpa.
  [Escopo GS4](evidence/macos-gs4-package.json).
- [x] Atualização manual GS3→GS4 no mesmo caminho: preflight/inventário,
  recusa de candidato adulterado e preservação de cards, configuração
  adicional, AOT e artefatos GS3. A CLI nova executa os runners antigos;
  reconstruir GS4 reutiliza o AOT existente. Ambos os GoWs mantêm 61/61
  imagens, PCM e ciclos na migração; estado inteiro só é comparado entre
  os mesmos runners GS3. Atomicidade, recuperação de interrupção, updater
  automático, máquina limpa e adoção padrão mantêm aceite próprio.
  [Escopo da atualização](evidence/macos-gs4-update.json).

- [x] Atualizar o consumidor C59→C60 no mesmo caminho: recusa de payloads
  adulterados e preservação de 17.323 entradas privadas, AOT/cards/artefatos
  antigos. Condição DMA: seis palavras divergentes passam a zero; novos GS
  reutilizam AOT. Ambos os jogos conservam 61 imagens pós-load, estado final
  inteiro, ciclos e PCM no C60 em 2×. Diferenças brutas entre versões são
  preservadas. [Escopo](evidence/macos-c60-update.json).

- [x] Conferir reparo manual macOS após cópia interrompida: dois SIGKILL
  observados e uma falha de gravação, com entrada íntegra reaplicada no mesmo
  caminho. Inventário/assinatura passam; cache, ferramentas e persistência
  permanecem intactos, com GoW II em boots 1×/2× sem rebuild. Mac preparado;
  não homologa atomicidade nem máquina limpa. [Escopo](evidence/macos-update-recovery.json).

- [ ] Levar o backend aceito e suas fontes/recursos GPU fixados ao fluxo de
  preparação e ao pacote de consumo, com instalação/atualização verificadas.
  Os três candidatos locais alinhados em `677d06f` têm evidências por alvo.
  O ZIP ARM64 de `b8cb4dd` atualiza e reabre pelo cache os dois GoWs em
  Metal 1×, 2× e 4×, pelo perfil padrão e sem janela.
  [C1136](evidence/macos-metal-drawable-package-c1136.json).
  O TAR.GZ Linux de `bfd82b3` repete build, retomada e janela virtual
  do perfil padrão em Vulkan/Lavapipe. [C1134](evidence/linux-x86-delivery-package-c1134.json).
  O C1137 alinha o TAR.GZ a `b8cb4dd`. O perfil sintético existente
  reabre em 1×, 2× e 4× após a atualização e também em X11 virtual.
  [C1137](evidence/linux-x86-metal-aligned-c1137.json).
  O ZIP ARM64 e o TAR.GZ Linux de `5726095` levam a correção MFIFO aos
  pacotes. Na instalação macOS, o runtime atualizado executa a fixture
  pelo Metal padrão e confere todos os 784 bytes. Os dois GoWs reabrem
  em 1×, 2× e 4× e repetem 8.100 quadros de Hydra e Rhodes em 2×.
  O Linux recompila a ISO sintética e confere os 784 bytes em 1× e 2×
  com Vulkan/Lavapipe e áudio dummy.
  [C1140](evidence/macos-mfifo-package-c1140.json) ·
  [C1141](evidence/linux-mfifo-package-c1141.json).
  O C1150 gera o ZIP ARM64 de `266d241`, confere as assinaturas locais
  após a extração e testa o reparo da receita Metal. A CLI comum atualiza
  os perfis dos dois GoWs, reabre em 1×, 2× e 4× e preserva os cartões.
  Em Metal 2×, GoW I carrega o save do balcão pelo menu inicial e
  GoW II retoma o checkpoint de Rhodes. O teste usa SDL dummy. [C1150](evidence/macos-metal-alpha-package-c1150.json).
  O C1152 gera o TAR.GZ Linux da mesma revisão. O Debian amd64 em
  Rosetta confere 1.541 arquivos, a atualização desde C1141 e o
  reparo em ambiente limpo, preservando os marcadores de save e
  cache. A fixture incluída passa em Vulkan/Lavapipe em 1× e 2×,
  com os 784 bytes esperados e áudio dummy. [C1152](evidence/linux-x86-metal-alpha-aligned-c1152.json).
  No Windows, o fluxo padrão com ISO sintética passa em Direct3D 12/WARP
  em VM preparada. [C1063](evidence/windows-native-default-warm-c1063.json).
  Para o ZIP Windows de `266d241`, o C1181 reúne os insumos D3D12 e
  recompõe o transporte Rust a partir dos componentes oficiais. O
  C1185 confere os hashes da ISO x64 e do UTM e prepara a receita
  para uma instalação limpa e offline.
  [C1185](evidence/windows-x86-foundation-media-c1185.json).
  A instalação nova confirma o Windows Server 2022 x64 build 20348,
  sem rede. Após o desligamento normal, a base QCOW2 fica selada em
  leitura para os overlays de produção e validação.
  [Boot C1185](evidence/windows-x86-fresh-foundation-c1185.json).
  A mídia offline de produção do C1187 reúne os insumos e a receita
  derivados. Os 11 arquivos conferem ao serem lidos de volta da ISO.
  [C1187](evidence/windows-x86-producer-medium-c1187.json).
  O produtor x64 offline gera o ZIP de `266d241`, repara a CLI
  extraída e preserva os dois marcadores. O disco da VM desligada
  fornece o arquivo conferido no host. [Produtor C1187](evidence/windows-x86-offline-producer-c1187.json).
  Em outra VM Windows limpa, o C1187 passa abertura, reparo e
  rollback/atualização de `677d06f` sem elevação. A instalação
  preserva os dois marcadores. [VM limpa C1187](evidence/windows-x86-clean-consumer-c1187.json).
  Os três pacotes de `266d241` conferem no inventário, nas fontes e nos
  avisos de licença. [Inventários C1204](evidence/native-delivery-archives-c1204.json).
  O C1145 liga a fixture de MFIFO à qualificação do ZIP Windows a partir
  da CLI extraída. A sonda já confere os 784 bytes em 1× e 2× nas
  extrações Metal e Lavapipe. A execução em WARP da revisão de entrega
  segue em validação. [C1145](evidence/native-package-mfifo-gate-c1145.json).
  O ensaio WARP de `266d241` compila Direct3D 12 e atinge o limite de
  360 s ao compilar SDL2, antes do primeiro quadro. A leitura offline
  confirma o passo 187 de 276 e preserva o disco para a retomada.
  [Diagnóstico C1187](evidence/windows-x86-warp-offline-diagnosis-c1187.json).
  A revisão de entrega precisa regenerar os três pacotes com a correção
  de VIF posterior a `266d241` e repetir seus testes de execução.
  [C1215](evidence/vif-unit-commands-c1215.json).
  O ZIP ARM64 local de `7c521bf` já inclui essa correção. A CLI passa na
  extração, no reparo da receita e nos 74 casos da fixture VIF. O C1236
  recompila uma ISO sintética pelo perfil Metal padrão desse ZIP e confere
  os 784 bytes do MFIFO nas reaberturas em 1× e 2×.
  [C1235](evidence/macos-arm64-vif-package-c1235.json) ·
  [C1236](evidence/macos-arm64-package-metal-mfifo-c1236.json).
  O C1260 usa a CLI extraída desse ZIP para atualizar os perfis comerciais
  com o VIF corrigido, preservar os cartões e reabrir os dois jogos em
  Metal 1× e 2×. GoW I carrega o save do balcão e GoW II lê o slot 10 de
  The Hand Cavern gravado no PCSX2.
  [C1260](evidence/macos-arm64-retail-save-reopens-c1260.json).
  O TAR.GZ Linux C1263 usa a revisão `e6ae57f` do ZIP ARM64. A extração
  limpa confere 1.636 arquivos e a CLI passa no reparo e na atualização
  desde C1238. O bootstrap retoma após falha de fetch e a ISO sintética
  confere o MFIFO em Vulkan/Lavapipe a 1× e 2×.
  [C1263](evidence/linux-x86-bootstrap-aligned-c1263.json).
  O ZIP Windows C1264 usa a mesma revisão `e6ae57f` dos pacotes Mac e
  Linux. O produtor MSVC offline confere a extração e o reparo de 1.643
  arquivos e seleciona Direct3D 12 por padrão.
  [C1264](evidence/windows-x86-bootstrap-aligned-c1264.json).
  Na VM Windows x86_64 sob TCG, o MFIFO do C1244 chegou à compilação de
  descoberta nos dois ensaios, com limites de 360 s e 900 s. O segundo
  limite valeu só para o diagnóstico; as reaberturas em WARP seguem abertas.
  [C1257–C1259](evidence/windows-x86-warp-build-deadline-c1259.json).
  O C1265 autentica o ZIP atual em uma VM preparada. O monitor encerra
  a conferência do componente D3D12 após novos swapouts do Mac, antes de
  iniciar a sonda MFIFO. [C1265](evidence/windows-x86-warp-host-memory-c1265.json).
  [Evidências](distribution.md#candidato-com-gs-nativo-como-padrão).
- [x] Recuperar uma cópia curta e migrar a instalação preparada para
  `c4ed8b1` nos três alvos. A migração com ISO própria recusa manifesto
  misto e preserva cartão, marcador e arquivos AOT. Linux e Windows usam
  GPU por software em VMs. O Windows reabre ambos os mixers em WARP.
  [Recuperação](evidence/native-installation-recovery.json) ·
  [Metal](evidence/macos-metal-package-upgrade-c4ed8b1.json) ·
  [Linux](evidence/linux-x86-package-upgrade-c4ed8b1.json) ·
  [Windows](evidence/windows-x86-package-upgrade-c4ed8b1.json).
  O C626 qualifica a atualização de `f96a410` para `bae1ffe` na CI Linux e
  Windows com ISO sintética. Os caches reabrem com os mesmos ciclos e
  preservam por hash e mtime sete itens no Linux e 13 no Windows, incluindo
  os cartões. Os dois mixers passam no Windows. [C626](evidence/m7-bae1ffe-hosted-upgrades.json).
- [ ] Qualificar a instalação limpa e a recuperação de atualização em
  máquinas de usuário. Os ensaios atuais cobrem o reparo manual e a
  migração do cache. [Atualização dos GoWs](evidence/macos-2a10dd4-upgrade.json).
  O ZIP ARM64 C1262 recupera uma falha de download no bootstrap em uma
  extração nova no Mac preparado. O teste usa espelhos Git locais e confere
  os três commits fixados. [C1262](evidence/macos-arm64-bootstrap-retry-c1262.json).
  Em VM Windows limpa, o ZIP C1264 abre sem elevação e confere 1.643
  arquivos. O teste restaura a CLI truncada. A atualização desde C1244
  rejeita o manifesto misto e reabre o predecessor com o manifesto anterior.
  Os marcadores de save e cache preservam hash, tamanho e data.
  [VM limpa C1264](evidence/windows-x86-bootstrap-aligned-c1264.json).
  No C1127, o ZIP ARM64 de `b644383` atualiza o C1122 no mesmo caminho.
  O reparo após a recusa da instalação mista conserva 1.200 arquivos
  dos dois perfis. A extração separada compila e executa a fixture
  VIF pelo `--legacy-gs` com todos os 800 bytes conferidos.
  [C1127](evidence/macos-vif-stop-package-c1127.json).
  No C1136, a atualização para `b8cb4dd` confere os 5.549 arquivos do ZIP
  ARM64. O reparo após a recusa do header Metal antigo preserva os dois
  perfis preparados e seus cartões. [C1136](evidence/macos-metal-drawable-package-c1136.json).
  O C1128 recria um Debian amd64 limpo e offline para verificar abertura
  e reparo do TAR.GZ de controle do C1055. O C1134 repete o teste com o
  pacote de `bfd82b3`, confere 1.519 arquivos e qualifica a atualização
  de `67a9c62`. [C1128](evidence/linux-diskless-preflight-c1128.json) ·
  [C1134](evidence/linux-x86-delivery-package-c1134.json).
  O C1137 confere 1.523 arquivos em Debian limpo e repara a CLI
  truncada. A atualização do C1134 preserva oito arquivos do perfil de
  teste, incluindo AOT e cartão, pelos hashes, tamanhos e datas.
  [C1137](evidence/linux-x86-metal-aligned-c1137.json).
  O C1140 recusa e repara o patch MFIFO antigo no mesmo caminho de
  instalação. O C1141 confere 1.528 arquivos em Debian limpo e restaura
  a CLI e o patch após adulteração, mantendo os marcadores de save e
  cache. [Mac](evidence/macos-mfifo-package-c1140.json) ·
  [Linux](evidence/linux-mfifo-package-c1141.json).
  No C1114, o Mac preparado aplica `677d06f` sobre `5e4574b`. A opção
  explícita do pacote antigo e os comandos padrão do novo reabrem os
  mesmos caches dos dois GoWs, com 13 arquivos de cache e persistência
  preservados. [C1114](evidence/macos-native-default-retail-upgrade-c1114.json).
  O C1057 passa abertura, reparo e atualização a partir de `5e4574b` em VM
  Windows x86_64 limpa e offline, com os marcadores conservados.
  [C1057](evidence/windows-native-default-package-c1057.json).
  O C578 reabre as três extrações no Mac e verifica o inventário e as
  licenças de cada pacote. O verificador recusa um aviso truncado e aceita
  a cópia restaurada com o marcador persistente. [C578](evidence/native-package-inventory-c578.json).
  O C590 gera o ZIP Metal da árvore local até C589 e passa em extração
  isolada com ISO própria, atualização incremental e recuperação no
  mesmo caminho. O C591 confirma primeira abertura e reparo do `f96a410`
  num Debian amd64 sem ferramentas de desenvolvimento, em VM offline
  com Rosetta. O C595 gera o TAR.GZ Linux da árvore local com Rust 1.100.0
  e verifica 1.041 arquivos, abertura da CLI e reparo da extração nova com
  o marcador de save preservado. No C596, o usuário repete a abertura e
  o reparo do pacote atual pelo console da VM. A instalação em máquinas
  de usuário permanece aberta.
  [Mac](evidence/macos-metal-c590-consumer.json) · [Linux `f96a410`](evidence/linux-x86-clean-first-launch-c591.json) · [Linux atual](evidence/linux-x86-current-package-c595.json) · [Validação acompanhada](evidence/linux-x86-interactive-c596.json).
  O TAR.GZ da CI de `bae1ffe` passa abertura limpa e reparo do executável em
  Debian amd64 via Rosetta, com 1.066 arquivos conferidos na extração e após
  o reparo. Os dois marcadores sintéticos de save e cache permanecem intactos.
  [C630](evidence/linux-x86-ci-bae1ffe-clean-consumer-c630.json).
  O C677 repete a abertura e o reparo com o TAR.GZ da CI de `7d01324`.
  Debian 12.15 amd64 via Rosetta confere os 1.106 hashes antes e depois do
  reparo do executável truncado. A VM usa instalação nova em RAM, sem
  rede, disco persistente ou ferramentas de build. Os marcadores de save
  e cache preservam hash, tamanho e horário de modificação.
  [C677](evidence/linux-x86-ci-7d01324-clean-consumer-c677.json).
  O ZIP Metal `5ea5445` passa em uma extração HFS+ com caminho acentuado,
  com boot e retomada da ISO própria, atualização incremental e reparo de
  cópia parcial. Os boots sem janela dos dois GoWs em 1× e 2× repetem os
  ciclos e os contadores GS/VU1 do C592. A migração de `bae1ffe` em APFS
  recusa o manifesto misto, reabre o cache com os mesmos ciclos e preserva
  sete itens por hash e mtime, incluindo o cartão. [C668](evidence/macos-metal-delivery-c668.json).
- [x] Compilar e verificar pacotes nativos na CI com dependências fixadas.
  A CI macOS ARM64 verifica o ZIP básico extraído. Linux x86_64/Vulkan
  (Lavapipe) e Windows x86_64/D3D12 (WARP) compilam e executam uma ISO
  própria pelo pacote extraído. Os três workflows retêm o pacote e o
  recibo por revisão. A prova do pacote Metal ocorre no Mac preparado.
  Os downloads da revisão `f96a410` passam SHA-256, recibos e extração.
  No Mac, a CLI do ZIP base passa assinatura ad hoc, versão e ajuda. Linux
  e Windows passam build, execução, atualização incremental e recuperação
  com ISO própria pela CLI do pacote extraído.
  [Pacotes `f96a410`](evidence/native-packages-f96a410.json) ·
  [Artefatos da CI](evidence/native-packages-ea78738.json) ·
  [Transporte C432](evidence/macos-hosted-candidate-4d7ff89.json) ·
  [Pacote Metal e boots dos GoWs](evidence/macos-metal-c4ed8b1-candidate.json).
  O ZIP Metal `4890034` compila GoW I e II em uma extração nova com rede e
  checkout bloqueados. A CLI extraída reabre os perfis pelo cache a 1×/2×,
  sem janela. Após atualizar a VU1, as retomadas na Hydra e em Rhodes
  registram zero chamadas interpretadas e conservam estado, PCM, capturas,
  cartão e ciclos dentro de cada replay. [Prova ARM64](evidence/macos-metal-4890034-candidate.json).
  O ZIP Metal local C590 compila os dois GoWs com as fontes VIF1/MFIFO de
  C589 e os reabre em 1×/2× sem janela. Os quatro runs completam 1.500
  quadros com zero erros do GS e zero chamadas interpretadas de VU1. Os
  cartões originais e as cópias usadas no ensaio preservam seus hashes.
  [C592](evidence/macos-metal-c592-retail.json).
- [x] Qualificar `bae1ffe` na CI nativa dos três alvos. A segunda tentativa
  passou os cinco jobs obrigatórios após o repositório passar a público.
  Os recibos vinculam à revisão o ZIP base ARM64, o TAR.GZ Vulkan/Lavapipe
  e o ZIP D3D12/WARP. Os três inventários foram conferidos após download.
  [CI C625](evidence/m7-bae1ffe-hosted.json) · [Provas locais C624](evidence/m7-bae1ffe-qualification.json).
- [x] Verificar a revisão publicada `7d01324` nos três alvos da CI e o ZIP
  Metal em extração APFS. Os pacotes x86_64 passam com ISO sintética e GPU
  por software. O mesmo ZIP Metal passa no Mac preparado com ISO sintética,
  retomada, atualização incremental, cancelamento e reparo. Um teste
  pareado local confirma parada no quadro zero quando o processo não tem
  acesso ao dispositivo Metal. [CI C671](evidence/m7-hosted-main-7d01324.json) ·
  [APFS C672](evidence/macos-metal-7d01324-apfs.json).
- [x] Verificar a CLI base ARM64 de `9fcb76b` na CI e o ZIP Metal local
  no Mac preparado. Em nova extração APFS, o C695 confere os 5.156
  arquivos, testa a recuperação com ISO sintética e abre GoW II em
  GS/Metal a 2×. A migração recusa uma instalação mista e preserva dois
  marcadores sintéticos. O macOS confirma que a segunda janela chegou
  ao primeiro plano. O proprietário confirmou a abertura em teste
  acompanhado. [C695](evidence/macos-metal-9fcb76b-c695.json) ·
  [Sessão acompanhada](evidence/macos-metal-9fcb76b-attended.json).
  O C704 repete a validação local com o ZIP de `7b1b50f`. O executável
  parcial e a migração mista são recusados. O reparo e a migração de
  `9fcb76b` preservam a retomada sintética com os mesmos ciclos, hashes
  e horários de modificação dos sete arquivos protegidos. O runner
  recém-compilado reproduz os cinco casos de MAC e STATUS da VU1. Os
  dois jogos compilam pelas ISOs e os quatro boots sem janela em 1×/2×
  preservam cartões e completam 1.500 quadros cada.
  [C704](evidence/macos-metal-vu-package-c704.json).
  O C708 confere os 5.171 arquivos do ZIP `cf6e5a4`, a abertura da CLI e
  o reparo do executável truncado. Os 13 caminhos alterados em relação ao
  C704 ficam em `docs/`. O launcher assinado e os insumos do Metal têm os
  mesmos hashes. [C708](evidence/macos-metal-matched-revision-c708.json).
- [x] Verificar os pacotes Linux e Windows de `9fcb76b` na CI e em VMs
  limpas e offline. A CI executa ISO sintética em Vulkan/Lavapipe e
  D3D12/WARP. Debian amd64 e Windows Server 2022 x64 conferem 1.130 e
  1.137 arquivos, respectivamente, antes e depois do reparo do executável
  truncado. Cada VM preserva dois marcadores sintéticos de save e cache.
  A saída virtual Windows reproduz um tom de controle de 750 Hz. A
  atualização dos dois pacotes de `7d01324` para `9fcb76b` passa na CI.
  [Pacotes e VMs](evidence/m7-x86-clean-vms-9fcb76b.json).
  O C705 gera o TAR.GZ Linux de `ba454f3` em Debian amd64 offline. A
  reaplicação repara o executável truncado e preserva hash, tamanho e
  mtime do marcador sintético. Uma extração separada executa a ISO própria
  em Vulkan/Lavapipe, incluindo abertura normal e com aquecimento em X11
  virtual e retomada com estado idêntico. O runner recompilado reproduz
  os 1.504 bytes dos cinco casos de MAC e STATUS da VU1.
  [C705](evidence/linux-x86-vu-package-c705.json).
  O C709 confere os 1.145 arquivos do TAR.GZ `cf6e5a4`, a abertura da CLI
  e o reparo do executável truncado em Debian amd64 offline. Os 12
  caminhos alterados no inventário em relação ao C705 ficam em `docs/`.
  O launcher e os insumos do Vulkan têm os mesmos hashes.
  [C709](evidence/linux-vulkan-matched-revision-c709.json).
  O C707 compila o ZIP Windows x86_64 de `cf6e5a4` com MSVC em VM offline.
  Uma VM limpa, sem ferramentas de build ou redistribuível MSVC, confere
  os 1.152 arquivos, abre a CLI e preserva dois marcadores sintéticos ao
  reparar o executável truncado. A saída de áudio virtual reproduz um
  tom de controle de 750 Hz. [C707](evidence/windows-d3d12-matched-revision-c707.json).
  O C713 confirma em MSVC a seleção do tar do Windows, a extração de
  um ZIP sintético e o reuso do diretório de fontes. O teste integra
  a sonda da CI Windows desde `cb10d9e`.
  [C713](evidence/windows-system-tar-c713.json).
  O C717 passa nove testes nativos do supervisor de processos, incluindo
  a recusa de um descendente inesperado. O ensaio do launcher para
  durante a configuração do SDL2, na verificação do header `immintrin.h`.
  A execução da ISO própria por esse launcher permanece em validação.
  [C717](evidence/windows-launcher-diagnostics-c717.json).
  O C721 mede 281,701 s para configurar o SDL2 a frio na VM x86_64.
  Com prazo de 360 s na candidata C723, o CMake registra 247,9 s.
  O SDL2 instala e passa na sonda com drivers de teste. Os nove testes
  do supervisor passam. A ISO sintética para na compilação seguinte
  do GS, antes de executar pelo D3D12.
  [C723](evidence/windows-sdl-configuration-c723.json).
  O C733 reutiliza o cache do GS preservado no C729.
  O launcher candidato refaz o link de três executáveis. A ISO sintética
  passa cinco casos em D3D12/WARP e reabre pelo cache por oito quadros.
  Os nove testes do supervisor passam. [C733](evidence/windows-gs-warm-relink-c733.json).
  O C739 verifica no Windows o encerramento do auxiliar de teste iniciado
  por caminho 8.3. A raiz sai com código zero e o Job Object esvazia.
  [C739](evidence/windows-msvc-short-helper-c739.json).
  No C740, o CMake termina a configuração e o supervisor detecta
  `vctip.exe` ativo após a saída da raiz. No C743, o launcher revisado
  compila e encontra um link no perfil de ferramentas do cache antes do
  CMake.
  [C740/C743](evidence/windows-gs-cold-diagnostics-c740-c743.json).
  No C746, o launcher isola o perfil antigo fora do cache do GS. O Ninja
  termina as 191 etapas da compilação fria. O teste específico do perfil
  passa no Windows e a ISO própria passa cinco casos em D3D12/WARP, com
  reabertura pelo cache por oito quadros.
  [C746](evidence/windows-gs-cold-profile-c746.json).
  O C752 gera o ZIP Windows de `10aa92c` a partir de checkout limpo e
  verifica 1.183 arquivos. O C755 repete a primeira abertura e o reparo
  em Windows Server 2022 x64 limpo, com usuário sem elevação. A atualização
  de `cf6e5a4` recupera o manifesto antigo após detectar a mistura de
  versões e reabre o pacote novo com os marcadores de save e cache intactos.
  [C752/C755](evidence/windows-x86-package-c752-c755.json).
  C756 e C757 completam os pacotes Vulkan e Metal da mesma revisão
  `10aa92c`. Os três passam em extração, abertura, reparo e atualização
  de `cf6e5a4`. No Debian amd64 offline sob Rosetta, o pacote preserva
  dois marcadores sintéticos de save e cache. No Mac preparado, o
  executável extraído passa na verificação da assinatura ad hoc.
  Após a atualização, um jogo sintético reabre pelo cache GS/Metal,
  com sete arquivos preservados.
  [C756/C757](evidence/native-packages-10aa92c.json).
  O C760 usa o mesmo ZIP Metal de `10aa92c` com os caches de GoW I e II
  gerados pelo pacote `7b1b50f`. Quatro boots sem janela em 1× e 2×
  completam 1.500 quadros cada e repetem ciclos e contadores do GS
  do C704, com cartões e arquivos AOT preservados.
  [C760](evidence/macos-metal-retail-reopen-c760.json).
  Em uma nova extração do mesmo ZIP, o C761 executa o bootstrap
  documentado e compila as duas ISOs sem rede, com um cache novo
  por jogo. O launcher registra 125 unidades AOT em GoW I e
  128 em GoW II. A verificação e os quatro boots de 1.500 quadros
  em 1× e 2× passam com cartões preservados e zero chamadas
  interpretadas de VU1. [C761](evidence/macos-metal-retail-cold-c761.json).
- [ ] Auditar e completar a [cobertura de cada opção da CLI](cli-validation.md)
  até seu efeito real. Mac tem controles próprios de projeto, frames/escala,
  deadline e limites de descoberta. A continuação nativa direta tem
  [prova Mac/ambos os mixers](evidence/native-incremental.json).
  O ZIP ARM64 `7b4de2a` recompila a mesma ISO sintética com a seleção
  padrão e com `--legacy-gs`. As atualizações de cada perfil preservam
  o cache do outro e o cartão por hash e mtime. A CLI padrão em nova
  extração verifica e executa os dois artefatos Metal após as atualizações,
  com RAM e ciclos iguais ao controle. [C1122](evidence/macos-paired-cli-c1122.json) ·
  [C1123](evidence/macos-metal-updated-replay-c1123.json).
  O ZIP ARM64 `677d06f` distingue os perfis comerciais GS/Metal e
  Web Recomp em `verify`, com recusas por conflito ou recibo ausente.
  [C1097](evidence/macos-retail-paired-legacy-selector-c1097.json).
  O mesmo ZIP reabre os dois GoWs com `--legacy-gs run` em 1× e 2×.
  Os quatro boots sem janela completam 300 quadros com WebGPU ativo
  e preservam o cartão de cada jogo.
  [C1099](evidence/macos-retail-legacy-reopen-c1099.json).
  O C681 confirma a continuação VU de GoW I com a CLI do ZIP Metal
  `7d01324` em um Mac preparado. `verify --native-gs` aceita o perfil
  anterior e o ampliado. [C681](evidence/gow1-hydra-long-route-aot-c681.json).
  Linux também passa com `pcsx2` explícito. Jogos e demais combinações
  mantêm aceite próprio.
  O pacote Linux exige o gate completo. O driver do pacote Windows exige
  precedência, paradas em 1/5/8 quadros, recusa de limites inválidos e
  timeout com inicialização D3D12 observada e Job drenado.
  No C625, a CLI extraída do ZIP Windows `bae1ffe` executa a ISO própria
  em D3D12/WARP com áudio dummy. Omitir `--spu2` seleciona `web-recomp`
  no recibo e no runner, e os controles exercitam os dois seletores
  explícitos. [C625](evidence/m7-bae1ffe-hosted.json).
  Na produção de um novo pacote Linux, o teste incremental usa o
  padrão da CLI e verifica `web-recomp` no recibo e no runner após atualizar
  a VU e o runtime. A migração invoca o script do pacote anterior com `pcsx2`
  explícito e aceita recibos anteriores ao campo de opção. O C594 confirma
  a omissão e a atualização incremental no TAR.GZ Linux `f96a410` com
  Lavapipe. O C598 repete esse teste no TAR.GZ C595 após atualizar a
  instalação `f96a410` no mesmo caminho. O cache anterior reabre e sete
  arquivos preservam hash e mtime.
  [C579](evidence/package-incremental-legacy-spu2-c579.json) · [C594](evidence/linux-x86-default-spu2-c594.json) · [C598](evidence/linux-x86-current-upgrade-c598.json).
  O C601 passa o gate de opções da CLI do TAR.GZ C595 em extração nova,
  incluindo limites de descoberta, escalas até 8× e prazo com o processo
  observado. A janela X11 virtual também passa com áudio dummy.
  [C601](evidence/linux-x86-current-cli-c601.json).
  O C980 confirma as opções da CLI e `--timeout 3` no TAR.GZ Linux
  `5e4574b`. O teste com ISO sintética interrompe e retoma o build
  incremental e preserva RAM, ciclos, cartão e inventário. O convidado
  Debian está offline e usa Vulkan/Lavapipe e SDL dummy.
  [C980](evidence/linux-x86-aligned-cli-c980.json).
  No mesmo pacote, o C1032 confirma a recusa de `build ISO` ordinário
  pela ausência de wgpu-native. O controle com `run --native-gs` reabre
  a mesma ISO sintética pelo cache C980 e confere os resultados literais
  de boot, FIFO e VU1. O fluxo padrão segue pendente de adoção do GS nativo.
  [C1032](evidence/linux-x86-cli-routes-c1032.json).
  O C1038 confere `build-gs auto --iso`, `compile-vu --native-gs` e
  reabertura por `run --native-gs` de 1× a 4× para GoW II no ZIP ARM64
  `5e4574b`. A instalação começa sem cache e a recusa de uma gravação
  truncada preserva o perfil anterior. [C1038](evidence/macos-rhodes-native-package-c1038.json).
  O C1000 atualiza `9160551` para o ZIP Metal `5e4574b` no Mac preparado.
  A atualização offline recusa o manifesto misto e preserva sete arquivos
  de cache e persistência. A CLI da instalação atual confirma projeto,
  frames e escalas, descoberta, seis recusas e encerramento com `--timeout 3`.
  O build incremental com `pcsx2` retoma após `SIGINT` e preserva RAM,
  ciclos e cartão. [C1000](evidence/macos-arm64-aligned-cli-c1000.json).
  Em `67a9c62`, extrações novas do ZIP ARM64 e do TAR.GZ x86_64 repetem
  o gate de opções com a ISO própria em Metal e Vulkan/Lavapipe. Os dois
  casos de descoberta, as escalas até 8× e o timeout têm recibos da CLI
  entregue. O Mac também repete a atualização incremental nativa.
  [C785](evidence/macos-arm64-current-cli-c785.json) · [C786](evidence/linux-x86-current-cli-c786.json).
  Em extração nova do mesmo ZIP ARM64, o C798 prepara as dependências
  fixadas offline e compila os dois GoWs a partir das ISOs. Os perfis passam
  em `verify --native-gs`. Os quatro boots sem janela, em 1× e 2×,
  completam 1.500 quadros por ensaio em Metal, com os mesmos ciclos e
  contadores do GS do C761. [C798](evidence/macos-metal-retail-current-c798.json).
  O C795 confirma o build das duas ISOs de GoW com a CLI extraída do
  mesmo TAR.GZ Linux. Os perfis passam em `verify --native-gs` e os
  quatro boots pelo cache em 1× e 2× repetem os ciclos e contadores do
  C765. O ensaio usa Vulkan/Lavapipe e áudio dummy.
  [C795](evidence/linux-x86-retail-package-c795.json).
  Os dois pacotes também exigem atualização incremental com a CLI
  extraída, incluindo cancelamento e preservação de cartão/cache.
  O TAR.GZ Linux e o ZIP Windows passaram na CI com ISO própria. As
  opções do ZIP Windows passaram nos dois mixers e o incremental em `pcsx2`.
  Em `36ea06f`, a CLI Windows extraída retorna 3× efetivo nos dois mixers.
  O C602 verifica a CLI e os exemplos do lote C600 para o alvo Rust
  Windows x86_64. O C625 confirma a linkedição MSVC e a execução do ZIP de
  `bae1ffe` em D3D12/WARP. [C602](evidence/windows-msvc-cross-check-c602.json) · [C625](evidence/m7-bae1ffe-hosted.json).
  [Integração Linux](evidence/linux-package-cli-options-gate.json) ·
  [Matriz Windows](cli-validation.md#reprodução) ·
  [Prova Windows em 3×](evidence/windows-x86-cli-scale-36ea06f.json) ·
  [Continuação incremental](evidence/native-package-incremental.json) ·
  [Execução do pacote Linux](evidence/linux-x86-package-c4ed8b1.json) ·
  [Execução do pacote Windows](evidence/windows-x86-package-c4ed8b1.json).
- [ ] Qualificar assinatura Developer ID e notarização quando aplicáveis
  ao canal de distribuição. O ZIP local com assinatura ad hoc passou a
  verificação estrita. O canal que exige notarização aguarda uma identidade
  Developer ID e a validação do pacote após aceite pela Apple. A consulta
  do C578 encontrou zero identidades Developer ID no chaveiro acessível.
  [C578](evidence/native-package-inventory-c578.json).
- [x] Abrir a CLI extraída de `ea78738` em Windows Server 2022 x64 limpo e
  offline. `--version` e `--help` passam sem o redistribuível MSVC instalado.
  [Primeira abertura](evidence/windows-clean-launch-2022.json) ·
  [Artefatos dos três alvos](evidence/native-packages-ea78738.json).
- [x] Registrar GoW II com a CLI Windows `f96a410` em VM offline. A descoberta
  para no limite de 1.800 quadros e o build publica o perfil direto com 128
  unidades AOT. `verify` passa e o mesmo cache completa 300 quadros em cada
  escala, 1× e 2×, com ciclos iguais. Os hashes do runner, ELF, origem,
  registro e ISO em leitura são preservados. D3D12/WARP e áudio de teste.
  [GoW II registrado](evidence/windows-x86-package-f96a410-retail-gow2-vm.json).
- [x] Reabrir GoW II em janela Win32 pelo pacote `f96a410` na VM offline.
  Em D3D12/WARP 1×, o C547W chega ao menu e para no limite de 600 quadros,
  com zero erros do GS. O WASAPI entrega PCM ao dispositivo virtual e a
  fila de áudio registra 138 faltas. O C539 havia atingido o limite externo
  de 410 s. [C547W](evidence/windows-x86-package-f96a410-retail-gow2-wasapi-completion.json) ·
  [C539](evidence/windows-x86-package-f96a410-retail-gow2-wasapi.json).
- [x] Registrar GoW I com a CLI Windows `f96a410` em VM offline. A descoberta
  para no limite de 1.800 quadros e o perfil direto tem 125 unidades AOT.
  `verify` passa e o mesmo cache completa 300 quadros em cada escala, 1× e
  2×, com os mesmos ciclos. D3D12/WARP e áudio de teste.
  [GoW I registrado](evidence/windows-x86-package-f96a410-retail-gow1-vm.json).
- [x] Reabrir GoW I e II em janela pela CLI Linux de `f96a410` na VM offline.
  O C538 verifica a extração e observa conteúdo na janela X11 de 960×720,
  com 900 quadros por jogo em 1×. O ALSA entrega PCM a um consumidor virtual
  ritmado a 48 kHz e os contadores registram faltas nos dois jogos.
  [C538](evidence/linux-x86-package-f96a410-retail-window.json).
- [x] Compilar GoW I e II pelo TAR.GZ C595 em uma extração nova na VM
  Linux offline. `verify` passa e cada cache completa 600 quadros em 1× e
  2× em Vulkan/Lavapipe, com ciclos iguais entre escalas, zero erros do GS,
  zero chamadas interpretadas de VU1 e cartões preservados.
  [C606](evidence/linux-x86-current-retail-c606.json).
  No TAR.GZ local C618 de `bae1ffe`, o C623 repete a compilação offline e
  quatro boots sem janela de 600 quadros cada. Os ciclos e contadores do GS
  e da VU1 coincidem com C606. Os cinco itens protegidos por jogo, incluindo
  o cartão, conservam hash e mtime. [C624](evidence/m7-bae1ffe-qualification.json).
  O C765 repete o fluxo em uma extração nova do TAR.GZ de `10aa92c`.
  Bootstrap, build direto das duas ISOs e `verify --native-gs` passam
  no Debian amd64 offline via Rosetta. Os quatro boots sem janela repetem
  os ciclos e contadores do C606/C623, com Vulkan/Lavapipe e áudio dummy.
  [C765](evidence/linux-x86-aligned-retail-c765.json).
  Na VM Windows, a mesma revisão para na configuração fria da zlib.
  O supervisor registra a saída do CMake com código zero e um auxiliar
  MSVC ainda ativo. A repetição para antes do CMake, ao detectar um
  link no perfil dentro do cache de dependências. Os dois ensaios
  terminam antes do AOT do jogo.
  [C768](evidence/windows-x86-aligned-retail-c768.json).
  A candidata MSVC do C770 passa nove testes do supervisor e instala
  zlib, PNG, JPEG e FreeType a frio. O CMake do zstd para no prazo de
  120 s, antes de recompilar código do jogo.
  [C770](evidence/windows-retail-cmake-helper-c770.json).
  O C772 conclui a preparação a frio das dependências, SDL, geradores e
  GS/Direct3D 12 com o perfil das ferramentas separado. A primeira
  descoberta de GoW I alcança 600 quadros e zero erros do host em WARP.
  O prazo externo encerra esse build antes do registro.
  [C772](evidence/windows-retail-first-discovery-c772.json).
  O C779 usa o mesmo launcher MSVC e as dependências já preparadas.
  Em perfil novo, o build registra GoW I, `verify --native-gs` confere
  hashes e arquitetura, e as aberturas pelo cache em 1× e 2× completam
  300 quadros cada, sem erros do GS nem chamadas interpretadas da VU1.
  A VM encerra normalmente. O ensaio usa D3D12/WARP e áudio dummy.
  [C779](evidence/windows-retail-warm-reopen-c779.json).
  O ZIP MSVC de `67a9c62` alinha a revisão dos três candidatos. O C784
  confirma extração, abertura, reparo e atualização de `10aa92c` em uma
  VM Windows x64 limpa e offline, com save e cache de teste preservados.
  Na VM preparada, a mesma CLI registra a ISO sintética, confere o cache
  e roda oito quadros em Direct3D 12/WARP. Os 1.504 bytes do teste VU1
  coincidem com a referência.
  [Pacote C784](evidence/windows-x86-current-package-c784.json) · [Execução da ISO](evidence/windows-x86-current-vu-c784.json).
  No C801, a CLI desse ZIP gera 125 unidades AOT para GoW I a partir da
  ISO com estado novo. O perfil passa na verificação de hashes e
  arquitetura. As reaberturas sem janela em 1× e 2× completam 300 quadros
  cada em Direct3D 12/WARP com áudio dummy, zero erros do GS e o cartão
  preservado. GoW II passa na inspeção e a CLI anuncia a recompilação
  AOT. O monitor encerra a VM abaixo de 8 GiB livres. O build e a
  reabertura de GoW II seguem abertos. [C801](evidence/windows-retail-zip-c801.json).
  No C816, o ZIP Metal de `7eff77c` inclui a receita CRT do C808.
  Uma extração independente prepara as dependências offline e registra a ISO
  sintética pelo launcher do ZIP. Os 29 valores de `SMODE1` conferem.
  O reparo do launcher truncado reaplica o mesmo ZIP e conserva os ciclos de
  reabertura, o cartão e os cinco arquivos do perfil.
  [C816](evidence/macos-metal-crt-package-c816.json).
  No C817, o mesmo ZIP compila as duas ISOs em extração nova. As quatro
  reaberturas headless em 1× e 2× completam 1.500 quadros cada e repetem
  os ciclos e contadores do C798, com os cartões de teste preservados.
  [C817](evidence/macos-metal-crt-retail-c817.json).
  O C820 compila o TAR.GZ Linux x86_64 de `23fe790` em Debian sob Rosetta
  e migra `67a9c62`, com recusa da instalação mista e recuperação do
  manifesto anterior. Um Debian limpo sem disco gravável verifica 1.242
  arquivos e reabre a CLI após reparar o executável truncado. Os
  marcadores de save e cache conservam hashes e datas de modificação.
  [C820](evidence/linux-x86-clean-current-c820.json).
  O C821 compila a ISO sintética CRT pela CLI extraída do TAR.GZ C820.
  Os 24 modos e cinco controles conferem `SMODE1` em Vulkan/Lavapipe 2×,
  no estado do guest e do GS. O verificador do inventário passa antes e
  depois do teste.
  [C821](evidence/linux-x86-vulkan-crt-c821.json).
  No C822, a CLI desse pacote compila as duas ISOs de GoW, verifica os
  perfis e reabre ambos em 1× e 2× sem janela. Nas quatro rodadas em
  Vulkan/Lavapipe com áudio dummy, o limite de 600 quadros, os ciclos
  e os contadores coincidem com o C795. Os cartões de teste e os arquivos
  do cache conservam hash e data de modificação.
  [C822](evidence/linux-x86-current-retail-c822.json).
  O C826 produz o ZIP Windows x86_64 de `274537b` com MSVC offline. Em
  Windows Server 2022 limpo, a CLI abre sem elevação e sem redistribuível
  MSVC. O teste confirma os 1.255 arquivos, repara a CLI truncada e migra
  `67a9c62`, com restauração da versão anterior após a recusa do estado
  misto e preservação dos marcadores de save e cache.
  [C826](evidence/windows-x86-clean-package-c826.json).
  O C830 gera o ZIP Metal ARM64 da mesma revisão, `274537b`, com assinatura
  ad hoc. A extração nova confere 5.274 arquivos e compila a ISO sintética
  com a rede bloqueada no Mac preparado. Os 1.504 bytes da VU1 coincidem
  com a referência. O reparo repete os ciclos da abertura pelo cache e
  preserva o cartão e seis arquivos de teste.
  [C830](evidence/macos-metal-aligned-package-c830.json).
  O C851 repete no mesmo ZIP a matriz de opções da CLI com ISO sintética.
  Os limites de descoberta, quadros, escala e timeout conferem.
  [C851](evidence/macos-metal-aligned-cli-c851.json).
  O C838 compila os dois GoWs pelo mesmo ZIP. As reaberturas em 1× e 2×
  repetem os ciclos e contadores do GS do C817 em 1.500 quadros sem
  janela, com áudio dummy e zero chamadas VU1 interpretadas. Os cartões
  preservam hashes e datas de modificação.
  [C838](evidence/macos-metal-aligned-retail-c838.json).
  O C841 aplica o ZIP C830 à instalação preparada de `67a9c62`. A
  verificação recusa o manifesto misto. O cache sintético reabre antes
  e depois com os mesmos ciclos, com cartão, marcador e cinco arquivos
  AOT preservados. [C841](evidence/macos-metal-aligned-upgrade-c841.json).
  No C861, o ZIP ARM64 de `d929ba5` passa em extração offline e reparo,
  com sete arquivos de cache e dados persistentes preservados. A CLI
  recompila os dois GoWs das ISOs. As quatro reaberturas sem janela em
  1× e 2× repetem os ciclos e contadores do C838 em 1.500 quadros.
  [C861](evidence/macos-arm64-delivery-package-c861.json).
  O C867 migra a instalação preparada de `274537b` para esse ZIP. O
  manifesto misto é recusado e a reabertura após a atualização conserva
  ciclos, cache e cartão. A matriz de opções e o ciclo incremental com
  cancelamento e retomada passam na CLI do ZIP.
  [C867](evidence/macos-arm64-delivery-consumer-c867.json).
  O C890 gera o ZIP ARM64 de `9160551` com o mesmo launcher de `d929ba5`.
  A extração isolada, o reparo e os quatro boots de GoW I/II em Metal
  1× e 2× passam no Mac preparado, com áudio dummy. O C892 migra o cache
  sintético desde `d929ba5` e repete as opções da CLI, o encerramento do
  grupo com `--timeout 3` e o ciclo incremental com cancelamento real.
  [C890](evidence/macos-arm64-current-delivery-c890.json) ·
  [C892](evidence/macos-arm64-current-consumer-c892.json).
  O C831 gera o TAR.GZ Linux x86_64 de `274537b` em Debian sob Rosetta.
  A atualização de `67a9c62` recusa a instalação mista, restaura o
  antecessor e preserva os marcadores de save e cache. Um Debian amd64
  limpo, offline e sem disco persistente confere 1.248 arquivos e reabre
  a CLI após reaplicar o TAR.GZ.
  [C831](evidence/linux-x86-aligned-package-c831.json).
  O C839 usa esse TAR.GZ para verificar 29 casos CRT e compilar GoW I e II
  a partir das ISOs. Os quatro boots em 1× e 2× completam 600 quadros
  com Vulkan/Lavapipe e áudio dummy. Ciclos, contadores, inventário e dados
  dos perfis conferem. [C839](evidence/linux-x86-aligned-retail-c839.json).
  O C849 reabre os dois perfis em janelas X11 com PCM estéreo na saída
  ALSA virtual. Os boots completam 900 quadros e preservam cartões
  e cache. O runtime registra underruns na fila de áudio da VM.
  [C849](evidence/linux-x86-aligned-window-alsa-c849.json).
  O TAR.GZ de `d929ba5` repete atualização, extração limpa e reparo no
  Debian amd64. O pacote contém 1.272 arquivos verificados. Uma extração
  no guest preparado confere os 29 casos CRT de `SMODE1` nos registros do
  guest e do GS, com Vulkan/Lavapipe e áudio dummy.
  [C864](evidence/linux-x86-delivery-package-c864.json).
  A CLI do mesmo TAR.GZ compila os dois GoWs em uma VM Debian offline.
  As quatro reaberturas de 600 quadros em 1× e 2× coincidem com o C839 em
  ciclos, contadores do GS e zero chamadas VU1 interpretadas. Os oito
  grupos de processos encerram e o inventário e os cartões conferem.
  [C866](evidence/linux-x86-delivery-retail-c866.json).
  A CLI do TAR.GZ também passa nos controles de opções, timeout e
  cancelamento com retomada do ciclo incremental. O inventário se mantém
  íntegro na VM Debian com Vulkan/Lavapipe e áudio dummy.
  [C868](evidence/linux-x86-delivery-cli-c868.json).
  O C891 gera o TAR.GZ Linux x86_64 de `9160551` em Debian sob Rosetta.
  A migração desde `67a9c62` preserva os marcadores, e uma sessão sem
  rede em Debian novo confere 1.298 arquivos, repara e reabre a CLI.
  O pacote também passa os 29 casos CRT sintéticos em Vulkan/Lavapipe
  no guest preparado, com áudio dummy. [C891](evidence/linux-x86-current-delivery-c891.json).
  O C967 alinha o TAR.GZ Linux ao ZIP macOS de `5e4574b`. O pacote confere
  1.362 arquivos, atualiza de `67a9c62`, recupera a CLI em Debian limpo
  sem rede e repete os 29 estados CRT de C891 em Vulkan/Lavapipe.
  [C967](evidence/linux-x86-aligned-delivery-c967.json).
  O C972 recompila os dois GoWs das ISOs pelo TAR.GZ atualizado. Os quatro
  boots pelo cache em 1× e 2× completam 600 quadros cada, repetem ciclos
  e contadores GS de C839 e preservam cartões e inventário. O ensaio usa
  Vulkan/Lavapipe e SDL dummy. O aceite físico segue aberto.
  [C972](evidence/linux-x86-aligned-retail-c972.json).
  O C974 alinha o ZIP Windows x86_64 a `5e4574b`. A VM limpa abre a CLI,
  repara a extração e confirma a atualização desde `274537b` com cache e
  save preservados. Com o mesmo ZIP, o teste sintético Direct3D 12/WARP
  passa cinco casos de VU1. O cache para no limite de oito quadros, com
  1.504 bytes de mailbox conferidos e zero chamadas VU1 interpretadas.
  A conferência dos três pacotes verifica 8.119 arquivos.
  [C974](evidence/windows-x86-aligned-delivery-c974.json) ·
  [Inventário](evidence/native-delivery-archives-5e4574b.json).
  No C984, o mesmo ZIP registra GoW I e II em estados novos e compila
  125 e 127 unidades AOT, respectivamente. Os quatro boots em 1× e 2×
  completam 300 quadros com WARP e SDL dummy. Os cartões e arquivos de
  cache mantêm hashes e horários. O coletor confirma as dez operações da
  CLI e o recibo conjunto após o encerramento da VM.
  [C984](evidence/windows-x86-aligned-retail-c984.json).
  O C893 recompila os dois GoWs pela CLI do TAR.GZ `9160551` e repete os quatro
  boots sem janela de 600 quadros em 1× e 2×, com Vulkan/Lavapipe e áudio
  dummy. Ciclos e contadores do GS coincidem com o C839. Os oito grupos
  encerram normalmente, com cartões e caches de teste preservados.
  [C893](evidence/linux-x86-current-retail-c893.json).
  O C895 qualifica as opções da CLI, o timeout de três segundos e a
  retomada do build incremental do mesmo TAR.GZ. A VU1 passa de uma
  chamada interpretada para zero. RAM, ciclos, cartão e inventário
  conferem. [C895](evidence/linux-x86-current-cli-c895.json).
  O C889 produz o ZIP Windows x86_64 de `9160551` offline com MSVC. Na
  VM limpa, a CLI abre sem elevação. A verificação confere 1.305 arquivos,
  repara o launcher truncado e passa na atualização desde `274537b`,
  com dois marcadores de cache e save preservados. Em outro convidado
  offline, o mesmo launcher passa cinco casos de VU1 em D3D12/WARP. A
  retomada completa oito quadros sem janela e zero chamadas interpretadas.
  [C889](evidence/windows-x86-current-delivery-c889.json).
  O C894 recompila GoW I e II a partir das ISOs em perfis novos pelo
  mesmo ZIP. As quatro reaberturas sem janela completam 300 quadros em
  1× e 2×, com D3D12/WARP e áudio SDL dummy. Os ciclos e contadores GS
  conferem com C829/C852, sem erros do GS ou chamadas VU1 interpretadas.
  Os cartões de teste são preservados e o convidado encerra normalmente.
  [C894](evidence/windows-x86-current-retail-c894.json).
  O C955 reconfere 7.927 membros dos três pacotes de `9160551` e compara
  as fontes com a main `82ac8a7`. A única mudança fora da documentação
  limpa uma fixture num teste Rust em Unix. O arquivo entra inteiro no
  inventário de insumos do GS nativo e no hash do adaptador dos geradores
  Windows. Os dois hashes mudam. A CI da revisão de entrega e os aceites
  por plataforma continuam abertos.
  [C955](evidence/native-delivery-source-scope-c955.json).
  O C834 verifica a árvore GS extraída no controle C833 e usa a CLI do
  ZIP Windows `274537b`. A fixture VU1 compila e reabre pelo cache em
  Direct3D 12/WARP. Ao fim de oito quadros sem janela, os 1.504 bytes do
  mailbox conferem, com áudio dummy e sem chamadas VU1 interpretadas.
  [C834](evidence/windows-x86-prepared-warp-c834.json).
  O C837 qualifica a extração fria do módulo corrigido em MSVC. A árvore
  fixada passa e a pasta temporária é retirada. O C889 exercita a fixture
  com a correção no ZIP de entrega. [C837](evidence/windows-gs-source-extraction-c837.json).
  O C829 usa o ZIP `274537b` para recompilar GoW I e II de ISOs somente leitura.
  GoW I completa 300 quadros em 1×. GoW II completa 300 quadros em 1× e 2×,
  com os mesmos ciclos e cartão preservado. Os três boots usam WARP e áudio
  dummy, com zero erros do GS e zero chamadas VU1 interpretadas. A sonda de
  processos da VM expira antes de iniciar GoW I em 2×.
  [C829](evidence/windows-x86-aligned-retail-c829.json).
  O C852 reabre GoW I em 2× pelo mesmo cache do ZIP Windows. O runner
  completa 300 quadros com os mesmos ciclos e qwords do GS de 1×.
  O recibo no disco da VM confirma o encerramento da CLI apesar do
  código ausente na leitura do supervisor PowerShell. [C852](evidence/windows-x86-aligned-gow1-scale-c852.json).
- [ ] Qualificar os pacotes Linux x86_64/Vulkan e Windows x86_64/D3D12
  com GPU e dispositivo de áudio físicos. Os builders, a instalação e a
  recuperação em ambientes preparados já passam com ISO própria, GPU por
  software e áudio de teste. [Pacotes verificados](evidence/native-packages-f96a410.json).

### M8 — Generalização

Após a prévia, amplie as campanhas de GoW I/II, a validação diferencial de
EE/FPU/VU/VIF e o sincronismo audiovisual em sessões longas. Qualifique 4×
e saída 4K em mais cenas, a matriz completa da CLI e instalações com GPU,
áudio e controle físicos em Linux e Windows x86_64. As regressões que
bloqueiem o fluxo jogável da prévia continuam com prioridade imediata.

O alvo é um framework para jogos de PS2 em geral. GoW I/II são os primeiros
casos de validação. Manifests devem fornecer nomes, opções e conhecimento de
compatibilidade. O fluxo genérico identifica e tenta construir uma ISO PS2
válida sem cadastro manual do título, com `build-gs auto` no caminho nativo.
A prova própria em Metal confere AOT, FIFO/VU, execução e abertura pelo cache;
o terceiro jogo real mantém seu gate abaixo. [Escopo](evidence/generic-iso-profile.json).

- [x] Preparar identificação/configuração genéricas, com builds e saves
  separados por identidade, preservando os caminhos existentes dos GoWs.
  A escolha do ELF validado também segue para a extração nos dois adaptadores,
  com regressão própria de variações `BOOT2`. [Escopo](evidence/generic-boot-binding.json).
- [ ] Selecionar e registrar um terceiro jogo/edição antes de executar o
  teste. A ISO adicional será fornecida pelo proprietário; o gate fica
  pendente enquanto isso. Uma falha mantém o título e o critério abertos.
- [ ] Partir de instalação sem AOT, receipt, código gerado ou save prévio
  desse título; executar o mesmo fluxo público da release desde a ISO.
- [ ] Alcançar menu e gameplay com progressão observável, conferir imagem,
  áudio e comandos e fazer um ciclo real de save/load pela interface do jogo.
- [ ] Encerrar e abrir novamente pelo cache, reutilizando EE/VU compilados e
  recuperando o save persistente. Registrar faltas de cobertura e fallbacks.
- [ ] Registrar edição/hashes, alvo/backend, comandos e motivos de parada,
  com revisão independente. Validar primeiro no Mac/Metal e repetir nos
  pacotes Linux/Vulkan e Windows/D3D12 quando esses ambientes estiverem prontos.

A [bancada de generalização](compatibility.md#bancada-de-generalização)
prioriza Jak and Daxter, seguido de Gran Turismo 4, Metal Gear Solid 3 e
Shadow of the Colossus. São propostas por mecanismo; edição e cena ficam
registradas antes da execução, conforme a ISO disponível.

Física, IA e animações pertencem à lógica recompilada de cada jogo. A
validação observa movimento, colisões e cadência na execução integrada;
divergências devem ser localizadas nos mecanismos compartilhados antes de
qualquer correção, preservando o comportamento original.

Correções atuam nos mecanismos compartilhados. O resultado entra na matriz
por jogo/edição/plataforma; um terceiro título aprovado amplia a cobertura
observada, sem certificar automaticamente todo o catálogo.

Retomar dos saves preservados e ampliar as cenas por jogo. Não há percentual
único de conclusão da campanha. [Decisões](research.md) ·
[Desenvolvimento](development.md).

### M9 — Interface e configuração automática

Ao apontar para a ISO, a pessoa vê o progresso da primeira compilação e
pode jogar com uma configuração inicial segura. A interface reutiliza o
launcher Rust e os mesmos builds, caches e saves da CLI. Após uma medição,
aplica o perfil recomendado de vídeo e oferece os ajustes compatíveis.

- [ ] Detectar CPU, RAM, GPU, backend, orçamento de memória gráfica quando
  disponível e modo da tela. Escolher um ponto de partida com essas capacidades.
- [ ] Medir cenas representativas com o jogo aquecido. Subir a escala interna
  e os efeitos gráficos enquanto a imagem e o áudio sustentarem a cadência
  original. Em títulos de 60 FPS, verificar a cadência de 60 (59,94 em NTSC)
  com os tempos dos quadros apresentados (incluindo p95 e p99). No áudio,
  medir faltas de amostras e intervalos entre callbacks. Medir a resolução de
  saída separadamente e manter as cadências originais dos demais jogos.
- [ ] Salvar localmente a recomendação por jogo, hardware, backend, driver e
  modo de tela. Revalidar quando essas condições mudarem. Mostrar a maior
  configuração verificada, permitir ajuste manual e recuperar o último perfil
  estável se uma tentativa falhar.
- [ ] Detectar e priorizar o controle conectado, aplicar o mapa da família do
  dispositivo e mostrar os botões correspondentes. Cobrir conexão, reconexão,
  teste dos comandos, remapeamento e atalhos reservados pelo sistema.
- [ ] Qualificar o fluxo completo em macOS/Metal, Linux/Vulkan e Windows/D3D12
  com hardware de entrada e com folga. Usar GoW I, GoW II e o terceiro título
  validado na M8. Conferir a recomendação contra medições manuais e verificar
  os caminhos de troca de GPU, tela e controle. [Hardware de referência](distribution.md#configuração-de-referência-para-windows-e-linux)
