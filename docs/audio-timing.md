# Áudio, filas e cadência

**Português (Brasil)** · [English](en/audio-timing.md)

O SPU2 do runtime PS2 Web produz PCM estéreo a 48 kHz. O host SDL transporta
essas amostras para o dispositivo. Mixer, transporte e agendamento têm
responsabilidades separadas; uma falha em uma camada exige diagnóstico
nessa camada.

## Mixer e transporte

O mixer usa intermediários de 64 bits antes da saturação final, preservando
a polaridade em somas/produtos grandes. O transporte usa um ring SPSC com
16.384 frames de capacidade, índices atômicos e backpressure explícito.
Nenhum frame não lido é sobrescrito.

A reprodução inicia após 64 ms de PCM disponível. O callback não aloca,
bloqueia, dorme, registra logs nem chama APIs de dispositivo. Rampas curtas
atuam em início, falta e retomada; PCM estável não recebe ganho, compressão,
resampling ou time-stretch. O clock do dispositivo regula a fila de saída,
sem alterar os clocks emulados.

No encerramento, o produtor sinaliza fim antes da limpeza UI/GS. O callback
adquire o marcador EOF antes de ler o índice de escrita, tornando visíveis
todos os pushes anteriores. O consumidor drena a fila e o
host fecha o dispositivo com prazo limitado. Contadores separam written,
consumed, underruns, concealment, refills, stalls e fila final. Consumo
completo sozinho não comprova ausência de faltas ou sincronismo AV.

### Cadência de entrega ao Metal

Com callbacks de 1.024 quadros a 48 kHz, a fila de software diminui em
blocos de cerca de 21,33 ms. A candidata C1268 usa o relógio monotônico
do host para estimar a parte restante do último bloco entregue ao SDL e
soma essa estimativa à ocupação real da fila. O controle e a candidata
usam o mesmo limite de 3.840 quadros e o mesmo caminho de produção de
PCM. A mudança atua na espera do produtor entre quadros emulados.
[Comparação em Rhodes](evidence/macos-metal-coreaudio-pacing-c1268.json).

No host Metal do Apple Silicon, o driver CoreAudio habilita a estimativa
quando a especificação do callback SDL é de 48 kHz, S16 estéreo e 1.024
quadros. O host configura o relógio com o dispositivo pausado. As demais
configurações com dispositivo de áudio regulam o produtor pela ocupação
do anel. O relógio usa a parte estimada do último bloco do SDL como
entrada para o pacing. A latência audível requer medição própria.

O observador C1269 usa o relógio da apresentação para registrar a espera
por trabalho da VU, as notificações, os pacotes de pelo menos 0,4 ms e a
espera por espaço na fila do GS. O tempo de CPU entre repasses consecutivos
ajuda a distinguir processamento de espera. O registro por quadro associa
as esperas aos intervalos de apresentação.
[Traço do worker VU](evidence/macos-metal-vu-relay-trace-c1269.json).

## Fidelidade SPU2

O transporte está separado da precisão do mixer. O diagnóstico offline atual
conserva diferenças estritas de MMIX/VMIX, saída entre núcleos e envelope.
A referência é o SPU2 do PCSX2 fixado; oito entradas ADPCM próprias observam
512 frames cada, sem CPU convidada, janela ou áudio físico. Um observador
com o mesmo corpo do mixer preserva 40 arquivos do controle original;
a captura final ocorre antes do filtro DC e do transporte.

O núcleo 1 fica com master/MMIX zerados nas oito entradas. A saída final da
referência é zero, mas o runtime emite áudio em sete casos. Também há
diferenças no barramento seco e ENVX; igualdade dos casos de silêncio não
homologa a forma de onda. As expectativas são amostras capturadas e comprimidas
sem perda, com hashes; nenhuma diferença recebe alinhamento, ganho ou tolerância.

O diagnóstico reproduzível exige um build AOT normal existente:

```sh
python3 scripts/spu2_routing_probe.py --build-dir <diretorio-cmake-native>
```

No estado atual, retorna **1** e grava o comparativo em `.work/spu2-routing/`.
A falha fica fora da suíte de regressões aprovadas; os testes unitários validam
a integridade do leitor/comparador, sem declarar o mixer correto.

Estados existentes dos dois jogos mostram reverb habilitado no núcleo 1 com
volume de efeito não nulo. A próxima correção precisa qualificar roteamento
seco/molhado, passagem entre núcleos e reverb em conjunto, reutilizando DSP
original. Interpolação/envelope, timing, escuta e AV sync mantêm aceite próprio.
O diagnóstico não altera o produto nem atribui os estalos anteriores a essa
lacuna. [Amostras, controles e limites](evidence/spu2-routing.json).

### Componente DSP original em ARM64

`native/spu2` reutiliza as unidades originais de mixer, ADSR, interpolação,
reverb, registradores, DMA e Freeze/Thaw da mesma revisão PCSX2 usada pelo GS.
As fontes são verificadas por hash, sem alteração dos cálculos DSP. A ponte
liga os acessos à RAM e aos registradores DMA reais do IOP existente; seus
jobs de hardware continuam processando IRQ/DMA com interrupções suspensas.
O clock permanece em uma amostra por 768 ciclos IOP e o sink recebe lotes
de 32 frames. Não há cópia paralela de RAM nem CPU guest neste gate.

O estado conserva os blocos ADPCM decodificados que as vozes ainda referenciam,
a relação nula/não nula com o cache, IRQs DMA e PCM pendentes. Isso completa o
Freeze/Thaw fixado: limpar o cache e restaurar um ponteiro não nulo descarta
o bloco em consumo. O controle original independente reproduz a divergência;
conservar os dados reais remove o transiente sem mudar o DSP. O formato 2
do componente não é o formato de estado dos jogos.

O build Rust/CMake oferece targets explícitos de validação. Use o diretório
`build/` da saída de `build_gs_runner` no Mac. [Build de desenvolvimento](development.md#build-experimental-do-runner-gs).

~~~sh
python3 scripts/spu2_native_smoke.py --build-dir <diretorio-cmake-gs-native>
~~~

Vinte e quatro entradas próprias conferem 144 arquivos da referência e 16
transcrições MMIO por byte, incluindo RAM inteira, barramentos, ENVX e PCM
pré-transporte. Os quatro casos adicionais exercitam o reverb do núcleo 1
com entrada do núcleo 0 e voz local em rotas seca e molhada. O controle com
apenas a entrada externa molhada fica silencioso ao desligar o efeito.
Os 136 checks de DMA/IRQ/estado usam o scheduler e o hardware IOP reais.
As retomadas de DMA e de reverb dos dois núcleos preservam o estado inteiro
em processos novos. No caso do núcleo 1, o save após 95 quadros conserva
31 quadros pendentes. A retomada entrega os 1.056 quadros estéreo do
intervalo `[64, 1120)` da captura original. [Roteamento](evidence/spu2-core1-routing.json) ·
[Retomada e controle](evidence/spu2-core1-restore.json).

O C573 executa as mesmas 24 entradas e confere as transcrições MMIO dos
dois mixers. O `web-recomp` coincide com 36 de 160 registros da referência
fixada. O `pcsx2` coincide com os 160, incluindo os 24 fluxos de PCM final.
Com reverb do núcleo 1 desligado e só entrada externa na rota molhada, o
`web-recomp` mantém a mesma forma de onda do caso com reverb ligado. O
`pcsx2` reproduz o silêncio da referência. [C573](evidence/spu2-mixer-comparison-c573.json).

No ciclo esperado do último quadro estéreo, as duas execuções observam RAM,
barramentos e ENVX. O `web-recomp` entrega os 32 quadros finais no avanço
de um ciclo do IOP. O `pcsx2` já as havia entregue no ciclo de observação.
Cada PCM completo é comparado byte a byte na ordem de captura. A escuta,
o sincronismo e o desempenho nos jogos seguem pendentes. [C573](evidence/spu2-mixer-comparison-c573.json).

O C580 acrescenta AutoDMA ao teste nativo do SPU2. Quatro fluxos de 2.304
amostras estéreo conferem com o DSP original, incluindo cada leitura de
`MADR`, `TADR` e do bit de atividade. Nos dois núcleos, o controle altera
oito palavras ainda na RAM IOP e produz a mesma alteração no PCM original
e na candidata. A retomada carrega o snapshot da amostra 97 em processo
novo e conserva o estado completo do IOP, a leitura do DMA e o PCM a
partir da amostra pendente. [C580](evidence/spu2-autodma-c580.json).

O C581 lê quatro checkpoints já preservados de Atenas e da mão do Titã.
A seção DSP de cada checkpoint é idêntica depois de serializar novamente.
Nos intervalos de 504 quadros de GoW I e 209 de GoW II, a contagem avança
403.604 e 167.368 amostras, respectivamente, a 768 ciclos IOP por amostra.
Nos quatro pontos, a diferença entre o último tick do DSP e o clock EE
sincronizado ao IOP fica abaixo de uma amostra. A prova mede os clocks
emulados. A escuta e o sincronismo na saída do Mac seguem pendentes.
[C581](evidence/spu2-retail-clock-state-c581.json).

O C982 amplia a leitura do SPU2 original para sete checkpoints e cinco
intervalos de *Treasure Room* e da mão do Titã. O leitor resserializa a
seção SPU2 dos sete checkpoints byte a byte. O DSP avança a 768 ciclos
IOP por amostra.
A maior defasagem entre EE e DSP nos checkpoints é de 5.814 ciclos EE,
abaixo dos 6.144 de uma amostra. Os dois pares de PCM de GoW II têm a
mesma contagem de quadros estéreo e conteúdo diferente conforme o input.
[C982](evidence/spu2-treasury-pegasus-clock-c982.json).

O fluxo padrão continua com o SPU2 anterior e o diagnóstico acima continua
reprovado. A candidata recusa DMA que cruza o fim do backing contíguo IOP;
espelhamento, demais formas MMIO/DMA e domínios DSP precisam de cobertura.
Adoção requer identidade de backend/estado, integração empacotada, jogos,
escuta, AV sync e desempenho próprios. O encerramento PCM tem contrato separado
abaixo. O ASan exercita as
unidades candidatas; os archives reutilizados não são inteiramente instrumentados.
[Gate e limites](evidence/spu2-runtime-bridge.json) ·
[Prova isolada anterior](evidence/spu2-native-component.json).

A ligação privada ao AOT/GS/Metal dos dois jogos completa boots de 600 frames
até o menu com PCM não nulo. A comparação com o mixer vigente preserva 2/10
capturas em GoW I e 3/9 em GoW II; o controle repetido de GoW I conserva todas
as imagens e PCM. O agrupamento de eventos não recupera a contagem GS anterior.
Essas diferenças exigem comparação independente do timing dos jogos; não
constituem causa isolada, ganho ou regressão de fidelidade comprovados.
Não houve aceite de gameplay, estado, escuta ou desempenho.
[Ligação e controles](evidence/spu2-game-linkage.json).

### DMA e fase do carregamento

A observação do mesmo barramento preserva imagens/PCM de controle e candidata.
As primeiras 313 solicitações DMA de GoW I coincidem; o caminho anterior e o
DSP original acumulam tempos de conclusão diferentes, da ordem de 24 frames
durante a carga. Nos 24 estímulos próprios, controlador e contador originais
confirmam os prazos, endereços, flags e RAM da candidata após C52.

As diferenças visuais durante o boot não demonstram por si uma falha do
renderer. O relógio do jogo permanece intacto; não há alinhamento de imagens
ou ajuste de latência para reproduzir o mixer anterior. Comparação independente
das cenas, escuta, AV sync e desempenho continuam necessários.
[Observação, correção IOP e limites](evidence/iop-dma-irq.json).

### Finalização do produtor PCM

Antes de retornar do loop de execução, o produtor entrega o lote PCM parcial
já calculado. Isso precede o dump WAV e o EOF do transporte SDL. O mixer
anterior entrega apenas lotes completos e sua finalização é vazia; a candidata
original pode ter até 31 amostras aguardando envio. Chamar a finalização de
novo não duplica dados. Não são executados novos ciclos nem alterados os
cálculos DSP, ganho, relógios ou formato de estado.

O gate de componente usa 64 contagens explícitas de amostras: 0–31 e
4.064–4.095. Compara o PCM pré-transporte aos prefixos exatos da captura
original congelada de reverb, confere WAV e drena o transporte existente.
O transporte conserva sua rampa de apresentação; ela não entra na comparação
DSP. Não é uma avaliação de dispositivo físico, AV sync ou campanha.
[Evidência e limites](evidence/spu2-producer-eof.json).

### Seleção SPU2 e snapshots

O build-gs aceita --spu2 web-recomp (padrão) ou --spu2 pcsx2 (candidata,
apenas GS/Metal). Rust inclui a seleção na chave do cache e na origem;
o receipt precisa concordar e novos runners informam o mixer efetivamente
ligado. O CMake substitui as unidades correspondentes, sem relink manual.

O cabeçalho de snapshot v12 identifica GS/Metal com o mixer vigente; v13
identifica o DSP original. A validação ocorre antes do bloco de CPU/RAM.
Não se convertem estados entre mixers; use o memory card, cujo formato e
diretório persistente permanecem. Receipts anteriores sem campo SPU2 seguem
aceitos pelo contrato antigo. Isso não promove a candidata ao padrão nem
homologa escuta, AV sync ou desempenho.
[Build, controles e limites](evidence/spu2-build-selection.json).

Nos replays v13 de GoW I e II, o estado final inteiro e o PCM pós-load
coincidem com a execução contínua. O checkpoint conserva 15 frames estéreo
pendentes; a comparação usa a fronteira de envio observada, sem buscar
alinhamento. Todos os 61 frames retomados são comparados: o primeiro difere
em 2× nos dois jogos, e os 60 seguintes coincidem. Portanto, o gate visual
integral continua reprovado. É consistência finita do mesmo runtime, sem
aceite independente de precisão PS2, escuta ou AV sync.
[Replays, controles de input e limites](evidence/spu2-game-state-roundtrip.json).

## UI e consumidor GS

SDL/AppKit permanecem na thread principal. Um consumidor do runtime existente
processa GS/Metal em worker no macOS; resize e progresso usam handoff atômico.
Estatísticas atravessam a mesma FIFO do trabalho renderizado. Pools de objetos
temporários são locais às threads/lotes.

A espera da fila usa APIs públicas do macOS sobre o mesmo contador atômico;
notificação, timeout e rechecagem compartilham o protocolo. Essa separação
reduz a interferência de resize/minimização na produção PCM. Foco, carga do
host e trabalho GPU ainda afetam uma execução; medições devem identificá-los.

No runner em janela, `post_present` publica um pedido na fila de saída
do EE para o GS, passando pela VU quando ela está ativa. A thread do EE
aguarda se mais de dois pedidos ainda estão sem processamento pelo GS.
A publicação também pode aguardar espaço na fila. Em Lahkesis, os
callbacks continuaram chegando no ritmo esperado durante duas faltas na
abertura. Nos dois casos, o produtor deixou de entregar PCM durante uma
chamada prolongada a `post_present`.
[Trace da abertura](evidence/gow2-lahkesis-startup-audio-c646.json).

Em uma abertura sem falta de amostras, o C660 mede 69,84 ms entre publicar
e iniciar o consumidor que libera a fila. A sonda do C661 repete a espera
e a localiza em oito transferências GIF, com 1,09 ms de CPU somados na
thread do GS. [C660/C661](evidence/gow2-lahkesis-render-queue-c660-c661.json).

O C662 mede 68,605 ms em 16 chamadas síncronas do Metal que especializam
shaders e criam pipelines. As chamadas ocorrem em oito transferências GIF
e ocupam quase toda a espera de 68,945 ms até o início do consumidor.
Nas cinco partidas seguintes, com os mesmos recursos, todas as
transferências GIF ficam abaixo de 2 ms. O estado do cache do macOS ficou
fora da medição. As seis partidas somam 2.256 callbacks sem faltas.
[C662](evidence/gow2-lahkesis-metal-compiler-c662.json).

No C664, o mesmo criador de pipelines do GS prepara 67 variantes na
abertura e termina 150,4 ms antes do primeiro callback. A sequência
controle → aquecimento → controle cria 67 → 0 → 67 pipelines durante
o desenho. Os três estados no quadro 5810 têm o mesmo SHA-256 e as
três rodadas somam 1.128 callbacks sem faltas. O perfil veio do mesmo
replay e o estado do cache do macOS ficou fora da medição. A integração
no pacote e o aceite das transições seguem abertos.
[C664](evidence/gow2-lahkesis-metal-warmup-c664.json).

Em janela com `--native-gs` no macOS, o launcher salva até 256 seletores
observados pelo GS/Metal. O perfil é separado por jogo e escala e só é
carregado para a mesma origem verificada do runner. O GS tenta antecipar os
seletores no início. O launcher retira do perfil as entradas que o GS
rejeita. Após 250 ms, o aquecimento deixa de iniciar outras compilações.
A chamada síncrona em curso pode ultrapassar esse limiar. O GS cria as
variantes ausentes pelo caminho original quando o desenho as solicita.

Na ISO sintética, a CLI reabre o perfil, recupera um checksum inválido e
descarta um seletor rejeitado. Nos replays sem janela a 2×, Hydra e
Lahkesis antecipam 37 e 67 pipelines e chegam ao mesmo estado, PCM e
imagem amostrada do runner anterior. A escuta nas transições do pacote
segue em validação. [C665/C666](evidence/gs-metal-launcher-profile-c665-c666.json).

O C667 repete 1.440 quadros em Lahkesis com a saída integrada do Mac.
AppKit confirma troca de foco, entrada e saída da tela cheia e
minimização/restauração em cada rodada. As duas registram 1.127
callbacks do CoreAudio sem faltas. Com o perfil de 67 variantes, o GS
cria dez pipelines durante o desenho. Sem perfil, cria 77. O primeiro
quadro após a confirmação de restauração chega em 10,95 ms na rodada
com perfil e em 12,53 ms no controle. Os tempos descrevem as duas rodadas.
[C667](evidence/gow2-lahkesis-metal-coreaudio-c667.json).

Em Metal 2× no C818, os runners com o ajuste CRT voltam a apresentar
quadros após trocar o foco, sair da tela cheia e restaurar a janela.
GoW I registra zero faltas em 1.314 callbacks. A primeira rodada de
GoW II registra uma falta e 2.144 quadros de preenchimento em 1.317
callbacks. O controle em janela fixa e a repetição das transições
registram zero faltas, com os mesmos ciclos e contadores do GS nas
três rodadas de GoW II. A saída da tela cheia na rodada da falta demora
60,46 ms até a próxima apresentação após confirmação do AppKit. O contador
de áudio é agregado por rodada. O instante da falta e o aceite por
escuta seguem abertos. [C818](evidence/metal-crt-coreaudio-transitions-c818.json).

No C819, GoW II em Metal 2× registra zero faltas em 3.942 callbacks
nas três rodadas qualificadas. Duas incluem as seis transições. Uma
pré-rodada em janela fixa perde o foco de forma imprevista e registra
uma falta de 96 quadros de áudio 597,27 ms após o primeiro callback. O callback
ocorre durante uma chamada de 82,86 ms a `post_present`. O produtor havia
entregado o último lote 67,78 ms antes. A causa e o aceite por escuta
seguem abertos. [C819](evidence/gow2-crt-coreaudio-callback-timeline-c819.json).

O C863 usa o relógio comum para conferir a cobertura de cada transição.
As seis mudanças de janela precisam de callbacks CoreAudio antes e depois.
O retorno de foco, a entrada e saída da tela cheia e a restauração também
exigem um quadro exibido após a confirmação da mudança. A reanálise das
quatro sessões C825 confirma as seis mudanças em cada uma e conserva a
falta na perda de foco da primeira rodada fria. Janela fixa, restauração
sem quadro, traço de áudio incompleto e a coleta vazia do C855 ficam sem
aceite de cobertura. A escuta na revisão de entrega continua pendente.
[C863](evidence/macos-transition-coverage-c863.json).

C20 publica a disponibilidade da janela a partir do AppKit. Durante a
transição de fullscreen, minimização, oclusão ou fechamento, o GS submete
seu trabalho sem adquirir uma nova imagem de apresentação. Isso evita
esperas de `nextDrawable` nesse estado; no wgpu fixado, a aquisição mantém
um lock da fence que também participa da submissão GPU.

Os callbacks de fullscreen suspendem antes de chamar o SDL e retomam após
seu callback de conclusão, incluindo falhas. Notificações cobrem minimização,
oclusão e fechamento. Ao sair, o monitor restaura o delegate original.
Nenhum clock, prefill, ganho ou PCM muda. Uma aquisição já iniciada não é
cancelada; ainda existe uma corrida entre consultar o estado e adquirir.
Concluir o callback SDL também não confirma que o worker já aplicou o resize;
esse handoff continua separado.

Contrato da versão fixada: [aquisição](https://github.com/gfx-rs/wgpu/blob/v29.0.3/wgpu-core/src/present.rs#L154)
e [submissão](https://github.com/gfx-rs/wgpu/blob/v29.0.3/wgpu-core/src/device/queue.rs#L1121).

### Suspensão da superfície Metal

No GS/Metal nativo, a camada permanece anexada durante indisponibilidade
temporária. O `BeginPresent` original consulta a disponibilidade do host e
entra no mesmo ramo de apresentação pulada, antes de `nextDrawable`.
GIF, desenho, VRAM e a submissão do GS continuam; o owner destrói a superfície
ao parar. Isso evita o `dispatch_sync` para detach/attach no AppKit durante
cada transição. A fila PCM, clocks, prefill e ganho não mudam.

O teste explícito `ps2_reloaded_gs_surface_checks` ocupa a fila principal por
400 ms em uma `NSView` sem janela. Oito desenhos e leituras de VRAM avançam
com a apresentação suspensa. Após restaurar, o teste redimensiona o drawable
de 64×64 para 80×64 e verifica o primeiro quadro e seus pixels em 1×/2×/4×.
Uma medição separada confirma a aquisição e submissão ao Metal. A janela
do jogo, a escuta real e a corrida com uma aquisição em curso mantêm
validação própria. [Evidência e controles](evidence/metal-surface-lifecycle.json).

Em 1×, 2× e 4×, o ensaio conjunto do Metal e do callback SDL dummy
conservou o PCM do teste durante a suspensão e o primeiro desenho após
restaurar. A espera síncrona injetada no produtor provocou falta de
amostras. A pausa injetada no SDL deixou o callback mais de 400 ms sem
executar, com consumo final completo e zero underruns. Para diagnosticar
o áudio entre transições, registre também o intervalo entre callbacks.
[C224](evidence/metal-surface-audio-callback.json).

Nos dois GoWs, os runners atualizados conservam estado completo, PCM,
ciclos e duas imagens em continuações pareadas 2×, incluindo controle de
input. A abertura pública em cache preserva AOT/cards. É uma regressão finita
no mesmo runtime; a validação interativa permanece aberta.
[Regressão dos jogos](evidence/metal-surface-games.json).

### Agendamento dos workers Metal

Com a superfície Metal anexada, o host macOS solicita a classe
`QOS_CLASS_USER_INITIATED` ao iniciar os workers do EE, da VU e do GS
que recebem a classe padrão ou indefinida. Esses três workers sustentam
o jogo em janela e a produção de PCM. [Classes de serviço da Apple](https://developer.apple.com/documentation/apple-silicon/tuning-your-code-s-performance-for-apple-silicon/) ·
[Medições em Rhodes](evidence/metal-worker-qos.json).

## Estado e limites

Uma sessão GoW II com captura externa registrou uma falta curta; o trace sem
captura e os ciclos finais foram limpos. A causa dessa falta permanece aberta.
Contadores não estabelecem percepção auditiva nem sincronismo AV.

GoW II tem confirmação auditiva limpa nos trechos observados. O controle
C19 GoW I de 9.001 frames consumiu todo o PCM sem underrun/concealment.
A regressão C19 valida EOF antes da limpeza UI/GS e publicação do último
PCM; a causa da falta original não foi estabelecida de forma conclusiva.
Escuta/AV sync de campanha, desempenho ampliado e reverb SPU2 permanecem
abertos. Reverb não está modelado; suavização do transporte não o substitui.

Implementação: `native/audio_output.hpp`, `native/render_handoff.hpp`,
`native/macos_window.mm`, `native/presentation_state.hpp`,
`native/macos_autorelease.hpp` e adaptações host/SPU2/fila em `patches/`.
[Evidência](evidence/aa1-audio-validation.json) ·
[Cadência](evidence/native-cadence.json) · [Compatibilidade](compatibility.md).

[EOF e controle final](evidence/audio-shutdown.json).

[Disponibilidade de apresentação — C20](evidence/presentation-lifecycle.json).
