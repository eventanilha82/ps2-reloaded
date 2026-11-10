# Validação de God of War II — M3

**Português (Brasil)** · [English](en/gow2-m3.md)

Estado de **10/11/2026**. A rodada funcional foi consolidada; os critérios
de homologação abaixo permanecem abertos. A validação usa a edição local
SCUS_974.81, o runner ARM64 existente e Metal no Apple M4, em 1×.

## Progresso real e persistência

A primeira luta do Colosso foi concluída com comandos normais: atordoamento,
disparo da balista, lançamento e sequência do olho. Kratos chegou ao banho
de Rhodes, atravessou a passagem submersa, quebrou a barreira com dash,
subiu a escada e acionou o primeiro save point. A navegação usou snapshots
privados de desenvolvimento; nenhuma instrução, atributo ou lógica do jogo
foi alterado nesta validação.

Após carregar esse save, foram percorridos o gancho, as plataformas, o
portão, o combate seguinte, outra escada e a sequência de força contra o
pé do Colosso. A escalada posterior foi concluída e a segunda luta foi
alcançada e concluída. O segundo ciclo real de save passou em **Rhodes
Palace**, conforme a continuação abaixo. Dificuldade de navegação por scripts
não é, por si só, defeito de colisão ou física.

Uma rodada de controle iniciou em processo novo e repetiu o percurso desde
o menu Load até a escalada, por 21.811 frames, sem carregar snapshots. O
frame capturado em 21.600 foi idêntico ao da rota com snapshots, e a parada
teve os mesmos 107.208.469.263 ciclos internos. Isso verifica consistência
desse percurso; não é referência independente de timing ou campanha completa.

O próprio jogo formatou o card novo, criou o save e mostrou **Save Complete**.
O host registrou dois commits completos de 8.650.752 bytes. Depois do
encerramento, um processo novo iniciou do ELF/ISO, sem `--load-state`, abriu
o menu **Load**, listou **Rhodes Bathhouse** e retomou o gameplay no ponto.
O hash do card permaneceu igual após o carregamento. Os processos encerraram
por `frame limit reached`, conforme solicitado.

O ciclo também passou no caminho persistente normal do launcher. O diretório
estava vazio; o próprio jogo criou o primeiro card ali, sem substituir um
save existente. Um novo boot carregou o ponto pelo menu. Uma execução pela
CLI Rust verificou os inputs/runner e usou esse mesmo card, encerrando no
limite de 300 frames. Essa rodada da CLI não incluiu seleção do save.

Isso fecha o primeiro ciclo real salvar → fechar → reabrir → carregar,
além dos oito testes sintéticos de armazenamento. Em uma cópia isolada do
card, o jogo também confirmou a sobrescrita do slot 1, mostrou Save Complete
e um processo novo carregou o save atualizado (0:09:59 → 0:10:07). O hash da
cópia mudou na gravação e permaneceu igual no carregamento; o card persistente
normal ficou intacto. O save seguinte foi validado depois, conforme abaixo.
Mais de dois slots,
encerramento forçado durante gravação e campanha
continuam fora desse resultado. Cards, imagens, BIOS, ISO e snapshots ficam
somente em `.work/`, ignorados. Evidência sanitizada:
[gow2-save-cycle.json](evidence/gow2-save-cycle.json).

## Escuta e interoperabilidade com a referência

Em uma sessão nova com o mesmo runner C17, sem captura de frames, o usuário
confirmou som limpo nas cinematics e na tela. A janela encerrou normalmente:
`window closed`, frame 11.772, 57.865.839.089 ciclos, exit 0. Todos os
9.414.912 frames PCM foram consumidos, sem underruns, concealment, refills ou
write stalls; fila final zero. A confirmação cobre os trechos ouvidos, sem
certificar toda a campanha ou sincronismo prolongado.

Com o Mac desbloqueado, o PCSX2 v2.8.2 já existente reconheceu a cópia do
card nativo, listou **Rhodes Bathhouse / Normal / 0:09:59** e retomou o
gameplay. O jogo então gravou um segundo slot vazio nessa cópia e mostrou
Save Complete. O runtime nativo iniciou em processos novos, sem snapshots,
carregou o segundo slot (0:14:13) e também recarregou o primeiro (0:09:59).
O card de teste permaneceu igual após os carregamentos; o card persistente
normal não foi substituído. Isso valida a ida e volta entre os runtimes e
dois slots lógicos nesse save point, não todo o filesystem ou outros pontos.

As capturas vieram do próprio renderer da referência, Software 512×448 em 1×.
Não houve instalação de outro PCSX2. BIOS, configuração, cards e estados de
teste permaneceram em cópias privadas. O calendário do mesmo primeiro slot
apareceu com diferença de nove horas entre os ambientes; configurações
regionais de BIOS/HLE não foram alinhadas e a causa ainda está em análise.
Isso não é tratado como corrupção de save nem como equivalência de timing.

## Continuação até a segunda luta

A partir do snapshot de controle no frame 21.810, comandos normais de
direção e salto completaram a escalada e acionaram a apresentação da segunda
luta do Colosso. Gancho, tutorial de magia, Poseidon's Rage e ataques do chefe
também foram executados. As tentativas de travessia incluem uma queda com
You Are Dead; são navegação, não prova de falha de física ou do gancho.
Essa continuação usou snapshots privados e captura interna em Metal 1×,
sem escuta nem benchmark. O runner C17 e a lógica do jogo não mudaram.

Uma primeira repetição não encontrou adaptador WebGPU, caiu no renderer
por software e chegou ao timeout de 50 s; foi descartada como validação.
A repetição com acesso nativo ao Metal completou os mesmos comandos e
encerrou no limite de frames. Uma rodada posterior iniciou no menu Load e
repetiu toda a extensão até a segunda luta, sem restaurar snapshots: 25.711
frames, 126.377.764.712 ciclos, parada pelo limite, exit 0. O frame 25.200
coincidiu byte a byte com a rota assistida, e os ciclos finais foram iguais.
Isso verifica consistência no mesmo runtime, sem provar timing independente
ou conclusão da luta. O replay curto no PCSX2 abaixo não compara essa luta.

## Segunda luta concluída e save no Palácio

A segunda luta terminou com golpes, magia, travessias do gancho nas duas
direções, as duas sequências de finalização e a fuga alternando L1/R1. O jogo
exibiu a cinematic seguinte e carregou a entrada de Rhodes Palace. A subida
posterior exigiu alinhar o salto à abertura entre os corrimãos; os comandos
anteriores não chegaram à plataforma. Nenhuma correção de física ou patch do
jogo foi usada para superar essa navegação. O C17 permanece com o mesmo hash.

Um processo novo refez o menu Load, a rota e a segunda luta inteira sem
restaurar snapshots: **42.681 frames**, **209.788.868.562 ciclos**, Metal 1×,
exit 0, parada `frame limit reached`. A rota assistida encerrou nos mesmos
ciclos. Continuações de dois frames, a partir dos estados finais de ambas
as rotas, produziram capturas idênticas nos frames 42.681 e 42.682. Isso
verifica consistência no mesmo runtime, sem referência independente de timing.
Os 397,49 s com captura não são benchmark.

O jogo abriu a porta superior do Palácio, alcançou o altar e gravou o slot 2
vazio da cópia privada, mostrando **Save Complete**. Em boot novo, sem quick
state, o menu listou **Rhodes Palace / Spartan (Normal) / 0:23:25** e retomou
gameplay no altar. Outro boot novo carregou o slot 1 original do banho. O
card de 8.650.752 bytes ficou inalterado nos dois carregamentos;
o card persistente normal do launcher continuou intacto. Isso amplia a
persistência a dois save points, sem validar os demais pontos ou a campanha.

O diagnóstico de input confirmou L2 com pressão `FF` em 80 relatórios SIO2,
além de 41 neutros, em cada uma de duas rodadas. Forçar o stick direito ao
centro não mudou a captura final. O problema das tentativas anteriores era
o momento dos comandos: Círculo fora da magia iniciava uma animação de agarrar.
Não foi necessário alterar o mapa de botões ou o jogo.

O replay maior, de 27.451 frames, foi preparado para o PCSX2 v2.8.2 instalado.
O Mac bloqueado impediu abri-lo; ele **não começou**. O supervisor recebeu
parada solicitada após 154,70 s, exit 0, sem validação de gameplay. A comparação
independente continua pendente, assim como o controle físico substituto.

## Palácio até Eastern Ramparts — 10/11

Comandos normais completaram o puzzle do pedestal e suas duas placas de
pressão, o elevador, o ataque ao olho do Colosso, a cinematic de Zeus, a
subida à passarela e a quebra da janela até a entrada das vigas. A subida
exigiu saltar para a borda sobreposta à direita. Não houve alteração de
física ou código. Tentativas de equilíbrio terminaram em quedas; a sala
inferior e agarrões de arqueiros foram exercitados. O terceiro save ainda
não foi alcançado.

Um boot novo refez Load → Rhodes Palace → entrada das vigas sem snapshots:
**35.421 frames**, **174.104.558.266 ciclos**, Metal 1×, exit 0, parada pelo
limite. Os ciclos finais e a captura do frame 35.400 coincidiram com a rota
assistida. O card privado manteve seu hash. É consistência do mesmo runtime;
capturas com áudio dummy não são benchmark ou validação auditiva.

Após o desbloqueio, o PCSX2 v2.8.2 instalado aceitou e processou o replay de
27.451 frames. O log registrou pausa automática ao fim e mudança para modo
de gravação. Capturas durante a reprodução mostraram gameplay; o quadro
final não foi capturado. O supervisor encerrou a sessão aos 900,49 s, exit 0,
por seu prazo. O arquivo terminou com um registro adicional de 36 bytes,
mantendo o cabeçalho e todo o prefixo original. Os estados iniciais não estavam
numericamente alinhados; essa rodada não aprova equivalência de timing ou
destino final.

O usuário confirmou que ainda não possui controle substituto. Em 10/11 pediu
consolidar M3 e avançar para GoW I. O avanço de prioridade mantém os critérios
pendentes registrados, sem declarar campanha completa ou homologação integral.

## Critérios ainda abertos

- Controle físico completo: o usuário ainda não tem o substituto. Os testes
  SDL/SIO2 e os comandos por script não substituem essa verificação.
- Áudio: trechos curtos têm confirmação auditiva; a rodada de dez minutos
  na cena do banho consumiu todos os 28.800.800 frames PCM, sem falta, e
  drenou a fila no encerramento. Não houve captura de frames. Ela não cobre
  combate prolongado, filme inteiro ou sincronismo ao longo da campanha.
  A visibilidade da rodada de dez minutos não foi confirmada; a escuta posterior
  nas cinematics/tela foi confirmada pelo usuário. O reverb SPU2 também está
  ausente na base fixada e requer investigação própria.
- Gráficos: a cobertura inclui os dois encontros, água, travessia e o Palácio;
  a equivalência de todas as cenas e o deinterlace em movimento faltam.
- Timing/comportamento: ausência de alteração intencional de clocks não é
  prova diferencial de física, colisões, IA ou animação.
- Campanha completa e os pontos seguintes de progressão ainda não foram
  validados. O relato de campanha de outro projeto não é validação local.

A próxima etapa é ampliar a progressão a partir deste save, repetir a
persistência nos próximos pontos e comparar os comportamentos relevantes
com a referência instalada. [Checklist mestre](master-plan.md).

A tentativa inicial da referência chegou ao limite de 600 s com o Mac
bloqueado e continua descartada. Após novo desbloqueio manual, o PCSX2
existente aceitou o replay `.p2m2`, formato 1, com 361 frames declarados.
A mesma sequência de direção, salto e R1 alcançou a plataforma oposta no
banho de Rhodes nos dois runtimes. O replay pausou automaticamente ao fim.
A captura final veio de um VSYNC retomado depois do replay; não é uma
comparação de imagem do mesmo frame. Estados iniciais e clocks não foram
alinhados numericamente. Isso valida a travessia curta de forma qualitativa,
sem certificar timing, física completa ou fidelidade visual. A referência
encerrou normalmente pela interface, exit 0, após 448,08 s de sessão.
[Protocolo e limites](differential-testing.md). A lógica do jogo e o runner
permanecem iguais.
