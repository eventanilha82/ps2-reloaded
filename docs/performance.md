# Desempenho

**Português (Brasil)** · [English](en/performance.md)

## Execução aquecida

O jogo usa o executável C++ AOT já compilado. Um início normal não traduz
MIPS nem recompila VU. O launcher Rust confere a ISO, o ELF e o runner antes
de iniciar o processo; essa leitura integral pertence ao tempo de preparação.
`refresh-runtime` recompila apenas dependências invalidadas e refaz EE quando
a revisão do gerador muda. Saves ficam fora desse cache.

O bootstrap e `script/build_and_run.sh` usam o perfil Rust release por padrão.
O perfil de desenvolvimento continua nos checks; `--debug` no script abre
o build de desenvolvimento no LLDB. O caminho release conserva as mesmas
verificações SHA-256, receipts, arquitetura e supervisão.

Na medição inicial no Apple M4, `verify` caiu de aproximadamente 64 s para
4 s em cada título. É uma passagem pareada por jogo, com cache de arquivos
do sistema não controlado. Não mede compilação, FPS ou tempo até gameplay.
[Valores, comandos e limites](evidence/launcher-profile.json).

## Perfil do jogo

Meça o caminho final com UI, consumidor GS e áudio ativos. Captura de frames,
driver de áudio dummy, GS desligado e `PS2_TIME` mudam o trabalho ou o
agendamento; servem a diagnósticos separados. Registre cena, runner, escala,
backend, frame times, trabalho CPU/GPU/VU e falhas de áudio. FPS da janela
e ausência de estalos não demonstram equivalência de timing com o PS2.

## Tempo dos comandos GS/Metal

O host habilita a API de timing do GS original e acumula o tempo dos command
buffers concluídos. A apresentação entrega sua amostra pelo callback existente;
a coleta no proprietário do GS drena apenas o restante. Leituras SDL usam o
handoff atômico já existente. A consulta não introduz flush ou espera pela GPU.

`GPU cmd … ms/f` divide o incremento do intervalo pelos frames concluídos no
host. É uma média assíncrona de comandos GS, sem equivalência a utilização total
do chip ou latência de um frame específico. Sem suporte, o título mantém
`GPU timing n/d`. O log final declara `available` e `completed_command_ms`.
A leitura dos timestamps segue os [pontos de conclusão do Metal](https://developer.apple.com/documentation/metal/mtlcommandbuffer/gpustarttime).

A fixture `ps2_reloaded_gs_runtime_checks`, excluída do build normal, verifica
GPU real, pixels, handoff, estado e ciclo de vida em 1×/2×/4×. Os replays dos
dois jogos em 2× preservam imagens, comandos, ciclos e snapshots finais.
Captura, readback e save/load contribuem trabalho e não homologam desempenho
interativo. [Evidência e limites](evidence/gs-metal-timing.json).

### Diagnóstico sem janela em 1×–4×

Uma passagem por escala, no M4, reaplicou a sequência de carga de cada jogo
em processos novos com áudio dummy. As oito execuções terminaram no limite
de quadros, sem erro no GS. Ciclos EE, qwords GIF e chamadas VU1 interpretadas
coincidiram entre escalas por título. A contagem de primitivas varia em 1×.

| Tempo médio dos comandos Metal por quadro emulado | 1× | 2× | 3× | 4× |
|---|---:|---:|---:|---:|
| GoW I | 2,40 ms | 3,53 ms | 4,25 ms | 4,43 ms |
| GoW II | 1,89 ms | 3,28 ms | 3,71 ms | 3,86 ms |

O tempo Metal cobre o processo inteiro. O tempo de CPU e o intervalo medido
com duas esperas do GS são registrados separadamente. FPS de apresentação,
áudio real e saída 4K exigem sessão com janela.
[Medição e comandos](evidence/gs-metal-headless-scales.json).

### Medição das transições de janela

As sessões em 2× estão preparadas para The Hydra Attacks em GoW I e o
banho de Rhodes em GoW II. Os controles sem janela preservam estado final,
PCM e ciclos com a instrumentação. A sessão visível de GoW II mediu
`nextDrawable` em 1.019 ms ao perder foco e 604–808 ms em tela cheia. O
CoreAudio continuou pedindo amostras enquanto a fila do GS atrasava o
produtor de PCM. [Preparação](evidence/metal-attended-preparation.json) ·
[Transições em Rhodes](evidence/metal-window-drawable-audio.json)

O GS prepara um drawable por vez fora da fila de render. O prazo de 8 ms
vale para pedidos do estado atual da janela e da geração atual da camada.
Após suspensão ou resize, o pedido anterior termina no worker e seu
resultado é descartado. As chamadas seguintes do GS usam o caminho de
quadro pulado enquanto esse pedido termina. O detach também invalida o
pedido. A sonda C1135 mantém a aquisição bloqueada e verifica as transições
por suspensão e resize. A superfície de teste conserva a camada, a VRAM
e os snapshots de referência em 1×, 2× e 4×.
[C1135](evidence/metal-stale-drawable-wait-c1135.json).

Na repetição do ensaio interativo C505, a fila do GS teve mediana de
59,9 FPS. O áudio teve zero faltas nos 1,5 s após cada um dos seis
comandos de tela cheia e uma falta fora desses intervalos. Uma rodada
anterior registrou queda de FPS e faltas de áudio. A M6 exige escuta e
tempos dos quadros exibidos nas transições dos dois jogos.
[Prova e limites](evidence/metal-window-drawable-audio.json)

Na sessão jogada com o DualShock 4, o usuário ainda ouviu cortes. O primeiro
ciclo de tela cheia teve três faltas nos 1,5 s após o início das transições
e o segundo teve uma. A sessão registrou 49 ao todo. Um controle separado em
600 quadros sem janela gerou PCM idêntico ao build `c4ed8b1`.
[Sessões e controle PCM](evidence/metal-window-drawable-audio.json)

### Rhodes com foco e CoreAudio em 1×–4×

No Apple M4, cada rodada usa o checkpoint da sua escala e mede três perdas
e três retornos de foco. O macOS registra a alternância de aplicativos e
a janela do jogo confirma cada evento. As quatro rodadas terminam no
quadro 5.040 com os mesmos ciclos EE e qwords GS e zero chamadas VU1 interpretadas.

| Medida com a janela em foco | 1× | 2× | 3× | 4× |
|---|---:|---:|---:|---:|
| p99 entre apresentações Metal | 16,67 ms | 16,67 ms | 16,67 ms | 16,67 ms |
| Mediana do tempo de comandos GPU por quadro | 3,49 ms | 4,56 ms | 7,28 ms | 9,62 ms |
| Mediana de CPU do processo em relação a um núcleo | 87% | 87% | 87% | 87% |

Os intervalos de apresentação usam os trechos de foco contínuo. O maior
intervalo foi de 33,334 ms. Em cada rodada, os 2.065
callbacks do CoreAudio registram zero faltas. A janela produz um drawable
de 1920×1440. A escuta, a saída 4K e as sessões prolongadas mantêm
validação própria. [Dados brutos e reprodução](evidence/metal-rhodes-live-scales.json).

### Transições na Hydra em 2×

GoW I usa o checkpoint de The Hydra Attacks. Três rodadas confirmam três
ciclos de alternar aplicativos, três de tela cheia e três de minimizar e
restaurar. Nas três rodadas o CoreAudio registra zero faltas em 2.065
callbacks por rodada. O drawable é de 1920×1440 em janela e 4480×2520 na tela
cheia. O p99 entre apresentações em foco é de 16,67 ms em cada rodada. O
replay ainda executa 44.880 chamadas VU1 pelo interpretador. A escuta
continua pendente. [Medições da Hydra](evidence/metal-hydra-window-focus.json).

### Runners do ZIP ARM64 em janela

Os runners gerados pelo ZIP `4890034` reproduzem The Hydra Attacks e Rhodes
em Metal 2×, com CoreAudio na saída integrada do Mac. Os bundles de teste
recebem assinatura ad hoc. As seções Mach-O e os bytes das bibliotecas do
runner registrado são conferidos. Em cada jogo, uma rodada confirma troca
de aplicativo, tela cheia do macOS e minimizar/restaurar. Outra confirma
a entrada e a saída por F11 antes e depois de minimizar/restaurar, com foco
da janela verificado antes de cada tecla.

| Trecho | Rodada | Mediana da cadência GS em foco | Mediana do tempo de comandos Metal por quadro do host | Mediana de CPU em relação a um núcleo |
|---|---|---:|---:|---:|
| Hydra | Ações do macOS | 59,8 FPS | 5,23 ms | 80% |
| Hydra | F11 | 59,9 FPS | 5,49 ms | 79% |
| Rhodes | Ações do macOS | 59,9 FPS | 5,085 ms | 86% |
| Rhodes | F11 | 59,9 FPS | 4,92 ms | 85% |

Cada rodada completa 2.640 quadros convidados, com os mesmos ciclos EE da
retomada sem janela do pacote e zero chamadas VU1 interpretadas. A fila de
áudio registra zero faltas nas 2.065 solicitações por rodada. A cadência GS
usa amostras de cerca de um segundo. O C537 mede os quadros exibidos no
mesmo pacote. A escuta segue aberta.
[Dados e comandos](evidence/metal-package-window-coreaudio.json).

### Tela cheia a 4480×2520 no ZIP ARM64

O C1189 reanalisa a apresentação em Metal 2× da rodada C1151. A janela
de análise começa 500 ms após a confirmação do AppKit e termina 250 ms
antes do pedido de saída da tela cheia. Em GoW I, 38 intervalos duram
dois períodos do monitor. Desses, 29 caem na segunda metade da amostra.
A aquisição de imagens do Metal tem p99 de 28,93 ms em GoW I e 11,60 ms
em GoW II. Nenhuma aquisição retorna nula nos dois trechos. A causa dos
atrasos e a escuta requerem uma rodada nova.
[C1189](evidence/macos-fullscreen-trace-recheck-c1189.json).

A CLI do ZIP C1150 recompila os dois runners no C1191. O teste restaura
os executáveis do ZIP privado. Com os intermediários na Lixeira, ambos
reabrem os mesmos checkpoints em Metal 2× sem janela e
avançam 121 quadros com os mesmos ciclos da primeira abertura, cartões
preservados e zero chamadas VU1 interpretadas. Os executáveis recompilados
têm hashes próprios. [C1191](evidence/macos-package-window-runners-restore-c1191.json).

Em tela cheia a 2× e 4480×2520, o C1193 mede 57,26 apresentações/s em
GoW I e 57,64 em GoW II, por 48,23 segundos cada. O intervalo no p99
é de 33,33 ms nos dois jogos, com 132 e 114 intervalos de dois
períodos do monitor. O CoreAudio integrado registra zero faltas e
nenhum intervalo entre callbacks acima do dobro do nominal nas
transições. Cada checkpoint roda com zero chamadas VU1 interpretadas.
A meta de 60 FPS sustentados e a escuta acompanhada seguem abertas. [C1193](evidence/macos-metal-sustained-fullscreen-c1193.json).

Os runners de diagnóstico C1196 alternam entre 8 e 13 ms de espera pelo
drawable. Ambos reproduzem os checkpoints em 2× sem janela com os mesmos
ciclos e cartões. A comparação ao vivo exige a VM Windows desligada. [C1196](evidence/macos-metal-drawable-wait-preparation-c1196.json).

O C1212 compara 8, 13, 13 e 8 ms em sequência, com 48,23 s por rodada em
tela cheia a 2× e 4480×2520. Com 13 ms, GoW I sobe de 57,06–57,10 para
59,32–59,34 apresentações/s e GoW II de 57,35–57,57 para 59,40–59,52.
As rodadas de 8 ms registram 114–140 esperas expiradas. As de 13 ms
registram 20–30. O CoreAudio integrado registra zero faltas nas oito
rodadas. Um intervalo de 83,33 ms em GoW I com 13 ms mantém em aberto a
qualificação da cadência. A escuta, a troca de aplicativo e a retomada
após minimizar seguem com aceite próprio. [C1212](evidence/macos-metal-drawable-wait-live-c1212.json).

O C1239 cruza as aquisições e apresentações nas mesmas oito rodadas.
Com 13 ms de espera, nos 114 intervalos de dois ou mais períodos, o
próximo drawable exibido foi adquirido 32,72 a 33,09 ms antes do primeiro
refresh esperado pela cadência de 60 Hz. Só um dos 114 contém um registro
de espera expirada. O trace registra aquisição e apresentação. Falta
medir o envio e a conclusão dos comandos do mesmo drawable.
[C1239](evidence/macos-fullscreen-drawable-phase-c1239.json).

O C1242 liga o envio e o término do comando Metal ao drawable exibido
em 3.591 apresentações de GoW I. Na rodada em janela a 1920×1440,
o comando do próximo drawable exibido terminou na GPU 14,84 a 36,22 ms
antes do primeiro refresh esperado nos quatro intervalos longos. O
maior intervalo foi de 66,67 ms. A confirmação de foco e a repetição
em tela cheia continuam abertas.
[C1242](evidence/macos-metal-present-command-phase-c1242.json).

O C1246 usa a mesma sonda em GoW I, com Metal 2× e foco confirmado.
Em um drawable de 4480×2520, a sessão mede 59,67 apresentações/s por
48,23 s. Os 2.817 callbacks de áudio registram zero faltas de amostras.
Nos 16 intervalos de 33,33 ms, o comando associado ao próximo drawable
termina de 10,88 a 13,94 ms antes do primeiro refresh previsto. Dez
intervalos de um período têm margem na mesma faixa. A escuta e o aceite
das transições nos dois jogos continuam em validação.
[C1246](evidence/macos-metal-focused-command-phase-c1246.json).

Em GoW II, o C1247 repete a medição a 2×, com foco e tela cheia
confirmados. São 59,42 apresentações/s em 48,23 s e zero faltas nos
2.817 callbacks contados pelo runtime. Nos 28 intervalos de dois períodos, o
comando do próximo drawable termina antes do primeiro refresh esperado.
As margens de conclusão se sobrepõem às dos intervalos de um período.
A causa da cadência irregular e a escuta nas transições seguem em validação.
[C1247](evidence/macos-metal-rhodes-focused-command-phase-c1247.json).

O C1249 reanalisa as duas sessões. A mediana entre a aquisição do
drawable e a chamada `presentDrawable:` passa de 0,055 para 16,695 ms
em GoW I e de 0,105 para 16,763 ms em GoW II nos intervalos de dois
períodos. Nos 44 intervalos longos, as apresentações são consecutivas
no rastro de comandos e nenhuma expiração foi registrada entre aquisição
e `commit`. O instante em que a thread gráfica recebe o drawable ainda
precisa ser medido.
[C1249](evidence/macos-metal-drawable-bind-timing-c1249.json).

Em GoW II, o C1250 acrescenta uma marca na rotulagem do encoder `Present`.
A mediana entre a aquisição e essa marca é 16,856 ms nos 21 intervalos
de dois períodos. Da marca a `presentDrawable:`, a mediana é 0,004 ms
em ambos os grupos. Ainda falta medir a entrega do drawable ao GS e
o trabalho que antecede a abertura do encoder.
[C1250](evidence/macos-metal-present-encoder-phase-c1250.json).

O C1251 mede a entrada de `BeginPresent` e o retorno de `take` em GoW II.
Nos 19 intervalos de dois períodos, o drawable já estava adquirido havia
17,166 ms na mediana ao entrar em `BeginPresent`. O máximo de `take`
nesses intervalos é 0,333 µs. A distribuição da espera antes de
`BeginPresent`, entre o envio do frame, a fila do GS e o escalonamento do
host, ainda precisa ser medida.
[C1251](evidence/macos-metal-drawable-handoff-phase-c1251.json).

O C1252 acompanha o mesmo frame do EE até o Metal em GoW II. Em 27 dos 28
intervalos longos, `CAMetalLayer.nextDrawable` já havia retornado quando
o EE iniciou o envio. A mediana dessa antecedência é 11,689 ms no grupo. O repasse VU → GS
tem mediana de 0,147 ms. O intervalo de 50 ms tem uma espera de 58,186 ms
entre o envio e o repasse pela VU. Com saída CoreAudio, o runtime registra
2.817 callbacks e zero faltas. A sonda do AudioQueue registra 2.824 callbacks.
O efeito do controle de cadência do host ainda
precisa de um teste com a mesma cena.
[C1252](evidence/macos-metal-present-queue-phase-c1252.json).

O C1256 reduz o callback CoreAudio de 21,333 para 10,667 ms na mesma cena
de GoW II. A taxa sobe de 59,52 para 59,73 apresentações/s. O maior intervalo
passa de 33,33 para 83,34 ms, com espera de 74,52 ms entre o repasse da VU
e o consumo pelo GS no pior caso. A rodada com 512 quadros de áudio registra
84 chamadas VU1 interpretadas e termina com três ciclos a menos. O runtime
registra zero faltas de áudio nas duas rodadas. O perfil de 512 fica fora
do aceite. [C1256](evidence/macos-metal-coreaudio-period-pair-c1256.json).

### Apresentação em UHD

O teste redimensiona a janela pelo SDL e confirma 3840×2160 nos drawables
apresentados pelo Metal. Cada rodada no Apple M4 usa um checkpoint da
escala interna e registra 2.640 quadros convidados e 2.065 callbacks do
CoreAudio. As três rodadas registram zero faltas de áudio e zero chamadas
VU1 interpretadas.

| Trecho | Escala interna | Apresentações por segundo em foco | p99 entre apresentações | p50 do tempo de comandos GPU por quadro |
|---|---:|---:|---:|---:|
| Hydra | 2× | 59,85 | 16,67 ms | 5,10 ms |
| Hydra | 4× | 59,68 | 16,67 ms | 8,92 ms |
| Rhodes | 4× | 59,83 | 16,67 ms | 9,60 ms |

As métricas de apresentação usam intervalos de foco contínuo em UHD. O
teste da Hydra usa o AOT ampliado de C524. A escuta e o launcher integrado
mantêm aceite próprio. [Replay VU1](evidence/metal-hydra-vu-window-span.json) · [Medições UHD](evidence/metal-uhd-presentation.json).

### Matriz UHD do ZIP da prévia

O ZIP ARM64 `70de457` gera os runners Metal usados nesta medição no M4.
Atenas (*God of War*) e Rhodes (*God of War II*) repetem a sequência de
menu e o cartão de cada jogo nas quatro escalas. Cada rodada gera um
checkpoint na escala testada e mede 28 s da cena em foco, com entrada
neutra e drawable de 3840 × 2160.

| Escala interna | Atenas (apresentações/s) | Rhodes (apresentações/s) | Atenas p99 (ms) | Rhodes p99 (ms) |
|---|---:|---:|---:|---:|
| 1× | 59,75 | 60,00 | 16,67 | 16,67 |
| 2× | 59,71 | 59,75 | 16,67 | 16,67 |
| 3× | 60,00 | 59,96 | 16,67 | 16,67 |
| 4× | 59,68 | 59,75 | 16,67 | 16,67 |

Em 4×, o maior intervalo entre apresentações foi de 33,33 ms nas duas
cenas. O tempo médio dos comandos Metal por quadro convidado foi de
12,12 ms em Atenas e 12,05 ms em Rhodes. A RAM do EE nos checkpoints
de partida coincide por jogo nas quatro escalas.

A fila de áudio registrou zero faltas em 13.904 callbacks do runtime via
CoreAudio nas oito execuções. A escuta nas transições e a cobertura de
outras cenas seguem com aceite próprio.
[C1278](evidence/macos-metal-preview-scales-c1278.json).

### Cadência de apresentação do pacote ARM64

O C537 lê `MTLDrawable.presentedTime` nos bundles de medição montados com
os runners gerados pelo ZIP `4890034`. A sonda usa os horários em que o Metal
informa ter exibido cada quadro. Os ensaios da Hydra e de Rhodes usam
entrada neutra e o checkpoint da escala. Cada rodada em janela executa 2.640
quadros do jogo. Em UHD,
cada rodada executa 5.280 quadros, com cerca de 85 s medidos em foco.
[API de apresentação do Metal](https://developer.apple.com/documentation/metal/mtldrawable/presentedtime).

| Escala interna | Saída | Hydra (apresentações/s) | Rhodes (apresentações/s) | p99 nos dois jogos |
|---|---|---:|---:|---:|
| 1× | 1920×1440 | 59,88 | 59,79 | 16,67 ms |
| 2× | 1920×1440 | 59,77 | 59,81 | 16,67 ms |
| 3× | 1920×1440 | 59,46 | 59,53 | 16,67 ms |
| 4× | 1920×1440 | 59,79 | 59,86 | 16,67 ms |
| 4× | 3840×2160 | 59,79 | 59,81 | 16,67 ms |

O maior intervalo fica em cerca de 33,3 ms em UHD e de 50 ms em 3× nos
dois jogos. Em UHD, a mediana do tempo de comandos Metal por quadro do host
é de 9,28 ms na Hydra e de 9,36 ms em Rhodes. Os dados também registram as
medianas de CPU e espera da VU e a dimensão do raster em cada checkpoint.

Na rodada de Rhodes com trocas de janela em 2×, o p99 dos trechos em janela
com foco foi de 33,33 ms. A apresentação voltou durante a restauração. Após
a segunda leitura do Accessibility confirmar a janela restaurada, o próximo
drawable de 1920×1440 apareceu em 5,26 ms na Hydra e em 7,36 ms em Rhodes.
O CoreAudio registrou zero faltas em 28.910 callbacks nas 12 rodadas medidas.
A confirmação por escuta durante o jogo segue aberta.
[Matriz, dados brutos e reprodução](evidence/metal-package-presentation.json).

### Runner do ZIP de entrega em 2× e 4× sem janela

O C1035 usa os runners gerados pelo ZIP ARM64 `5e4574b` no Apple M4
com Metal e áudio SDL dummy. O pacote recusou os checkpoints v47
anteriores no quadro zero. Cada jogo gerou um checkpoint v46 pelo menu
original em cada escala antes da medição.

| Trecho | Escala interna | Quadros executados por segundo | Tempo de comandos Metal por quadro | Chamadas VU1 interpretadas |
|---|---:|---:|---:|---:|
| Hydra | 2× | 74,31 | 1,507 ms | 774.098 |
| Hydra | 4× | 72,16 | 4,296 ms | 774.098 |
| Rhodes | 2× | 37,35 | 2,783 ms | 2.298.998 |
| Rhodes | 4× | 35,75 | 7,776 ms | 2.298.998 |

A Hydra completa 5.460 quadros e Rhodes completa 2.640 por rodada. Entre
2× e 4×, cada jogo mantém os ciclos do EE, contadores do GS, RAM final do
EE/IOP/SPU2 e PCM. A taxa inclui a carga do estado, os dumps e a saída do
runner. A rodada da Hydra em 2× usa os horários do recibo do processo. O
tempo Metal vem dos comandos concluídos, medidos de forma assíncrona. A
cadência exibida, a escuta e a saída 4K desta revisão seguem abertas.
[Dados e reprodução](evidence/metal-delivery-offscreen-c1035.json).

### Rhodes com AOT VU1 ampliado

O C1037 recompila 206 entradas VU1 observadas durante o replay de Rhodes
com o `compile-vu --native-gs` do pacote. Um controle gerado por
`refresh-runtime --native-gs` conserva a cobertura VU1 original e usa os
mesmos insumos SDL e GS/Metal da candidata. Cada rodada executa 2.640
quadros usando o mesmo checkpoint e cartão de teste para sua escala.

| Escala interna | Controle sem janela | AOT ampliado sem janela |
|---|---:|---:|
| 2× | 36,10 quadros/s | 96,25 quadros/s |
| 4× | 34,63 quadros/s | 102,12 quadros/s |

As chamadas VU1 interpretadas caem de 2.298.998 a zero em cada escala.
Ciclos, contadores do GS, RAM final do EE/IOP/SPU2 e PCM coincidem. O
cartão de teste permanece intacto. A taxa inclui carga, dumps e saída,
com uma rodada por perfil e escala. A validação no build padrão, a
cadência em janela, a escuta nas transições e a saída 4K seguem abertas.
[Dados e reprodução](evidence/gow2-rhodes-delivery-vu-c1037.json).

O C1038 aplica as mesmas entradas com a CLI do ZIP `5e4574b` em uma
extração nova. O runner registrado repete Rhodes em quatro escalas.

| Escala interna | Raster no checkpoint | Quadros executados por segundo |
|---|---:|---:|
| 1× | 512×448 | 104,08 |
| 2× | 1024×896 | 100,82 |
| 3× | 1536×1344 | 103,93 |
| 4× | 2048×1792 | 103,02 |

Cada replay executa 2.640 quadros sem janela, com entrada neutra e zero
chamadas VU1 interpretadas. Ciclos, tráfego GIF, RAM final e PCM coincidem
com a referência em todas as escalas. Os contadores completos do GS também
coincidem nas comparações de mesma escala em 2× e 4×. A cadência exibida,
a escuta e a saída UHD desse runner permanecem abertas.
[Medições no ZIP extraído](evidence/macos-rhodes-native-package-c1038.json).

O C1069 verifica as escalas efetivas de 2×, 3× e 4× no fluxo padrão do
ZIP ARM64 `677d06f`, a partir dos caches dos dois GoWs. Cada abertura
termina no limite de 1.500 quadros sem janela. Para cada jogo, os ciclos,
todos os contadores do GS, os 36 MiB de memória e o PCM coincidem nas três
escalas, com zero chamadas VU1 interpretadas. A cadência exibida, a saída
4K e a escuta em CoreAudio têm aceites próprios.
[C1069](evidence/macos-retail-default-scales-c1069.json).

### Replay da Hydra no ZIP com GS nativo como padrão

O C1075 acrescenta 130 entradas VU1 com `compile-vu` da CLI padrão do ZIP
ARM64 `677d06f`. Em estado separado, `refresh-runtime` recompila o
controle com a descoberta original. Os dois runners usam o mesmo
componente GS/Metal, bibliotecas e recursos Metal. Em cada escala, a
comparação usa o mesmo checkpoint e os mesmos 5.460 quadros de entrada.

| Escala interna | Controle (quadros PS2/s) | Atualizado (quadros PS2/s) | CPU do processo (controle → atualizado) |
|---|---:|---:|---:|
| 2× | 73,56 | 123,90 | 74,39 s → 44,58 s |
| 4× | 72,69 | 131,63 | 75,95 s → 42,63 s |

As 774.098 chamadas VU1 interpretadas caem a zero nas duas escalas.
Ciclos EE, contadores do GS, RAM, PCM e cartão coincidem. Cada condição
tem uma execução. O controle roda primeiro em 2× e por último em 4×.
O tempo total inclui a gravação dos dumps. A cadência em janela, a saída
4K e a escuta em CoreAudio continuam abertas para estes runners.
[C1075](evidence/gow1-hydra-native-default-vu-aot-c1075.json).

### CPU no replay de The Hydra Attacks

Quatro execuções sequenciais em ordem ABBA, no M4 em 2× sem janela,
reaplicaram a carga do slot 4 de GoW I. Com o AOT VU1 ampliado de 435 para
514 gravações, a média de CPU do processo (usuário mais sistema) caiu de
18,46 s para 17,75 s, redução de 3,8% nessa série. As 14.501 chamadas VU1
interpretadas chegaram a zero. As quatro execuções completaram os mesmos
3.121 quadros, ciclos EE, qwords GIF e primitivas. A medição cobre um trecho
finito, com áudio dummy. FPS de apresentação e áudio real seguem com
validação própria. [Medições e verificação de equivalência](evidence/gow1-vu-poseidon.json).

### CPU no replay de The Gates of Athens

Em The Gates of Athens, o candidato AOT da rota pós-Hydra registra 66.218
chamadas VU1 interpretadas entre o menu e a saída do primeiro combate no
cais, em Metal 2× sem janela. As 32 chaves VU1 gravadas correspondem a 18
imagens distintas da micromemória. O gerador emite as 32 chaves e amplia
a tabela de 522 para 554 entradas, preservando os vínculos anteriores.
[C418](evidence/gow1-gates-of-athens-dock.json).

O C419 vincula essa tabela no ARM64 e reduz as 66.218 chamadas a zero.
O par de replays Metal 2× conserva estado inteiro, ciclos do EE, PCM,
cartão e 43 capturas. A regressão da Hydra conserva cinco capturas e os
mesmos dados de estado, PCM e ciclos do trecho original. Na série ABBA
de quatro execuções sem janela, gravação PCM ou captura de tela, o tempo
médio de CPU cai de 65,78 s para 64,68 s (1,68%).
[C419](evidence/gow1-athens-vu-aot.json).

No pacote ARM64, a CLI parte de um build direto da ISO e incorpora 52
gravações com `compile-vu`. A tabela vai de 500 para 554 vínculos e inclui
as 32 chaves de Atenas do C419. O replay em 2× vai de 68.573 chamadas
interpretadas a zero, com as mesmas 43 capturas, estado, ciclos, PCM e
cartão. A CLI reabre o cache de 1× a 4× sem janela. FPS de apresentação
e áudio físico mantêm aceite próprio. [C420](evidence/macos-athens-vu-package.json).

### VU1 no combate de The Road to Athens

No C763, `compile-vu` incorpora o programa registrado no combate dos
Minotauros. Em Metal 2× sem janela, as chamadas interpretadas caem de
76 a zero entre os quadros salvos 8.640 e 9.456. Os replays preservam
ciclos, contadores do GS, estado final, PCM estéreo a 48 kHz, cartão
e 17 capturas. A medição de cadência em janela segue aberta.
[C763](evidence/gow1-athens-fight-vu-aot-c763.json).

### VU1 na ponte de Suicide Bluff

A CLI do ZIP ARM64 C1150 atualiza o perfil de GoW I e recompila o
programa que o C1182 registrou na ponte. Em Metal 2× sem janela, as
chamadas VU1 interpretadas passam de 26 a zero em 454 quadros. Os dois
replays conservam ciclos, estado final, RAM, cartão e cinco capturas.
[C1183](evidence/gow1-suicide-bluff-metal-vu-aot-c1183.json).

### VU1 na entrada e no altar de Typhon

O `compile-vu` da CLI empacotada usa 293 gravações do trecho num estado
isolado. Em Metal 2× sem janela, as chamadas VU1 interpretadas passam de
8.249.318 a zero nos 8.944 quadros do replay. O candidato preserva estado
inteiro, ciclos EE, PCM estéreo de 48 kHz, cartão e 89 capturas. A medição
cobre chamadas ao interpretador. FPS sustentado e áudio de saída exigem
sessões próprias. [C210](evidence/gow2-typhon-vu-aot.json).

O mesmo conjunto AOT carrega o slot 7 de Typhon's Cavernous Prison. Nos
2.700 quadros em Metal 2× sem janela, as 1.608.578 chamadas interpretadas
chegam a zero. O estado inteiro, o PCM, os ciclos EE, o cartão e as 36
capturas coincidem. [C217](evidence/gow2-typhon-slot7-vu-aot.json).

### VU1 no trecho do arco e do retorno de Typhon

O `compile-vu --native-gs` conserva as 387 gravações da origem e acrescenta
23. Em Metal 2× sem janela, o replay da rampa até a seleção do slot 8
zera 7.562 chamadas interpretadas em 9.528 quadros. Outra retomada após
o altar do slot 8 zera 786 em 420 quadros. As 33 capturas, o estado
inteiro, o PCM, os ciclos e o cartão coincidem nos pares. A medição cobre
despacho da VU1 e fidelidade do replay. [C272](evidence/gow2-typhon-post-bane-vu-aot.json).

### VU1 na varanda de Lahkesis

A CLI empacotada de `bae1ffe` incorpora 285 gravações pelo `compile-vu`
em uma cópia do perfil Metal. As chamadas interpretadas passam de 2.185.480
a zero em 1.440 quadros de combate. O estado v46 e sete capturas conferem
com o C629. O PCM estéreo de 48 kHz coincide com uma nova execução do
runner original. Ciclos e cartão conferem nas duas comparações. O controle
sem ataques também zera as chamadas e conserva ciclos, contadores do GS,
cartão e sete capturas.

Em quatro replays de 480 quadros na ordem ABBA, em Metal 2× sem janela e
sem capturas, o tempo médio de CPU cai de 17,33 s para 4,76 s (72,5%).
A cadência de apresentação e o áudio físico têm medições próprias.
[C631](evidence/gow2-lahkesis-vu-aot-c631.json).

O C632 repete o combate em janela Metal 2× com saída de 1920×1440 e
CoreAudio integrado. Os dois runners completam 1.440 quadros no mesmo
checkpoint e registram os mesmos ciclos e contadores do GS. Os timestamps
dos drawables mostram 24,27 → 59,96 apresentações/s e p99 de 50,00 → 16,67 ms.
As faltas de amostras no CoreAudio passam de 264 a zero. A confirmação
externa de foco, as transições de janela e a escuta acompanhada seguem
abertas. [C632](evidence/gow2-lahkesis-metal-window-c632.json).

O C633 usa o runner C631 em um bundle de teste com assinatura local e
seções Mach-O preservadas. Na janela em Metal 2×, a imagem volta até 13 ms
após o sistema confirmar o retorno do foco, a entrada ou saída da tela
cheia ou a restauração da janela.
Durante 1,73 s de minimização estável, o Metal registra zero apresentações.
O CoreAudio registra zero faltas de amostras nas três rodadas.

Na janela UHD de 3840×2160, o jogo apresenta 59,95 quadros/s durante 20,93 s,
com p99 de 16,67 ms. A tela cheia nativa de 4480×2520 apresenta 53,86
quadros/s numa amostra de 2,93 s. As duas saídas usam escala interna 2×.
A escuta acompanhada segue aberta. [C633](evidence/gow2-lahkesis-metal-transitions-c633.json).

### GoW I em janela na Hydra

O C634 cria um checkpoint v46 em The Hydra Attacks pelo menu original. As
medições retomam desse estado em Metal 2× com o runner gerado pela CLI de
`bae1ffe` no C621 e executado em um app com assinatura local de teste.
O controle em foco contínuo mede 51,66 apresentações/s e
67 faltas de amostras no CoreAudio. Na rodada com seis transições
confirmadas pelo macOS, são 45,06 apresentações/s e 114 faltas. As duas
rodadas completam os mesmos 1.440 quadros, com ciclos e contadores do GS
iguais. Uma repetição sem janela reproduz as 312.604 chamadas VU1
interpretadas e grava 112 chaves ausentes.
[C634](evidence/gow1-hydra-metal-transitions-c634.json).

O C635 recompila as 112 chaves e repete a cena em Metal 2×. Em 1.440
quadros sem janela, as chamadas interpretadas caem a zero e o tempo
de CPU cai de 28,69 s para 15,33 s em uma rodada por perfil. Os dois
runners conferem no quadro de parada, nos ciclos, nos contadores do GS,
na captura do quadro 4.480, no PCM produzido e no cartão.

| Medida em janela | C634 | C635 |
|---|---:|---:|
| Apresentações/s em foco contínuo | 51,66 | 59,74 |
| Faltas no CoreAudio em foco contínuo | 67 | 0 |
| Faltas no CoreAudio na rodada com seis transições | 114 | 0 |
| Apresentações/s em 4480×2520 durante a tela cheia | 42,03 | 55,69 |

A amostra C635 em tela cheia dura 3,02 s com 2× interno. O primeiro
quadro reaparece até 13,35 ms após a confirmação do macOS nas quatro
retomadas. A escuta acompanhada continua pendente.
[C635](evidence/gow1-hydra-vu-aot-c635.json).

### Escala interna e saída na Hydra

O C636 usa o runner C635 e repete 1.440 quadros em sete configurações.
Os checkpoints de 1×, 3× e 4× vêm do mesmo save e roteiro de menu do
checkpoint de 2×. As rodadas chegam ao mesmo quadro e ciclo de parada,
com a mesma contagem de qwords GIF, zero chamadas VU1 interpretadas e
zero faltas no CoreAudio. Em 1×, o frontend conta menos primitivas, como
no [C519](evidence/metal-hydra-scale-checkpoints.json).

| Escala interna | Saída medida | Apresentações/s | p99 |
|---|---|---:|---:|
| 1× | Janela 1920×1440 | 59,81 | 16,67 ms |
| 2× | Janela 1920×1440 | 59,91 | 16,67 ms |
| 3× | Janela 1920×1440 | 59,61 | 16,67 ms |
| 4× | Janela 1920×1440 | 59,70 | 16,67 ms |
| 4× | Janela UHD 3840×2160 | 59,68 | 16,67 ms |
| 2× | Tela cheia nativa 4480×2520 | 56,62 | 33,33 ms |
| 4× | Tela cheia nativa 4480×2520 | 55,72 | 33,33 ms |

A janela UHD tem 18,83 s medidos em foco. Nas rodadas em tela cheia, a
mediana dos registros do GS com o jogo em foco é de 59,9 FPS, incluindo
o trecho anterior à troca de modo. As amostras de apresentação em tela
cheia duram cerca de 20 s cada. A cadência em tela cheia segue em investigação.
A escuta acompanhada e o aceite sustentado permanecem abertos.
[C636](evidence/gow1-hydra-metal-scale-c636.json).

O C637 repete a cena em Metal 2× no runner C635. Em tela cheia nativa
de 4480×2520, alterna o envio pelo command buffer e pelo handler de
agendamento na ordem A, B, B, A. Cada amostra em tela cheia dura cerca
de 20 s.

| Saída e envio | Apresentações/s | p99 de apresentação | p50 de `nextDrawable` |
|---|---:|---:|---:|
| Janela 1920×1440, command buffer | 59,75 | 16,67 ms | 6,99 ms |
| Tela cheia, command buffer | 57,45–57,88 | 33,33 ms | 13,96–14,20 ms |
| Tela cheia, handler de agendamento | 57,64–58,02 | 33,33 ms | 14,41–14,49 ms |

Os dois modos de envio em tela cheia apresentam faixas sobrepostas.
A camada mantém a sincronização com a tela e o limite de três drawables.
Todas as chamadas em foco retornam um drawable e o CoreAudio registra
zero faltas nas cinco rodadas. A duração de `nextDrawable` é medida
na thread de aquisição. A causa dos intervalos longos entre apresentações
segue em aberto.
[C637](evidence/gow1-hydra-fullscreen-drawable-c637.json).

O C638 mede a espera do GS em um runner relincado para diagnóstico.
Nos trechos estáveis em foco das quatro amostras em tela cheia e Metal 2×, o GS encerra 242
tentativas sem drawable ao esgotar o limite de 8 ms. Em 213 delas, a
chamada a `nextDrawable` já em curso no worker termina até 4 ms após o
registro da expiração.

Com o pedido original em `EndPresent`, as duas amostras registram
60 e 64 expirações. Com o pedido adicional em `BeginPresent`, registram
61 e 57. O p99 de apresentação é 33,33 ms nas quatro amostras. Junto
com o controle em janela, as cinco rodadas mantêm os mesmos ciclos, a
mesma contagem de qwords GIF, zero chamadas VU1 interpretadas e zero
faltas no CoreAudio. [C638](evidence/gow1-hydra-fullscreen-prefetch-c638.json).

O C640 compara 8 e 13 ms no fixture sintético ARM64 da passagem de drawables.
As duas variantes passam os controles de bloqueio do worker, detach,
época após suspensão e invalidação no resize. A suspensão também
impede novos pedidos nos seis controles por variante.

| Atraso programado do worker | Primeiro `take()` com 8 ms | Primeiro `take()` com 13 ms |
|---|---:|---:|
| 9,25 ms | 10/12 | 12/12 |
| 12,00 ms | 4/12 | 12/12 |
| 16,25 ms | 0/12 | 10/12 |

Os demais drawables válidos são entregues no segundo `take()`.
O relógio real registra entregas além do limite nominal com os dois
ajustes. O maior tempo medido no primeiro `take()` da variante de
13 ms é 16,27 ms. [C640](evidence/metal-drawable-wait-fixture-c640.json).

O C639 alterna as esperas de 8, 13, 13 e 8 ms em tela cheia no
mesmo runner de diagnóstico, com Metal 2× e replay de 1.440 quadros
na Hydra. O envio por command buffer, a sincronização com a tela e
o limite de três drawables são comuns às rodadas. O tempo entre
apresentações é medido nos intervalos estáveis em foco.

| Saída e espera | Apresentações/s | p99 de apresentação | Expirações em foco |
|---|---:|---:|---:|
| Tela cheia 4480×2520, 8 ms | 57,87–58,66 | 33,33 ms | 43 e 27 |
| Tela cheia 4480×2520, 13 ms | 59,45–59,70 | 16,67 ms | 10 e 6 |
| Janela 1920×1440, 13 ms | 59,91 | 16,67 ms | 1 |

Nas duas rodadas em tela cheia com 13 ms ainda há 11 e 6 intervalos
acima de 25 ms. As cinco rodadas têm os mesmos ciclos e qwords GIF,
zero chamadas VU1 interpretadas e zero faltas no CoreAudio.
[C639](evidence/gow1-hydra-fullscreen-wait-c639.json).

O C641 (Hydra) e o C642 (Lahkesis) fazem uma rodada por espera em
Metal 2×, com o mesmo executável por jogo. As quatro rodadas confirmam
os estados esperados das seis ações de foco, tela cheia e
minimizar/restaurar. O CoreAudio consome os 1.153.152 quadros produzidos
por rodada sem registrar falta ou ocultação de quadros de áudio.
Cada trecho estável em tela cheia dura cerca de 3 s.

| Cena e espera | Apresentações/s em janela | Apresentações/s em tela cheia | Retorno da imagem após confirmar o foco |
|---|---:|---:|---:|
| Hydra, 8 ms | 60,00 | 58,04 | 3,51 ms |
| Hydra, 13 ms | 60,00 | 60,00 | 6,59 ms |
| Lahkesis, 8 ms | 59,16 | 60,00 | 11,40 ms |
| Lahkesis, 13 ms | 58,59 | 59,37 | 74,80 ms |

Lahkesis a 13 ms registra uma ativação fora do roteiro cerca de
810 ms antes da troca de foco planejada. A ação roteirizada encontra
o jogo já fora de foco e confirma a ativação do app de teste.
[C641/C642](evidence/metal-drawable-wait-transitions-c642.json).

O C643 repete Lahkesis na ordem 13 e 8 ms com o mesmo executável.
As duas rodadas confirmam cada mudança de estado e mantêm o foco
nos três intervalos em que o jogo deve estar à frente.

| Espera | Apresentações/s em janela | Apresentações/s em tela cheia | Expirações no trecho estável em tela cheia | Faltas no CoreAudio na sessão |
|---|---:|---:|---:|---:|
| 13 ms | 59,37 | 60,00 | 0 | 1 |
| 8 ms | 60,00 | 53,04 | 21 | 0 |

Os trechos estáveis em tela cheia duram cerca de 3 s cada. A
rodada de 13 ms registra 1.120 quadros de áudio ocultados. Os
contadores de áudio abrangem a sessão inteira. O instante da falta
na fila segue desconhecido.
[C643](evidence/gow2-lahkesis-controlled-focus-c643.json).

O C644 registra, em RAM, o instante de cada callback CoreAudio,
o nível da fila e o horário da última escrita do produtor. Os logs são
gravados após fechar o dispositivo. Cada rodada completa registra
1.127 callbacks e zero faltas. A rodada de 8 ms teve uma perda
de foco fora do roteiro cerca de 449 ms após a confirmação da
saída da tela cheia, o que invalida o pareamento com a de 13 ms.
A falta do C643 não se repetiu nessas rodadas. A produção usa 8 ms
enquanto a candidata aguarda uma reprodução instrumentada mais longa,
escuta acompanhada e validação no pacote.
[C644](evidence/gow2-lahkesis-audio-timeline-c644.json).

Em Lahkesis, o C646 abre quatro processos em janela, em Metal 2×,
na ordem 13, 8, 8 e 13 ms. Todos param no quadro 5.811 com os mesmos
ciclos. A primeira rodada de 13 ms registra uma falta. As duas de
8 ms e a segunda de 13 ms registram zero. Na última rodada houve
uma ativação externa cerca de 5,4 s após confirmar a janela em foco. O
trecho inicial de 0,1 a 2 s tem foco observado nas quatro rodadas.

A falta da primeira rodada de 13 ms ocorre cerca de 597 ms após o
primeiro callback, durante uma chamada de 73,79 ms a `post_present`.
O callback mantém intervalo de 21,34 ms. A fila tem 928 dos 1.024
quadros de áudio solicitados, e a última escrita do produtor ocorreu
69,93 ms antes. O C645 registra os mesmos 96 quadros faltantes por
volta de 597 ms, durante uma chamada de 75,63 ms a `post_present`.
O C645 estava em janela e a falta precede a primeira troca de foco
roteirizada. As medições localizam esses dois episódios no tempo. A
operação responsável pela espera dentro de `post_present` e o instante
da falta agregada no C643 seguem em aberto.
[C645/C646](evidence/gow2-lahkesis-startup-audio-c646.json).

O C648 cruza os callbacks com os eventos Metal já capturados.
As faltas do C645 e do C646 coincidem com intervalos de 70,21 e
69,28 ms entre aquisições bem-sucedidas de drawables. Entre os
quadros exibidos, o intervalo é de 66,67 ms nos dois casos.
Durante cada chamada de `post_present`, o trace registra uma
aquisição bem-sucedida e zero expirações do handoff. A sonda
marca o retorno bem-sucedido de `nextDrawable`. Para medir a
duração da aquisição, falta registrar seu início.
[C648](evidence/gow2-lahkesis-drawable-gap-c648.json).

### Cadência sustentada da Hydra em 4×

O mesmo runner com VU1 compilada percorre 5.460 quadros do altar ao
combate no Apple M4. As duas execuções usam raster interno de 2048×1792
e medem o horário de apresentação dos drawables com o jogo em foco após
o aquecimento inicial.

| Modo e resolução do drawable | Tempo em foco | Apresentações/s | p99 | Intervalos acima de 25 ms |
|---|---:|---:|---:|---:|
| Janela UHD, 3840×2160 | 86,28 s | 59,74 | 16,67 ms | 16 |
| Tela cheia nativa, 4480×2520 | 86,43 s | 56,91 | 33,33 ms | 260 |

O GS registra mediana de 59,9 FPS nas duas sessões. A saída integrada
registra zero faltas em 4.271 callbacks por sessão. A medição de tela
cheia confirma intervalos mais longos entre quadros exibidos nesse
trecho. A preparação de ambas as sessões registra a VM Windows em execução.
[Janela UHD C736](evidence/gow1-hydra-expanded-display-c736.json) ·
[Tela cheia C738](evidence/gow1-hydra-native-fullscreen-c738.json).

O C742 compara dois prazos de espera por drawable no mesmo executável de
diagnóstico em tela cheia nativa. Com 8 ms, registra 56,03 apresentações/s em
86,47 s contínuos em foco e 346 expirações na sessão. Com 13 ms, registra
58,76 apresentações/s em 67,52 s contínuos e 85 expirações. Os dois replays
completam os mesmos quadros e ciclos, com zero faltas em 4.271 callbacks do
CoreAudio. Cada prazo teve uma execução, na ordem 8 ms e 13 ms. A checagem
antes de cada rodada registrou a VM Windows como inativa. A carga do Mac
variou entre as rodadas. O aceite requer repetir os ensaios em ordem
alternada nos dois títulos e ouvir o áudio nas transições do pacote.
[C742](evidence/gow1-hydra-fullscreen-wait-c742.json).

## Raster GPU

O perfil de GoW II no Palácio, em 2× no Apple M4, concentra cerca de 96% da
soma dos tempos GPU na rasterização. C28 usa grupos de 64 threads com os
mesmos bins de primitivas; o raster passou de 19,594 para 18,050 ms por frame
no intervalo instrumentado, redução de aproximadamente 7,9%.

É uma passagem de 12 frames por versão. O profiler separa os dispatches em
passes e espera a leitura dos timestamps; apresentação e áudio ficam fora
dessa medição. Isso mantém a comparação de FPS com janela e áudio como um
critério separado. O baseline observado com foco em 2× ficou em 49,8 FPS;
ainda falta uma execução comparável com foco da variante.

O [registro C28](evidence/gpu-raster-scheduling.json) contém tempos por etapa,
controles negativos e equivalência de VRAM/subpixels/replays. O ajuste de
grupos segue o princípio de medir os limites de recursos do kernel descrito
pela [Apple](https://developer.apple.com/videos/play/tech-talks/10580/).
Ocupação de registradores e ganhos em outros dispositivos continuam por medir.

C29 pré-calcula os descritores de formato. Quatro replays em ordem ABBA,
com intervalos de 12 frames, mediram 18,002 ms de raster no baseline C28 e
15,987 ms na variante (médias por versão), redução de 11,2%. Padding
isolado teve efeito pequeno; descritores compactos ficaram mais lentos que
os completos. O custo inclui aumentar cada setup de 100 para 160 bytes.
São tempos do profiler com passes separados; FPS/áudio no caminho final e
ganhos em outros dispositivos permanecem critérios independentes.
[Evidência C29](evidence/gpu-format-descriptors.json).

## Custo da filtragem ampliada C34

GoW II, checkpoint do banho, Apple M4/Metal, 2×: quatro sessões sequenciais
de 1.800 frames, áudio real, sem captura, snapshot ou profiler GPU.

| Sessão | Mediana dos intervalos com foco | Underruns de áudio | Limite da medição |
|---|---|---|---|
| C33 A1 | 59,8 FPS | 6 | 27 intervalos após aquecimento; exit code não recolhido pelo supervisor |
| C34 B1 | 47,9 FPS | 108 | 29 intervalos; encerramento e condições conferidos |
| C34 B2 | 47,8 FPS | 96 | 26 intervalos; encerramento e condições conferidos |
| C33 A2 | 59,8 FPS | 5 | 16 intervalos, abaixo do mínimo previsto de 20; exit code não recolhido |

Todos registraram limite de frames e desaparecimento do PID. A sequência
ABBA completa não passou no protocolo: A1/A2 têm limitação de supervisão,
e A2 também de foco. Os valores são contadores GS por segundo, não medidas
independentes de flips ou frames únicos. O usuário relatou falhas de áudio
nas duas sessões C34 e melhora ao voltar ao controle. A meta de 60 FPS em
2× não foi atendida pelo C34 nesse trecho.

Um diagnóstico separado de 12 frames por versão mediu raster de 15,992 ms
no C33 e 20,079 ms no C34; snapshots passaram de 0,405 para 0,767 ms.
As quantidades de comandos coincidem. Timestamps com passes separados
localizam custo, sem substituir a medição interativa ou provar causalidade
completa. [Evidência C34](evidence/gpu-source-provenance.json).

A próxima etapa é a [avaliação do backend gráfico](architecture.md#backend-gráfico-por-hardware--em-avaliação),
antes de novas otimizações pontuais do compute. Os resultados não certificam
um teto do algoritmo nem uma limitação do hardware.

## GS reutilizado sobre wgpu

A comparação inicial em 2× usa GoW II/Rhodes Bathhouse no mesmo Apple M4,
AOT/runtime e host SDL/áudio, com 1024×896 internos e saída FIFO 1920×1440.
Os intervalos abaixo têm cerca de um segundo, entre os frames 1.500–2.600,
com foco confirmado. FPS mede a cadência concluída da fila do host; o tempo
GPU não foi medido. CPU usa 100% por núcleo.

| Caminho | Intervalos | FPS ponderado | CPU média | Faltas de PCM no trecho |
|---|---:|---:|---:|---:|
| GS/Metal direto | 19 | 59,77 | 77% | 0 |
| GS/wgpu antes dos caches de upload | 10 | 57,55 | 190% | 4 |
| GS/wgpu com uploads agrupados, cache e submissão combinada | 19 | 59,60 | 179% | 1 |

Essas coletas precedem o reaproveitamento de passes gráficos. São indicativas,
em processos distintos: os fluxos GS em janela não são idênticos e não
constituem um benchmark estatístico. O usuário aprovou o trecho Metal;
não acompanhou a versão wgpu da tabela. As sessões completas tiveram duas
faltas no Metal e quatro nessa versão wgpu.

Na versão com passes persistentes, a coleta de 2.700 frames terminou com
zero faltas de áudio, zero amostras ocultadas e nenhum erro de superfície.
Foram 91.653 passes para 218.871 desenhos. A janela ficou sem foco; essa
coleta não certifica fluidez interativa nem substitui a escuta do usuário.
As sondas de tempo por desenho estavam desativadas, portanto o ganho não
pode ser atribuído somente à reutilização de passes. **O aceite de 2× segue
pendente; 4× aguarda esse fechamento.**

O device reduz a criação de buffers de destino e as chamadas de staging:
no replay sem janela, 1.074.562 uploads usam dois buffers e 5.201 chamadas de
escrita. A cópia e a alocação interna do driver continuam existindo. O staging
agrupado ocorre na submissão; tempos de fases isoladas não representam o
custo total. FIX permanece dinâmico, e módulos VS/PS são reutilizados entre
pipelines. Desenho e apresentação compartilham uma submissão normal.
Passes HW permanecem abertos enquanto os attachments de cor e profundidade
coincidem; cópias, clears e comandos utilitários encerram o passe antes de
continuar. Isso reduz a criação de encoders nativos preservando as barreiras.

Os três frames 2× do candidato conservaram os pixels após essas mudanças.
A comparação com Metal mantém pequenas diferenças, além de divergências
conhecidas nos controles estritos. Aquecer um conjunto finito de seletores
retira compilações observadas da partida; não cobre cenas futuras nem entrega
um cache persistente de binários GPU. [Método, hashes e limites](evidence/gs-wgpu-host.json).

## Resolução

Escala interna multiplica o raster do GS; tamanho de janela e HiDPI tratam
da apresentação. Registre os pixels efetivos, pois 4K de janela não prova
4K interno. Os trechos medidos de GoW I/II produzem scanout de 512×448 em 1×;
outros modos/cenas podem mudar esse tamanho. Para esse scanout, as dimensões
aritméticas são:

| Escala | Raster |
|---|---|
| 1× | 512×448 |
| 2× | 1024×896 |
| 3× | 1536×1344 |
| 4× | 2048×1792 |
| 6× | 3072×2688 |
| 8× | 4096×3584 |

4K UHD descreve uma saída de 3840×2160; multiplicadores não são resoluções
fixas. Preserve a proporção original do jogo e registre raster, viewport e
modo do monitor separadamente. O framebuffer maior também não cria detalhe
ausente nas texturas originais.

Use `run <jogo> --scale N` para substituir `graphics.resolution_scale` do
manifest (padrão 1). O runner informa requested/effective após criar o device
e os pipelines. O launcher exige confirmação compatível em escalas ampliadas;
cards e AOT não são recriados ao alternar N. A inicialização de pipelines
wgpu/Metal continua pertencendo ao início de cada processo.

As escalas acima de 1× são experimentais: os dois jogos produziram capturas
4096×3584 após load real em 8×. C34 corrige o bilinear de fontes
renderizadas elegíveis; o controle POINT/STQ em 3× e a comparação de
efeitos continuam abertos. Dimensões e integração não certificam qualidade
completa ou FPS sustentado. [C34 e limites](evidence/gpu-source-provenance.json).

Memória escala aproximadamente com N². Limites de API por recurso não
garantem memória total disponível, FPS sustentado ou sincronismo de áudio.
O teste de desenvolvimento `native_smoke.py --gpu --max-scale 8` amplia a
cobertura sintética no dispositivo escolhido; o check padrão mantém seu
escopo normal. [Evidência C26 e limites](evidence/internal-resolution.json).

[Renderização](rendering.md) · [Áudio/cadência](audio-timing.md) ·
[Plano M5–M7](master-plan.md).
