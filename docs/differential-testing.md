# Validação diferencial

**Português (Brasil)** · [English](en/differential-testing.md)

Compare estados equivalentes com uma referência identificada. Fixe revisão,
estado inicial, dificuldade, save e inputs por frame. Tempo de inicialização,
FPS da janela e ciclos do host não medem diretamente timing PS2.

## Camadas

| Camada | O que verifica | Limite |
|---|---|---|
| Fixture MIPS própria | Delay slots, 64/128 bits, FPU e Exit por stores explícitos em RAM | Cobertura finita de instruções |
| EE contra PCSX2 | Mesmo ELF próprio, 52 casos e 896 bytes iguais nos dois modos EE da referência e no AOT nativo | Valores finitos; estados completos e timing continuam abertos |
| Condição de desvio DMA | Seis bits de condição publicados, oito contratos BC0 de delay/annul próprios, 352 bytes; 196.914 controles MMIO/estado | ELF próprio não executado em console; timing DMA e comportamento dos jogos têm [gates próprios](evidence/dma-condition.json) |
| Controle FPU contra observações de hardware | 77 casos próprios de CFC1/CTC1 e 1.296 bytes comparados a resultados publicados do ps2autotests | Dados de terceiros; nosso ELF não foi executado em console físico |
| Aritmética EE/ACC | 380 linhas publicadas em 430 contextos/13.888 bytes; históricos e persistência separados | Conjuntos finitos e contratos próprios; flags aritméticos, VU e timing abertos |
| Divisão EE | 76 casos/1.280 bytes: 36 resultados DIV.S publicados, dois estados iniciais de flags e aliases de destino | Flags projetados pelo contrato; variantes próprias não executadas em console físico |
| Raiz EE | 46 casos/800 bytes: todos os 21 resultados SQRT.S publicados, flags preenchidos e aliases de destino | Flags por contrato; ELF próprio não executado em console físico |
| Resultado RSQRT EE | 125 slots/2.064 bytes contra 39 observações publicadas; aliases, delay e loops próprios | Cobertura finita; sem nova captura em console |
| Flags RSQRT EE | 47 casos/816 bytes de FCR31 e canários; dois seeds, aliases e sequência I→D→normal | Projeções do contrato; não verifica o resultado numérico |
| DMA/VIF contra observações publicadas | 570 casos/164.224 bytes, formatos, modos/ROW e ciclos; 84 controles próprios de contrato/estado | DMA normal; não cobre chain, IRQ, consumo parcial, threads ou timing |
| CLIP VU | 16 programas/28 leituras FCGET publicadas em VU0; projeções separadas em VU1 AOT/rápido/exato, 9.280 bytes | Somente 12 bits observáveis; sem nova captura física ou timing global |
| Registrador Q da VU | 27 sequências DIV/SQRT/RSQRT/WAITQ, 321 vetores publicados em VU0, projeções VU1 e um controle próprio por unidade | Latência observada pelos vetores. Flags de exceção, cantos numéricos e temporização global seguem abertos |
| EFU da VU1 | 192 leituras publicadas de doze operações em 16 operandos, com despacho AOT/rápido/exato | Resultado em P após WAITP. `EEXP` e a latência de P seguem abertos |
| AOT versus interpretador VU | Mesmo estado/entrada no runtime reutilizado | Pode compartilhar erros da base |
| GS independente | Geometria, alpha/Z, sampler e composição de entradas sintéticas | Não certifica o pipeline inteiro |
| Replay nativo contínuo versus retomado | Consistência do checkpoint com os mesmos inputs | Não é uma referência independente de PS2 |
| Replay de jogo | Comportamento com input/cena equivalentes | Exige alinhamento de estado e timing |
| Save real | Persistência e carregamento pelo jogo em novo processo | Snapshot não substitui esse ciclo |

`tests/synthetic.py` contém a fixture própria. O checkpoint EE começa em
`0x00100000`; `PS2_PEEK=102000,40` lê o resultado antes/depois de Exit.
Registre GPR/FPR/HI/LO/memória e trate separadamente bits internos de unwind.

## Oráculo EE reproduzível

`tests/ee_fixture.py` produz um ELF próprio com entradas explícitas e stores
dos valores observados em GPR/FPR/HI/LO e memória. Cobre inteiros, branches e
JALR, cargas/stores alinhados e combinados sem alinhamento, MMI e FPU finita.
O programa publica a conclusão em `0x00102000` e permanece num loop estável.
O ELF é idêntico no PCSX2 2.8.2 e na recompilação nativa.

O coletor usa a [interface PINE da referência](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/PINE.cpp):
leituras locais `Read64` após a conclusão, confirmadas por duas leituras iguais.
Perfis isolados desativam cards, patches e game fixes. Os modos EE recompilador
e interpretador concordaram em todos os bytes. Ambos pertencem ao mesmo
emulador; a cobertura continua sendo uma referência de software.

`tests/fixtures/ee-reference.json` fixa o hash do ELF, layout e palavras
capturadas. `scripts/ee_reference_smoke.py` faz build/run nativos pelo launcher,
confere o motivo de parada, exige o bloco completo e compara todos os bytes,
incluindo controle e canários. Divergência retorna erro com detalhes privados.
Esse gate integra `scripts/check.sh --native`.
Após passar, o teste conserva `result.json`, logs nativos e recibos de
origem em `.work/ee-differential/` e limpa o projeto sintético gerado.
Use `--keep-project` para inspecionar a compilação.

```sh
python3 scripts/ee_reference_smoke.py
python3 scripts/capture_ee_reference.py --pcsx2 '<executável instalado>' --bios '<BIOS existente>'
```

A coleta abre janelas breves da referência e encerra seus processos após a
leitura; usa cópia privada da BIOS e saída em `.work/`. Ela não atualiza o
oráculo congelado. Mudanças de fixture ou referência exigem nova captura e
revisão independente. O caminho foi validado no macOS ARM64.

Exceções aritméticas, divisão inexata, limites de rounding/overflow/underflow,
VU, DMA/VIF/IOP, estados de jogos e timing exigem cobertura própria.
[Resultados e limites](evidence/ee-differential.json).

### Referência sem janela

O comparador privado reutiliza o core original do PCSX2 2.8.2 e adapta somente
seu frontend GSRunner: entrada de VM, perfil isolado, renderer Software,
saída Null e limite de frames. O core, os clocks e a reprodução de comandos
permanecem os originais. Leituras PINE usam um socket privado; comandos PINE
que dependem de `Host::RunOnCPUThread` não estão qualificados nesse frontend.

A identidade do comparador inclui fontes efetivamente compiladas, headers,
bibliotecas e frontend, além da revisão upstream. O executável local é x86_64
sob Rosetta; não representa o desempenho do produto ARM64. A coleta exige
motivo de parada e processo recolhido. Capturas assíncronas e repetibilidade
interna preparam a comparação, mas não estabelecem alinhamento com o AOT,
equivalência de estado ou timing PS2. O coletor público acima mantém seu
comportamento com janela. [Qualificação e limites](evidence/pcsx2-headless-reference.json).

### Fase de input e captura em replays de jogo

Uma receita por frame precisa identificar a atribuição do controle, sua
visibilidade na RAM EE e o instante da captura. O mesmo save do jogo não
alinha a memória inteira, o histórico de animação/IA ou os clocks de dois
boots. Contadores absolutos, paradas e diferenças permanecem registrados.

O C1111 usa o mesmo estado inicial, cartão e 211 quadros de entrada no
PCSX2 2.8.2, com e sem abertura de um novo processo no quadro relativo
111. Os 211 registros de controle, o quadro final e o ciclo EE final
coincidem.
Sete dos 16 membros do snapshot diferem, incluindo 102.877 bytes da RAM EE.
O snapshot contínuo do Reloaded coincide byte a byte com o resultado
segmentado do C1110. O histórico de retomadas integra a identificação
da execução de referência nas comparações de estado.
[Controle de continuidade](evidence/gow1-athens-transverse-beam-c1111.json).

A primeira calibração mantém quatro valores analógicos distintos e lê os
32 MiB inteiros de RAM EE em três fases, com troca de padrão como controle.
As cópias aparecem nas mesmas posições; as janelas completas de 128 bytes
conservam as diferenças dos offsets 124/125. O código guest seleciona entre
duas áreas separadas por `0x80`, comparando os contadores em `+0x7c`.

Uma segunda medição observa o retorno da cópia do pacote ao chamador do
jogo, em `0x002B7B68`. Um objeto diagnóstico nativo usa o hook existente;
o núcleo original usa seus breakpoints. São 38 observações nativas e nove
capturas originais de RAM inteira: origem e destino dos 18 bytes coincidem.
A referência observa o novo padrão nas ocorrências 2, 3 e 7 e a soltura em
8 e 9; 4–6 não foram amostradas. Isso não identifica a primeira decisão de
movimento/IA nem qualifica botões/pressões de combate.

A primeira leitura permanece diferente: o snapshot nativo restaura os eixos;
o controle da referência começa em 127 antes do poll do replay. O formato
original não serializa esses valores analógicos. O estado de um gerador
numérico do próprio jogo também já diverge antes do combate. Essas
observações não estabelecem a causa dos cinco/quatro golpes ou dos
1.849/1.848 orbs posteriores à passagem pela grade.

No C609, retomar o snapshot do quadro 28.351 sem eventos de eixo conserva
a posição à esquerda. Prescrever a mesma inclinação reproduz estado,
12 capturas, ciclos e PCM. Centralizar o eixo altera as 12 capturas. O
VBlank do quadro já salvo consumiu sua entrada antes do snapshot. Um
comando L2 agendado nesse quadro em processo novo começa a valer no
VBlank seguinte. A composição do replay mantém o fim de cada pressão,
alinha os inícios efetivos de L2 e prolonga a inclinação conservada no
snapshot. Os 4.856 quadros em processo único reproduzem o snapshot final,
os ciclos, 17 capturas e o PCM da última etapa da rota retomada.
Na referência, o filme único e a rota retomada param no quadro 32.915,
com o mesmo ciclo e cartão. Oito membros do arquivo de estado diferem,
entre eles RAM EE, GS e SPU2. A primeira captura comum após o corvo já
difere. A causa dessas divergências segue em aberto.
[C609](evidence/gow2-pegasus-first-wave-c609.json).

No C611, o controle que volta ao quadro 30.800 em Metal aproxima Pégaso
do primeiro grifo ferido. Acrescentar um pulso de Círculo no quadro 30.911
aciona a montagem. O controle mantém o voo e o ícone sobre o grifo.
Nesse percurso, o jogo pede Círculo na confirmação. Responder com
Círculo rende 25 orbes, e Triângulo deixa a confirmação expirar. Outra
rota Metal pede Triângulo e concede o bônus ao receber esse botão.
O replay único de 2.681 quadros até voltar a Pégaso preserva o
estado, os ciclos, o cartão, 18 capturas e 1.153.212 bytes finais de PCM.
No PCSX2, a composição preserva os registros de controle das cinco
etapas. A execução única de 2.525 quadros também exibe os 25 orbes,
iguala os ciclos e o cartão, e coincide em três das 16 capturas.
Dez membros do snapshot divergem, incluindo RAM EE, GS e SPU2.
[C611](evidence/gow2-pegasus-griffins-c611.json).

O C612 verifica a gravação no altar de Lahkesis por dois caminhos
independentes. Cada runtime confirma a troca do slot 10 na sua cópia e
mostra Save Complete. O controle chega a Yes e aguarda, preservando o
hash do cartão. Nas recargas, o cartão gravado pelo Metal abre com o
slot 10 selecionado. O cartão gravado pelo PCSX2 abre no slot 9 e recebe
um pulso para a direita. Os quatro boots partem do quadro zero, exibem
The Cliffs of Lahkesis no slot 10 e voltam ao altar pelo menu. Os hashes
dos quatro cartões montados permanecem iguais antes e depois.
[C612](evidence/gow2-island-flight-c612.json).

O C614 reutiliza os snapshots das recargas pelo menu e os cartões próprios
de cada runtime. O controle lateral troca só o valor de X do analógico.
À esquerda, Kratos passa do teto à face quebrada. À direita, ele continua
sob o teto nas capturas de controle. O par seguinte usa o mesmo snapshot
na borda e muda só o pulso de X no quadro relativo 14, por seis quadros.
As imagens finais mostram Kratos pendurado no controle e enfrentando os
guardiões quando o jogo recebe X. Os 32 grupos encerram no limite de
quadros, os cartões preservam o hash e seis checkpoints ficam disponíveis.
O timing entre os runtimes e a conclusão da luta continuam abertos.
[C614](evidence/gow2-lahkesis-walkway-c614.json).

No C700, cada runtime reabre o mesmo checkpoint para o controle e para a
rodada que acrescenta R1. O analógico e a duração do replay coincidem.
Em cada runtime, o hash da captura anterior ao primeiro pulso coincide
entre as rodadas. R1 aciona a alavanca e a câmera mostra a corda baixada.
As 24 etapas pareadas usam comandos relativos iguais e partem de
checkpoints próprios de cada runtime. A prova compara a progressão do
jogo. A equivalência de estado e timing conserva critérios próprios.
[C700](evidence/gow2-steeds-rope-c700.json).

No C701, as duas rodadas de cada runtime partem do mesmo checkpoint no
patamar e capturam a cada 110 quadros. O controle acrescenta 368 quadros
neutros antes de repetir o deslocamento e os pulsos de X. No ensaio sem
a espera, Kratos agarra a corda e chega à outra plataforma. No controle,
a corda sobe e o salto termina no primeiro patamar. A progressão segue
até a abertura do combate com Teseu nos dois runtimes.
[C701](evidence/gow2-steeds-theseus-c701.json).

No C702, dois replays por runtime partem do mesmo checkpoint e mantêm
os mesmos botões. Um envia o semicírculo do analógico esquerdo e o outro
mantém o analógico neutro. No Reloaded, as três capturas anteriores ao
gesto coincidem byte a byte e a primeira captura posterior mostra que o
indicador do agarrão desaparece após o gesto. O arquivo de entrada do
PCSX2 confirma os valores do eixo nas amostras previstas. O movimento de
Kratos muda nesse trecho. [C702](evidence/gow2-theseus-duel-c702.json).

No C703, a retomada do PCSX2 mantém checkpoint, botões e esquivas. O
arquivo de entrada confirma que só variam as amostras do semicírculo
pelo lado direito. As quatro capturas anteriores ao gesto coincidem.
Depois dele, Kratos está livre e Teseu está caindo. No controle, Teseu
ainda gira Kratos na lança no mesmo quadro.
[C703](evidence/gow2-theseus-ice-c703.json).

No C706, os três ensaios de esquiva compartilham checkpoint e botões no
Reloaded. As três capturas anteriores ao primeiro comando do analógico
direito coincidem. No quadro 131.208, a sequência que começa pela direita
segue em combate. As outras duas mostram a derrota. No ensaio da lança,
os três controles coincidem até a captura 135.674, que mostra a seta.
No quadro 135.718, o gesto pela direita aciona o contra-ataque. O gesto
oposto e o analógico neutro quebram o indicador. [C706](evidence/gow2-theseus-defense-c706.json).

Em GoW II, o valor inicial do gerador é `1` no ELF e ambos os runtimes
alcançam a mesma palavra na parada de 120 quadros sem comandos de menu.
Na parada de 320, o Reloaded está no menu e o PCSX2 ainda exibe a abertura.
O avanço de 4 para 82 passos aparece entre as paradas 136 e 137 no Reloaded
e entre 337 e 338 no PCSX2. Quatro pares posteriores com a mesma diferença
de 201 quadros ainda têm três palavras divergentes.
No nativo, o observador contou 7.715 chamadas até a parada de 320 e 207.297
até o altar do slot 3. Os dois pares com e sem observador mantiveram ciclos
e 36 MiB de RAM EE, IOP e SPU2 idênticos. No PCSX2, as distâncias na
sequência são derivadas das palavras lidas em RAM.

O controle de espera desloca a sequência do menu e a parada em 120 quadros
em cada runtime. As quatro execuções chegam ao mesmo altar, com igual
número de quadros após o último comando dentro de cada par. O atraso muda
a posição na sequência em 18.448 passos no nativo e 18.600 na referência.
A causa da defasagem no boot e da diferença de golpes e orbs segue aberta.
[Evidência da fase no boot](evidence/gow2-boot-rng-phase.json).

Na sala dos guardas, a rodada-base de seis boots do slot 3 mostra 5 golpes
e 1.809 orbs no meio da luta e 1.849 na amostra tardia em ambos. A espera de
120 quadros antes dos comandos de menu conserva a agenda relativa de
gameplay e o primeiro placar amostrado. A última captura mostra 1.848 no
Reloaded e 1.837 no PCSX2, com um guarda visível na referência. O controle
que remove só os 27 comandos de Quadrado/Triângulo mantém 1.795 e guardas
visíveis nos dois. Antes do primeiro ataque agendado, as capturas do
controle e da base coincidem dentro de cada runtime, 43 no Reloaded e 72
no PCSX2. A espera altera o histórico do boot. As capturas têm etiquetas
brutas e a agenda registra os comandos enviados para replay. A fase em
que o jogo consome a entrada e a causa da divergência continuam abertas.
[Combate com e sem espera](evidence/gow2-guard-menu-wait.json).

Na terceira interação com a espada, cinco replays do PCSX2 retomam o mesmo
estado do quadro 19.380. A rodada-base reproduz os hashes históricos das
capturas 21.360 e 21.420. Adiantar a tentativa de R1 da linha 1.981 para
1.960 do filme inicia `R1 Hold` na captura 21.348. O controle suprime R1
somente na janela da espada e preserva as pressões anteriores. Com R1
mantido até a parada, a captura 21.552 mostra a interrupção na pancada.
Outro replay supera a onda seguinte em salto duplo e volta a exibir R1 na
captura 21.822. Os ensaios usam retomadas.
[Janela de R1 e controles](evidence/gow2-pcsx2-third-charge-window.json).

No C172, a mesma aproximação pelo flanco registra dois acertos e atordoa
o Colosso quando recebe Quadrado e Triângulo. O controle com os mesmos
eixos deixa o Colosso de pé. A partir do quadro 23.066, Kratos chega mais
cedo à espada, transfere vida e adquire a Lâmina do Olimpo. O controle
com a mesma retomada e deslocamento mantém a espada cravada. O par
para no quadro 24.374, com os mesmos ciclos EE. A vitória e a rota sem
retomadas têm aceite separado.
[Terceira carga e controles](evidence/gow2-pcsx2-third-blade-charge.json).

O filme recomposto desde o quadro zero usa o slot 3 de Eastern Ramparts.
As 290 capturas em comum com o filme da segunda carga são idênticas.
A partir da primeira amostra após a emenda, no quadro 17.640,
as 99 capturas pareadas divergem dos trechos retomados. A execução
contínua para no mesmo quadro e ciclo do positivo, com a espada cravada
e dez dos 16 membros do estado final diferentes.
[Teste contínuo](evidence/gow2-pcsx2-cold-third-charge.json).

No C186, os dois controles ficam neutros em torno do quadro 17.610.
O boot contínuo e a retomada param em 17.850 no mesmo ciclo EE. As quatro
capturas posteriores à emenda diferem em pixels e nove dos 16 membros do
estado final divergem. Carregar o checkpoint no boot sem filme reproduz
as quatro capturas da retomada. Nos cinco deslocamentos de −2 a +2 linhas,
0/4 capturas de cada retomada coincidem com o filme contínuo ativo. As
comparações com o C153 usam os catálogos SHA-256 preservados. Os campos de
estado responsáveis pela diferença seguem em aberto.
[Controle neutro e fase do replay](evidence/gow2-pcsx2-splice-neutral.json).

No C187, o PCSX2 volta ao quadro 17.610 dentro do mesmo processo. As
quatro capturas após a recarga coincidem com o carregamento direto do
C186. O gravador alterna de replay para gravação e zera 240 linhas do
segundo controle na cópia do filme. Essa mudança limita o ensaio a uma
observação diagnóstica.
[Recarga no mesmo processo](evidence/gow2-pcsx2-rewind-recording.json).

No C173, a retomada no quadro 26.526 preserva a aproximação pelo flanco
e varia apenas o bit e a pressão de Círculo. As nove capturas iniciais
coincidem. O positivo entra no interior e o controle fica na arena,
ambos até o quadro 27.006. A saída e a vitória mantêm aceite próprio.
[Controle de entrada](evidence/gow2-pcsx2-colossus-interior.json).

No C174, o par principal do segundo salto restaura o quadro 28.032.
Mudar o eixo horizontal do analógico esquerdo de 0 para 127 em 37 linhas
do filme permite a aterrissagem e retoma o combate. O controle cai.
Uma retomada posterior alcança a borda de outra plataforma. No novo par,
X faz Kratos subir. Com o mesmo eixo vertical, o controle segue pendurado.
[Controles de salto e borda](evidence/gow2-pcsx2-colossus-platforms.json).

No C175, o mesmo deslocamento a partir do quadro 29.112 difere apenas
pelo bit e pela pressão de X em 23 linhas do filme. As três primeiras
capturas coincidem. O salto duplo chega ao piso além da viga azul e o
controle fica no lado inicial. Um novo processo continua do lado oposto
até 29.964.
[Controle da viga azul](evidence/gow2-pcsx2-colossus-blue-beam.json).

No C176, R1 é acionado após o aviso do primeiro mecanismo. Os eixos
coincidem e o controle mantém as vigas ativas. O positivo desativa a
estrutura e, em retomadas, mostra a confirmação de drenagem. Alterar só
42 linhas do eixo horizontal confirma a volta do movimento até 31.260.
[Controles do mecanismo](evidence/gow2-pcsx2-colossus-first-mechanism.json).

No C177, o salto até a grade parte do quadro 32.052. Apenas o bit e a
pressão de X mudam em 23 linhas, e as cinco primeiras capturas coincidem.
O replay com X alcança a plataforma da grade. O controle fica abaixo.
A subida e a travessia lateral chegam à borda sobre a passarela.
Do quadro 33.204, R1 em 12 linhas solta Kratos. O controle neutro
continua agarrado. Ambos param em 33.420.
[Controles da grade](evidence/gow2-pcsx2-colossus-mesh.json).

No C178, dois pulsos de X em 56 linhas do filme separam o salto que
alcança a corda do controle que fica no andaime inicial. Após a travessia,
R1 em 18 linhas solta Kratos no andaime oposto. O controle fica agarrado.
Os pares param nos quadros 33.864 e 34.836, respectivamente, com a mesma
contagem de ciclos dentro de cada par.
[Controles da corda](evidence/gow2-pcsx2-colossus-rope.json).

No C179, o mesmo trajeto leva os dois replays ao segundo mecanismo. O par
conserva os eixos e o R1 anterior usado no baú. O positivo usa R1 em mais
378 linhas e drena a estrutura. As vigas continuam ativas no controle.
Ambos param no quadro 38.692 e no mesmo ciclo de EE.
[Controles do segundo mecanismo](evidence/gow2-pcsx2-colossus-second-mechanism.json).

No C181, R1 em nove linhas coloca Kratos abaixo da viga energizada. Com
os mesmos eixos, o controle continua em contato com a viga e recebe dano.
Após a travessia e o salto à plataforma superior, dois acionamentos de R1
em 852 linhas drenam a terceira estrutura. As vigas seguem ativas no
controle. Os pares param em 43.003 e 46.467, com os ciclos iguais em cada par.
[Controles do terceiro mecanismo](evidence/gow2-pcsx2-colossus-third-mechanism.json).

No C182, o replay até a corda vertical começa do mesmo estado que o do
terceiro mecanismo e coincide nas primeiras 1.342 linhas de entrada e em
19 capturas comuns. No núcleo, R1 em 275 linhas separa a desativação do
controle que mantém a estrutura ativa. Os dois param no quadro 55.640.
Em Rhodes, um novo par varia apenas 145 linhas do eixo vertical. O positivo
avança e o controle fica na área inicial, até o mesmo quadro 62.125.
[Controles da fuga e de Rhodes](evidence/gow2-pcsx2-colossus-escape.json).

No C184, os replays escolhem o slot 4 vazio no altar. X em dez linhas é
a única mudança de input no par de gravação. O jogo confirma `Save Complete`
e grava na cópia do card. O controle conserva o hash inicial. Em dois boots
do PCSX2 com o mesmo filme, o card gravado carrega `Return from Hades` e
o inicial fica no menu com `Empty`. O nativo carrega o mesmo arquivo. Os
dois menus mostram `1:02:17` de tempo de jogo. A data da gravação aparece
com nove horas de diferença entre os runtimes.
[Gravação e leituras em processos novos](evidence/gow2-pcsx2-return-from-hades.json).

No frontend privado da referência, o nome do PNG usa um contador enviado à
fila GS após o VSync. No fluxo contínuo normal, `PNG_F` corresponde ao VSync
enfileirado quando o contador CPU era `F+1`. Startup, restore e apresentações
adicionais têm condições próprias: não se aplica deslocamento universal
nem se renomeiam capturas para obter igualdade.

O observador nativo é comparado ao executável normal pelo estado inteiro,
áudio, ciclos e pixels. A extensão VU usa o mesmo crivo, partindo de um
snapshot inicial e removendo apenas R1 no controle negativo. Mantenha os
intervalos de áudio explícitos: um arquivo da continuação inteira não é
comparável ao arquivo de sua última etapa. [Inputs, artefatos e limites](evidence/gow2-eastern-behavior.json).

Na arena do Colosso, duas rotas registram as mesmas três chaves VU com 567
bytes distintos por captura de 16 KiB. O compilador emite as mesmas três
funções a partir dos dois conjuntos separados. Os replays pareados também
conservam estado inteiro, áudio, ciclos, imagem e card. O crivo de colisão
do arquivo inteiro continua em vigor. [Escopo](evidence/vu-aot-gow2.json).

### Captura no mesmo ponto de instrução

O hook `probe()` existente do recompilador AOT e os breakpoints do debugger
original permitem observar o estado antes de uma instrução guest. O mesmo
serializer próprio, `tests/ee_pc_capture.hpp`, grava 171 palavras de
GPR/FPR/HI/LO/SA/FACC/FCR31 e os 32 MiB de RAM. PC semântico, PC bruto do
contexto, frame, ciclo EE e ocorrência ficam separados no pacote little-endian
`EEPCAP1`. O PC do contexto pode representar o dispatch; ciclos AOT podem
estar agrupados até o fim do bloco. Nenhum desses campos é reescrito na análise para
forçar igualdade.

`tests/ee_pc_fixture.py` produz um ELF próprio com dois pontos antes/depois
de um store. Nativo e recompilador EE original coincidem nas 171 palavras e
nos 16.384 bytes pertencentes ao ELF em ambos os pontos. A comparação
cruzada dos pontos acusa quatro bytes de RAM diferentes. A RAM inteira
difere pela inicialização; o interpretador original não atingiu o breakpoint
e não está qualificado nesse caminho. As expectativas próprias ficam em
`tests/fixtures/ee-pc-reference.json`.

```sh
python3 scripts/ee_pc_capture.py .work/<nativo> .work/<referencia> --ram-range 0x100000:0x4000
```

O leitor exige pacote e RAM completos, compara todas as lanes e devolve erro
para diferenças de PC semântico, registradores ou RAM selecionada. Sem
`--ram-range`, compara todos os 32 MiB. O relatório conserva os metadados
originais; igualdade nesse escopo não aceita timing nem estado completo de jogo.

Em GoW I, a primeira observação cobre oito retornos consecutivos de uma
leitura do TIMER0 após vblank por runtime, com modo/divisor verificados e
wrap de 16 bits. As duas séries têm sete avanços de vblank e buffers
alternados. Usam checkpoints próprios de cada motor: chegar ao mesmo PC
não torna os estados equivalentes. Registradores/RAM divergem e os intervalos
brutos permanecem distintos. O jogo não recebe patch de comportamento;
o AOT diagnóstico acrescenta somente uma chamada ao hook já existente.
[Dados, hashes e limites](evidence/ee-pc-alignment.json).

#### Funções com a mesma entrada

Para isolar a tradução AOT, capture a entrada e o retorno de uma rotina
folha no mesmo processo original. Forneça os registradores e a RAM completos
da entrada à função já compilada no archive normal. Isso elimina diferenças
de cena/save da comparação local, sem trocar instruções do jogo. Confira
registradores, toda a RAM e bytes alterados fora dos destinos previstos.
A comparação final não detecta stores idempotentes.

Duas rotinas matemáticas de GoW I têm essa comparação. Uma coincide nas
171 palavras e nos 32 MiB; alterar um parâmetro numa cópia privada muda seis
campos e 12 bytes de saída. A outra mantém 13 palavras e oito bytes distintos.
Breakpoints nos operandos isolam duas SQRT: o caminho SSE do PCSX2 2.8.2 usa
arredondamento IEEE; o AOT usa o modelo inteiro PS2Float integrado em C47.
Esses resultados diferem em um ULP e se propagam. As expectativas de console
já publicadas têm cobertura finita e não resolvem esses novos operandos;
a divergência permanece registrada, sem mudar o runtime para forçar consenso.

GoW II tem duas rotinas medidas pelo mesmo método, reutilizando seu próprio
archive normal. A primeira coincide nas 171 palavras e nos 32 MiB; a segunda
diverge em nove palavras e seis bytes. Um breakpoint confirma o operando de
SQRT; outro confirma uma DIV com numerador/denominador iguais nos dois
modelos. Os dois resultados diferem em um ULP entre PS2Float e o caminho
IEEE observado. Cada controle de entrada altera 12 bytes de saída. Nenhuma
alteração de RAM aparece fora dos destinos declarados. A referência usa
PCSX2 2.8.2 x86_64/Rosetta, com GS software e sem áudio físico.
[Resultados e tentativas limitadas](evidence/gow2-leaf-state.json).

A chamada isolada não inicializa scheduler/GS. Frame/ciclo de saída são
explicitamente indisponíveis, representados por zero. Breakpoints adicionais
na referência também podem alterar o contador de ciclos do recompilador sem
mudar registradores/RAM. Esta prova cobre resultados funcionais locais;
timing, sistema completo e comportamento do jogo mantêm gates próprios.
[Entradas, identidades e limites](evidence/gow1-leaf-state.json).

## Registradores de controle FPU

`tests/fpu_control_fixture.py` executa transferências CFC1/CTC1 e armazena
leituras, FCR31 e canários. As expectativas são separadas do gerador e vêm
dos [resultados de PS2 publicados pelo ps2autotests](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/fcr.expected),
com revisão, hashes e [licença ISC](../licenses/ps2autotests-ISC.txt) preservados.
O ELF próprio reorganiza essas transferências; não é uma captura nossa de hardware.

C22 adapta somente `cop.cpp` no staging: CFC1 seleciona o ID `0x2E30` em
0–15 e FCR31 em 16–31; FCR31 conserva bits fixos `0x01000001` e graváveis
`0x0083C078`. A leitura também normaliza valores antigos sem alterar o formato
dos snapshots. CTC1 continua escrevendo somente o seletor 31; os demais
aliases de escrita não foram validados. Não muda a aritmética FPU.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-control
python3 scripts/capture_ee_reference.py --suite fpu-control --pcsx2 '<executável instalado>' --bios '<BIOS existente>'
```

O recompilador EE do PCSX2 2.8.2 coincidiu nos 77 casos; seu interpretador
divergiu nos 77. O coletor preserva ambos e retorna erro quando os modos
divergem. Essa captura adicional não substitui o oráculo publicado.
A regressão nativa exige todos os bytes e integra `scripts/check.sh --native`.
[Evidência C22](evidence/fpu-control.json).

## Flags aritméticos EE

O resultado inteiro já calculado por PS2Float transporta overflow e underflow
em bits separados da codificação numérica. O adaptador comum de destinos EE
substitui as causas O/U e acumula SO/SU em FCR31. Preserva I/D, SI/SD e a
condição. ABS/NEG/MIN/MAX limpam O/U, conservando a seleção numérica. Apenas
escritas em ACC atualizam seu histórico oculto de overflow; CTC1 não o apaga.
Não há novo estado nem mudança de ABI/formato. VU e a unidade de divisão
conservam seus caminhos anteriores.

Sete valores de FCR31 vêm do `fcr.expected` fixado. O mesmo ELF próprio de
176 bytes de mailbox expõe duas omissões O/SO da base em ADD/MUL e confere
os sete após a correção. Esse conjunto não observa resultados numéricos nem
qualifica U/SU aritméticos. Os modos recompilador/interpretador do PCSX2
original também divergem; suas saídas brutas são conservadas como diagnóstico,
sem substituir as observações publicadas.

Os 19 controles AOT adicionais e o status dos 430 contextos ACC são contratos
próprios de modelo e expectativas literais. A tabela ACC foi calculada com o modelo original
antes da alteração do adaptador; as 380 colunas numéricas publicadas, o ELF e
o layout permanecem idênticos. Nenhuma palavra é mascarada na comparação.
A leitura CFC1 acrescenta bits fixos; snapshots preservam o armazenamento
bruto de FCR31, inclusive antes do primeiro CTC1.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-flags
python3 scripts/ee_reference_smoke.py --suite fpu-status
```

A revisão de conteúdo força EE/AOT e runtime coerentes no refresh. Cobertura
física ampliada, flags completos e timing continuam abertos.
[Proveniência, regressões e limites](evidence/ee-arithmetic-flags.json).

## Seleção lógica MIN/MAX EE

`MIN.S`/`MAX.S` retornam a codificação escolhida sem flush de entrada ou
comparação IEEE do host. C67 transforma os bits em uma chave unsigned:
`~bits` no domínio negativo e `bits ^ 0x80000000` no não negativo.
Assim, `-0` precede `+0`, os payloads são preservados e a seleção não depende
do rounding do host. Apenas esses dois casos do gerador EE usam os helpers
`ee_min`/`ee_max`; a chave relacional e o caminho VU permanecem iguais.

O oráculo contém 72 linhas publicadas do ps2autotests fixado, incluindo
entradas repetidas. A fixture própria amplia cada linha a três destinos e
dois seeds de FCR31: 432 contextos AOT e 13.952 bytes completos. A base
mantém 18 resultados divergentes, associados a dois pares de operandos;
a candidata coincide com a mesma expectativa literal. As 36 palavras
anteriores incluem releituras duplicadas do destino.

Seeds de flags, aliases e canários são contratos próprios. C123 conserva
a leitura anterior à instrução e limpa apenas O/U na leitura posterior,
sem novas medições físicas de flags MIN/MAX. A regra geral para operandos
não presentes na amostra mantém aceite finito; a fixture não foi executada
em console. Não altera VU ou o mixer e não atribui efeito visual aos jogos.

A revisão do gerador C24 regenera EE; o vínculo AOT/headers exige fontes
coerentes. A receita CMake GS acompanha esse fingerprint, com preimage e
resultado reauditados. O programa próprio também passa pelo build/registro,
verificação e execução GS/Metal com SPU2 original, mantendo a mailbox inteira.
A regressão pública e os 52 casos EE anteriores passam. Os perfis anteriores
dos GoWs foram preservados; AOT/GS novos e retomadas curtas têm o escopo
finito descrito em [replays](#replays-e-revisões-de-aritmética). [Dados, controles e limites](evidence/fpu-minmax.json).

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-minmax
```

## Produto multiplicativo EE

Os seis opcodes EE `MUL/MULA/MADD/MADDA/MSUB/MSUBA` compartilham o produto
`PS2Float::Mul` da revisão fixada. A ordem Fs/Ft é significativa:
`3f800000 × 3fffffff` produz `3ffffffe`; a ordem inversa produz `3fffffff`
nas observações publicadas. [Fonte e licença](../native/ee_fpu/README.md).

O gate MUL/MULA confere 72 linhas publicadas em 148 contextos/4.864 bytes,
incluindo aliases e quatro cancelamentos próprios. Em C112, o produto
reduziu de 34 para 16 as diferenças do diagnóstico de 308 linhas. C113
resolve essas 16 ao reutilizar também a composição Add/Sub/MAC original.
A [evidência C112](evidence/fpu-mul.json) conserva o diagnóstico anterior.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-mul
```

## Aritmética EE e histórico de ACC

`ADD/ADDA/SUB/SUBA/MUL/MULA/MADD/MADDA/MSUB/MSUBA` usam a mesma unidade
numérica fixada. A composição MAC conserva o overflow oculto de ACC;
somente destinos ACC o atualizam. Valores iguais de ACC podem carregar
históricos diferentes e produzir resultados posteriores diferentes.
Flags EE usam o adaptador descrito acima; VU permanece separado.

O gate transporta 236 resultados MAC e 144 Add/Sub literais do ps2autotests
fixado. Oito aliases e 42 contratos próprios de histórico somam **430
contextos/13.888 bytes**, incluindo FPRs, leitura de ACC, status FCR31 e
canários. Status e históricos são contratos próprios, separados
das observações de terceiros. A candidata atual confere o mailbox inteiro
com o status C123. A evidência C113 vinculada preserva as medições do
contrato numérico anterior.

O mesmo gate compila os codecs reais de CPU/kernel com ASan/UBSan e roda
856 controles semânticos com cobertura dos formatos v24 a v53. Ele também
grava e lê registros atuais e legados em processos novos e executa dois
controles que apagam apenas um histórico válido. Ambos falham pelo
resultado numérico esperado. São registros de componentes. Separadamente,
o programa próprio `ee_accumulator_snapshot.py` confere estado de máquina
inteiro contínuo/retomado em sete processos, incluindo um controle literal
de FCR31; apagar apenas o histórico muda o resultado MIPS, preservando
ciclos e motivo de parada.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-accumulator
```

Expectativas numéricas vêm das colunas publicadas, sem usar o modelo sob
teste. Nosso ELF e os contratos de histórico não foram executados em console
físico. Não é homologação exaustiva de flags, timing, VU ou jogos.
[Identidades, comandos e limites](evidence/ee-accumulator.json).

## Divisão EE

C23 adapta os headers no staging, validando seus hashes e separando os dois
níveis de symlinks dos builds anteriores. `DIV.S` substitui as causas I/D,
acumula SI/SD e preserva condição e O/U. Zero sobre zero indica operação
inválida; valor não zero sobre zero indica divisão por zero. O resultado
numérico usa a unidade inteira reutilizada em C47, descrita abaixo; o
arredondamento convencional não reproduz todos os casos do console.
A VU conserva seu helper anterior. O layout da CPU e dos snapshots permanece o mesmo.

O oráculo fixa **todos os 36 resultados DIV.S** do
[muldiv.expected publicado](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/muldiv.expected),
com [proveniência e licença](credits.md). Flags com estado inicial preenchido
são expectativas derivadas do contrato, confirmadas no recompilador PCSX2;
não são observações diretas nossas de hardware. O programa próprio inclui
quatro casos em que o destino coincide com um operando.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-div
```

O gate exige o bloco completo e verifica também 15 conversões matemáticas
do helper legado, com empates/sinal/carry/saturação e o default VU preservado.
A precisão numérica vigente do EE tem o gate C47 separado. Antes de C23,
50 células divergiam: 49 em flags e duas em valor, com sobreposição.
Na captura adicional do PCSX2 2.8.2, o recompilador coincidiu nos flags mas
divergiu em 52 valores; o interpretador divergiu em 76 flags e 30 valores.
Os dumps integrais e o erro do coletor foram preservados.

A fixture finita não certifica toda a precisão do divisor, SQRT/RSQRT ou
demais flags aritméticos. Empates da conversão são testes matemáticos do
helper, não novos resultados de console. Alterar headers recompila os
objetos dependentes uma vez; execuções seguintes reutilizam o binário.
[Evidência C23](evidence/fpu-div.json).

## Raiz quadrada EE e cache AOT

C24 faz o recompilador existente emitir `fpu_sqrt`, que atualiza causas I/D,
acumula SI e usa o resultado numérico de C47. O sinal bruto do operando determina
I, inclusive em −0, conforme o contrato de referência. A VU mantém o caminho
anterior. O oráculo fixa todos os 21 resultados SQRT do
[sqrt.expected publicado](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/sqrt.expected);
flags preenchidos e aliases são projeções próprias verificadas com o
recompilador PCSX2, não novas capturas nossas de hardware.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-sqrt
```

O teste também compila e executa um cache legado divergente. Injeta uma
falha após o link real, exige restauração de runner/receipt e atribui um
timestamp novo ao executável restaurado. O retry precisa produzir os 46
resultados corretos; a atualização seguinte mantém fontes e objetos.
Isso verifica comportamento do binário, além do marcador do gerador.
Guards separados recusam revisão/checkout alterados antes da preparação e
um root de staging que seja symlink, preservando a origem sintética.

Antes de C24, 34 células divergiam: 12 em valor e 31 em flags. Na captura
adicional do PCSX2 2.8.2, o recompilador divergiu em 14 valores e coincidiu
nos flags; o interpretador divergiu em 24 valores e 46 flags. Os dumps e o
erro por desacordo dos modos permanecem preservados.

Precisão exaustiva permanece aberta. A caracterização anterior de RSQRT
encontrou duas linhas numéricas divergentes; o gate C45 abaixo trata esse
conjunto finito sem alterar o escopo do gate SQRT.
[Evidência C24](evidence/fpu-sqrt.json).

## Resultados da unidade de divisão EE

`DIV.S` e `SQRT.S` chamam os corpos inteiros `PS2Float::Div` e `Sqrt` já
reutilizados por RSQRT em C45. Os corpos matemáticos permanecem intactos;
as novas entradas C devolvem somente bits do resultado. Flags e VU mantêm
contratos separados. A revisão de conteúdo participa da compilação e do
vínculo AOT/headers, inclusive no host GS experimental.

O gate C47 usa 87 linhas publicadas e 35 testemunhos individuais do yaps2,
distribuídos na revisão fixada do ARMSX2. Extrai as colunas de console,
excluindo expectativas IEEE/modelos: **359 casos, 380 valores e 5.808 bytes**.
Em 21 sequências SQRT→DIV, lê também a raiz intermediária. A base diverge
em 77 casos/81 valores; a candidata conserva todos os bytes esperados.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-divunit
python3 scripts/emit_fpu_divunit.py --source-dir .work/fontes-divunit
```

O segundo comando confere byte a byte a extração das duas fontes com hashes
fixados; não baixa nem executa programas remotos. São observações de terceiros
em SCPH-90000, sob GPL; o arquivo bruto de capturas citado pelos autores não
foi reauditado. Essa cobertura finita não comprova precisão exaustiva, FCR31,
timing ou a causa de uma divergência de progressão em jogo.
[Proveniência, resultados e limites C47](evidence/ee-divunit-results.json).

## Flags RSQRT EE

C25 altera somente FCR31 no helper `fpu_rsqrt`. Sinal bruto negativo de Ft
indica I; divisor zero após flush indica I se Fs também for zero, senão D.
As causas são independentes: Ft=−0 com Fs não zero produz I e D juntos.
A operação substitui I/D anteriores, acumula SI/SD e preserva os demais bits.
O [relato de hardware 90K](https://github.com/PCSX2/pcsx2/pull/12001#issuecomment-5074203305)
sustenta o caso simultâneo; seeds, aliases e sequência são projeções próprias
do contrato, não novas medições físicas.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-rsqrt-flags
```

A fixture grava somente FCR31 e conserva canários; não mascara nem aprova
valores numéricos. As 47 células coincidem com o recompilador PCSX2 2.8.2;
o interpretador diverge em todas. Antes da correção, 37 células divergiam.
C25 preserva `fp::rsqrt`, VU, codegen e revisão do gerador. Sua validação
de flags é independente do resultado numérico integrado em C45. [Escopo e evidência C25](evidence/fpu-rsqrt-flags.json).

A caracterização anterior do AOT encontrou 14/125 slots divergentes nas
linhas Fs/Ft `3F800000/41C80000` e `3F800000/7F800001`. Esse controle negativo
é reproduzido pelo gate numérico C45; os dados originais permanecem na
[evidência C25](evidence/fpu-rsqrt-flags.json).

## Resultado numérico RSQRT EE

C45 integra o modelo inteiro `PS2Float` da [PR PCSX2 #12001](https://github.com/PCSX2/pcsx2/pull/12001),
na revisão GPL fixada em `third_party/pins.toml`. Rust verifica três arquivos
e deriva uma unidade C++ com os corpos matemáticos originais. Uma entrada C
numérica alimenta `fpu_rsqrt`; C25 continua responsável por FCR31 e a VU
mantém o caminho existente. [Fonte e licença](../native/ee_fpu/README.md).

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-rsqrt
```

A fixture própria executa os 39 resultados publicados, com 34 pares brutos
únicos: destinos distintos/aliases, branch delay e dois loops somam 125 slots.
Os 2.064 bytes conferem valores, contadores e canários; FCR31 não é gravado
nesse mailbox. O oráculo congelado deriva das observações publicadas, sem
calcular expectativas pelo modelo testado. O controle anterior diverge em
14 valores; a integração passa todos, preservando os 47 casos de flags.

A revisão de conteúdo força recompilação coerente de runtime/AOT. O receipt
só associa archive e 13 headers após sucesso; importar GS exige esse vínculo.
O controle de cache confere o header privado pela receita vigente e reverte
somente o resultado numérico de RSQRT, preservando o cálculo de I/D.
Falhas antes de compilar, depois do link e alteração tardia de header são
recusadas, com runner anterior recuperável, retry e cache aquecido conferidos.
O card sintético contém dados não vazios e permanece íntegro.

ASan/UBSan cruzam a fonte efetivamente derivada com um port C relacionado:
1.069.312 pares sem diferenças. Isso compara modelos, sem novas observações
físicas. Precisão exaustiva, estados/timing dos jogos e FPS/áudio têm critérios
próprios. [Evidência C45](evidence/fpu-rsqrt-runtime.json).
Nos replays privados 2×, 57 capturas e os comandos GS coincidem com a referência.
Os snapshots de GoW I/II mudam em 51/77 bytes, dos quais 40/64 são RAM EE real.
Essas diferenças são preservadas; a comparação não certifica estado completo.

A [prova privada anterior](evidence/fpu-rsqrt-model.json) conserva seus resultados
e a medição de custo inconclusiva; ela não mede o desempenho desta integração.

## Transferências DMA/VIF

C46 mantém o decoder VIF existente e corrige três contratos compartilhados:
WL=0 representa um ciclo de escrita de 256 no cálculo do consumo e do destino
de UNPACK; MODE=3 grava os dados
em ROW nas lanes sem substituição por máscara; UNPACK sem payload expõe
CODE/NUM e VPS de espera. VIF0 conserva NUM=0 para o campo bruto zero, enquanto
VIF1 expõe 256. O formato V4_5 ignora MODE; o estado shadow EE mantém ROW
coerente com o papel consumidor VU. CYCLE e MODE conservam seus valores brutos.

```sh
python3 scripts/ee_reference_smoke.py --suite vif
```

Uma fixture própria de 87 palavras EE envia pacotes por DMA normal a VIF0 e
VIF1. Os 570 casos cobrem formatos, ROW/modos e ciclos normais/truncados do
ps2autotests fixado: 164.224 bytes incluem leituras observadas, controle de
espera DMA e canários. As assinaturas publicadas de STCYCL representam a
primeira lane de 64 vetores; não certificam todas as lanes desses ciclos.
Valores de preenchimento sem seleção ROW/COL, inclusive WL=0, continuam
abertos; a política preexistente dessas lanes não é alterada por C46.
O JSON compacto conserva as observações separadas do programa. A identidade
do layout usa JSON UTF-8 com chaves ordenadas, separadores `,`/`:` e sem newline.
O modelo em teste não calcula expectativas.

Outros 84 controles próprios conferem independência de MODE em V4_5, snapshot
com UNPACK pendente e despachos determinísticos entre os papéis EE/VU, usando
o decoder, fila e serializador reais. ASan/UBSan instrumentam VIF e fixture;
o restante do runtime é vinculado normalmente. Não há threads reais nesses
controles nem novas observações de console.

A [receita com hashes](../patches/ps2-web-recomp-vif.toml) atua no staging por
substituição atômica. O gate verifica arquivo privado e upstream intacto.
DMA chain, IRQ/stalls, consumo parcial do payload, concorrência e temporização
precisam de cobertura adicional. O snapshot mantém o layout; esta fixture
não homologa estados completos dos jogos. [Resultados e controles C46](evidence/vif-differential.json).

A caracterização isolada do decoder C da referência usa lookahead sintético
limitado e conserva as divergências observadas. A telemetria dos dois replays
registra 31.189.204 UNPACK sem transferências de preenchimento, com 57 imagens
e comandos GS preservados. Isso delimita o caminho exercitado; a precisão de
dados brutos de preenchimento permanece aberta.

## NUM durante UNPACK parcial

C49 corrige a leitura do contador enquanto o decoder aguarda o restante do
payload. O cálculo usa os bits já recebidos e os campos de formato/CL/WL;
conserva o buffering, a execução completa e o formato dos snapshots.

A fixture própria lê STAT/VPS, NUM e CODE após DMA normal. O núcleo original
PCSX2 2.8.2, em ambos os modos EE, produziu os mesmos 23.104 bytes. O oráculo
fixa 80 casos V4_32, dois VIFs, quatro modos, máscara ligada/desligada e cinco
prefixos. AOT anterior: 48 leituras NUM divergentes; C49: zero. Expectativas
vêm da execução independente, sem modelo numérico do projeto.

    python3 scripts/ee_reference_smoke.py --suite vif-partial

O gate anterior mantém seus 570 casos; os controles próprios passam de 84
para 156, incluindo snapshots com um a três qwords de payload já recebidos.
ASan/UBSan instrumentam VIF e a fixture; concorrência real não é exercitada.

O oráculo C49 observa registradores. A caracterização de memória/ROW e do
histórico sob reset está no [gate de continuação](#continuação-de-unpack-por-dma).
As diferenças antigas permanecem preservadas; não foram normalizadas. Outros formatos e
ciclos, visibilidade de escritas parciais, DMA chain/IRQ e timing continuam
abertos. Boots finitos dos dois jogos não certificam gameplay ou AV sync.
[Oráculo](../tests/fixtures/vif-partial-reference.json) ·
[Resultados e limites](evidence/vif-partial-num.json).

## DMA de entrada do IPU

O DMA normal de entrada do IPU com `QWC=0` percorre os 65.536 qwords do
contador de 16 bits. A transferência progride conforme o FIFO aceita dados.
A fixture EE compara normal zero, normal um e uma cadeia com tag `END`
vazia. Verifica resultado e busy do FDEC, `QWC`, `MADR`, `STR` e IRQ.

    python3 scripts/ee_reference_smoke.py --suite ipu-dma

Os 208 bytes do mailbox coincidem com o PCSX2, incluindo os canários. A
base anterior diverge em seis palavras do caso normal zero. O replay de
GoW II passa pela cena de Prometeu em Metal 2×. Timing fino, registradores
do FIFO e outros canais DMA têm cobertura própria.
[Fixture](../tests/fixtures/ipu-dma-reference.json) · [Evidência](evidence/ipu-dma-normal-zero.json).

## DICR/DICR2 do IOP

A leitura de palavra calcula o bit 31 a partir de força, master e pedidos
pendentes habilitados; os pedidos SIF0/SIF1 do segundo banco ignoram a máscara
do canal. Escritas conservam os controles e os flags W1C e reavaliam o pedido
latched em I_STAT. Conclusões DMA só registram flags/pedidos com o canal
habilitado ou com o bypass SIF. Prazos DMA, clocks, despacho HLE e formato
de snapshot permanecem intactos.

O oráculo usa 792 estados próprios de flags pendentes, máscara, master,
força e limpeza, além de 5.148 sequências de conclusão/ack/habilitação posterior.
Os handlers originais do PCSX2 fixado produzem oito arquivos completos de
entradas, palavras lidas e I_STAT. A fixture congela tamanhos e hashes dessas
observações; não contém um modelo do resultado. O target explícito usa o corpo
IOP real, com acesso de teste aos flags internos. Esse acesso não entra no jogo.
A conclusão também precisa limpar CHCR, inclusive quando o IRQ está mascarado.

Com um build GS/Metal recente, o mesmo gate de componente executa o teste:

~~~sh
python3 scripts/spu2_native_smoke.py --build-dir <diretorio-cmake-gs-native>
~~~

A varredura de seis canais na reavaliação de escrita e o bypass SIF são
comportamentos do pin de software, não uma homologação de todos os canais em
hardware. A matriz de conclusão cobre flags e IRQ dos canais 0–12; dados e
prazos DMA são conferidos separadamente nos 24 casos SPU2. Despacho HLE,
acessos de byte/meia palavra e combinações adicionais ficam fora desse gate.
[Fixture](../tests/fixtures/iop-dma-irq-reference.json) ·
[Integração e evidência](evidence/iop-dma-irq.json).

## Consistência dos checkpoints

Antes de usar snapshots na comparação, confronte uma execução contínua com
a retomada do mesmo percurso, com seed e card idênticos. No runtime normal
C47/v7, GoW I e II preservam todos os bytes dos snapshots finais em trechos
de 1.200 frames, com corte após 600: 46.233.178 e 46.233.206 bytes, respectivamente.
Os ciclos finais e as dez imagens pós-corte de cada jogo coincidem.

GoW II atravessa o corte com a direção pressionada. Um controle que a solta
após o load muda o estado e as dez imagens, confirmando sensibilidade ao input.
Os cards permanecem iguais. GoW I usa o interpretador existente para 13 programas
VU ausentes do AOT; não é uma medição de desempenho.

Essa igualdade cobre o que o serializador v7 grava nesses trechos. Não prova
que todo estado necessário esteja serializado, nem precisão independente de
PS2, timing global, áudio ou o estado GS experimental v11.
[Identidades, controles e limites](evidence/game-state-roundtrip.json).

O formato nativo v6 serializa algumas estruturas C++ como blocos. Seus
bytes de alinhamento podem variar entre processos. Conserve os hashes dos
arquivos integrais e identifique diferenças por campo; não altere dumps para
forçar igualdade. O [controle histórico GoW I](evidence/gow1-state-replay.json)
verificou CPU EE, RAM, scratchpad e sete capturas após o frame 7000.

### Pedidos de snapshot e encerramento

VBlank sinaliza o pedido; a CPU grava no ponto seguro existente antes do
próximo dispatch. C77 atende também o pedido pendente quando o loop termina,
antes do EOF de áudio e do teardown GS, sem executar ciclos adicionais.
A fila fecha sob o mesmo mutex usado pelo produtor. Gravação e callback
ocorrem fora do lock; pedidos posteriores são recusados. Um load pendente
na saída recebe cancelamento explícito. Load malsucedido fecha a fila antes
do callback e impede gravar o estado parcialmente carregado.

Falhas de gravação da CLI e do save atendido na saída propagam erro no
retorno real; a interface recebe o resultado pelo callback. O contrato é
uma sessão de máquina por processo, com o serializer e formato existentes.
Troca atômica de arquivos arbitrários e interrupção fatal exigem contratos
separados.

O teste `scripts/gs_iso_smoke.py` usa o host original e um caller próprio da
API: save antecipado/final, cancelamento de load, erros de I/O, produtores
concorrentes, reentrada e recusa após fechamento. No Mac, 18 casos passam.
Nos dois GoWs em 2×, o checkpoint na parada coincide com o checkpoint
ordinário e sua retomada conserva estado final inteiro, WAV/PCM, ciclos e
imagens amostradas. A CI Linux exige também save final em X11 virtual normal
e com aquecimento, confirmando Vulkan no próprio processo. Esses controles
não homologam campanhas, input físico, AV sync ou desempenho.
[Evidência e limites](evidence/state-request-lifecycle.json).

## Expansão M5

Priorize necessidades medidas: chamadas indiretas, alinhamento e MMI;
rounding/overflow/underflow FPU; VU flags/Q/CLIP; DMA/VIF/IOP; física, colisões,
IA, animação e sincronismo. Campanha exige um percurso completo.

Cada resultado deve identificar fixture/hash, runner/revisão, checkpoint,
input e divergência. Expectativas calculadas pelo próprio projeto não são
rotuladas como execução de referência. Dump GS gerado pelo runtime compara
GS/PCRTC; não valida de forma independente EE ou decoder IPU.

Replays atuais têm comparações qualitativas; equivalência numérica completa
de comportamento/timing permanece aberta. [Compatibilidade](compatibility.md).
Evidências: [VU](evidence/gow2-vu-check.json),
[GS](evidence/gs-texture-filter.json), [VSync](evidence/gs-vsync.json).

## CLIP e leitura de flags da VU

```sh
python3 scripts/ee_reference_smoke.py --suite vu-clip
python3 scripts/emit_vu_clip.py --source '<árvore ps2autotests fixada>'
```

O gate reutiliza 16 programas do
[teste CLIP do ps2autotests](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/vu/upper/clip.cpp)
e suas 28 leituras publicadas de FCGET/VI na VU0. O assembler e os trechos
originais de preparação/saída emitem os inputs; o transporte EE/DMA é nosso,
compartilhado com VIF. Programas e expectativas ficam em arquivos separados.
O emissor confere dez fontes por SHA-256, usa arrays locais no lugar de MMIO
e nunca executa um ELF remoto nem atualiza o oráculo congelado.

São 14 programas básicos e duas sequências de histórico/leitura, incluindo
CLIP e FCGET no mesmo par de instruções e o atraso de quatro ciclos.
`RunnerExit` permanece no programa. A preparação original sobrescreve o
vetor `C_MIN`, em `0x100`, com `CCCCCCCC`; a fixture preserva esse alias,
sem atribuir ao caso uma observação de NaN negativo. Um preâmbulo FCSET(0)
e quatro pares NOP estabelecem a condição inicial de CLIP limpo, sem alegar
equivalência do pipeline inteiro à inicialização CTC2 original.

Os mesmos programas na VU1 são projeções do contrato de ISA, **não outras
28 observações físicas**. VU0 usa o interpretador exato da base. Na VU1,
o gate compara AOT, interpretador rápido e exato, com 9.280 bytes idênticos
em cada execução. Um objeto de teste lê o contador existente de chamadas
ao interpretador rápido. O controle sem registro AOT produz 16 chamadas
e 16 programas ausentes; com o registro, ambos são zero. O override exato
no controle sem registro também produz zero/zero, confirmando seu desvio.
Esse contador não mede o loop exato. Os arquivos de link originais são
conferidos antes/depois; o objeto de teste não entra no produto.

FCGET expõe somente os 12 bits inferiores. O conjunto não certifica todos
os 24 bits de histórico, outras flags/instruções, estados completos, timing
global, fidelidade ou desempenho dos jogos. Não houve correção de runtime:
a base já passa nesse domínio. [Identidades, resultados e limites](evidence/vu-clip.json).

## Persistência de MAC e STATUS na VU1

O gerador AOT e os intérpretes atualizam MAC e os bits acumulados de
STATUS pelo mesmo helper. O código gerado conserva esses valores entre
entradas. Um salto por registrador retoma o pipeline do bloco de origem,
inclusive quando o destino usa o interpretador. Assim o atraso de leitura
atravessa o salto. Uma instrução que sobrescreve MAC preserva as ocorrências
acumuladas em STATUS até uma operação que as altere.
[Manual da VU, seção 3.3](https://docs.alexrp.com/mips/ee_vu.pdf#page=39).

```sh
python3 scripts/ee_reference_smoke.py --suite vu-flags
```

A suíte cobre a leitura local, duas ordens de carregamento de microcódigo,
a acumulação após sobrescrever MAC e a janela de leitura de um salto `JR`.
No salto, o terceiro par lê o MAC anterior e o quarto lê o STATUS novo.
Os seis modos nativos coincidem com os 1.504 bytes do interpretador VU1
do PCSX2 2.8.2 com o atalho de flags desativado. Os casos cobrem zero e
sinal. O timing geral das flags e as exceções aritméticas mantêm seus
próprios critérios. [C699](evidence/vu1-mac-status-c699.json).

## Registrador Q da VU

```sh
python3 scripts/ee_reference_smoke.py --suite vu-fdiv
```

As 27 sequências do ps2autotests observam quando `DIV`, `SQRT` e `RSQRT`
tornam o resultado visível em Q. `MULq` copia esse valor para um vetor antes
e depois de `WAITQ`, incluindo operações sobrepostas, dependências entre
instruções e um desvio. O assembler original emite os pares de instruções.
A fixture usa o driver EE/DMA próprio para enviar dois `MPG`, `MSCAL` e
`FLUSHE`. Neste ensaio, `MSCAL` executa em linha e o driver verifica o término
do DMA antes das leituras. A referência vem da execução do programa original
em VU0. [Fonte](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/vu/lower/fdivdelay.cpp) ·
[Vetores publicados](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/vu/lower/fdivdelay.expected).

A VU0 usa o interpretador da base. Na VU1, os mesmos 321 vetores são
projeções de ISA. O teste compara AOT e interpretadores rápido e exato com
os mesmos vetores. Cada unidade tem ainda um controle próprio, que troca o
divisor de 4 por 16 em uma instrução e confere `0,25 → 0,0625` nas duas
leituras seguintes. Os 56 casos e todos os 16.192 bytes do bloco
coincidiram. Sem registro AOT, 28 chamadas ao interpretador rápido gravam
os mesmos 28 programas da descoberta inicial. O seletor exato passa no
controle sem registros pelo seu próprio caminho.

O runtime existente passou. Os resultados cobrem o atraso de Q observado
nessas sequências. Flags de exceção, outros limites numéricos, execução
física da fixture em VU1, sincronização do programa inteiro e gameplay
mantêm validação própria. [Recibo C190](evidence/vu-fdiv-delay.json).

## EFU escalar da VU1

```sh
python3 scripts/ee_reference_smoke.py --suite vu-efu
```

A EFU calcula funções auxiliares da VU1 e publica o resultado em P.
`ERCPR`, `ESQRT` e `ERSQRT` agora compartilham a unidade PS2Float já
vinculada ao runtime. O código AOT e os interpretadores chamam a mesma
função e entregam P ao fluxo existente de `WAITP` e `MFP`.

O teste envia as sequências do ps2autotests para a VU1 e compara `VF02.X`
após `WAITP` e `MFP`. Inclui 16 operandos por operação, entre eles zeros
com sinal, expoentes extremos e valores fracionários. No diagnóstico
de 208 casos, as divergências caíram de 125 para 103. Os 48 valores das
três instruções agora coincidem com o hardware e os outros 160 resultados
conservaram os mesmos bytes da base. A regressão original comparou os
48 resultados de hardware e todos os bytes de guarda em cada modo.
O build direto da ISO sintética com GS/Metal também passou em 1× e 2×,
sem janela.
[Fonte dos testes](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/vu/lower/efu.cpp) ·
[Valores publicados](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/vu/lower/efu.expected) ·
[Recibo C191](evidence/vu-efu-scalar.json).

O build vincula o archive AOT ao novo header da VU. Atualize runners normais
com `refresh-runtime` ou um novo build. A importação GS usa o archive
normal atualizado. Para o fluxo GS direto, repita `build-gs --iso`.

## EFU vetorial da VU1

`ESADD`, `ERSADD`, `ELENG` e `ERLENG` reutilizam a multiplicação
e a soma de PS2Float para a soma de quadrados XYZ. As formas derivadas
aplicam raiz, recíproco ou ambos, na ordem da operação. `ESUM` acumula
X, Y, Z e W sequencialmente. A soma pareada usada como controle coincide
em 12 dos 16 vetores publicados, e a soma sequencial em 16.

No C192, o teste `vu-efu` compara 128 resultados e 36.928 bytes,
incluindo os 48 casos escalares. Na matriz de 208 leituras, as cinco
operações passam nos 80 casos e corrigem 37 resultados. Restam 66
diferenças nas três variantes de `EATAN`, em `EEXP` e em `ESIN`. O
teste lê P depois de `WAITP`. A latência de disponibilização tem
validação própria. [Recibo C192](evidence/vu-efu-vector.json).

Os replays dos slots 4 dos dois GoWs, em Metal 2×, preservam ciclos, PCM
e cartões. Em GoW I, sete das 26 capturas mudam, com diferença de um
nível por canal afetado e até 464 pixels por captura. As quatro capturas
de GoW II coincidem. Os snapshots completos mudam nos dois jogos.
Reverter apenas `ERLENG` reproduz os snapshots e as capturas do C191.
[Comparação dos replays](evidence/vu-efu-vector.json).

## ESIN da VU1

`ESIN` parte da componente escalar selecionada, Z na fixture. Acumula
esse valor e quatro termos do polinômio do microVU e escreve em P.
As multiplicações e somas usam PS2Float. A ordem das operações afeta o
arredondamento. Num teste isolado, multiplicar a potência pelo coeficiente
passa nos 16 vetores publicados. Trocar os operandos dessa multiplicação
resulta em 13 acertos.

O teste `vu-efu` cobre 144 resultados e compara os 41.536 bytes do
mailbox. Na matriz diagnóstica maior, as dez correções são de `ESIN`.
As outras 192 palavras permanecem iguais. As 56 divergências restantes
estão em `EATAN`, `EATANxy`, `EATANxz` e `EEXP`. O resultado é lido
após `WAITP`. A latência de P ainda precisa de validação.
[C193](evidence/vu-efu-sine.json).

## Arctangente vetorial da VU1

`EATANxy` e `EATANxz` selecionam Y ou Z e usam X como a outra
componente. PS2Float calcula a razão da diferença pela soma das duas
componentes e avalia os oito coeficientes do microVU. A multiplicação
recebe o coeficiente antes da potência. O termo final usa `0x3f490fda`,
observado para componentes normais e iguais no formato PS2.

O teste `vu-efu` compara 176 resultados e 50.752 bytes nos três modos
de despacho. As duas operações vetoriais passam nas 32 leituras novas
de P após `WAITP`. A matriz diagnóstica de 208 resultados conserva
25 divergências de `EATAN` escalar e `EEXP`.
[Método e limites](evidence/vu-efu-vector-atan.json).

## Arctangente escalar da VU1

`EATAN` reutiliza a avaliação de oito termos de `EATANxy` e `EATANxz`.
A instrução seleciona a componente `fsf` e usa 1 como base da razão
`(x − 1)/(x + 1)`.
[Manual da VU, p. 130](https://docs.alexrp.com/mips/ee_vu.pdf#page=130).

No caminho escalar, zeros com sinal e subnormais reduzidos a zero
retornam o resíduo `0x33e60000` observado no console.
A suíte `vu-efu` compara as 16 leituras adicionais de P após `WAITP` e
55.360 bytes no total. O diagnóstico de 208 resultados mantém dez
divergências de `EEXP`. O despacho, o cartão e os replays Metal 2× dos
slots 4 de GoW I e II foram conferidos no escopo do teste.
[Recibo C213](evidence/vu-efu-scalar-atan.json).

## Visibilidade do registrador P na VU1

`MFP` lê o valor anterior enquanto a EFU calcula o próximo. `WAITP`
sincroniza a leitura. Uma segunda instrução da EFU espera pelo recurso,
deixando o primeiro resultado disponível antes do segundo.
[Manual da VU, pp. 48–49](https://docs.alexrp.com/mips/ee_vu.pdf#page=48).

Com `ESQRT`, o runtime vigente antecipa três das 16 leituras em quatro
programas próprios. O PCSX2 fornece a mesma saída em dois modos do EE
com microVU1 comum. Uma candidata privada conserva o valor pendente
e os ciclos restantes no salto dinâmico entre blocos AOT. Nos cinco
casos, o mailbox coincide com a referência e a matriz numérica de 208
casos conserva os 59.968 bytes do C213. Relincar o runtime novo com
o AOT antigo reproduz a leitura antecipada. A atualização do cache
precisa regenerar o VU antes de promover a correção.
[Diagnóstico e controle](evidence/vu-efu-p-visibility.json).

## Replays e revisões de aritmética

Fixe executável, ELF, checkpoint, comandos por frame e mídia externa. O codec
SIO2 conserva endereço/terminador do card; seus dados persistentes ficam no
arquivo externo. Portanto, o mesmo snapshot com outro card não define a mesma
entrada. Um hash do estado serializado não substitui essa identificação.
Versões distintas do formato exigem regiões comprovadamente estáveis;
não compare arquivos v6/v7 inteiros como se tivessem o mesmo layout.

O replay GoW I de 14.100 frames preserva as 117 imagens entre o runner desse ensaio
e o build coerente C45/C46; frame final e contagem de ciclos coincidem. Há 33 bytes diferentes:
um em FPR7 e 32 em RAM EE; não há equivalência integral. O executável histórico
reproduz seu estado/imagens antigos, mas o controle atual termina em outra
situação de combate. Nos controles de 121 frames, a primeira etapa testada
divergente é C23, da divisão EE. Isso localiza uma fronteira para investigação;
não decide a correção numérica nem a causa completa do QTE.

Usar card novo ou formatado não alterou o percurso do executável histórico
nem do controle atual. C45/C46 foi testado com card formatado. A trajetória
exige comparação independente antes de aceitar
fidelidade/timing ou reclassificar o resultado. Não normalize imagens, clocks
ou lógica do jogo para fazer um roteiro antigo passar.
[Condições, controles e limites](evidence/gow1-precision-replay.json).

C67 recompila os mesmos fontes EE dos dois GoWs: apenas os nomes dos helpers
MIN/MAX mudam, com fontes VU idênticas e vínculo dos 13 headers. O gate 2×
confere boot de 3.001 frames, duas imagens e hashes WAV completos. A retomada
parte do mesmo estado C66 no frame 3.000 e termina em 3.061; compara o estado
salvo em 3.060, ciclos, hashes/contagens PCM e três imagens. Uma execução de
um frame confere também a primeira imagem, 3.001. Esses dados não equivalem
a um roundtrip C67→C67 ou a 61 capturas. Os perfis de uso foram preservados.
[Escopo C67](evidence/fpu-minmax.json).

## Representação do estado de threads EE

O serializer atual grava `Thread` como POD, incluindo padding do compilador.
O layout ARM64 medido tem 768 bytes e lacunas `[60,64)`/`[72,80)`. Os boots
C66/C67 diferem em 10/12 bytes, todos nessas lacunas; o código do kernel é
idêntico. Os arquivos brutos continuam desiguais e integralmente recuperáveis.

A correção exige campos explícitos, versão e leitura legada. Classificar
padding não altera o oráculo nem encerra determinismo geral ou fidelidade PS2.
[Layout, diferenças e limites](evidence/kernel-thread-state.json).

## Cadência de vídeo por modo CRT

C48 usa uma fixture própria com `SetGsCrt`, mailbox de conclusão e loop ocioso.
O núcleo original PCSX2 executa cada modo por 120 e 240 vblanks; os parâmetros
são conferidos na RAM EE do checkpoint. A diferença dos ciclos elimina o custo
inicial do programa e mede o período estável, sem presumir alinhamento de fase.
Não é uma medição em console físico.

| Modo | Ciclos EE por vblank na referência |
|---|---:|
| Antes de SetGsCrt, NTSC selecionado | 4.915.200 |
| NTSC entrelaçado | 4.920.120 |
| NTSC não entrelaçado | 4.929.166 |
| PAL entrelaçado | 5.898.240 |
| PAL não entrelaçado | 5.926.688 |
| 480p | 4.920.120 |

`python3 scripts/video_timing_smoke.py` compila uma única fixture AOT pelo
launcher e executa os seis inputs, cujos bytes de código são idênticos. São
variações próprias de dados, verificadas antes de cada execução direta;
nenhum receipt de jogo é alterado. O teste compara intervalos de 120 e 1.200
vblanks, com tolerância absoluta de dois ciclos EE para o loop branch/delay slot.
Isso detecta tanto a cadência incorreta quanto atraso acumulado por evento.
Amostras parciais, fallback ou motivo de parada divergente são recusados.

Dois ciclos adicionais salvam no frame 1.200, retomam e comparam o frame 2.400
com a execução contínua. Frames, ciclos e mailbox devem coincidir. A suíte
compara os bytes integrais em scratch e registra hashes e igualdade no recibo.
O C48 mediu o período estável. Fase inicial, hsync/blanking completos, mudanças
diretas de registradores GS, AV sync e estados/timing dos jogos exigem outros
gates.
[Oráculo fixado](../tests/fixtures/video-timing-reference.json) ·
[Resultados e limites](evidence/video-timing.json).

### Programação dos registradores CRT

O C807 lê os registradores brutos do GS no estado da referência após 30
execuções de programas próprios. São 17 configurações iniciais, seis
repetições com o interpretador do EE e sete controles de transição ou
escrita. NTSC, PAL e 480p repetem a configuração do modo de destino após
uma troca. O seletor `0x01` pode deixar o modo do núcleo em PAL com
registradores do GS em NTSC. A chamada `0x53` após PAL preserva a
configuração bruta de PAL nessa BIOS. Uma escrita direta em `SMODE1`
permanece no estado, inclusive com valor zero.
[Medições, comandos e limites](evidence/gs-crt-register-reference-c807.json).

O C808 usa a escrita privilegiada do GS dentro de `SetGsCrt` para
programar `SMODE1`. O runner Metal recompilado confere 24 seletores e
cinco controles, incluindo escritas diretas de zero e de um valor para
720p. Em GoW I, `refresh-runtime --native-gs` conserva as entradas de
descoberta e AOT. A chamada do jogo reproduz a captura corrigida a partir
do checkpoint intacto. A retomada seguinte preserva o registro, o limite
de quadros e os ciclos. [Implementação e validação](evidence/gs-native-crt-smode1-c808.json).

## Fases do VBlank visíveis ao jogo

C365 mede INTC VBlank start, GS CSR.VSINT/FIELD e INTC VBlank end
com um ELF próprio. A fixture chama `SetGsCrt`, desativa as interrupções
mascaráveis do EE e mede os intervalos com Timer0 em ticks de 512 ciclos.
Após um campo de aquecimento, quatro campos por modo entram na comparação.
Os dois modos EE do PCSX2 produziram os mesmos intervalos em cada modo.

| Modo | Início até VSINT (ticks) | Início até fim (ticks) |
|---|---:|---:|
| NTSC entrelaçado | 128–129 | 823–824 |
| NTSC não entrelaçado | 146–147 | 841–842 |
| PAL entrelaçado | 111 | 904 |
| PAL não entrelaçado | 166 | 958–959 |
| 480p | 128–129 | 823–824 |

O transporte do quadro ocorre no início. O scheduler calcula os prazos
do VSINT e do fim de blanking a partir do prazo nominal de início e dos
deslocamentos em meias linhas. O evento GS alterna FIELD no entrelaçado,
fixa FIELD nos modos progressivos medidos e sinaliza a interrupção quando
VSINT está limpo. EE e IOP usam o mesmo prazo de fim de blanking.

`python3 scripts/video_phase_smoke.py` confere a ordem, os bits observados
e os intervalos com tolerância de um tick. Um processo novo restaura o
estado salvo no quadro 3 com VSINT ainda agendado. Build e estado usam
diretório temporário. Os recibos ficam em `--work`. O gate cobre modos
estáveis no runtime headless. Paridade absoluta de FIELD entrelaçado,
trocas de modo, escritas diretas de registradores, console físico e timing
dos jogos mantêm aceite próprio.
[Oráculo](../tests/fixtures/video-phase-reference.json) ·
[Evidência](evidence/video-phase.json).

## Continuação de UNPACK por DMA

O oráculo mantém o mesmo comando entre prefixo e continuação: dois VIFs,
quatro modos, máscara com seletores data/ROW/COL/preservação e prefixos de
zero a quatro qwords. O próximo cenário começa após completar o anterior.
São 80 streams e 160 observações de VPS/NUM/CODE, ROW e 16 palavras de memória
VU. Os 46.144 bytes, incluindo canários, coincidem no AOT e nos dois modos
EE do núcleo original. Não há mudança no decoder do produto.

    python3 scripts/ee_reference_smoke.py --suite vif-stream

Nesses caminhos de software, memória VU/ROW só mudam com o payload completo.
Isso não estabelece quando as escritas ficam visíveis no console físico.
O controle negativo altera um bit de payload próprio: o mesmo binário/instruções
produz uma diferença detectada, preservando os demais bytes observados.

O diagnóstico separado aborta UNPACK por reset. A referência reutiliza três
qwords anteriores na transferência seguinte; o AOT conserva os dados novos.
Uma intervenção no fragmento abortado altera somente a palavra correspondente
na referência. A fonte mantém o buffer parcial fora da estrutura limpa pelo
reset, o que explica esse histórico como inferência apoiada pelo experimento.
O comportamento físico de reset continua aberto, e ambos os códigos permanecem
intactos. Demais formatos/ciclos, chain/IRQ, concorrência e timing mantêm gates
próprios. [Expectativas](../tests/fixtures/vif-stream-reference.json) ·
[Resultados, diagnóstico e limites](evidence/vif-stream.json).

## Formatos VIF e preenchimento

O gerador próprio cruza 21 combinações de formato/extensão, ambos os VIFs,
quatro modos, máscara e cinco ciclos, incluindo CL=0 e WL=0. Prefixo e
continuação conservam o comando. A matriz contém 3.984 fluxos em 50 lotes;
16 entradas de preenchimento do último lote ficam fora das contagens.

VPS/NUM/CODE, ROW e 64 palavras VU são comparados sem descartar lanes. Os
dois modos EE do núcleo original coincidem nas 7.968 observações; usam o
mesmo motor VIF, portanto não são dois oráculos VIF independentes. O AOT
vigente diverge em 2.652 observações/31.367 palavras, concentradas no
preenchimento e no campo W de V3.

    python3 scripts/ee_reference_smoke.py --suite vif-formats

Esse comando reproduz o primeiro lote, escolhido pela ordem SHA-256 dos
nomes antes das capturas: 80 fluxos, todos os 21 formatos e 160 observações.
**É um diagnóstico reprovado:** retorna 1 com 54 observações divergentes;
não integra o gate de regressões aprovadas de `scripts/check.sh --native`.
Seu resultado completo fica em `.work/ee-differential/`.

O manual deixa componentes de V2/V3 indeterminados. A referência implementa
regras de alinhamento para V3 e pode observar dados após o payload lógico
durante preenchimento. Copiar o próximo elemento indiscriminadamente cria
regressões. Quatro variantes privadas separam limites de leitura, antecipação
V3 e preenchimento; nenhuma passou ou foi incorporada. Comportamento de
console, histórico do buffer, alinhamentos adicionais, chain/IRQ,
concorrência e timing continuam abertos.
[Expectativas do primeiro lote](../tests/fixtures/vif-formats-reference.json) ·
[Método, fontes e matriz completa](evidence/vif-formats.json).

### Caminhos do oráculo

O crivo compara `dVifUnpack` (`Vif_Dynarec.cpp`) com as funções C++
originais da mesma versão fixada, mantendo o MODE real. Um controle de relink conserva todos
os mailboxes anteriores. Nos 570 casos publicados, C++ e JIT coincidem
integralmente entre si e mantêm a divergência de NUM do núcleo original;
o fallback SSE selecionado na prova privada tem falhas adicionais e é recusado.

Na matriz completa, C++/JIT diferem em 384 observações/2.219 palavras:
W de V3 e ROW_W derivado dessa componente indeterminada. O AOT ainda difere
em 30.951 palavras onde ambos concordam. Todos os valores e as 2.652
observações reprovadas do gate original permanecem preservados.

Parser e buffer parcial continuam compartilhados. Em variantes de partição
DMA com o mesmo UNPACK/payload e prefixo seguinte conferido, ROW/VU diferem
em 277 alternativas JIT e 326 C++. A sequência completa de comandos de
controle não foi igualada; essa caracterização não estabelece causalidade
exclusiva da partição ou comportamento físico do FIFO.
São caminhos distintos do mesmo núcleo, não dois oráculos de hardware.
Um controle separado usa a sequência VIF inteira idêntica: 176 bytes,
V4_32, CL2/WL4 e MODE0 nos dois VIFs. Separar só o cabeçalho mantém os
71 valores pós-transferência. Separar após um vetor faz JIT/C++ mudarem
duas palavras X por repetição, incluindo o primeiro stream em processo novo.
O resultado é consistente com o buffer parcial compartilhado não conservar
os bytes seguintes vistos pelo caminho direto; a causa é inferida de fonte
e saída controlada. A invariância do nativo não homologa seus valores.
[Qualificação e limites](evidence/vif-reference-engines.json).

### Seletor de entrada durante preenchimento

Uma reprodução V4-32, CL2/WL4, MODE0 usa UNPACK com máscara ativa (`m=1`).
O seletor X varia; Y=ROW, Z=COL e W=preservar ficam fixos.
Cada programa tem 16 fluxos e 32 observações: primeiro pacote completo e
cauda sem payload novo. O nativo atual e três caminhos PCSX2 mantêm todas
as 72 palavras por observação; os caminhos da referência compartilham parser.

| Seletor X | ROW_X bit0: nativo/referência | Comando seguinte bit0: nativo/referência |
|---|---|---|
| 0 — entrada | 5/1 | 0/2 |
| 1 — ROW | 9/9 | 0/0 |
| 2 — COL | 1/1 | 0/0 |
| 3 — preservar | 1/1 | 0/0 |

Os números são palavras alteradas por observação, incluindo o registrador
ROW_X. O segundo controle mantém ROW e payload e muda só o imediato do
FLUSHE seguinte. A referência altera VU6.X/VU7.X, de `0x10000000` para
`0x10000001`; os demais campos ficam iguais. Isso confirma dependência do
word seguinte nesse caminho de software, sem determinar o latch físico.

O manual distingue os seletores e suspende a leitura durante fill; essa
descrição não resolve qual dado o seletor 0 apresenta nessa suspensão.
Esse caso mantém uma pendência física própria, distinta das componentes
V2/V3 explicitamente indeterminadas. O decoder e o diagnóstico estrito
anterior permanecem inalterados. [Prova e limites](evidence/vif-fill-selection.json).

## Ponteiros de dados do VIF e da VU

C1115 limita a cópia de TOPS para TOP no VIF1 a dez bits ao iniciar um
microprograma. O interpretador usa os mesmos acessores do AOT para
`XTOP` e `XITOP`. A VU0 lê oito bits por `XITOP`. O manual especifica dez
bits para os registradores ITOP e ITOPS que o EE lê. Os acessores também
limitam os valores de estados gravados pelo runtime anterior.
[Manual do EE, pp. 130–135](https://manuals.plus/m/55bdc71d3aebc33752a7dad6526b78248b6c258294fcf8a3ebed1f010da22365.pdf#page=130)

    python3 scripts/ee_reference_smoke.py --suite vif-pointer

A fixture cruza `MSCAL`, `MSCALF` e `MSCNT` com o limite dos 1.024
endereços da VU1. Lê os registradores no EE, guarda os valores de
`XTOP` e `XITOP` escritos pelo microprograma e confere os destinos de
UNPACK absoluto e relativo. As dez palavras divergentes de ponteiros
ficam corretas. O AOT e os quatro controles de despacho da VU coincidem
nos 2.944 bytes, incluindo os canários. A matriz anterior de 570
observações e os 370 controles de estado e execução também passam.
O runner gerado por `build-gs` reproduz o mesmo mailbox em GS/Metal 2×,
com as treze execuções VU1 no interpretador.

O recibo conserva os dois mailboxes originais do PCSX2. A referência
estreita ITOP e ITOPS do VIF0 nas duas sequências de overflow. O teste usa
os valores documentados desses campos para a leitura pelo EE. Overflow
de TOPS, latch de preenchimento e timing de filas em console mantêm
validação própria. [C1115](evidence/vif-buffer-pointers-c1115.json)

Depois de `refresh-runtime`, os dois jogos retomam os checkpoints v46
em Metal 2× e repetem 5.460 quadros na Hydra e 2.640 em Rhodes. Os replays
pareados coincidem em ciclos, contadores do GS, seis capturas, RAM,
PCM, snapshots finais e cartões. Ambos os perfis têm zero chamadas VU1
interpretadas. O C1035 também coincide em ciclos, GS, RAM e PCM, com
outra cobertura AOT. [C1116](evidence/gow-retail-vif-regression-c1116.json)

## Parada por software no VIF

`FBRST.STP` permite concluir o comando em execução e segura o próximo
comando. `STAT.VSS` sinaliza a parada efetiva e `FBRST.STC` libera a
fila. O decoder mantém o pedido durante uma transferência parcial. O
estado existente distingue um pedido pendente de uma parada efetiva e
conserva ambos ao salvar e restaurar.
[Manual do Emotion Engine, pp. 140–145](https://manuals.plus/m/55bdc71d3aebc33752a7dad6526b78248b6c258294fcf8a3ebed1f010da22365.pdf#page=140)

    python3 scripts/ee_reference_smoke.py --suite vif-stop
    python3 scripts/ee_reference_smoke.py --suite vif

A fixture própria usa expectativas do manual e observa sete sequências
por VIF, com `MARK`, dois vetores de `UNPACK V4_32` e os casos de
pedido, retenção e cancelamento. Antes da correção há dez palavras
divergentes. A candidata confere todos os 800 bytes. O teste de estado
usa também `STROW` parcial, restauração, cancelamento e reset, incluindo
os papéis do EE e do consumidor VU1. A latência em console e a ocupação
do FIFO mantêm validação própria.
[C1124](evidence/vif-software-stop-c1124.json)

O C1125 atualiza pelo `refresh-runtime` os dois perfis comerciais do
C1116 e retoma os mesmos estados v46 em GS/Metal 2×. Hydra (5.460 quadros)
e Rhodes (2.640) coincidem com o controle em ciclos, contadores do GS,
seis capturas, RAM, PCM, snapshots finais e cartões. Os arquivos de
descoberta, as fontes AOT geradas e os headers do runtime conferem por
hash. O replay usa Metal sem janela e captura PCM com SDL dummy.
[C1125](evidence/gow-retail-vif-stop-c1125.json)

## Comandos reservados do VIF

O cálculo do payload e o decoder usam a mesma lista de formatos `UNPACK`.
A codificação de cinco bits é válida para `V4_5`, nas formas com e sem
máscara de componentes. Os comandos reservados ocupam uma palavra. Com
`ERR.ME1` desativado, o decoder sinaliza `STAT.ER1` e retém os comandos
seguintes até `FBRST.STC`. Com `ERR.ME1` ativado, passa pelo comando como
`NOP`. O snapshot preserva o erro e a fila pelos campos existentes.
[Manual do Emotion Engine, pp. 89 e 140–146](https://manuals.plus/m/55bdc71d3aebc33752a7dad6526b78248b6c258294fcf8a3ebed1f010da22365.pdf#page=89).

    python3 scripts/ee_reference_smoke.py --suite vif-error
    python3 scripts/ee_reference_smoke.py --suite vif

Nos dois VIFs, a fixture com `I=0` observa `ER1`, o comando `MARK` seguinte
e quatro palavras da VU. A candidata resolve 184 palavras divergentes em
38 observações e confere todos os 1.600 bytes nas 46 observações. Os 427
controles de estado e papéis em `vif` passam com ASan/UBSan. Eles conferem
também a preservação do tratamento vigente de `I=1` e `ERR.MII`.

Os dois modos EE do PCSX2 fixado produzem o mesmo resultado entre si e
divergem em 100 palavras das expectativas do manual. Na amostra após a
transferência, `ER1` já está limpo e `MARK` já foi executado. O loop de
transferência dessa revisão limpa `ER1` a cada chamada. A captura em
console da interação entre o erro e o bit `I` mantém teste próprio.
[Fonte do PCSX2](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2/Vif_Transfer.cpp) ·
[C1129](evidence/vif-command-errors-c1129.json).

O C1130 atualiza pela CLI os dois perfis comerciais do C1125. Os replays
da Hydra e de Rhodes totalizam 8.100 quadros em GS/Metal 2× sem janela.
Ciclos, contadores GS, seis capturas, RAM, PCM, snapshots finais e cartões
coincidem com os controles. Os dois runners usam VU1 AOT durante os
replays. [C1130](evidence/gow-retail-vif-errors-c1130.json).

### Comandos exclusivos do VIF1

O C1215 rejeita `OFFSET`, `BASE`, `MSKPATH3`, `FLUSH`, `FLUSHA`, `DIRECT`
e `DIRECTHL` no VIF0. A unidade é verificada tanto ao calcular o tamanho
do payload quanto ao despachar o opcode. Com isso, `DIRECT` e `DIRECTHL`
no VIF0 chegam ao tratamento de `ER1` e `ME1` sem aguardar um pacote GIF.
`FBRST.STC` permite continuar pelo `MARK` que vem na próxima palavra.

A fixture `vif-error` agora confere 74 observações e 2.496 bytes. No
mesmo build AOT, `refresh-runtime` reduz de 16 a zero as palavras
divergentes e preserva os sete controles em VIF1. Os 570 casos da suíte
`vif` e 427 controles de estado e papéis com ASan/UBSan passam. Os dois
modos EE do PCSX2 divergem em 116 palavras das expectativas, com seis
bytes diferentes entre eles. O tempo de execução de `MARK` no VIF1 fica
para a validação em console. As tabelas resumida e detalhada do manual
divergem sobre `MSCALF` no VIF0. [Manual do EE, pp. 87 e 116](https://manuals.plus/m/55bdc71d3aebc33752a7dad6526b78248b6c258294fcf8a3ebed1f010da22365.pdf#page=87) · [C1215](evidence/vif-unit-commands-c1215.json).

No C1216, o build Metal do C1190 é reutilizado com a troca isolada do
objeto VIF. GoW I e II repetem a inicialização e a retomada de checkpoints
com comandos neutros em 2×. Em 12.304 quadros por variante, coincidem
ciclos, contadores VIF, RAM, áudio PCM, estado final e uma imagem por par.
Os originais dos cartões e das ISOs conferem por hash. O teste usa SPU2
do Web Recomp e saída SDL dummy. Os testes de áudio ao vivo e a
reconstrução dos pacotes de entrega seguem em aberto.
[C1216](evidence/gow-retail-vif-unit-c1216.json).

## Tags DMA na fila VIF

Com `CHCR.TTE` no modo source chain, o DMAC entrega ao VIF as duas
palavras de dados da tag. O preenchimento anterior com dois zeros podia
consumir posições de um UNPACK já aberto. A fila EE/VU agora transporta a
contagem de palavras até o mesmo decoder. Cada qword de uma transferência
normal equivale a quatro palavras.

    python3 scripts/ee_reference_smoke.py --suite vif-tag

A fixture própria cobre VIF0 e VIF1, três posições do corte de um
V4_32, END sem qwords e os controles de TTE e TIE. O AOT anterior diverge
em 18 palavras de memória VU em seis dos 12 casos. A correção coincide
nos 704 bytes capturados nos modos EE recompilador e interpretador do
PCSX2. Os controles ASan/UBSan exercitam a entrega de duas palavras ao papel
VU e a retomada com o payload parcial serializado. MFIFO, stalls, timing
físico e regressão de campanha têm critérios próprios. [Prova](evidence/vif-dma-tag.json).

O C574 amplia o teste para V4-16, V4-8 e V4-5 sem máscara no VIF0 e no VIF1.
Cada par entrega as mesmas oito palavras na mesma ordem. Uma variante
concentra o `UNPACK` no payload do END. A outra divide os dados entre o
payload do CNT e as palavras TTE de um END sem qwords. Os 2.816 bytes das
24 observações, incluindo registradores e sentinelas nos saltos de STCYCL,
conferem. Um controle muda um bit TTE e altera só a coordenada Z esperada.

    python3 scripts/ee_reference_smoke.py --suite vif-tag-packed

O primeiro vetor de cada formato usa valores publicados de console. Os
demais valores são expectativas literais fixadas antes do teste. O controle
de recaptura no C574 parou em `shm_open` antes de executar a fixture.
[C574](evidence/vif-tag-packed-c574.json).

O C575 põe a interrupção na tag CNT dos mesmos formatos. Com `CHCR.TIE`
ligado, a primeira parada deixa o VIF aguardando um ou dois vetores e
`TADR` aponta para a tag END. O teste reconhece a IRQ e reinicia pelo
`STR`. Com `TIE` desligado o comando completa na primeira partida. Os
doze pares coincidem nas leituras finais em VIF0 e VIF1. [C575](evidence/vif-tag-irq-resume-c575.json).

No C576, VIF0 recebe V4-16 sem sinal e VIF1 recebe V4-5 com quatro vetores.
O programa espera três inícios de VBlank antes de reconhecer as IRQs. O
snapshot do quadro 1 contém as duas filas parciais, as IRQs e os ponteiros
para as tags END. As 20 palavras sondadas da RAM de cada VU ainda têm o
valor inicial. Depois de carregar o snapshot em processo novo, o estado
inteiro do quadro 4, as leituras do programa e os ciclos no fim do quadro 5
coincidem com a execução contínua. Um byte alterado na fila salva muda
somente o X previsto de VIF0. [C576](evidence/vif-tag-state-resume-c576.json).

O C577 executa as funções originais de preparação e buffering do PCSX2
fixado com os mesmos dados em VIF0 e VIF1. Nos 12 pares, o primeiro
fragmento conserva o `NUM` observado no C575 sem chamar o decoder. A
entrega após o segundo fragmento contém as mesmas duas palavras do caso
contíguo. [C577](evidence/vif-tag-pcsx2-component-c577.json).

O C583 executa C574 e C575 no PCSX2 completo com os dois modos de EE.
Os 2.816 bytes do primeiro mailbox e os 3.200 do segundo coincidem.
[C583](evidence/vif-tag-full-pcsx2-c583.json).

O C584 amplia a espera do C576 de 3 para 120 VBlanks para capturar a
RAM VU com as duas transferências pausadas. Os dois modos do PCSX2
preservam todas as 20 palavras sondadas por VU. No programa de 3 VBlanks,
as 14 palavras observadas antes do reconhecimento da IRQ coincidem.
Nas leituras logo após `STR`, os dois modos do PCSX2 ainda mostram o
canal ativo e os valores iniciais na RAM VU, enquanto o AOT já mostra
a conclusão. São 28 palavras e 90 bytes diferentes. As 20 palavras
finais de cada VU coincidem no snapshot do PCSX2. O preenchimento e a
latência física mantêm validação própria. [C584](evidence/vif-tag-paused-pcsx2-c584.json).

O C585 consulta `CHCR.STR` até o canal parar e então lê os mesmos
campos. O AOT e o recompilador do PCSX2 observam `STR=0` na primeira
consulta de VIF0 e VIF1. O interpretador observa `STR=1` uma vez por
canal. Os 312 bytes fora das duas contagens coincidem nos três
runners. As novas instruções mudam o instante da leitura.
[C585](evidence/vif-tag-str-poll-c585.json).

O C587 reproduz uma leitura adiantada no anel MFIFO do VIF1. O AOT
consome a sentinela antes de `fromSPR` terminar a gravação. O C588 limita
a entrega pelos qwords produzidos, sinaliza a fila vazia e conserva o
cursor durante a espera. O C589 compara dez fases de CNT, END e fila
vazia com os dois modos do PCSX2. O snapshot do quadro 1 contém um
qword pendente. A retomada em processo novo reproduz o estado integral
do quadro 4, o mailbox e a parada no quadro 5.
[C587–C589](evidence/vif1-mfifo-producer.json).

Quando o MFIFO fica vazio, o bit MEIS de `D_STAT` conserva o evento até
o reconhecimento. O C616 inclui MEIS e a máscara MEIM no despacho DMAC
do EE. A fixture sintética registra dois despachos de causa 14, incluindo
a entrega de um evento que já estava pendente ao habilitar a máscara.
Confere também o reconhecimento por escrita e o rearmamento. Os dois modos
do PCSX2 não chamam o handler nessa fixture. A entrega no BIOS de
referência e o timing físico permanecem em investigação. A matriz de
864 bytes por polling segue passando. [C616](evidence/vif1-mfifo-irq-c616.json).

    python3 scripts/ee_reference_smoke.py --suite vif-mfifo-irq

C1139 cobre as tags indiretas REF, REFS e REFE com carga fora do anel.
Quando a tag fica no fim do lote do `fromSPR`, `TADR` alcança `D8_MADR`.
O runtime mantém o DMA ativo com dois qwords pendentes, conserva a RAM
da VU1 e retoma quando o produtor acrescenta os tags seguintes. Nesse
tipo de espera o manual define MEIS limpo. [Manual do Emotion Engine, seção 5.5](https://studylib.net/doc/25813272/emotion-engine-user-s-manual)

O AOT anterior e os dois modos EE do PCSX2 produzem os mesmos bytes
entre si e leem a carga antes dessa espera. A correção confere as nove
observações por inteiro. As três transferências publicadas em um lote
continuam iguais ao controle. A retomada em processo novo conserva os
784 bytes observados, os ciclos e o estado final integral. A exposição
em console físico, os stalls de REFS com `STD` habilitado e a entrega
de interrupções nessa situação seguem em aberto.
[C1139](evidence/vif1-mfifo-reference-tags-c1139.json).

    python3 scripts/ee_reference_smoke.py --suite vif-mfifo-indirect

## Interrupções VIF e MARK

C59 mantém o decoder compartilhado e separa detecção de interrupção de parada.
Com ERR.MII=0, `MARK(I)` sinaliza INT e continua; NOP/STMASK com I bloqueiam
o comando seguinte. Um comando bloqueado expõe VPS em decodificação. `MARK` também
seta MRK; escrever no registrador MARK pela EE limpa apenas essa detecção.
ABI, clocks e layout do estado permanecem iguais.

    python3 scripts/ee_reference_smoke.py --suite vif-irq

A expectativa copia do ps2autotests fixado os doze valores completos
MASK/STAT de seis testes de console. O transporte próprio cancela o DMA
anterior e usa uma espera finita: não afirma conclusão de DMA ou timing
físico. As oito palavras divergentes da base coincidem após C59; nenhum bit
de STAT foi removido. Cabeçalho, VPS após reset e canários são contratos
próprios, separados das observações publicadas.

O núcleo de referência conserva diferenças em FQC e em MRK após reset. Os
dois modos EE compartilham o motor VIF e produzem a mesma captura; essa
concordância não substitui os dados de console. Os valores brutos e suas
divergências ficam preservados. Uma redução da espera e uma alteração de
um bit após MARK verificam estabilidade e sensibilidade do transporte.

GoW I/II completam replays até o frame 3.001 em 2× com GS/Metal e SPU2
original, com snapshot no frame 3.000: dez imagens amostradas e o WAV inteiro coincidem por jogo. Os
estados completos diferem em 13/15 bytes: um byte MRK corrigido e 12/14
bytes de padding de Thread, identificados pelo layout real do compilador.
Todos os demais bytes coincidem; arquivos e hashes desiguais são
preservados. Isso não demonstra timing independente ou campanha.

O gate VIF acrescenta controles de ERR.MII, MRK, STC, INTC, estado pendente
e papéis EE/VU: 360 verificações com ASan/UBSan, sem concorrência real.
Fronteiras de pacotes, passagem de MARK durante uma parada anterior,
FIFO/backpressure e timing completo continuam abertos.
[Observações fixadas](../tests/fixtures/vif-irq-reference.json) ·
[Provas e limites](evidence/vif-interrupts.json).

## Condição de desvio DMA

C60 deriva CPCOND0 do estado DMA existente: os bits 0–9 de D_PCR selecionam
as flags de conclusão D_STAT que precisam estar todas ativas. Sem seleção,
a condição é verdadeira; prioridade e máscara de interrupção não participam.
O gerador EE já chama esse helper para BC0F/T/FL/TL e dispensa alteração.
Antes, o helper retornava uma constante. Controle FCR da mesma fonte,
agendamento DMA, clocks, ABI e layout do estado permanecem iguais.

    python3 scripts/ee_reference_smoke.py --suite cpcond

O ELF próprio de 228 instruções realiza uma transferência finita de 16 KiB
pelo canal 9. Seis bits de condição usam observações do ps2autotests fixado;
estado inicial controlado, leituras PCR/CIS, timeout e canários são contratos
próprios. Oito casos adicionais exercitam os desvios comuns/likely tomados e
não tomados, incluindo execução/anulação do delay slot. A base diverge em duas palavras publicadas da condição e quatro de desvios
próprios; AOT corrigido e ambos os modos EE originais coincidem nos
352 bytes. Isso não é execução física do nosso ELF nem comparação de timing DMA.

O gate nativo também cobre as 1.024 seleções de canal contra 24 padrões de
conclusão, variando prioridades/máscaras IRQ. Os serializadores HW/DMAC
existentes restauram bytes exatos nas versões 7/12/13, incluindo W1C e ack
pela API do owner. As 196.914 verificações instrumentam helper e harness com
ASan/UBSan; o archive do runtime vinculado não está totalmente instrumentado.

A regressão de GoW I/II compara C59/C60 em GS/Metal 2× com SPU2 original,
parada no frame 3.001 e snapshot no 3.000. Dez imagens amostradas e todo o
PCM/WAV não nulo coincidem por jogo. Os estados brutos diferem em onze bytes
por título, restritos ao padding nativo já existente de Thread; os demais
bytes coincidem. Arquivos/hashes desiguais são preservados sem normalização.
Isso verifica integração finita, sem aceite de timing PS2 independente,
escuta, janela ou FPS com foco. O pacote consumidor C60 tem [qualificação própria](evidence/macos-c60-update.json).

[Fontes e dados fixados](../tests/fixtures/cpcond-reference.json) ·
[Evidência e limites](evidence/dma-condition.json).
