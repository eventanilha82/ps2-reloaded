# Compatibilidade

**Português (Brasil)** · [English](en/compatibility.md)

A plataforma visa jogos de PS2 em geral. Os títulos desta matriz são casos
de validação, sem limitar quais jogos entram no build. GoW I/II continuam
como regressão; cada novo motor amplia a cobertura do runtime compartilhado.
[Entrada suportada e limites](development.md#identificação-e-build-genéricos).

As validações recentes usam execução AOT de EE/VU e GS/Metal no macOS
ARM64. A escala interna padrão é 1×. A partir dos pacotes locais de
`9160551`, os dois GoWs recompilam e reabrem em 1× e 2× sem janela no
Mac com Metal e em VMs com Vulkan/Lavapipe no Linux e D3D12/WARP no
Windows. Cada resultado vale para a edição, o alvo e o cenário registrados.
[Distribuição](distribution.md).

No ZIP macOS `677d06f`, a CLI padrão reabre os perfis dos dois GoWs
criados pelo pacote `5e4574b`. Os quatro boots em 1× e 2× completam
1.500 quadros cada em GS/Metal, conservam os cartões e repetem os
ciclos e contadores de referência. [C1058](evidence/macos-retail-default-cache-c1058.json).

No ZIP macOS `b8cb4dd`, a CLI atualiza os dois runners Metal pelo fluxo
padrão e mantém os cartões. As seis aberturas sem janela em 1×, 2× e 4×
completam 600 quadros por execução, com os mesmos ciclos e qwords das
aberturas de controle. [C1136](evidence/macos-metal-drawable-package-c1136.json).

No TAR.GZ Linux `677d06f`, `verify` e `run` reabrem os perfis dos dois
GoWs registrados pelo pacote `5e4574b`. Cada jogo completa 600 quadros em
1× e 2× pelo cache, conserva o cartão e repete os ciclos e contadores do
ensaio anterior em Vulkan/Lavapipe. [C1056](evidence/linux-retail-default-cache-c1056.json).

| Critério | GoW I — SCUS_973.99 | GoW II — SCUS_974.81 |
|---|---|---|
| Build | Compilado | Compilado |
| Executável ARM64 | Conferido | Conferido |
| Boot nativo | Executado | Executado |
| Menu | New/Load funcionais | New/Load funcionais |
| Gameplay | Desde Shipwrecked Vessel (Mortal), os replays contínuos GS/Metal 2× e PCSX2 SW 1× atravessam as redes e a corda, adquirem Poseidon's Rage e chegam a The Hydra Attacks. [Nativo](evidence/gow1-the-hydra-attacks.json) · [Referência](evidence/gow1-pcsx2-continuous-hydra.json) | Reloaded e PCSX2 cruzam a ponte de Eastern Ramparts e chegam à arena em replays contínuos. GS/Metal vence o Colosso e chega ao altar após Hades em execução contínua. PCSX2 chega ao altar por retomadas. [Ponte](evidence/gow2-pcsx2-eastern-bridge.json) · [Altar no nativo](evidence/gow2-return-from-hades.json) · [Altar na referência](evidence/gow2-pcsx2-return-from-hades.json) |
| Renderização | Cinematic/gameplay observados; tearing corrigido; fidelidade completa aberta | AA1, PCRTC e sampler gerais. Tutorial comparado em 1×. Linhas de cópia em Hades corrigidas no replay em 2× e 4×. [Evidência GS](evidence/gs-sprite-copy-coverage.json) |
| Áudio | Usuário não percebeu estalos na sessão interativa; C20 valida transições de janela; cobertura e AV sync prolongados abertos | Escuta limpa em cinematics/combate; falta curta com captura sem atribuição; cobertura e AV sync prolongados abertos |
| Input | Scripts e teclado disponíveis | DualShock 4 Bluetooth em macOS, com painel SDL2 e teste em gameplay. [C499](evidence/macos-dualshock4-physical.json) |
| Saves | Troca bidirecional em Shipwrecked Vessel e no slot 4 de The Hydra Attacks. No altar da Hydra, cada runtime grava em uma cópia própria do cartão e ambos carregam as duas gravações pelo menu em processos novos. [Shipwrecked Vessel](evidence/gow1-save-slot-interop.json) · [The Hydra Attacks](evidence/gow1-pcsx2-continuous-hydra.json) | GS/Metal: troca de gravações entre nativo/referência em Bathhouse/Palace. Eastern Ramparts acrescenta um slot vazio gravado no nativo e carregado por ambos em boots novos; slots antigos também carregam no nativo. Cards canônicos preservados. [Troca](evidence/gow2-save-slot-interop.json) · [Eastern Ramparts](evidence/gow2-eastern-ramparts-save.json). Em Return from Hades, cada runtime grava o slot 4 em sua cópia e ambos carregam as duas gravações. O nativo também carrega os três slots anteriores. [Save nativo](evidence/gow2-return-from-hades.json) · [Save da referência](evidence/gow2-pcsx2-return-from-hades.json) Em The Hand Cavern, ambos gravam o slot 5, carregam as duas gravações pelo menu em processos novos e voltam ao altar. [Caverna](evidence/gow2-hand-cavern-save.json). Em Fire of Olympus, cada runtime grava no slot vazio 6 de sua cópia, e os dois carregam ambas as gravações em processos novos. O Reloaded também grava em replay contínuo desde o slot 5. [Reloaded](evidence/gow2-fire-of-olympus-continuous.json) · [PCSX2](evidence/gow2-pcsx2-fire-of-olympus-save.json) |
| Timing | Em The Hydra Attacks, dois replays independentes contam 480 vblanks e 480 entradas do último job. O intervalo EE difere em dois ciclos. A homologação geral segue aberta. [Altar](evidence/gow1-hydra-altar-timing.json) | Os boots passam por fases diferentes no mesmo quadro bruto. O estado do gerador diverge antes dos comandos de menu e permanece distinto no altar do slot 3. Timing e AV sync seguem abertos. [Fase do boot](evidence/gow2-boot-rng-phase.json) |
| Campanha completa | Pendente | Pendente |

Em GoW I, replays retomados prendem as duas cabeças laterais da Hydra no
Reloaded e no PCSX2. Os dois chegam ao mastro e causam dano à cabeça
principal. Com os mesmos comandos programados na abertura, a barra cai de
100 a 88 no Reloaded e de 100 a 97 no PCSX2. Nos dois runtimes, pulsos de
Círculo acionam o primeiro golpe contra o mastro. No Reloaded, a mesma
interação em processo único e por retomada conserva o snapshot final, o
ciclo de parada e cinco capturas ao alinhar o primeiro pulso. Os dois
runtimes também chegam ao segundo impacto. O Reloaded repete a interação
com snapshot e seis capturas iguais. No PCSX2, os dois replays chegam ao
impacto com diferenças em todas as 13 capturas comuns após a retomada.
O terceiro impacto quebra o mastro e expõe a ponta nos dois runtimes.
No Reloaded, 30 capturas, snapshot e parada coincidem entre processo único
e retomada nessa interação. O Reloaded derrota a Hydra ao responder aos
dois avisos de Círculo da finalização e aceita novos comandos após a cena.
Kratos entra na boca da Hydra no replay com movimento.
[Plataformas](evidence/gow1-hydra-platform-progression.json) · [Entrada no mastro](evidence/gow1-hydra-main-fight-entry.json) · [Primeiro impacto no PCSX2](evidence/gow1-hydra-mast-circle.json) · [Primeiro impacto no Reloaded](evidence/gow1-hydra-mast-recovery.json) · [Segundo impacto](evidence/gow1-hydra-second-strike.json) · [Quebra do mastro](evidence/gow1-hydra-mast-break.json).

No Reloaded, R2 aciona a cena do capitão. A confirmação da chave aparece
na tela, e X e os saltos seguintes levam Kratos de volta ao convés. A
entrada neutra deixa o aviso R2 ativo. O PCSX2 vence a Hydra com duas
janelas de Círculo e reproduz a obtenção da chave e a volta ao convés
com os comandos do Reloaded. Ambos sobem pelas caixas e pela rede, pegam
a corda e chegam ao altar do outro navio. Cada runtime grava no quarto
espaço de uma cópia do cartão. Os dois leem ambos os saves pelo menu
inicial e voltam ao altar.
[Chave do capitão](evidence/gow1-hydra-captain-key.json) · [Vitória no PCSX2](evidence/gow1-hydra-reference-finish.json) · [Subida até a corda](evidence/gow1-hydra-rope-platform.json) · [Travessia e save](evidence/gow1-hydra-rope-save.json).

Do altar pós-Hydra, os dois runtimes atravessam o convés dos arqueiros,
sobem pela rede e entram na cabine do capitão após usar a chave. As
execuções com a mesma caminhada e sem R2 ficam diante da porta fechada.
As retomadas cruzam a segunda porta, passam pela cinemática e chegam
ao próximo altar após a devolução do controle.
[Porta do capitão](evidence/gow1-captains-cabin.json).
Nesse altar, os dois gravam Docks of Athens no quarto espaço de suas
cópias. Cancelar conserva o cartão byte a byte. Cada runtime carrega as
duas gravações pelo menu inicial e volta ao altar, com o cartão intacto.
[Save em Docks of Athens](evidence/gow1-docks-of-athens-save.json).
Em replays contínuos do menu com a mesma gravação, os dois runtimes
recarregam magia, sobem ao convés, falam com Atena e atravessam a prancha
ao cais. A defesa ajuda nos dois, com medidores distintos. A mesma
sequência de combate deixa um inimigo ainda visível no PCSX2 depois de
Kratos seguir até a barreira.
[The Gates of Athens](evidence/gow1-gates-of-athens-dock.json).

Do checkpoint do cais, os replays por retomadas cruzam a ponte e alcançam a
passarela de madeira. O Reloaded chega ao topo do primeiro elevador com R2.
No PCSX2, o mesmo salto cai na água e a mesma aproximação à alavanca
mantém o elevador embaixo. Ao ajustar o avanço, o salto e os pulsos de R2
à posição da referência, Kratos chega ao topo também no PCSX2.
[Primeiro elevador de Atenas](evidence/gow1-athens-first-lift.json).

Após o elevador, os dois runtimes entram no primeiro combate dos
Minotauros. A primeira finalização usa X para fechar o tutorial e Círculo
para executar o golpe e recuperar vida. No controle com apenas X, o
Minotauro derruba Kratos. Os dois chegam ao baú azul após sequências
ajustadas às posições do restante do combate. Em processo único desde
o checkpoint da arena, ambos repetem a primeira finalização com
medidores finais diferentes dos replays por retomadas.
[Encontro dos Minotauros](evidence/gow1-athens-minotaur-encounter.json).
Do baú azul ao pátio, os dois replays abrem o baú com R2, sobem o segundo
elevador e passam pela cena do portão. Ambos voltam a responder aos comandos,
inclusive em processo único a partir dos checkpoints após o combate.
[Pátio de Atenas](evidence/gow1-athens-courtyard.json).
No combate seguinte, ambos vencem os Cíclopes e entram no corredor de
pedra. No Reloaded, repetir a sequência de quatro botões da finalização
em processo único conserva o estado final, os ciclos e 11 capturas em comum.
[Cíclopes de Atenas](evidence/gow1-athens-cyclopes.json).
Do corredor, ambos chegam à sala de caixas com os mesmos comandos relativos.
Dentro de cada runtime, os replays de ataque e neutro começam no mesmo estado
e duram 600 quadros. Uma caixa baixa após os golpes e fica apoiada no controle
neutro. O salto duplo deixa Kratos junto à borda da caixa.
[Sala de caixas](evidence/gow1-athens-crates.json).
Da borda, X leva Kratos ao topo da primeira caixa nos dois runtimes. No
replay neutro, Kratos continua agarrado. Os dois testes de salto a partir
do topo terminam entre as caixas. [Primeira caixa](evidence/gow1-athens-first-crate.json).
Do piso, os mesmos golpes revelam os patamares nos dois runtimes. O
controle com os mesmos eixos conserva o arranjo anterior. Os checkpoints
preservam a sala após os golpes. [Patamares de Atenas](evidence/gow1-athens-platform-support.json).
Dos checkpoints após os golpes, ambos sobem no caixote baixo, na pilha
dupla e na caixa do baú. Os controles neutros mantêm Kratos agarrado a cada
borda. Os mesmos comandos levam Kratos pela escada até a cornija superior.
[Escada de Atenas](evidence/gow1-athens-ladder-crest.json).
Nos dois runtimes, soltar o analógico a tempo deixa Kratos em cima do
caixote adjacente. O salto alcança a rede. Na borda superior, dois pulsos
de X deixam Kratos no topo.
[Rede de Atenas](evidence/gow1-athens-netting.json).
Os golpes no apoio de madeira junto à parede rebaixam a pilha e abrem a
passagem nos dois runtimes. O controle sem golpes conserva o apoio. O
mesmo roteiro atravessa a porta, aciona a cena de Afrodite e chega ao
combate com Medusa. Há um checkpoint por runtime antes da petrificação.
[Passagem de Atenas](evidence/gow1-athens-crate-doorway.json).
Reloaded e PCSX2 vencem Medusa e recebem a magia pelos respectivos roteiros
e sinais de rotação do analógico. Na abertura com a mesma entrada, Kratos
continua em combate no Reloaded e morre por petrificação no PCSX2. O
teste parte de checkpoints próprios e a causa da diferença segue em aberto.
Os dois petrificam minotauros com L2 e Quadrado e quebram as estátuas.
[Medusa](evidence/gow1-athens-medusa.json).
O Reloaded conclui o treino, atravessa a passagem e sobe à sala da balista.
O altar grava *Fortress of Athens* no slot 4 de um cartão isolado. Cancelar
a sobrescrita conserva o cartão de controle. Reloaded e PCSX2 carregam o
save pelo menu em processos novos e voltam ao altar.
[Fortaleza de Atenas](evidence/gow1-athens-fortress-save.json).
O reinício após a derrota no PCSX2 volta ao treino com 100 de vida e com o
Olhar da Medusa. O PCSX2 conclui o combate, atravessa a passagem liberada
por Afrodite e grava *Fortress of Athens* no slot 4 de uma cópia do cartão.
Cancelar conserva o cartão de controle. Os dois runtimes carregam a gravação
pelo menu em processos novos e voltam ao altar.
[Gravação pela referência](evidence/gow1-athens-fortress-terrace.json).
No save da Fortaleza, os mesmos comandos agarram a balista e disparam
contra a parede lateral nos dois runtimes. O controle com R2 mantém a
balista carregada. Depois de acionar a alavanca, os mesmos comandos rompem
a primeira porta de madeira e chegam à escada do corredor.
O replay contínuo de 4.344 quadros chega ao mesmo ponto em cada runtime.
O estado final do Reloaded coincide com o do replay segmentado. Os estados
do PCSX2 divergem em componentes que incluem a RAM do EE.
[Balista da Fortaleza](evidence/gow1-athens-fortress-ballista.json).
Os dois runtimes saltam para o terraço e enfrentam a patrulha. No quadro
9.576, o roteiro segmentado registra 60 de vida no Reloaded e 61 no PCSX2.
Em cada runtime, a rodada contínua repete a entrada desde o mesmo estado
inicial. O Reloaded preserva o estado final. O PCSX2 registra 64 de vida.
A rodada contínua com outro estado do PCSX2 salvo no mesmo quadro passa por
outro pátio. A causa da divergência segue aberta.
[Terraço da Fortaleza](evidence/gow1-athens-fortress-terrace.json).
A prova iniciada no C544 confirma três saltos laterais e a chegada à
plataforma inferior nos dois runtimes.
No segundo vão, a mesma sequência de comandos funciona a partir de um
checkpoint próprio de cada runtime. A primeira descida longa do Reloaded
registra 172 chamadas VU1 interpretadas. A gravação de sete blocos preserva
o estado final, a parada e as 16 capturas desse replay.
[Muro da Fortaleza](evidence/gow1-athens-fortress-wall.json).
Na continuação, a mesma sequência de R2 derruba a estátua a partir de
estados próprios de cada runtime. Ambos retomam o controle depois da cena,
descem a escada e chegam ao portão danificado. R2 abre o mesmo bilhete.
[Estátua da Fortaleza](evidence/gow1-athens-fortress-statue.json).
Os dois chegam à cabeça caída e sobem as duas escadas com o mesmo
roteiro. No terraço, o primeiro pilar cede aos golpes nos dois runtimes.
A rodada contínua preserva o estado final inteiro no Reloaded. O PCSX2
chega ao mesmo ponto com os mesmos ciclos e apresenta divergências no
arquivo de estado entre as duas rodadas.
[Escadas da Fortaleza](evidence/gow1-athens-fortress-high-ladder.json).
O segundo pilar cede aos mesmos golpes. Na referência, o salto que alcança
o primeiro pilar inclui uma espera e um ajuste de direção. Os mesmos saltos
e o comando X na borda do pilar alto levam ao telhado. Os dois chegam
à balista e mostram R2. A patrulha interrompe a tentativa de armar a balista.
[Telhado da Fortaleza](evidence/gow1-athens-fortress-rooftop.json).
Após a melhoria das Lâminas do Caos para o nível 2 e a ativação da Fúria,
os replays dos dois runtimes liberam a segunda balista. O mesmo comando
dispara o projétil e estende a corda. O salto duplo com avanço agarra a
corda a partir do piso. Os replays entram no combate suspenso, com a
chegada à plataforma oposta ainda pendente.
[Segunda balista](evidence/gow1-athens-second-ballista.json).
Em retomadas a partir de pontos distintos na corda, Quadrado seguido de
Círculo derruba um inimigo e deixa Kratos pendurado em ambos os perfis.
Na extensão de 660 quadros, a última captura mostra um novo agarrão no
Reloaded e Kratos livre na referência. A plataforma e o próximo save
seguem pendentes. [Combate na corda](evidence/gow1-athens-rope-combat.json).

Em replays posteriores do corredor principal de Atenas, os dois runtimes
descem pelo vão da segunda escada e chegam ao terraço externo. A cinemática
começa nas rodadas com avanço ao centro. O controle neutro permanece no
terraço por 120 quadros e os cartões ficam intactos.
[Terraço de Atenas](evidence/gow1-athens-lower-ladder-c747.json).

Os dois runtimes cruzam a ponte e gravam no slot 4 de cópias separadas
no altar do mirante de *The Road to Athens*. Cada runtime carrega as duas
gravações pelo menu em processos novos e retorna ao altar.
[Save de The Road to Athens](evidence/gow1-road-to-athens-save-c748.json).

Na retomada desse save, a mesma sequência de comandos inicia e conclui
a cena de Ares e leva à sala dos Minotauros nos dois runtimes. Ambos
reproduzem o impacto que fecha a entrada e reabrem na sala em processos
novos.
[Sala dos Minotauros](evidence/gow1-athens-minotaur-room-c753.json).

A placa abre a grade nos dois runtimes. Após a petrificação, o Reloaded
chega ao baú depois da grade e reabre no corredor. Com os mesmos comandos,
o PCSX2 permanece na sala. Essa diferença se repete sem retomadas entre
os comandos. Os dois checkpoints ficam disponíveis para continuar o teste.
[Placa e grade](evidence/gow1-athens-pressure-plate-c754.json).

Na aproximação anterior ao feitiço, os estados salvos mostram a vida
indicada cair de 100 para 98 no PCSX2 entre os quadros 8492 e 8493.
Reloaded mantém 100. Com o movimento atrasado em 16 quadros, ambos
marcam 100 no quadro salvo 8506. A travessia com esse comando continua
em validação. [Aproximação](evidence/gow1-athens-approach-c758.json).

Com o atraso aplicado à sequência completa, as capturas finais deixam
ambos na sala. Uma variação do PCSX2 registra a grade aberta no quadro
8928 e fechada no 8976. O checkpoint anterior ao fechamento reabre
com o cartão intacto.
[Abertura da grade](evidence/gow1-athens-gate-replay-c759.json).

No PCSX2, Kratos despedaça um Minotauro, abre o baú de magia e retorna à
placa. A retomada junto à placa conserva o cartão. Os ensaios com salto
ou esquiva e outro feitiço terminam do lado da sala.
[Combate e baú de magia](evidence/gow1-athens-minotaur-lure-c762.json).

No PCSX2, o segundo Minotauro original é despedaçado e um substituto
aparece perto da grade. A retomada durante a finalização com Círculo
termina com Kratos de pé e a vida recuperada. A grade está fechada na
captura final.
[Minotauro substituto e finalização](evidence/gow1-athens-replacement-c764.json).

No PCSX2, a petrificação do substituto na placa mantém a grade aberta
enquanto Kratos atravessa. Dois trajetos chegam ao baú de vida do outro
lado. O controle com os mesmos movimentos, sem o feitiço, termina do lado
da sala. Um processo novo retoma junto ao baú e conserva o cartão.
O PCSX2 alcança o arco do C754 e sai à rua. A equivalência de estado
e timing continua em validação.
[Travessia no PCSX2](evidence/gow1-athens-reference-crossing-c766.json).

Os dois runtimes retomam no arco e chegam à colunata com os mesmos
comandos. O controle neutro fica no arco. Depois dos escombros, ambos
alcançam os arqueiros. A vida indicada termina em 100 no Reloaded e 93
no PCSX2, que registra 98 com L1. Os dois chegam à primeira Górgona
pela rua, com 94 de vida. A sequência dos ataques e o próximo save
seguem em validação.
[Rua de Atenas nos dois runtimes](evidence/gow1-athens-paired-street-c767.json).

Na retomada do Reloaded, alternar o analógico quebra a petrificação. A
entrada neutra leva à tela de morte. O PCSX2 retoma com o ataque anterior
já terminando e aparecem orbes. Os dois alcançam a mesma
porta arqueada por caminhos ajustados. Com os mesmos comandos a partir da
porta, o PCSX2 entra no edifício. No Reloaded, acrescentar o gesto de fuga
preserva a captura anterior ao gesto e mantém Kratos vivo na escada.
A travessia no Reloaded e o próximo save seguem abertos.
[Petrificação e porta arqueada](evidence/gow1-athens-gorgon-recovery-c771.json).

A mesma esquiva para trás seguida de recuo leva os dois runtimes de
volta à rua. As entradas neutras mantêm o enquadramento na porta. Por caminhos
ajustados, os dois chegam aos Minotauros de armadura depois da curva.
Processos novos retomam o combate com a mesma sequência de recuo e defesa.
A Górgona continua no trecho do Reloaded e o próximo save segue aberto.
[Minotauros de armadura](evidence/gow1-athens-armored-minotaurs-c773.json).

O Olhar da Medusa contra uma Górgona abre o aviso de imunidade nos dois
runtimes. A entrada de recuo mantém o aviso aberto. Acrescentar X fecha
o aviso e devolve o movimento. Os dois avançam até avistar a barricada.
O PCSX2 quebra as tábuas, desce ao rebaixo e retoma ali em processo novo.
Na primeira tentativa do Reloaded, a petrificação antecede a morte junto
à barricada.
[Aviso da Medusa e barricada](evidence/gow1-athens-immunity-roadblock-c775.json).

Partindo do mesmo checkpoint do Reloaded, alternar o analógico rompe a
petrificação. Em outro par, só a adição dos golpes muda. As tábuas cedem
e um novo processo atravessa a abertura e desce até o rebaixo observado
no PCSX2. A referência repete o começo da quebra até um checkpoint antes
da descida, com três capturas iguais ao replay anterior.
[Quebra e passagem da barricada](evidence/gow1-athens-roadblock-crossing-c776.json).

Do checkpoint da barricada aberta, dois pulsos de X levam o Reloaded à
primeira corda. A mesma direção sem os saltos leva ao rebaixo. Em novos
processos, X fecha o tutorial e Círculo inicia o balanço. A adição de
direção e um segundo X no salto leva à segunda corda. O Reloaded retoma
nessa corda, alcança a rua do outro lado e reabre após o pouso. O replay
avança até a rua diante da escadaria.
[Travessia pelas cordas](evidence/gow1-athens-rope-crossing-c777.json).

No PCSX2, o recuo e o deslocamento lateral chegam à ponta direita da
barricada. Com os mesmos movimentos, só os golpes adicionais rompem as
tábuas. Dois pulsos de X agarram a primeira corda, e a variante sem os
saltos desce ao rebaixo. A partir da primeira corda, os mesmos comandos
de balanço, salto, pouso e subida levam os dois runtimes à praça de Atenas
e ao primeiro Ciclope.
[Praça de Atenas](evidence/gow1-athens-town-square-c778.json).
Os dois exibem o aviso de Círculo sobre o Ciclope e retomam o combate
em processos novos.
[Combate com o Ciclope](evidence/gow1-athens-cyclops-c781.json).
Uma sequência prolongada chega à onda com dois Ciclopes. Os dois runtimes
reabrem nessa onda em processos novos.
[Onda dupla](evidence/gow1-athens-cyclops-wave-c782.json).
Ambos vencem a onda, cruzam a saída da praça e retomam no corredor até
a sala dos murais. Os dois sobem a escada e chegam ao primeiro balcão
externo.
[Saída da praça](evidence/gow1-athens-square-exit-c783.json).
Os dois chegam ao pátio inferior nas tentativas de salto e sobem pela
escada até o balcão de partida. Os checkpoints conservam o cartão e
reabrem para novas tentativas. [Retorno ao balcão](evidence/gow1-athens-balcony-recovery-c787.json).
Uma sequência com os mesmos comandos leva os dois runtimes ao balcão
oposto e, pela escada, ao save *Athens Town Square*. Cada runtime grava
numa cópia do cartão. A leitura cruzada pelo menu volta ao ponto de save
em processos novos. [Save da praça de Atenas](evidence/gow1-athens-balcony-save-c789.json).
Os dois retomam no balcão, descem à praça e obtêm a chave. Uma rota
separada até a escotilha confirma o bloqueio antes da coleta nos dois
runtimes. [Chave e escotilha de Atenas](evidence/gow1-athens-square-key-c790.json).
O retorno com a chave leva os dois à luta dos guardas de escudo na sala
dos murais. Os replays com os mesmos ataques têm vidas e contadores de
golpes diferentes. Os estados preservam o combate em andamento.
[Guardas na sala dos murais](evidence/gow1-athens-mural-shields-c793.json).
Com a chave, ambos sobem até as górgonas e alcançam o balcão dos
arqueiros. A mesma sequência de dois saltos atravessa o vão. Os
controles só com o analógico caem no pátio inferior. Os checkpoints
preservam posições nos dois lados do vão.
[Travessia com a chave](evidence/gow1-athens-key-balcony-crossing-c794.json).
Nos dois runtimes, R2 junto à escotilha apresenta a confirmação da
chave. Aceitar libera a trava. A aproximação pelo fecho e os toques de
R2 abrem a tampa. Os mesmos comandos de descida chegam à grade do
corredor inferior, com checkpoints preservados.
[Escotilha de Atenas](evidence/gow1-athens-key-hatch-c796.json).
No túnel, os dois runtimes abrem as grades com R2, reproduzem os
controles com as grades fechadas e chegam à escada seguinte. Cada um
grava *Tunnel Passage* em uma cópia do cartão e carrega pelo menu a
gravação do outro, voltando ao mesmo ponto de save.
[Túnel de Atenas](evidence/gow1-athens-tunnel-passage-c797.json).
Reloaded e PCSX2 sobem a escada até *Rooftops of Athens* e escalam a
parede de hera. Cruz fecha o tutorial nos dois runtimes. A mesma
sequência de analógico e dois pulsos de Cruz atravessa o vão e deixa
Kratos agarrado à hera da parede oposta. Os checkpoints preservam os
dois lados do salto. [Telhados de Atenas](evidence/gow1-athens-rooftops-c799.json).
Da hera oposta, os dois runtimes sobem e saltam de volta à parede direita.
Dois pulsos de Cruz alcançam um ponto mais alto que o controle com um
pulso. Um processo novo por runtime reabre nesse ponto e sobe pela hera.
[Segundo salto nos telhados](evidence/gow1-athens-second-wall-jump-c802.json).
Da parte superior da hera direita, os dois runtimes chegam ao telhado
dos baús com dois pulsos de Cruz. Com o mesmo analógico e um só pulso,
Kratos termina agarrado à hera abaixo do patamar. Cada runtime reabre
o checkpoint do telhado em um processo novo e entra na sala pela porta.
[Travessia até o telhado dos baús](evidence/gow1-athens-upper-landing-c804.json).
Na sala dos telhados, a mesma entrada dispara a cinemática de apresentação
do inimigo, devolve o controle e acerta golpes nos dois runtimes. As
capturas finais do C806 ainda mostram a barreira. No C810, as esquivas
aproximam Kratos do baú enquanto a luta continua nas amostras. Os estados
salvos registram valores distintos de vida. No C811, os dois estados do
C810 reabrem e novas aproximações chegam junto ao baú fechado. A vitória e o
próximo save continuam pendentes. [Entrada no combate](evidence/gow1-athens-rooftop-encounter-c806.json) ·
[Aproximação do baú](evidence/gow1-athens-rooftop-fight-c810.json) ·
[Retomada junto ao baú](evidence/gow1-athens-rooftop-chest-c811.json).
No patamar externo, ambos retomam os estados do C804 e abrem os baús de
vida e magia com a mesma sequência de aproximação e R2 sustentado. Os
estados preservados registram vida 100 antes de entrar na sala.
[Reposição no patamar](evidence/gow1-athens-rooftop-supplies-c812.json).
Com a reposição feita, ambos reabrem, passam pela cinemática e usam a
magia de Poseidon no encontro. As capturas finais mostram o combate em
andamento. Os checkpoints registram vida 82 no Reloaded e 100 no PCSX2.
[Combate após a reposição](evidence/gow1-athens-recharged-fight-c813.json).
Dos checkpoints do combate, o Reloaded sai do canto junto à barreira
e chega à base da escada de madeira. A sequência de subida leva Kratos
aos degraus no PCSX2. No Reloaded, a mesma sequência começa em outra
posição e Kratos volta à base depois do salto.
[Escada na sala dos telhados](evidence/gow1-athens-wraith-grabs-c814.json).
Na retomada seguinte, o Reloaded contorna a base e sobe a escada. Os
dois runtimes chegam ao patamar superior de madeira e avançam até a
abertura junto à tocha. Os dois pontos de retomada foram preservados.
[Patamar superior](evidence/gow1-athens-stair-landing-c815.json).
Os dois runtimes atravessam entre os pilares, sobem na ponte e entram na
sala de gravação. Cada runtime grava *Treasure Room* numa cópia própria
e carrega pelo menu, num processo novo, a gravação do outro. Os dois
voltam ao mesmo ponto de gravação e preservam os hashes dos cartões.
[Travessia](evidence/gow1-athens-second-pillar-c879.json) ·
[Ponte e estrada](evidence/gow1-athens-east-road-c882.json) ·
[PCSX2 → Reloaded](evidence/gow1-athens-treasure-room-save-c884.json) ·
[Reloaded → PCSX2](evidence/gow1-athens-treasure-room-reciprocal-c886.json).

Em *Treasure Room*, os dois replays usam o mesmo cartão gravado pelo
Reloaded. Cada runtime alcança a escada, sobe pela abertura e chega ao
telhado. Em novas execuções, ambos voltam ao pé da escada. Os checkpoints
preservam o cartão de teste.
[Subida](evidence/gow1-athens-treasure-ladder-c898.json) ·
[Descida](evidence/gow1-athens-treasure-roof-return-c899.json).
Na volta pelo piso, o Reloaded cruza a porta de entrada e para do lado de
fora. O PCSX2 para junto aos vasos dentro da sala.
[Entrada de Treasure Room](evidence/gow1-athens-treasure-room-entrance-c900.json).
Em seguida, o PCSX2 quebra os vasos e também sai. Os dois runtimes sobem
a ponte dos arqueiros. O PCSX2 continua até o pátio, com o cartão intacto.
[Ponte dos arqueiros](evidence/gow1-athens-archers-bridge-c901.json).
O Reloaded também chega ao pátio. Os dois runtimes seguram e soltam a
primeira balista com a mesma sequência de R2 e preservam os cartões.
[Interação com a balista](evidence/gow1-athens-ballista-grip-c902.json).
Os dois também empurram a balista pelo pátio até a entrada do corredor
com os mesmos comandos.
[Transporte da balista](evidence/gow1-athens-ballista-transport-c903.json).
A balista passa pela porta nos dois runtimes. O tutorial aparece e a
sequência de R2 e Cruz faz a balista descer a rampa.
[Chute na rampa](evidence/gow1-athens-ballista-corridor-c904.json).
Depois, os dois chegam a pé à sala de rotação pela abertura à direita.
[Sala de rotação](evidence/gow1-athens-rotation-chamber-c905.json).
Retomando na entrada do corredor, os dois descem a rampa com a balista
mantendo R2 pressionado. A tentativa de curva termina junto à parede,
ainda no corredor. [Transporte até a curva](evidence/gow1-athens-ballista-corner-c912.json).
Os mesmos comandos de recuo e alinhamento centralizam a balista diante
da abertura nos dois runtimes. A balista ainda está do lado do corredor.
[Alinhamento no patamar](evidence/gow1-athens-ballista-central-landing-c913.json).
Um recuo curto e um deslocamento lateral mais longo levam o carrinho
através do batente. Ambos guardam posições pelo lado interno da entrada.
[Travessia do batente](evidence/gow1-athens-ballista-doorway-c914.json).
A vista interna confirma a balista na sala de rotação nos dois runtimes.
Os novos checkpoints ficam junto à parede esquerda, antes da placa.
[Balista na sala](evidence/gow1-athens-ballista-chamber-c916.json).
O mesmo ajuste lateral e avanço põem a base da balista sobre a placa
nos dois runtimes. A base permanece no disco após soltar o carrinho.
[Balista sobre a placa](evidence/gow1-athens-ballista-on-plate-c917.json).
Os dois runtimes recuam antes da investida e a luta segue ativa.
Em replays separados a partir dos puxadores, ambos saltam para
dentro da sala lateral e exibem o aviso de R2 com a vida inicial preservada.
O acionamento da alavanca e o giro da plataforma continuam em validação.
[Sala lateral](evidence/gow1-athens-helmet-side-room-c908.json) ·
[Interação na sala](evidence/gow1-athens-helmet-lever-probes-c910.json).
As capturas com a balista sobre a placa não mostram a abertura. Em uma
retomada da maçaneta com a placa vazia, os dois runtimes abrem a porta,
mostram a Fúria de Poseidon e terminam com a luta ativa e os cartões
de teste preservados.
[Combate junto à placa](evidence/gow1-athens-helmet-wave-c920.json).
Na Sala do Tesouro, os dois runtimes abrem o baú na fase verde e guardam
checkpoints com 100 de vida para a próxima tentativa.
[Recuperação de vida](evidence/gow1-athens-treasure-refill-c921.json).
Os replays desses pontos cruzam a ponte dos arqueiros e chegam à primeira
balista com vida 100 no Reloaded e 98 no PCSX2.
[Retorno ao pátio](evidence/gow1-athens-refilled-bridge-c922.json).
Os dois runtimes mantêm esses valores ao empurrar a balista pelo batente,
exibir a instrução de chute e lançar o carrinho pela rampa.
[Balista no corredor](evidence/gow1-athens-refilled-ramp-c923.json).
No retorno à sala de rotação, ambos mantêm a vida e os cartões. Os pontos
de retomada ficam no corredor central no Reloaded e junto à maçaneta no
PCSX2. [Entrada na sala](evidence/gow1-athens-refilled-chamber-c924.json).
Os dois abrem a porta, mostram a Fúria de Poseidon e mantêm a luta ativa
após a retomada. Os estados finais guardam vida 76 no Reloaded e 89 no
PCSX2. [Retomada do combate](evidence/gow1-athens-refilled-combat-c925.json).
Após duas novas sequências iguais de combate, as amostras finais mostram
a área em volta de Kratos livre de inimigos. Os dois cartões são preservados.
[Combate na sala de rotação](evidence/gow1-athens-legionnaire-waves-c926.json).
Os dois alcançam a porta aberta após o combate. O Reloaded entra e exibe
o aviso R2 ao passar perto da alavanca.
[Retorno à porta](evidence/gow1-athens-post-combat-door-c927.json).
As duas execuções chegam ao interior do compartimento. A alavanca mantém
a posição anterior nas imagens do ajuste com R2.
[Interior do compartimento](evidence/gow1-athens-side-room-switch-c928.json).
O R2 durante a aproximação gira a placa vazia e baixa a escada no
Reloaded. No mesmo ensaio, o PCSX2 termina ao lado da alavanca, na posição
inicial nas amostras. [Primeiro giro](evidence/gow1-athens-empty-turntable-c929.json).
O ajuste entre as correntes no C930 leva o PCSX2 a girar a placa vazia
e baixar a escada. Os dois runtimes preservam a posição final da escada
nos checkpoints. [Giro na referência](evidence/gow1-athens-turntable-reference-c930.json).
O segundo acionamento faz o disco vazio girar de volta e a escada se
recolher nas duas execuções.
[Retorno do disco](evidence/gow1-athens-turntable-reset-c931.json).
Após o retorno, os dois runtimes recuperam a balista do corredor e a
trazem até a borda do disco com a mesma sequência.
[Retorno ao corredor](evidence/gow1-athens-return-to-ramp-c932.json) ·
[Transporte](evidence/gow1-athens-ballista-return-c933.json) ·
[Aproximação](evidence/gow1-athens-ballista-near-reset-disc-c934.json).
Os dois avançam a balista sobre o anel e voltam à alavanca. A alavanca
permanece em repouso nas amostras dessa aproximação.
[Volta à alavanca](evidence/gow1-athens-loaded-disc-lever-approach-c935.json).
A aproximação pelo lado da entrada aciona a alavanca nos dois runtimes.
A balista muda de orientação sobre a placa e a escada desce.
[Primeiro giro com a balista](evidence/gow1-athens-first-loaded-turn-c937.json).
Os dois runtimes estacionam a balista no corredor e voltam à alavanca.
O acionamento gira a placa vazia de volta e recolhe a escada.
[Retirada da balista](evidence/gow1-athens-ballista-off-disc-c939.json) ·
[Retorno da placa](evidence/gow1-athens-empty-disc-with-cart-parked-c940.json).
Os dois acionam a alavanca pela segunda vez com a balista junto à placa.
No Reloaded, o projétil passa a apontar ao longo do corredor. No PCSX2,
mantém a orientação transversal com esse posicionamento.
[Segunda colocação](evidence/gow1-athens-ballista-reloaded-c941.json) ·
[Segundo giro](evidence/gow1-athens-second-loaded-turn-c942.json).
O Reloaded alinha a balista e abre a porta reforçada com um disparo.
No PCSX2, o novo encaixe da base e a aproximação frontal permitem girar
a balista na direção do corredor.
[Porta e posicionamento](evidence/gow1-athens-reloaded-door-and-reference-seat-c944.json) ·
[Giro com a base reposicionada](evidence/gow1-athens-reference-turn-after-reseat-c945.json).
O PCSX2 alinha a balista e abre a mesma porta. Os dois atravessam o arco
e preservam estados de retomada na passagem de dentro.
[Abertura nas duas execuções](evidence/gow1-athens-ballista-door-both-runtimes-c946.json) ·
[Travessia](evidence/gow1-athens-paired-arch-crossing-c947.json).
Os dois avançam pelo corredor, alcançam a sala de piso refletivo, abrem a
inscrição do mural e acionam a cena de Zeus. Ambos recebem a Fúria de Zeus
e chegam ao tutorial. Os checkpoints preservam 80 de vida no Reloaded e
90 no PCSX2.
[Corredor](evidence/gow1-athens-inner-corridors-c948.json) ·
[Mural](evidence/gow1-athens-zeus-mural-c949.json) ·
[Cena](evidence/gow1-athens-zeus-scene-c950.json) ·
[Magia e tutorial](evidence/gow1-athens-zeus-fury-award-c951.json).
Após a cena, os dois atravessam a porta com o comando vertical encurtado
durante a mudança de câmera. Ambos chegam ao tutorial de mira no exterior.
[Fim da cena e controle](evidence/gow1-athens-zeus-door-control-c954.json) ·
[Travessia e mira](evidence/gow1-athens-zeus-aim-tutorial-c956.json).
Após confirmar o tutorial com X, os dois executam a mira com L2 e disparam
com Quadrado. O raio aparece e a barra azul encurta nos dois replays.
Os checkpoints ficam depois do disparo, com o contador de golpes em zero.
[Controle do tutorial](evidence/gow1-athens-zeus-aim-confirm-c957.json) ·
[Disparo e barra de magia](evidence/gow1-athens-zeus-first-cast-c958.json).
No pátio, os dois runtimes registram a volta à sala da balista pela
passagem lateral. Ao pular os escombros pela frente, ambos chegam à ponte
com o tutorial de combate e os arqueiros à vista.
[Pátio e corredor](evidence/gow1-athens-zeus-exterior-c959.json) ·
[Volta à sala](evidence/gow1-athens-ballista-hall-return-c961.json) ·
[Entrada da ponte](evidence/gow1-athens-zeus-archer-bridge-c962.json).
As duas execuções acertam os arqueiros. Na primeira série, o contador
termina em seis no Reloaded e dois no PCSX2. Com mais disparos, a cena
mostra a abertura da barreira e volta à ponte nos dois runtimes. Os
checkpoints ficam antes de cruzar a porta liberada.
[Comparação de acertos](evidence/gow1-athens-rooftop-archer-hits-c963.json) ·
[Barreira aberta](evidence/gow1-athens-archer-gate-cleared-c965.json).
De volta ao pátio, os dois atravessam os escombros. O PCSX2 entra na sala
de Zeus na primeira sequência. O Reloaded entra depois de alinhar o
analógico com o centro da porta. A passagem liberada fica à direita da sala.
[Retorno pelo pátio](evidence/gow1-athens-archer-bridge-return-c966.json) ·
[Travessia](evidence/gow1-athens-courtyard-door-c968.json).
Os dois runners alcançam a porta da cena pela direita do pátio. Na
continuação, ambos cruzam a soleira e guardam checkpoints do lado de dentro.
[Porta liberada](evidence/gow1-athens-cleared-gate-c970.json) ·
[Corredor](evidence/gow1-athens-cleared-passage-c971.json).
Na outra ponta da ponte, os dois gravam em *Treasure Room* e retomam
o jogo pelo menu inicial com o cartão de teste escrito pelo outro runtime.
[Save e carga cruzada](evidence/gow1-athens-post-archer-save-c977.json).
A partir dessas duas cargas, os mesmos comandos passam pela abertura,
sobem a escada e chegam ao combate no telhado. Os dois cartões e os
checkpoints no telhado foram preservados.
[Saída de Treasure Room](evidence/gow1-athens-treasury-exit-c981.json).
No salto direto, o Reloaded sofre um golpe junto à beirada e cai, e o
PCSX2 aterrissa no segundo telhado. A sequência com defesa inicial e
saltos mais tarde chega ao segundo telhado nos dois runtimes. Os mesmos
ataques quebram a barricada e preservam um checkpoint por runtime.
[Segundo telhado](evidence/gow1-athens-next-roof-c983.json).
No terceiro telhado, o PCSX2 pousa e o Reloaded se agarra à borda na
mesma sequência de salto. O comando seguinte permite a subida e ambos
guardam checkpoints com o Minotauro ativo e os cartões intactos.
[Terceiro telhado](evidence/gow1-athens-third-roof-c987.json).
Os dois runtimes exibem `+15 Crushed!` ao estilhaçar um Minotauro
petrificado. O Reloaded chega a esse ponto em um roteiro com o disparo
mais longo e ajuste de posição. O encontro no telhado continua em
validação. [Petrificação](evidence/gow1-athens-minotaur-shatter-c988.json).
Roteiros distintos quebram a barreira de pedra e revelam a parede de
trepadeiras nos dois runtimes. Os saltos testados a partir da abertura
terminam em queda. Os dois checkpoints preservados ficam antes do salto.
[Barreira de pedra](evidence/gow1-athens-stone-barrier-c989.json).
O salto duplo com dois comandos de Cruz separados por 30 quadros leva
os dois à borda na parede de trepadeiras. Na retomada, avanço e Cruz
levam ao telhado oposto. Os dois seguem em direção ao baú azul e à escada.
[Telhado oposto](evidence/gow1-athens-opposite-roof-c990.json).
Os dois abrem o baú azul e recuperam magia. Os mesmos comandos levam à
rampa e ao indicador R2 diante da ponte. As retomadas ficam junto à
coluna quebrada, com a interação e a travessia pendentes.
[Ponte levadiça](evidence/gow1-athens-drawbridge-approach-c991.json).
Na retomada, R2 aciona a cena do guarda. Após o diálogo, os dois usam a
Fúria de Zeus com os mesmos comandos. A porta abre e a descida da ponte
começa. A travessia segue aberta. [Guarda](evidence/gow1-athens-drawbridge-guard-c992.json).
Em seguida, a ponte termina de baixar nos dois. O avanço atravessa até
a alavanca e termina diante da entrada. O ajuste lateral com salto
duplo leva os dois ao salão dos dois baús, com os cartões intactos.
[Travessia](evidence/gow1-athens-drawbridge-crossing-c993.json).
Os mesmos comandos levam os dois ao corredor seguinte. Os inimigos
atacam no PCSX2. O Reloaded chega à água com vida constante e sem
inimigos nas capturas. A equivalência do encontro continua aberta.
[Corredor](evidence/gow1-athens-corridor-encounter-c994.json).
O C995 repete os comandos em uma execução contínua de 1.512 quadros.
No Reloaded, o estado final e três capturas em comum coincidem com o
ensaio por etapas. O PCSX2 continua no combate e termina com 64 de vida.
[Execução contínua](evidence/gow1-athens-corridor-continuous-c995.json).
O C996 começa durante a descida da ponte e segue por 2.760 quadros em
um processo por runtime. O Reloaded repete o snapshot na água. O PCSX2
mantém os ataques e termina com 63 de vida. A causa continua aberta.
[Desde a ponte](evidence/gow1-athens-bridge-to-corridor-c996.json).
No C997, a curva antecipada e o avanço seguinte levam os dois ao
combate. Retirar apenas o ajuste lateral inicial mantém o encontro no
Reloaded. Os dois usam a Fúria de Poseidon e a luta continua aberta.
[Curva antecipada](evidence/gow1-athens-corridor-encounter-route-c997.json).
Das retomadas de combate, os mesmos comandos de esquiva, salto e avanço
levam os dois à sala alagada. A perseguição na água aparece no PCSX2.
Na sequência lateral, o Reloaded volta à entrada do corredor e o PCSX2
permanece na água. O fim do encontro e o próximo save continuam abertos.
[Sala alagada](evidence/gow1-athens-water-room-c998.json).
Um controle reduz de 277 para 90 quadros a primeira curva à direita
da rota C995. A posição muda, e a diferença do encontro permanece nas
capturas. O Reloaded chega à água. O PCSX2 continua sob ataque no corredor.
[Duração da curva](evidence/gow1-athens-right-turn-duration-c999.json).
Acrescentar 214 quadros de avanço após a curva curta leva o Reloaded
ao braseiro pela parede esquerda e depois à água. O PCSX2 mostra ataques
no corredor. A vida final é 58 nos dois, com estados de combate distintos.
[Avanço após a curva](evidence/gow1-athens-post-turn-advance-c1001.json).
Antecipar a curva para o quadro relativo 241 mantém a duração de 90
quadros e se sobrepõe por 35 quadros ao avanço inicial. Os dois chegam à
água. O PCSX2 mostra ataques e perseguição antes da chegada.
[Início da curva](evidence/gow1-athens-turn-onset-c1002.json).

Após a cena do Oráculo, Reloaded e PCSX2 cruzam a trave, chegam à plataforma
e gravam *Return to Town Square* em cópias separadas do cartão. Cada um
carrega pelo menu a gravação feita pelo outro e volta ao ponto de save.
[Plataforma](evidence/gow1-athens-save-platform-c1030.json) ·
[Save e carga cruzada](evidence/gow1-athens-return-to-town-square-save-c1031.json).

Na passagem acima da escadaria, os dois recuperam o controle após o
agarrão com a mesma alternância horizontal do analógico esquerdo.
O teste termina com checkpoints em combate e os cartões íntegros.
[Fuga do agarrão](evidence/gow1-athens-upper-stair-grab-c1039.json).

Com a mesma rota pela tocha e pela segunda escadaria, os dois chegam à
entrada do Templo do Oráculo. O baú verde está visível nos dois.
A retomada até a plataforma exibe o letreiro do templo nos dois runtimes.
[Escadaria](evidence/gow1-athens-temple-approach-c1040.json) ·
[Plataforma](evidence/gow1-athens-temple-entrance-c1041.json).

A partir dos checkpoints junto ao baú, ambos cruzam a ponte, passam pelas
estátuas e iniciam a cinemática do pátio. Os cartões ficam íntegros, com
a vida em 21 no Reloaded e 28 no PCSX2.
[Ponte e pátio](evidence/gow1-athens-temple-bridge-c1043.json).

Os checkpoints do pátio reabrem nos dois runtimes e a luta com as harpias
começa. O HUD registra reservas iniciais de magia de 19 no Reloaded e
85 no PCSX2. O último replay termina com reserva 19 em ambos, vida em
17 e 38 e inimigos ainda ativos.
[Combate no pátio](evidence/gow1-athens-temple-courtyard-c1044.json).

Com a mesma reserva inicial de magia, os dois enfrentam a Górgona.
A sequência reproduz a petrificação, a morte e o retorno à luta pelo
menu. A alternância do analógico após a amostra da petrificação também
termina em morte. Os estados anteriores ao raio ficam preservados.
[Petrificação e retorno](evidence/gow1-athens-temple-gorgon-c1045.json).

Com a alternância horizontal iniciada 104 quadros antes, ambos saem da
petrificação. As duas sequências seguintes usam as mesmas entradas e
levam à cinemática após a luta, com os cartões íntegros.
[Fuga e fim do combate](evidence/gow1-athens-temple-gaze-timing-c1046.json).

Reloaded e PCSX2 retomam a cena do coveiro e voltam ao pátio. A rota
contorna o muro, sobe a escadaria e chega à luz de gravação. R2 e
Cruz abrem a lista de arquivos do cartão de memória em ambos.
[Escadaria](evidence/gow1-athens-temple-stair-base-c1047.json) · [Menu de gravação](evidence/gow1-athens-temple-save-menu-c1048.json).

Cada runtime grava *Temple of the Oracle* no primeiro arquivo de sua
cópia do cartão. Em processos iniciados do zero, cada um abre pelo
menu a gravação feita pelo outro e volta à luz do templo.
[Gravação e carga cruzada](evidence/gow1-athens-temple-save-roundtrip-c1049.json).

A partir das cargas cruzadas, as mesmas entradas levam os dois pelo
pórtico e pela escadaria interna até a cinemática do salão das harpias.
Na retomada, ambos cruzam a piscina e chegam à plataforma durante o
combate. Em roteiros próprios, os dois levam as estátuas ao piso
principal e mantêm os cartões íntegros. A peça direita permanece junto
à abertura. A posição do escudo esquerdo coincide nos dois runtimes
com diferença de 0,00055 unidade. Os dois levantam a grade junto à
entrada, sobem e se equilibram no primeiro caibro. Nos ensaios de encaixe,
os dois runtimes registram a entrada direita. O empurrão frontal aciona
também o sensor esquerdo e preserva o evento direito. Os dois passam pela
grade e preservam checkpoints na escadaria. A partir desses checkpoints,
ambos chegam ao primeiro cruzamento à altura dos caibros com a vida
registrada na escada. Do cruzamento, o mesmo comando diagonal leva os
dois à viga transversal com a vida preservada durante a curva. Nos
avanços mais longos, ambos ficam pendurados ou caem ao piso. Os
controles centrais com e sem L1 terminam com 65 de vida no Reloaded
e 91 no PCSX2, a partir de 70 e 92. Em novas retomadas, os dois voltam
ao centro da viga a partir de bordas opostas e chegam ao segundo
cruzamento. A tentativa à direita no trecho rompido deixa ambos
pendurados. Com o comando para seguir à esquerda, as posições finais
ficam mais de 140 unidades além do cruzamento no eixo X. O Reloaded
termina sobre a viga. No PCSX2, a captura preservada do quadro 22.144
mostra Kratos no piso. Nas retomadas seguintes, ambos preservam novos
checkpoints sobre a viga. No PCSX2, dois saltos a partir do segundo
cruzamento mantêm a vida e permitem retomar o avanço. A referência
preserva um ponto mais adiante sobre a viga e alcança uma plataforma
lateral em uma tentativa separada. No Reloaded, o avanço parte de outro
checkpoint e registra dano e queda. O perfil atualizado do Reloaded
reproduz o mesmo salto de 42 quadros do runner anterior, com estado e
capturas idênticos. Depois, em outro replay, Kratos se estabiliza numa
borda inferior. Depois de vedar as duas aberturas, a mesma sequência de
ataques muda o campo de destruição direito no Reloaded e no PCSX2.
Na retomada posterior, ambos chegam ao primeiro cruzamento com a vida
preservada. A caminhada na travessa registra dano nos dois. O salto
adiantado termina pendurado a menos de 0,003 unidade entre as posições.
Na retomada seguinte, o Reloaded volta ao apoio a Y 992,006 e avança
113,31 unidades a oeste com a vida preservada.
O PCSX2 preserva dois pontos adicionais em ramos separados, na plataforma
lateral e sobre a viga. Depois, os dois runtimes cruzam o salão e gravam
*The Path to the Oracle* no balcão. Cada um carrega o cartão gravado
pelo outro em um processo novo e volta ao balcão. [C1149](evidence/gow1-athens-balcony-roundtrip-c1149.json).
No C1153, ambos saem do balcão, cruzam o corredor com guardas, sobem
a escada e chegam ao pórtico do jardim. Cada runtime preserva seu
checkpoint de chegada e o cartão de entrada. [C1153](evidence/gow1-athens-oracle-garden-c1153.json).
No C1155, os dois atravessam a cinemática do jardim e descem com a primeira
estátua na plataforma móvel usando os mesmos comandos. Os checkpoints
guardam a descida.
[C1155](evidence/gow1-athens-oracle-lift-c1155.json).
No C1156, os dois voltam ao terraço com salto duplo e puxam a segunda
estátua. Os checkpoints preservam a primeira no elevador embaixo e a
segunda fora da base. [C1156](evidence/gow1-athens-oracle-second-statue-c1156.json).
No C1157, os dois empilham as estátuas e retomam a subida do elevador
com as duas alinhadas. O resgate segue em validação.
[C1157](evidence/gow1-athens-oracle-statue-stack-c1157.json).
No C1158, ambos retiram a pilha do elevador e movem as duas estátuas
juntas no piso do pátio, com os cartões intactos.
[C1158](evidence/gow1-athens-oracle-garden-floor-c1158.json).
No C1159, ambos deixam a pilha junto à fonte e alcançam a cobertura do
pavilhão pelo telhado baixo. [C1159](evidence/gow1-athens-oracle-pavilion-c1159.json).
O replay contínuo leva Kratos à borda da cobertura nos dois runtimes.
[C1160](evidence/gow1-athens-oracle-pavilion-edge-c1160.json).
Nos dois runtimes, o salto passa pelo topo da pilha e a subida pelas
trepadeiras aciona a cena antes do resgate.
[C1161](evidence/gow1-athens-oracle-vine-climb-c1161.json).
A rota cronometrada passa pela primeira roda e chega à borda da segunda
nos dois runtimes. [C1162](evidence/gow1-athens-oracle-timed-first-wheel-c1162.json).
Na segunda roda, o mesmo salto alcança a trepadeira seguinte no Reloaded
e termina em queda no PCSX2.
[C1163](evidence/gow1-athens-oracle-second-wheel-c1163.json).
A diferença aparece na amostra de 24 quadros e reaparece em um replay
sem retomada no meio da sequência.
[C1164](evidence/gow1-athens-oracle-wheel-jump-onset-c1164.json).
O C1165 confirma os mesmos valores de controle no jogo nas três
amostras iniciais. A queda ocorre nos dois modos de EE do PCSX2.
[C1165](evidence/gow1-athens-oracle-wheel-input-ee-c1165.json).
Com o salto no mesmo quadro relativo, ambos caem nas três
aproximações, incluindo a borda cerca de 40 unidades mais baixa.
[C1166](evidence/gow1-athens-oracle-wheel-height-c1166.json).
Os dois runtimes cruzam a segunda roda em tempos distintos e passam
pelo conjunto largo. [C1167](evidence/gow1-athens-oracle-wheel-crossings-c1167.json).
Ambos passam pela plataforma de espinhos e chegam à parede em
frente à corda com 21 segundos nas capturas finais.
[C1168](evidence/gow1-athens-oracle-rope-approach-c1168.json).
Os dois runtimes agarram a primeira corda e pousam em frente às
vigas com os mesmos comandos.
[C1169](evidence/gow1-athens-oracle-first-rope-c1169.json).
Ambos passam pela plataforma circular e chegam à saída das
vigas com 1 segundo nas capturas finais.
[C1170](evidence/gow1-athens-oracle-beams-c1170.json).
Com a subida encurtada e o salto corrigido, os dois chegam ao
patamar antes da segunda corda. As últimas capturas mostram 3 segundos.
[C1171](evidence/gow1-athens-oracle-fast-rope-c1171.json).
O salto único aproxima Kratos da segunda corda nos dois runtimes.
Há estados salvos para conferir se ele ficou preso.
[C1172](evidence/gow1-athens-oracle-second-rope-c1172.json).
Os dois runtimes agarram a segunda corda e chegam à bacia,
onde começa a cena da Oráculo.
[C1173](evidence/gow1-athens-oracle-rope-followup-c1173.json).
A cena termina no menu de falha por tempo. Os dois runtimes voltam
às trepadeiras ao reiniciar e cruzam a primeira roda com mais tempo
no cronômetro.
[C1174](evidence/gow1-athens-oracle-timeout-retry-c1174.json).
Na retomada, os dois passam pela segunda roda com um salto
imediato e pelo conjunto largo com dois saltos após esperar
42 quadros. As últimas capturas mostram 51 segundos.
[C1175](evidence/gow1-athens-oracle-retry-wheels-c1175.json).
O Reloaded retoma no patamar da segunda corda com 9 segundos
na captura. No PCSX2, o salto rente à parede passa pelos
espinhos com 33 segundos e preserva a retomada na trepadeira seguinte.
[C1176](evidence/gow1-athens-oracle-retry-vines-c1176.json).
A nova rota conclui o resgate nos dois runtimes. Ambos chegam
à bacia antes de o tempo acabar e acionam a conversa com a Oráculo.
[C1177](evidence/gow1-athens-oracle-retry-rescue-c1177.json).
Depois da cena do resgate, os dois retomam diante da porta
aberta pela Oráculo.
[C1178](evidence/gow1-athens-oracle-after-rescue-c1178.json).
Os dois atravessam a passagem e alcançam a entrada do terraço,
de onde o próximo ponto de save está visível.
[C1179](evidence/gow1-athens-oracle-exit-save-c1179.json).
No terraço, cada runtime grava *Suicide Bluff* em uma cópia do cartão.
Os dois carregam pelo menu a gravação do outro, em processos novos,
e voltam ao pé do marcador.
[C1180](evidence/gow1-athens-oracle-next-save-c1180.json).
A partir das duas cargas, a mesma sequência de comandos leva Kratos
pela ponte da estátua e pela escada em espiral até o piso alagado
da entrada dos esgotos. Os dois estados finais foram preservados.
[C1182](evidence/gow1-suicide-bluff-sewer-entry-c1182.json).
Em *The Sewers of Athens*, os dois entram no corredor e chegam à grade
com a mesma sequência. No primeiro encontro, o medidor cai cinco pontos
no Reloaded e sete no PCSX2. O Reloaded sobe sobre a grade com o salto
duplo. O PCSX2 chega à mesma galeria após ajustar a aproximação.
[C1184](evidence/gow1-sewers-upper-gallery-c1184.json).
Os dois passam pelo arco e percorrem o canal inferior até a segunda
subida. A retomada com os mesmos comandos começa em alturas distintas.
O Reloaded anda pela plataforma. No PCSX2, Kratos fica pendurado e
alcança o mesmo patamar numa retomada separada que inclui Cruz.
[C1188](evidence/gow1-sewers-lower-reach-c1188.json).
Ao sair da plataforma, a primeira caminhada com comandos iguais deixa
as posições finais a cerca de 0,1 unidade de distância. Na sala dos
ciclopes, o dano diverge e cada runtime segue por uma escada diferente.
Os checkpoints preservam as duas chegadas ao alto e os cartões.
[C1192](evidence/gow1-sewer-cyclops-ladders-c1192.json).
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
[Saída no PCSX2](evidence/gow1-sewer-exterior-reference-c1200.json). [Saída no Reloaded](evidence/gow1-sewer-exterior-native-c1211.json).
Reloaded e PCSX2 gravam *Athens Battleground* no mirante, cada um em uma
cópia do cartão. Ambos carregam os dois cartões pelo menu em processos
novos e retornam ao ponto de save. [Cartão PCSX2](evidence/gow1-athens-battleground-save-c1202.json) · [Cartão Reloaded](evidence/gow1-athens-battleground-native-card-c1213.json).
Com os mesmos comandos relativos a partir dos checkpoints do C1202,
Reloaded em Metal 2× e PCSX2 em software 1× cruzam a saída de Atenas.
Os dois checkpoints finais ficam do lado do deserto. [C1217](evidence/gow1-desert-gate-c1217.json).
O baú da passagem concede vida na fase verde e magia na azul nos dois
runtimes. Os replays preservam os checkpoints com magia cheia antes de
Atena. [C1225](evidence/gow1-desert-gate-supply-c1225.json).
Os dois runtimes retomam a cena de Atena e recuperam o controle no
deserto. Com os mesmos comandos, chegam à apresentação da primeira
Sirene na escadaria. Cada um preserva um checkpoint do encontro.
[C1218](evidence/gow1-desert-siren-c1218.json).
Em combate, o mesmo comando abre o baú e restaura a magia nos dois
runtimes. O primeiro feitiço registra 13 golpes em ambos. Na continuação
com os mesmos comandos, o Reloaded registra 26 e o PCSX2, 19. Os
checkpoints preservam a luta. [C1219](evidence/gow1-desert-siren-combat-c1219.json).
Os dois runtimes reabrem o combate e derrotam a primeira Sirene com
Círculo. As capturas mostram a alma liberada nos dois e os estados
preservam a cena. Restam as outras duas Sirenes e a entrada no templo.
[C1220](evidence/gow1-desert-siren-first-soul-c1220.json).
Após a primeira alma, os dois voltam ao controle e encontram a próxima
Sirene. O primeiro golpe reduz o campo observado no alvo de 10.000 para
9.994 em ambos. As capturas registram a Sirene e um minotauro na emboscada.
[C1221](evidence/gow1-desert-second-siren-ambush-c1221.json).
Na derrota, C1223 confere a retomada pela opção do jogo nos dois
runtimes. Ambos voltam à escadaria com vida 25, recuperam a magia de
1 a 100 e cruzam até as ruínas com os mesmos comandos. A retomada do
combate segue aberta. [C1223](evidence/gow1-desert-siren-restart-c1223.json).
Na rota com a magia do portão, os dois retornam da cena de Atena e
derrotam a primeira Sirene com o baú do templo fechado. Ambos preservam
o estado na liberação da alma. [C1227](evidence/gow1-desert-siren-sealed-chest-c1227.json).
Da primeira alma, ambos voltam ao baú do templo e recuperam a magia de 0 a
100 usando R2 na fase azul. Um replay separado do mesmo checkpoint no
Reloaded confirma a fase verde, com vida 100 e magia 0. Os cartões permanecem
íntegros.
[C1228](evidence/gow1-desert-temple-refill-c1228.json).
Depois da recarga, ambos chegam à segunda emboscada com os mesmos comandos.
As trajetórias de combate seguem a Sirene de cada runtime. Ambos finalizam
com Círculo e preservam um checkpoint na segunda alma.
[C1229](evidence/gow1-desert-second-soul-c1229.json).
O aviso da última Sirene e a volta ao controle também coincidem. Ambos
se movem com os mesmos comandos e preservam a vida e o cartão.
[C1230](evidence/gow1-desert-final-siren-start-c1230.json).
O reinício após derrota restaura vida e magia, e a vitória seguinte
exibe o aviso de duas Sirenes restantes nos dois runtimes. A rota que
conserva as duas almas tem checkpoints junto da última Sirene.
[C1231](evidence/gow1-desert-restart-counter-c1231.json).
Os blocos de comandos do C1233 reproduzem os três pontos nativos byte
a byte. No PCSX2, o combate do terceiro bloco diverge e é retomado com
comandos ajustados até o aviso de duas Sirenes restantes.
[C1233](evidence/gow1-desert-compact-recovery-c1233.json).
Na rota retomada, os dois liberam a segunda e a terceira almas e veem o
aviso de que o caminho foi liberado. Os mesmos comandos da entrada levam
o Reloaded e o PCSX2 à mesma sala interna do templo. Os cartões isolados
conservam seus hashes. [C1234](evidence/gow1-desert-recovered-last-siren-c1234.json).
No ponto de save do templo, os dois gravam *Desert of Lost Souls* em
cópias distintas do cartão. Cada runtime carrega o cartão gravado pelo
outro pelo menu inicial e volta ao ponto de save. Os hashes dos dois
cartões gravados permanecem iguais durante a leitura.
[C1237](evidence/gow1-desert-temple-card-roundtrip-c1237.json).
Do save cruzado do templo, os mesmos comandos levam os dois runtimes
à esteira, deslocam o bloco e soltam Kratos do agarrão. O PCSX2 chega
antes à alcova. No trecho seguinte, a diferença de posição junto ao
baú cai para menos de 0,001 unidade. Os checkpoints ficam antes da tentativa
de recarga.
[C1241](evidence/gow1-desert-temple-conveyor-c1241.json).

No C1248, os mesmos comandos levam os dois runtimes da alcova ao plano
da esteira. O bloco desce e se desloca no Reloaded. No PCSX2, a posição
amostrada do bloco fica na alcova. As duas retomadas foram preservadas.
A recarga e a subida ao patamar continuam em validação.
[C1248](evidence/gow1-desert-temple-conveyor-return-c1248.json).

No C1254, o mesmo replay chega ao rolo da esteira nos dois runtimes.
A esquiva conserva a vida e o controle neutro confirma que a esteira
continua ativa. Os checkpoints ficam antes de mover o bloco.
[C1254](evidence/gow1-desert-temple-roller-control-c1254.json).

No C1266, os dois runtimes abrem a grade e puxam o bloco para a esteira.
As duas posições do bloco após a primeira puxada ficam a 0,081 unidade.
O empurrão de 210 quadros repete posição, HUD e imagem em cada runtime.
O estado serializado do PCSX2 difere entre repetições. A subida ao
patamar segue aberta.
[C1266](evidence/gow1-desert-temple-block-push-c1266.json).

No C1267, os mesmos comandos levam os dois replays à base do patamar
com posições a cerca de 0,001 unidade. Ambos voltam ao piso após o
salto duplo. Os checkpoints C1266 preservam a posição anterior do bloco
para retomar a subida. [C1267](evidence/gow1-desert-temple-ledge-control-c1267.json).

No C1279, os dois replays passam para trás do bloco em 119 quadros com
os mesmos comandos, terminando a menos de 0,001 unidade entre si. Ambos
voltam à frente com o bloco na posição inicial. Dois puxões recuam o
bloco cerca de 81 unidades no eixo Z. Depois do contorno, ambos passam
pela grade e chegam à frente do baú. A recarga sob combate e a subida ao
patamar seguem em validação. [C1279](evidence/gow1-desert-temple-gate-reentry-c1279.json).

[Sensor direito](evidence/gow1-athens-harpy-sensors-c1104.json) · [Encaixe frontal](evidence/gow1-athens-harpy-frontal-seat-c1107.json).
[Checkpoints no cruzamento](evidence/gow1-athens-rafters-sealed-route-c1109.json) · [Curva e controles](evidence/gow1-athens-rafter-turn-c1110.json).
[Segundo cruzamento](evidence/gow1-athens-transverse-beam-c1111.json) · [Retomadas na viga](evidence/gow1-athens-rafter-advances-c1112.json).
[Viga oeste e plataforma lateral](evidence/gow1-athens-rafter-west-span-c1113.json).
[Perfil atualizado e borda inferior](evidence/gow1-athens-harpy-west-c1117.json).
[Combate após vedar as aberturas](evidence/gow1-athens-harpy-sealed-combat-c1118.json).
[Retomada nos caibros após o combate](evidence/gow1-athens-post-combat-rafters-c1119.json).
[Avanço na travessa oeste](evidence/gow1-athens-west-rafter-turn-c1120.json).
[Plataforma lateral e retomada na viga](evidence/gow1-athens-rafter-corridor-c1121.json).
[Entrada do salão](evidence/gow1-athens-temple-interior-c1050.json) · [Travessia da piscina](evidence/gow1-athens-harpy-hall-pool-c1051.json) · [Degraus do altar](evidence/gow1-athens-harpy-hall-altar-c1052.json) · [Peça da direita](evidence/gow1-athens-harpy-hall-centered-push-c1086.json) · [Descida da esquerda](evidence/gow1-athens-harpy-hall-left-statue-grip-c1088.json) · [Alinhamento](evidence/gow1-athens-harpy-hall-left-contact-c1091.json) · [Subida pela grade](evidence/gow1-athens-harpy-hall-gate-lift-c1093.json) · [Primeiro caibro](evidence/gow1-athens-rafters-entry-c1094.json).

Os dois também levantam a porta lateral e acionam a primeira onda. O
combate permanece em validação, com checkpoints na abertura.
[Porta e combate](evidence/gow1-athens-helmet-door-encounter-c907.json).

Em GoW II, o slot 6 de Fire of Olympus leva ao primeiro combate na caverna
de Typhon. Reloaded e PCSX2 atravessam a escalada e o balanço, e a sequência
de analógico encerra a petrificação em testes com retomadas.
[C208](evidence/gow2-typhon-gorgon-entry.json). O PCSX2 limpa a sala por
retomadas, abre a passagem e grava em Typhon's Cavernous Prison, slot 7.
Os dois runtimes carregam essa gravação pelo menu em processos novos e
voltam ao altar. A gravação própria do Reloaded nessa primeira chegada segue aberta.
[C216](evidence/gow2-typhon-slot7-reference-save.json).
Do menu do slot 7, ambos reproduzem a queda na primeira rajada e a volta à
passagem com a sequência de recuperação. Um replay separado do Reloaded
chega ao segundo abrigo e sobrevive à rajada. [C244](evidence/gow2-typhon-ledges.json).
O Reloaded cruza a última passarela e chega à plataforma ampla em um replay
contínuo desde o menu do slot 7. O PCSX2 chega à mesma plataforma por
retomadas. Os dois runtimes baixam a ponte de pedra e confirmam Typhon's Bane
com os mesmos comandos relativos de subida. No ensaio com disparos do
Reloaded, a descida chega à base da rampa. [C247](evidence/gow2-typhon-platform.json) · [C250–C251](evidence/gow2-typhon-platform-bridge.json) · [C253–C256](evidence/gow2-typhon-bane.json).
Depois dos disparos e da descida no PCSX2, os mesmos comandos relativos
levam os dois runtimes ao encontro com os guardas. Os desfechos do primeiro
ensaio de combate diferem. A partir das respectivas derrotas, ambos voltam
ao tutorial do arco. Uma rota do Reloaded chega ao primeiro balanço sobre
o vão. [C258–C262](evidence/gow2-typhon-guard-encounter.json).
O Reloaded cruza o vão e grava no slot 8 de Typhon's Cavernous Prison
ao voltar ao altar. Os dois runtimes carregam a gravação pelo menu em
processos novos. [C265–C268](evidence/gow2-typhon-slot8-reloaded-save.json).
O Reloaded também chega ao slot 8 em um processo desde a rampa, após
alinhar a fase de 15 comandos de eixo. [C269](evidence/gow2-typhon-slot8-continuous.json).
Do menu do slot 8, os dois runtimes atravessam a corrente do retorno e
chegam aos dois baús. Nos ensaios por retomadas, prolongar a aproximação
diagonal do salto produz derrota nos dois. [C270–C275](evidence/gow2-typhon-slot8-return-chain.json).
Os dois runtimes abrem o baú vermelho, voltam à neve e chegam à cena de
Prometeu. A correção do DMA de entrada do IPU permite ao Reloaded terminar
a cinemática e receber Rage of the Titans, como no PCSX2. O replay 2× vai da
roldana à habilidade em um processo. [C286–C294](evidence/ipu-dma-normal-zero.json).
A correção do FIFO preserva a concessão da habilidade no mesmo replay
em Metal 2×, com diferenças nas capturas amostradas e no PCM do trecho.
[C378](evidence/gow2-prometheus-ipu-fifo.json).
Depois da concessão, os mesmos comandos relativos por trecho passam pelo
tutorial de Rage of the Titans, ativam a habilidade e produzem golpes
com contagem de acertos nos dois runtimes. [C296–C300](evidence/gow2-post-prometheus-rage.json).
Após derrota, os dois runtimes voltam ao tutorial pelo menu do jogo e
reativam a habilidade. Pulsos de Círculo completam uma finalização de
Minotauro. No controle sem botões, Kratos é derrubado nos dois.
[Reinício e finalização](evidence/gow2-prometheus-restart-finisher.json).
O runner do pacote Metal `c4ed8b1` retoma o combate do checkpoint v27 e
salva em v47. Reabrir em v47 preserva o estado final, os ciclos na parada
e o PCM do replay contínuo do mesmo runner.
[Retomada no pacote](evidence/gow2-prometheus-metal-package-resume.json).
O Reloaded e o PCSX2 liberam o nível 2 do arco de Typhon no menu original.
Os roteiros de combate derrubam a barreira e os dois chegam ao braseiro
além da arena. O ensaio conserva um checkpoint por runtime e os cartões.
[Arena após Prometeu](evidence/gow2-prometheus-arena-clear.json).
Do Fogo do Olimpo, os dois runtimes sobem os dois patamares nevados,
abrem o baú de vida e chegam à base da corda.
[Base da corda](evidence/gow2-prometheus-rope-base.json).
Recuando até o baú e saltando em movimento, os dois replays agarram a
corda, sobem à roldana e saltam para a plataforma de pedra à direita.
Cada runtime retém seu checkpoint e preserva o cartão.
[Subida](evidence/gow2-prometheus-rope-ascent.json).
Os degraus seguintes levam ao andaime. Os dois replays agarram a corrente
pela frente, combatem durante a travessia e descem na área da porta de Rage.
[Travessia](evidence/gow2-prometheus-rage-door.json).
Os dois replays quebram a porta com Rage, usam o gancho para atravessar a
caverna e chegam à área do altar.
[Caverna](evidence/gow2-prometheus-hand-cavern.json).
Após Prometeu, o Reloaded grava The Hand Cavern no slot 9 e o PCSX2 grava
no slot 10 de uma cópia. Em processos novos, ambos leem cada gravação pelo
menu e voltam ao altar. O cartão original e as cópias usadas nas leituras
preservam seus hashes. [Slot 9](evidence/gow2-hand-cavern-card.json) ·
[Slot 10](evidence/gow2-hand-cavern-slot-ten.json).
Dos checkpoints do slot 10, os mesmos comandos levam os dois runtimes à
parede e acionam uma finalização durante a escalada. Em tentativas próprias,
ambos alcançam as estalactites. Cada runtime volta ao altar ao confirmar o
reinício depois de uma derrota. [Escalada e reinício](evidence/gow2-hand-cavern-wall.json).
Em retomadas próprias, PCSX2 e Reloaded cruzam o vão e chegam ao chão sob a
mão do Titã. O Reloaded repete a chegada em processo único, partindo do
checkpoint do teto.
[PCSX2](evidence/gow2-hand-cavern-crossing.json) · [Reloaded](evidence/gow2-hand-cavern-native.json).
No C556, o PCSX2 liberta Pégaso, devolve o controle e chega aos degraus da
saliência. O Reloaded ergue os dedos em etapas próprias.
[Soltura no PCSX2](evidence/gow2-pegasus-release.json).
No runner Metal 2× de `c4ed8b1`, adicionar X ao ataque pelo chão produz
o salto e revela o indicador circular. O ensaio da retomada com L3+R3
mostra o dedo baixado até a última amostra de ambos os braços.
[Salto](evidence/gow2-pegasus-floor-hit.json) · [L3+R3](evidence/gow2-pegasus-rage-chord.json).
O PCSX2 repete o salto acima dos degraus e volta ao ponto baixo na
continuação com e sem X.
[Degraus e borda](evidence/gow2-pegasus-ledge-c586.json).
O C599 chega à plataforma, monta Pégaso com R1 e inicia o segundo voo
no PCSX2. A decolagem acontece tanto em processo único quanto em etapas.
Os estados finais desses replays diferem. A retomada confirma movimento
em direções opostas com o analógico. [C599](evidence/gow2-pegasus-flight-c599.json).
No Reloaded, a CLI do ZIP C590 atualiza uma cópia do perfil C566. Com
as fontes MFIFO de C589, a retomada sem janela na mão do Titã preserva
os ciclos, o estado final, o PCM e as dez capturas de C566.
[C600](evidence/gow2-hand-cavern-metal-refresh-c600.json).
Em 21 replays com esse runner, o C603 demonstra que L3+R3 desativa a Fúria
na descida do polegar. A partir do mesmo checkpoint no chão, o acorde
reativa a Fúria e retrai o dedo durante o ataque. O controle conserva o
dedo baixado. A continuação registra outro dedo retraído e chega sob o
dedo da esquerda pela rota curta. A entrada mais cedo ainda deixa esse
dedo baixado enquanto outro desce à direita. O C604 compila um programa VU1
e reproduz os seis ataques do controle com estado, PCM, ciclos e imagens
iguais. [Progressão](evidence/gow2-pegasus-current-route-c603.json) ·
[VU1](evidence/gow2-pegasus-contact-vu-c604.json).

No C605, o Reloaded em GS/Metal 2× liberta Pégaso, volta a aceitar comandos
e sobe à plataforma. Na mesma aproximação, R1 aciona a montagem e a
decolagem. Os dois extremos do analógico horizontal fazem Pégaso virar em
direções opostas. A rota pelo chão e o voo à direita se repetem em
um único processo do quadro 16.614 ao limite de 20.082, com o mesmo estado
final, ciclos, cartão, seis capturas em comum e PCM do trecho final.
[Segundo voo no Reloaded](evidence/gow2-pegasus-native-flight-c605.json).

No C607, os dois runtimes saem da caverna, respondem à investida com X e
atravessam a cena dos cavaleiros. O tutorial de Typhon's Bane aparece nos
dois. Com L2 pressionado, um pulso de Quadrado reduz a barra de magia nos
dois runtimes. A derrota dos inimigos, o timing entre runtimes e a campanha
completa continuam em validação. [Primeiro disparo](evidence/gow2-pegasus-air-combat-c607.json).

No C609, os dois runtimes acertam a investida, respondem aos avisos de X
no Reloaded e Triângulo no PCSX2, e finalizam o corvo com Círculo. O jogo
exibe o bônus de 25 orbes e devolve o controle de Pégaso. Os tiros
atingem as harpias e a oscilação horizontal do analógico derruba o
primeiro cavaleiro que sobe em Pégaso. O replay preserva os checkpoints
de entrada na luta com os grifos. [C609](evidence/gow2-pegasus-first-wave-c609.json).

No C611, Círculo permite montar no primeiro grifo ferido nos dois runtimes.
Em duas rotas Metal, o jogo pede Triângulo ou Círculo. No PCSX2, a rota do
primeiro grifo pede X. O comando exibido rende 25 orbes e Kratos volta a
Pégaso. O Reloaded vence o segundo grifo por golpes e o PCSX2 por
Triângulo. Ambos derrotam o segundo corvo após Triângulo e pulsos de
Círculo. Os checkpoints preservados abrem a onda seguinte.
[C611](evidence/gow2-pegasus-griffins-c611.json).

O C612 parte desses checkpoints e chega ao altar após o Dark Rider.
Os dois runtimes atravessam a perseguição, respondem aos avisos de cada
execução e recebem o bônus de 25 orbes ao final do combate. X prende
Kratos à parede. Os controles com R1 e sem botão passam pelo aviso e
caem. A escalada termina na varanda de The Temple of Lahkesis. Cada
runtime grava The Cliffs of Lahkesis no slot 10 de sua cópia do cartão.
Os dois leem as duas gravações pelo menu e voltam ao altar em processos
novos. Os cartões de origem e os cartões de entrada das recargas
preservam seus hashes.
[C612](evidence/gow2-island-flight-c612.json).

O C614 parte dos dois carregamentos pelo menu de The Cliffs of Lahkesis.
Com o analógico para a esquerda, Kratos passa do teto à face quebrada da
varanda nos dois runtimes. À direita, ele continua pendurado sob o teto.
Na borda, um pulso de X leva os dois à varanda dos guardiões. O controle
com o mesmo analógico e sem o botão termina na borda. As duas lutas
continuam nos checkpoints finais e os cartões mantêm seus hashes.
[C614](evidence/gow2-lahkesis-walkway-c614.json).

No C615, o Reloaded cruza a varanda até a base da escada depois do combate.
No PCSX2, a sequência termina em derrota. X reinicia no altar, com o
cartão intacto. O checkpoint ainda em combate na referência foi preservado.
[C615](evidence/gow2-lahkesis-guardians-c615.json).

O C627 alcança o pátio dos cães no runner C610 (Metal 2×, mixer PCSX2) e
na referência PCSX2, a partir dos checkpoints de cada runtime. No Metal,
o analógico para cima faz Kratos subir e o controle neutro o mantém na escada.
No PCSX2, as duas tentativas partem da borda com X e avanço iguais. No
quadro 11.837, a de 22 quadros para a esquerda está no pátio e a de 12
está na varanda inferior. Os cartões mantêm seus hashes. [C627](evidence/gow2-lahkesis-ladder-c627.json).

No C628, o runner de entrega `bae1ffe` (Metal 2×, `web-recomp`) carrega
pelo menu o save 10 escrito pelo PCSX2 no cartão da porta 1. A rodada sem
confirmar mantém o save 10 selecionado no menu de arquivos. A retomada v46
chega à varanda dos guardiões. Com o mesmo analógico, Kratos fica suspenso
na borda quando se omite X.
Os replays separados no C610 e no PCSX2 alcançam o salão dos corpos
suspensos. A passagem pelo elevador e a chegada ao pátio no runner de
entrega seguem abertas. [C628](evidence/gow2-lahkesis-release-card-c628.json).

O C629 retoma a luta em `bae1ffe` do mesmo estado v46 em duas rodadas com
o mesmo analógico. A sequência de ataques chega a um combo de dez golpes.
No quadro 6.752, os guardiões ainda aparecem no controle sem ataques. Na
rodada com ataques, eles voltam a aparecer no quadro 6.913 da retomada.
A tentativa chega junto à escada. No último quadro capturado, o 10.382,
Kratos está na varanda inferior. O pátio segue aberto no runner de entrega.
[C629](evidence/gow2-lahkesis-release-guards-c629.json).

No C657, `bae1ffe` em Metal 2× retoma do piso inferior de Lahkesis.
O corpo sobre a placa mantém a primeira grade aberta. A segunda abre
com a manivela e fecha após a liberação. A correção do analógico no corredor leva Kratos ao pátio. O checkpoint 23.673 reabre no pátio.
O PCSX2 mostra outra leva de cães no salão acima. O
comparativo das grades entre os runtimes mantém aceite próprio.
[C657](evidence/gow2-lahkesis-crank-c657.json).

No C658, o PCSX2 chega ao piso inferior no elevador vazio. Kratos abre a
primeira grade ao pisar na placa. A grade fecha ao sair, como no controle
de C657 no Reloaded. [C658](evidence/gow2-lahkesis-reference-c658.json).

No C659, o PCSX2 repete a coleta, a descida com o corpo e a operação das
duas grades observadas no Reloaded. A travessia usa o mesmo roteiro de
analógico de C657. O estado 29.390 reabre no pátio. [C659](evidence/gow2-lahkesis-reference-gates-c659.json).

Do pátio, a mesma sequência de comandos leva os dois runtimes à ponte
levadiça. R1 baixa a ponte e avançar pelo tablado aciona a cinemática.
Após a cena, os checkpoints 35.132 no Reloaded e 40.862 no PCSX2 reabrem
na ponta da ponte. Kratos recua com o analógico e permanece na ponta com
a entrada neutra. [C669](evidence/gow2-lahkesis-bridge-c669.json).

No C670, os dois runtimes voltam à bifurcação. No balcão lateral, R1 abre
o baú do Olho de Górgona e X fecha a mensagem. O controle mantém o baú
fechado. Na passagem que desmorona, dois saltos cruzam o vão. O controle
que conserva só o analógico termina em queda. Após um segundo tramo de
saltos, o jogo chega ao pátio de Cérbero. Os checkpoints 37.414 e 43.150
reabrem no início do combate. A mesma sequência de ataque produz combos
nos dois runtimes. [C670](evidence/gow2-lahkesis-cerberus-c670.json).

No C673, Círculo agarra e arremessa os cães menores nos dois runtimes.
Após a morte, X seleciona o reinício e Kratos volta à ponte. Os mesmos
comandos da rota C670 cruzam de novo a passagem e reabrem a luta. A mesma
aproximação e o R1 abrem o baú verde nos dois runtimes. Os checkpoints
44.217 e 48.628 preservam o combate após recuperar vida e reabrem em
processos novos. O cartão conserva o hash. [C673](evidence/gow2-cerberus-retry-c673.json).

No C674, os dois runtimes abrem o baú azul e completam as três finalizações
de Cérbero. Em cada runtime, alternar o analógico esquerdo durante o
agarrão libera Kratos antes do controle com os mesmos botões. Os dois
checkpoints após a vitória reabrem em processos novos, com os cães menores
ainda ativos e o cartão intacto. Ambos chegam à parede das estátuas.
[C674](evidence/gow2-cerberus-takedown-c674.json).

No C675, o Reloaded quebra a estátua decorativa no fim da parede com
Triângulo. O controle que omite esse golpe mantém a estátua em pé. Depois
da vitória, os dois runtimes derrubam a estátua do nicho que libera o
pedestal. No Reloaded, R1 e o analógico deslocam o pedestal para fora do
nicho. O controle que omite esse R1 conserva o pedestal junto à parede.
Os dois checkpoints reabrem junto ao pedestal com o cartão intacto.
[C675](evidence/gow2-garden-pedestal-c675.json).

No C676, o PCSX2 tira o pedestal do nicho. O controle que omite o segundo
R1 o mantém junto à parede. Os dois runtimes retomam em processos novos
com o bloco deslocado e Kratos respondendo ao controle. O hash do cartão
permanece igual. Subida ao altar, save e carregamento pelo menu seguem em
homologação. [C676](evidence/gow2-pedestal-movement-c676.json).

No C678, os dois runtimes permitem derrotar cães com Círculo e retomar a
rota pelo pátio. O par controlado de cada runtime varia só esses comandos.
As rodadas sem os acionamentos terminam em morte. O reinício volta à
ponte anterior à arena e as retomadas preservam o cartão.
[C678](evidence/gow2-lahkesis-hound-control-c678.json).

No C682, Reloaded e PCSX2 contornam os baús com o pedestal e sobem no bloco
junto à borda de Cérbero. O controle com os mesmos comandos de analógico
mantém Kratos no chão ao omitir os dois saltos. Os checkpoints reabrem com
o cartão intacto.
[C682](evidence/gow2-lahkesis-pedestal-route-c682.json).

No C684, os dois runtimes passam pela borda e gravam no altar do Jardim de
Lahkesis em cópias separadas do cartão. Reloaded e PCSX2 carregam cada
gravação do slot 10 pelo menu original em processos novos. Os controles
sem a confirmação final preservam o cartão byte a byte.
[C684](evidence/gow2-lahkesis-altar-save-c684.json).

No C685, os dois runtimes retomam no altar, descem a parede externa e chegam
às sentinelas no teto pela escada da passarela inferior. Sem o movimento
lateral na parede, Kratos retorna à varanda superior. Com agarrões
antecipados, os dois passam pelas primeiras sentinelas. Os ataques quebram
o arco rachado, e os checkpoints reabrem do outro lado com o cartão intacto.
[C685](evidence/gow2-lahkesis-wall-ceiling-c685.json).

No C686, os dois runtimes retomam antes do arco e passam pela segunda leva.
Com os mesmos botões, manter o analógico neutro ou avançar termina em
queda. Virar mantém Kratos no teto. A sequência seguinte derrota a última
sentinela nos dois runtimes. Os dois atravessam o restante do teto, sobem
pela parede lateral e chegam à parte superior da ponte com um
toque de Cruz. Os checkpoints reabrem ali em processos novos. O cartão
preserva o hash em todos os ensaios.
[C686](evidence/gow2-lahkesis-second-sentries-c686.json).

No C687, os dois runtimes passam pelos cães da ponte com as mesmas
esquivas. Após alcançar a borda com sequências distintas, os dois usam
os mesmos saltos para chegar à passarela dos arqueiros. Um comando
de direção ajusta a aterrissagem no Reloaded. Os checkpoints de
aterrissagem de cada runtime reabrem na passarela. Os dois bloqueiam com
L1, avançam pelo combate e sobem pelos escombros ao terraço superior.
Os checkpoints reabrem no terraço em processos novos. O cartão conserva
o hash.
[C687](evidence/gow2-lahkesis-broken-bridge-c687.json).

No C688, os dois runtimes alcançam o baú de recuperação no terraço.
Segurar R1 libera orbes verdes. O controle com a mesma caminhada
mantém o baú fechado. Os dois chegam com vida recuperada ao corredor
das sentinelas junto ao elevador. As retomadas da descida chegam à sala
da corrente. Os mesmos movimentos acionam a cena da primeira Sirene nos
dois runtimes, com o cartão intacto.
[C688](evidence/gow2-lahkesis-terrace-c688.json).

No C689, os mesmos ataques chegam ao grito da primeira Sirene nos dois
runtimes, com desfoque e aviso do analógico na tela. Em cada runtime,
os ensaios partem do mesmo checkpoint durante o grito e variam só o
analógico esquerdo. Os quadros amostrados mostram mudança no movimento
posterior e volta ao combate também com o analógico em repouso. Após
a morte em cada runtime, Cruz reinicia na entrada da sala da corrente.
As rodadas de controle ficam no menu. A duração do atordoamento e a
vitória no combate seguem em homologação.
[C689](evidence/gow2-lahkesis-sirens-c689.json).

No C690, os dois retomam na entrada e abrem o menu com Start. Segurar
Cruz gasta os 2.750 orbes indicados na tela e libera o nível 2 das
Lâminas de Atena. O saldo e o nível 1 permanecem nas rodadas em repouso.
Os dois voltam à sala, e o golpe liberado por L1 + Círculo acerta a
primeira Sirene. Os dois derrotam a primeira inimiga após sequências
próprias de combate, recolhem orbes e reabrem durante o combate seguinte.
No PCSX2, os dois ensaios a partir do aviso de finalização terminam com
a queda da Sirene. Um deles acrescenta um pulso de Círculo. A vitória
na sala inteira continua em homologação.
[C690](evidence/gow2-lahkesis-siren-takedown-c690.json).

No C691, os dois reabrem o combate e derrotam mais uma Sirene em
sequências próprias. No Reloaded, o mesmo trajeto chega ao baú nas
duas rodadas. Segurar R1 abre o baú, libera orbes verdes e recupera a
vida. A rodada sem R1 mantém o baú fechado. Uma finalização posterior
mostra a parede rachando. O combate continua com duas Sirenes. Em
processos novos, o Reloaded retoma após a rachadura e o PCSX2 retoma
após a segunda queda. A saída da sala segue em homologação.
[C691](evidence/gow2-lahkesis-chain-chamber-c691.json).

No C692, cada runtime chega ao aviso de finalização com seu próprio
trajeto. Em cada par de ensaios, o checkpoint e os movimentos são os
mesmos. Acrescentar Círculo aciona o agarrão e a cena da parede
rachando. As rodadas que omitem Círculo permanecem em combate na arena
durante o intervalo amostrado. Outra finalização abre a passagem no
PCSX2. Kratos atravessa o corredor, chega ao altar e abre com R1 a
confirmação de salvamento. O controle em repouso fica na plataforma.
O ensaio para antes de confirmar o salvamento, com o cartão intacto.
A travessia da saída no Reloaded segue em homologação.
[C692](evidence/gow2-lahkesis-siren-finalizers-c692.json).

No C693, dois ensaios do Reloaded partem do mesmo checkpoint com L1
pressionado. O quadro 99835 é idêntico. Acrescentar movimentos alternados
no analógico esquerdo recupera o controle até o quadro 99958, quando a
outra rodada ainda mostra o atordoamento. No PCSX2, o altar externo altera
11.381 bytes em uma cópia do cartão. A rodada sem confirmação deixa a
cópia intacta. Em processos novos, selecionar o slot 10 carrega
*Pathway to the Steeds* e recoloca Kratos no altar. Manter o slot 9
selecionado carrega *The Hand Cavern*. Os dois carregamentos preservam
o cartão gravado. O Reloaded termina esse ensaio na arena.
[C693](evidence/gow2-lahkesis-pathway-save-c693.json).

No C694, o Reloaded concentra as flechas em uma Sirene até aparecer
o aviso de Círculo. Antes da finalização, as rodadas têm o mesmo
checkpoint, a mesma aproximação e a mesma captura no quadro 100408.
O pulso de Círculo aciona a cena que rompe o painel. O controle mantém
o combate na arena. Kratos cruza o corredor e chega ao altar externo.
Confirmar a sobrescrita altera 11.386 bytes na cópia do cartão. Pelo
menu inicial, processos novos carregam o slot 10 próprio e o gravado
pelo outro runtime no mesmo altar. No PCSX2, orientar o analógico após
a mudança de câmera permite atravessar a corrente até a plataforma de
*The Steeds of Time*. Manter a direção anterior leva Kratos de
volta aos primeiros elos. Em uma rodada contínua de 4.390 quadros, o
PCSX2 repete o destino e o total de ciclos da travessia segmentada. Os
hashes da captura bruta no quadro 107250 diferem.
[C694](evidence/gow2-lahkesis-chain-crossing-c694.json).

No Reloaded, partir da posição preservada no altar, andar à esquerda e
depois avançar alinha Kratos aos primeiros elos. O controle que mantém a
direção após a virada da câmera retorna pelos elos. Ao corrigir a direção,
Kratos passa sob o corcel e chega à plataforma de *The Steeds of Time*.
Os dois runtimes retomam na plataforma em processos novos com os
cartões intactos. No Reloaded, o replay contínuo de 4.303 quadros
iguala os ciclos finais, uma captura bruta compartilhada e o checkpoint
inteiro da travessia segmentada. [C696](evidence/gow2-steeds-platform-c696.json).

No trecho de 495 quadros antes da plataforma, o perfil C697 preserva
ciclos, seis capturas, PCM e cartão. O checkpoint difere nos registradores
MAC e STATUS da VU1. Com a correção C699, o AOT em Metal 2× repete o estado
integral do interpretador nesse trecho, com zero chamadas interpretadas.
[C697](evidence/gow2-steeds-vu-aot-c697.json) · [C699](evidence/vu1-mac-status-c699.json).

O Reloaded com o runner C699 e o PCSX2 sobem a parede dos corcéis,
recuperam a vida no baú verde e exibem o pedido da chave na porta.
Os pulsos de R1 na alavanca baixam a corda nos dois runtimes.
Os checkpoints reabrem no patamar de madeira ao pé da escada, com os
cartões intactos.
[C700](evidence/gow2-steeds-rope-c700.json).

No C701, um ajuste curto à direita e o salto quando a corda ainda está
baixada levam Kratos ao outro corcel. Com a mesma sequência aplicada
368 quadros depois, ele termina no patamar original nos dois runtimes.
Os dois exibem a cena de Teseu, registram dois acertos com as lâminas
e retomam com a luta em andamento. A vitória sobre o chefe segue em
homologação. [C701](evidence/gow2-steeds-theseus-c701.json).

No C702, L3 e R3 ativam a Fúria dos Titãs nos dois runtimes. No Reloaded,
o gesto de cima para baixo pela esquerda libera Kratos do agarrão de
Teseu. No controle com analógico neutro, o indicador persiste no quadro
correspondente. Os dois retomam em guarda, com o cartão intacto.
[C702](evidence/gow2-theseus-duel-c702.json).

No C703, o PCSX2 exibe o semicírculo pelo lado direito. Kratos escapa
e derruba Teseu ao seguir a seta. Os dois runtimes registram acertos com
o arco e voltam à luta pelo menu de derrota. Os cartões permanecem intactos.
[C703](evidence/gow2-theseus-ice-c703.json).

No C706, os contadores chegam a 11 golpes no Reloaded e 12 no PCSX2 em
trechos distintos. Os dois voltam à luta após reiniciar pelo menu de
derrota. A retomada final do PCSX2 usa o checkpoint anterior em combate,
pois a sequência mais longa chega à derrota. A fase do telhado segue em
homologação. [C706](evidence/gow2-theseus-defense-c706.json).

O Reloaded alcança a primeira onda de minotauros. Em outro ensaio, ambos
os runtimes reiniciam o duelo no piso a partir do menu de derrota com a
mesma sequência de controle e reabrem em combate. A fase do telhado no
PCSX2, a vitória e a equivalência de estado e timing seguem abertas.
[Onda de minotauros](evidence/gow2-theseus-minotaurs-c719.json) ·
[Reinício comparado](evidence/gow2-theseus-matched-retry-c720.json).

O mixer padrão mantém as diferenças de roteamento e envelope medidas no
diagnóstico e segue sem reverb. O mixer PCSX2 opt-in reproduz os casos
sintéticos de passagem entre núcleos e reverb. A escuta e a fidelidade DSP
de cada jogo ainda precisam de validação. [Diagnóstico](evidence/spu2-routing.json) ·
[Roteamento e reverb](evidence/spu2-core1-routing.json).

**M4 conclui integração funcional inicial de GoW I.** O checklist acima
continua sendo o critério de homologação por jogo. Fixtures sintéticas e
paradas por limite não demonstram campanha ou semântica PS2 completa.

**GS/Metal + AOT experimental:** Rust/CMake compila os dois jogos com AOT
coerente. C48 verifica loads reais e capturas 2×; em GoW I, cria o slot 3 e
sobrescreve o slot 2. O núcleo original carrega os três e regrava o terceiro;
ambos os runtimes carregam essa gravação pelo menu em novos boots. Um save
point, sem equivalência de estado/timing.
[Interoperabilidade](evidence/gow1-save-slot-interop.json).
O protótipo anterior de GoW II teve qualidade/fluidez aprovadas pelo
usuário em 2×/4×; o build atual ainda exige foco, áudio e transições de janela
antes da adoção. A matriz do caminho normal wgpu e as demais plataformas
mantêm aceite separado. [Build](evidence/gs-metal-build.json),
[C48](evidence/video-timing.json), [saves](evidence/gow1-save-slots.json).

Na atualização de superfície Metal C111, os runners dos dois jogos passaram
pela CLI preservando código gerado e descoberta EE/VU. Em continuações pareadas 2×,
com input igual e controle alterado, estado inteiro, PCM, ciclos e duas
imagens coincidem com os runners anteriores. Cache e cards são preservados;
janela/escuta/FPS e campanha mantêm aceite próprio.
[Regressão da atualização](evidence/metal-surface-games.json).

A revisão EE/ACC vigente regenera o EE dos dois jogos, conservando VU,
descoberta, recursos Metal e cards. Duas sequências por jogo em 2× preservam
PCM, ciclos e duas imagens contra C112, com zero chamadas VU interpretadas.
Os snapshots 27 leem o formato 17; os arquivos antigos não contêm o histórico
oculto de ACC e o leitor o inicializa em zero. Novas continuações diretas e
retomadas igualam o estado inteiro, ciclos e imagens em ambos os jogos.
Não se alega igualdade bruta entre formatos 17/27 nem precisão independente
de PS2. Janela/escuta/FPS e campanhas continuam abertos.
[Aritmética e persistência](evidence/ee-accumulator.json).

O modo direto `build-gs --iso` tem prova com ISO própria no Mac e na CI
Linux x86_64/Lavapipe: descoberta EE/VU, AOT, execução, FIFO e retomada
integral. Linux inclui X11 virtual normal/com aquecimento e áudio dummy;
não comprova GPU/áudio físicos ou desempenho. Os replays curtos 2× dos GoWs
pela importação legada conservam imagens/PCM/ciclos; não validam os jogos
pelo novo modo direto ou no Linux. [Escopo](evidence/native-iso-build.json).

Em uma VM Linux local, a CLI extraída de `c4ed8b1` gera AOT separado
para GoW I e II a partir das ISOs comerciais em leitura. Em Vulkan/Lavapipe,
cada jogo completa 1.500 quadros em 1× e em 2×, com os mesmos ciclos entre
escalas e cache intacto. Gameplay, janela, áudio físico e desempenho
mantêm aceite próprio. [GoWs na VM Linux](evidence/linux-x86-retail-local-vm.json).

O TAR.GZ C595 também compila os dois jogos por `build-gs --iso` em uma
extração nova. Na VM com Vulkan/Lavapipe e áudio dummy, o cache de cada
jogo para no limite de 600 quadros em 1× e 2×. Os ciclos por jogo, os
cartões e os arquivos do cache são preservados. [C606](evidence/linux-x86-current-retail-c606.json).

GoW II/SCUS_974.81 também passou pelo fluxo direto no Mac: descoberta de
12.000 frames até o combate inicial de Rhodes, AOT/registro/verificação,
VU incremental e refresh. Entre os snapshots 3005 e 3030, em 2×, estado
inteiro, PCM, ciclos e duas imagens amostradas
coincidem com o runner importado; VU interpretada cai de 283 para zero.
O controle por comando altera estado, imagens e PCM. Duas aberturas pela CLI
conservam o cache. Escuta, janela/FPS, campanhas e demais alvos mantêm aceite
separado. [Edição, execução e limites](evidence/gow2-native-iso-lifecycle.json).

GoW I/SCUS_973.99 também completa o ciclo direto no Mac, com descoberta de
12.000 frames até o combate no navio. Duas sequências de input em 2× conservam
estado inteiro, PCM, ciclos e duas imagens contra o candidato C76. Capturas
reais ampliam VU AOT; a sequência principal e o controle chegam a zero chamadas
interpretadas, com resultados preservados após refresh e abertura pelo cache.
São comparações entre snapshots; campanha, escuta, janela e FPS mantêm aceite
próprio. [Edição, execução e limites](evidence/gow1-native-iso-lifecycle.json).
O mesmo ciclo também passou pelo pacote GS/Metal extraído em um Mac preparado,
com AOT novo e card persistente preservado. [Consumo Mac](evidence/macos-native-consumer.json).

O fluxo público Windows x86_64/D3D12 passou com ISO própria e WARP, com
ambos os mixers, Win32 com áudio dummy e persistência de estados e SIO2.
Na VM preparada, o ZIP `f96a410` registra GoW I e II a partir das ISOs e
reabre cada cache por 300 quadros em 1× e 2×. GoW II também completa 600
quadros em Win32 com WASAPI virtual e 138 faltas na fila de áudio.
Desempenho e validação com GPU e áudio físicos seguem em aberto.
[Prova da ISO própria](evidence/windows-aot-host.json) ·
[GoW I](evidence/windows-x86-package-f96a410-retail-gow1-vm.json) ·
[GoW II](evidence/windows-x86-package-f96a410-retail-gow2-vm.json) ·
[GoW II em janela](evidence/windows-x86-package-f96a410-retail-gow2-wasapi-completion.json).

O candidato GoW I com VU AOT ampliada conserva as 500 entradas anteriores
e acrescenta sete pelo compilador existente. Nos replays qualificados em 2×,
fallbacks VU1 caem a zero, preservando estado inteiro, PCM, ciclos e imagens
amostradas. Campanhas, desempenho e adoção mantêm aceite próprio.
[Escopo VU](evidence/vu-aot-gow1.json).

A cobertura de GoW II até a entrada da ponte reuniu 628 gravações VU e
705 entradas AOT pelo compilador
existente. A extensão preserva todas as 704 funções anteriores, os 121
arquivos não VU e 13 headers. Uma continuação da escada à ponte do Colosso,
com um snapshot inicial e sem retomadas intermediárias, reduz VU interpretada
de 59 para zero em 2×. Positivo e controle sem R1 conservam estado inteiro,
PCM/WAV, ciclos, imagem e card contra o candidato anterior. A descoberta
original e os recursos Metal permanecem vinculados por hash. Campanhas,
comparação independente e janela/AV/FPS mantêm aceite próprio.
[Palace](evidence/vu-aot-gow2.json) · [Extensão até a ponte](evidence/gow2-eastern-behavior.json).

Na revisão EE atual, o boot pelo menu chega ao combate do piso superior de
Eastern Ramparts em 2×. Salvar o snapshot 25.740 e retomá-lo preserva todos os
45.489.502 bytes do estado final no frame 31.620, ciclos e seis capturas. Um
controle sem o comando de subida altera estado/PCM e as duas capturas posteriores.
O checkpoint histórico mantém sua diferença no flag SU, sem normalização.
Esse crivo de snapshots não homologa timing independente, campanhas ou AV/FPS.
[Retomada e limites](evidence/gow2-ramparts-traversal.json).

A continuação por checkpoints atravessa as vigas e grava o slot 3 vazio no
altar de Eastern Ramparts. Boots novos do executável AOT e do núcleo original
carregam o mesmo card pelo menu e voltam ao altar; Bathhouse/Palace também
continuam carregando no nativo. A rota completa Palace→altar ainda não foi
reproduzida sem snapshots intermediários. Estado/timing independentes,
campanhas e AV/FPS mantêm aceite próprio.
[Save e carregamento](evidence/gow2-eastern-ramparts-save.json).

Após esse load, a mesma receita relativa reproduz escada e corrente no
nativo e na referência; sem movimento, ambos permanecem no altar. O combate
seguido da interação R1/Círculo passa pela grade até a ponte nos dois
executáveis. A diferença de cinco/quatro golpes e o total posterior de
1.849/1.848 orbs permanecem registrados. A memória inicial, inclusive o
estado de um gerador numérico identificado no ELF, já diverge antes do
combate; não se atribui a causa a esse gerador nem se homologa timing.
[Método e limites](evidence/gow2-eastern-behavior.json).

Na comparação da sala dos guardas desde o boot, ambos mostram 5 golpes e
1.849 orbs em amostras da rodada-base. A mesma agenda de combate, após 120
quadros extras antes do menu, resulta em 1.848 orbs no Reloaded e 1.837 no
PCSX2 na última captura. O controle que omite os ataques deixa guardas
visíveis nos dois, com 1.795 orbs. [Escopo](evidence/gow2-guard-menu-wait.json).

Em um boot novo do candidato GS/Metal em 2×, o menu carrega Eastern Ramparts
e a rota atravessa a ponte. Kratos completa a primeira carga da espada.
Após a derrota, o checkpoint do jogo retoma na escadaria depois da ponte.
O núcleo original do PCSX2 também chega à arena e reinicia na mesma
escadaria após a derrota, em replay contínuo do mesmo slot. Em um ensaio
separado a partir da tela de derrota, o controle sem entrada permaneceu
nessa tela. [Comparação](evidence/gow2-pcsx2-arena-restart.json).

Ao continuar o replay desde o boot, a referência volta à arena, atordoa o
Colosso e leva a zero o contador de orbs durante a primeira carga da espada.
As próximas cargas e a vitória na referência mantêm validação própria.
[Primeira carga](evidence/gow2-pcsx2-blade-transfer.json).

Em outra execução contínua desde o slot 3, o PCSX2 abre os baús junto à
grade, enche as barras de vida e magia e atravessa a ponte durante o
colapso até a arena. [Rota com reabastecimento](evidence/gow2-pcsx2-refilled-arena.json).

Com retomadas a partir dessa rota, o PCSX2 atordoa o Colosso e drena os orbs
na primeira carga da espada, com magia disponível. O filme recomposto desde
o boot para no mesmo quadro e ciclo com a mão do Colosso ainda na arena.
A primeira captura comum após a retomada já diverge no trecho de entrada
neutra.
[Comparação](evidence/gow2-pcsx2-refilled-first-charge.json).

O replay ajustado desde o boot leva o contador de orbs a zero com magia
restante, no núcleo original. A execução para no quadro 15.040. O estado
final permite retomar o combate após a carga. [Rota contínua](evidence/gow2-pcsx2-cold-first-charge.json).

As retomadas desse estado chegam à segunda carga. No quadro 17.250,
o ajuste de aproximação exibe `R1 Hold` e inicia a transferência azul.
No quadro 17.580, a barra de magia aparece vazia. A execução contínua
desde o slot 3 chega à mesma transferência e para no quadro 17.610.
O estado final retoma o combate com a magia esvaziada.
[Retomadas](evidence/gow2-pcsx2-second-blade-charge.json) · [Execução contínua](evidence/gow2-pcsx2-cold-second-charge.json).

Na referência, um replay retomado após a segunda carga inicia `R1 Hold`
na tentativa da terceira carga. A onda da pancada interrompe a interação com o
botão mantido. O salto duplo permite voltar ao alcance da espada.
[Comparação de entradas](evidence/gow2-pcsx2-third-charge-window.json).

As retomadas seguintes acertam o flanco, completam a terceira carga e
exibem a confirmação de aquisição da Lâmina do Olimpo no PCSX2. Na rota
contínua, a espada permanece cravada ao atingir o limite de quadros.
A aquisição contínua e a vitória na referência seguem pendentes.
[Terceira carga](evidence/gow2-pcsx2-third-blade-charge.json) · [Rota contínua](evidence/gow2-pcsx2-cold-third-charge.json).

Em PCSX2, as quatro amostras após a primeira emenda diferem entre o boot
contínuo e a retomada com os controles neutros. Carregar o checkpoint no
boot sem filme reproduz as imagens da retomada.
[Controle neutro](evidence/gow2-pcsx2-splice-neutral.json).

Após a aquisição por retomadas, Kratos aciona Círculo e chega ao interior
do Colosso no PCSX2. No controle com os mesmos eixos, ele fica na arena.
[Entrada no interior](evidence/gow2-pcsx2-colossus-interior.json).

As retomadas do interior no PCSX2 passam pelo segundo salto e chegam ao
topo da plataforma próxima à viga azul. O salto duplo leva Kratos ao piso
do outro lado. Um novo processo retoma a caminhada nessa plataforma.
[Salto e subida](evidence/gow2-pcsx2-colossus-platforms.json).
[Viga azul](evidence/gow2-pcsx2-colossus-blue-beam.json).

Na primeira estrutura central, R1 drena a energia e desativa as vigas.
O replay retomado exibe a confirmação do jogo e responde ao analógico.
[Primeiro mecanismo](evidence/gow2-pcsx2-colossus-first-mechanism.json).

As retomadas chegam à plataforma da grade, sobem até a borda esquerda
e usam R1 para desembarcar na passarela superior.
[Grade e passarela](evidence/gow2-pcsx2-colossus-mesh.json).

Da passarela superior, o replay salta para se agarrar à corda, cruza o vão
e usa R1 para pousar no andaime oposto.
[Travessia da corda](evidence/gow2-pcsx2-colossus-rope.json).

Do andaime oposto, as retomadas passam pelos guardas, cruzam a bifurcação
na viga e drenam o segundo mecanismo com R1.
[Segundo mecanismo](evidence/gow2-pcsx2-colossus-second-mechanism.json).

Na volta, Kratos sobe a grade superior e contorna a estrutura pendurado
abaixo da viga energizada. R1 drena o terceiro mecanismo. A sequência termina
ao lado da corda vertical.
[Terceiro mecanismo](evidence/gow2-pcsx2-colossus-third-mechanism.json).

No PCSX2, as retomadas sobem pela corda vertical, passam pelo pêndulo,
desativam o núcleo e saem pela boca do Colosso. A referência volta à arena
de Rhodes e responde ao analógico após nova retomada.
[Fuga e retorno a Rhodes](evidence/gow2-pcsx2-colossus-escape.json).

No PCSX2, novas retomadas passam por Zeus, atravessam Hades e voltam ao
altar de Rhodes. O jogo grava `Return from Hades` no slot 4 vazio. PCSX2
e Reloaded GS/Metal 2× carregam essa gravação pelo menu em processos novos
e voltam ao altar. [Save da referência](evidence/gow2-pcsx2-return-from-hades.json).

Em boot contínuo desde Eastern Ramparts, o candidato derrota o Colosso,
volta de Hades e grava o slot 4 vazio no altar. Um novo boot carrega esse
save pelo menu e retorna ao mesmo altar, no nativo e no núcleo original
PCSX2 2.8.2. [Return from Hades](evidence/gow2-return-from-hades.json).

Do slot 4, o Reloaded vence a ave maior e pousa na caverna do Titã em uma
execução contínua. O PCSX2 chega ao primeiro combate aéreo em boot
contínuo e pousa por retomadas. A tentativa contínua pelo PCSX2 termina
no menu de derrota com a mesma contagem final de quadros e ciclos EE da
rota em trechos. A equivalência de estado e o próximo save continuam abertos.
[Voo de Rhodes](evidence/gow2-rhodes-flight.json).

Na primeira parede de Hades, a cobertura das cópias do GS elimina
as linhas verticais em 2× e 4×. O replay contínuo em 4× preserva
ciclos e PCM. [Evidência GS](evidence/gs-sprite-copy-coverage.json).

O compilador acrescenta três entradas VU usadas na arena, totalizando 631
gravações e 708 funções. As duas rotas comparadas preservam estado inteiro,
PCM, ciclos, imagem e card. [Cobertura VU](evidence/vu-aot-gow2.json).

C77 preserva os replays curtos 2× dos dois jogos e confere save de snapshot
exatamente na parada, com retomada integral igual à execução contínua. É
consistência do mesmo runtime; não acrescenta save point do jogo, campanha
ou aceite de janela/áudio. [Contrato](differential-testing.md#pedidos-de-snapshot-e-encerramento).

**GS + wgpu experimental:** o componente reutiliza o GS do PCSX2 e já
apresenta GoW II pelo host SDL/áudio existente em 1×/2×/4×. O controle GS/Metal
em 2× foi observado como fluido. A avaliação atual do caminho wgpu em 2×
foi considerada a melhor versão até agora, mas ainda apresentou travadas ou
falhas de áudio: 21 faltas em 4.500 frames, com foco nas 78 amostras do host.
Os contadores abrangem carregamento, menus e gameplay. O aceite sustentado
de 2× precede novas medições em 4×. A matriz dos runners vigentes permanece
preservada. [Avaliação e limites](evidence/gs-resource-reuse.json).

As fixtures de apresentação, uploads, blending, AA1, PCRTC e profundidade
passam no conjunto finito; o teste estrito de pontos HW/SW mantém 18 diferenças.
A fixture C35 materializa o clear Metal de ColorClip no gate padrão; seu
controle arquivado conserva as falhas C36. O GS/Metal nativo usa a correção
de divisores [C65](evidence/gs-metal-colorclip-clear.json). Os frames 2× do candidato mantêm os
pixels após as otimizações, mas não são idênticos ao Metal. Isso não homologa
demais cenas, campanha, AV sync prolongado ou outras plataformas.
[Contratos, comparação e limites](evidence/gs-wgpu-host.json).

A biblioteca experimental completa replays próprios de GoW I (3.000 frames)
e II (2.700), em 2×/1024×896. Digests dos comandos e registradores GS
coincidem com o controle Metal; retornos FIFO não foram exercitados.
Amostragem a cada 100 frames cobre 30 imagens de GoW I e 27 de GoW II.
C40 reduz o delta máximo por canal de GoW I de 35 para 2 ao conservar as
coordenadas de expansão de linhas AA1. GoW II mantém as 27 capturas anteriores,
com delta máximo 3. Nenhuma amostra tem delta maior que 5; diferenças residuais
e cobertura completa permanecem abertas. Essas capturas headless não homologam
áudio ou FPS com janela. [Resultados e limites](evidence/gs-wgpu-aa1-coordinates.json).

A sessão pública GS/AOT C41 conserva as 57 capturas 2× e os comandos desses replays. Seus snapshots usam Freeze v9 limitado; uma leitura FIFO pendente é recusada. O build normal e a matriz acima seguem separados. [Contrato original](evidence/gs-wgpu-aot-session.json).

C42 compila o host experimental dos dois jogos a partir das fontes, importando
seu AOT existente. Replays 2× preservam as mesmas 57 capturas e comandos GS.
Isso verifica o build e a integração amostrada; não acrescenta aceite de
FPS/áudio, restore ou plataformas. [Build e limites](evidence/gs-wgpu-aot-build.json).

C43 corrige a quantização de alfa dos clears; C44 conserva dimensões nativas,
MRU e idade. O envelope GS2 não inclui pixels físicos dos targets. Seus
históricos ampliados e o primeiro frame após load conservam diferenças,
inclusive no controle com o Metal original. Esses limites continuam válidos
para GS/wgpu e arquivos legados; não descrevem o novo GS/Metal GS3.
[C43](evidence/gs-rta-clear.json) · [C44](evidence/gs-target-history.json) ·
[Controle original](evidence/gs-state-reference.json).

C56 acrescenta cor, profundidade/stencil, cache, épocas, transferências e GIF
no envelope GS/Metal GS3. Nos intervalos 2× dos dois jogos, 61/61 imagens
pós-load, snapshot final inteiro, ciclos e PCM coincidem com a execução
contínua. O primeiro frame está incluído; controle de input altera 28/29
imagens. São trechos finitos no mesmo runtime, sem aceite de campanha,
timing independente, escuta, janela ou FPS sustentado.
[Evidência C56](evidence/gs-metal-target-state.json).

C57 conserva também os vértices/cursores pendentes no GS4 e repete os
61 frames pós-load, estado e PCM dos dois jogos em 2×. C66 complementa o
transporte com coerência de cache e passa no conjunto estrito de Flush.
As retomadas atuais C66 também conservam 61/61 imagens, estado final inteiro,
ciclos e PCM em processos novos; mudança de input altera 28/29 imagens,
estado e áudio. É um teste de snapshot no mesmo runtime, sem novo save point,
fidelidade independente ou aceite de campanha, janela e FPS.
[C66](evidence/gs-target-coherence.json) · [Escopo C57](evidence/gs-primitive-state.json).

O pacote C60/GS4 atualiza o runtime reutilizando AOT dos dois jogos e
preservando cards/artefatos anteriores. No mesmo runner C60, as retomadas
em 2× conservam as 61 imagens pós-load, estado final inteiro, ciclos e PCM.
Os replays C59/C60 mantêm imagens/WAV/ciclos; os estados brutos diferem em
onze bytes de padding Thread por jogo, com os demais bytes iguais. É uma
qualificação finita no mesmo Mac preparado, sem novo aceite de campanha,
timing independente, janela ou FPS. [Pacote/atualização](evidence/macos-c60-update.json).

C59 corrige flags de interrupção/MARK no decoder compartilhado, com seis
observações publicadas de console e controles de estado/papéis. Não muda
o código dos jogos ou o formato de saves. Replays GS/Metal com DSP original,
em 2×/3.001 frames, preservam dez capturas e WAV por jogo. Estado bruto difere
em MRK/padding; impacto visual específico, FIFO e timing continuam abertos. [Escopo](evidence/vif-interrupts.json).

O diagnóstico VIF ampliado mantém diferenças em formatos/preenchimento,
  incluindo campos documentados como indeterminados. A matriz não foi
  normalizada, e as candidatas privadas não foram adotadas. Isso mantém
  aberto o critério de semântica VIF; não foi atribuído um defeito visual
  dos jogos a essas diferenças. [Escopo](evidence/vif-formats.json).

O [oráculo EE](evidence/ee-differential.json) compara uma fixture própria
de 52 casos com os dois modos EE do PCSX2 2.8.2. Os 896 bytes coincidem com
o AOT nativo; estados e timing dos jogos mantêm validação independente aberta.

A captura por instrução verifica GPR/FPR/HI/LO/SA e RAM própria antes/depois
de um store. Em GoW I, oito observações consecutivas de TIMER0/vblank por
runtime incluem wrap, mas partem de checkpoints distintos e não coincidem
em registradores/RAM. O mesmo PC não homologa estado completo ou timing.
[Escopo](evidence/ee-pc-alignment.json).

Duas rotinas matemáticas de GoW I foram comparadas com a mesma entrada
capturada. Uma coincide integralmente nos 171 campos e nos 32 MiB; a outra
mantém 13 campos/oito bytes distintos, isolados em modelos SQRT diferentes.
Não há expectativa independente de console para esses novos operandos.
A tradução AOT normal foi preservada. [Escopo](evidence/gow1-leaf-state.json).

C22 acrescenta [77 casos de controle FPU](evidence/fpu-control.json) baseados
em observações de hardware publicadas por terceiros. Isso cobre transferências
CFC1/CTC1, sem certificar exceções aritméticas ou fidelidade completa da FPU.

C23 valida [um conjunto finito de DIV.S](evidence/fpu-div.json), incluindo
valores extremos, flags e aliases de destino. C24 acrescenta
[46 casos SQRT.S](evidence/fpu-sqrt.json) e valida o upgrade/rollback do cache AOT.
C25 verifica [47 casos de flags RSQRT.S](evidence/fpu-rsqrt-flags.json).
C45 integra o PS2Float original no resultado numérico de novos builds/refreshes:
os 125 slots/2.064 bytes passam, com o controle anterior de 14 diferenças.
O receipt associa AOT e headers após sucesso; importação GS exige esse vínculo.

Os replays privados C45 em 2× preservam 30 imagens de GoW I e 27 de GoW II,
além dos comandos GS. Os snapshots diferem em 51/77 bytes, incluindo 40/64
de RAM EE: não há equivalência de estado inteiro. Runners normais, cards e
candidata gráfica anterior permanecem preservados. Isso verifica integração
finita, sem homologar precisão completa, timing, FPS/áudio ou campanha.
[Evidência C45](evidence/fpu-rsqrt-runtime.json).

C47 reutiliza a mesma unidade numérica para DIV.S/SQRT.S EE em novos builds
e refreshes. O gate de 359 casos/380 valores passa integralmente, contra 77
casos/81 valores divergentes na base. Inclui 21 sequências SQRT→DIV reais;
flags e VU preservam seus contratos. É validação finita por observações de
terceiros; progressão, timing e desempenho dos jogos exigem evidência própria.
[Escopo C47](evidence/ee-divunit-results.json).

Com a mesma entrada original, uma rotina de cada jogo coincide em todos os
registradores capturados e na RAM; uma segunda rotina por título mantém
divergências numéricas estritas. São comparações locais, sem aceite global
de estado, física ou timing.
[GoW I](evidence/gow1-leaf-state.json) · [GoW II](evidence/gow2-leaf-state.json).

No replay privado C47, a segunda Hydra e a transição ao trecho submerso
foram revalidadas desde um checkpoint. O core original PCSX2 alcança a mesma
área com seu input gravado. Os pontos de partida e frames são distintos:
trata-se de progressão qualitativa, com estado e timing ainda abertos.
[Revalidação e limite de cadência](evidence/gow1-hydra-c47.json).

Os snapshots normais C47/v7 foram conferidos por execução contínua e retomada
em trechos de 1.200 frames por jogo: arquivos finais inteiros, ciclos e dez
capturas pós-corte coincidem. Um controle de input detecta diferenças reais.
É consistência interna finita; a comparação independente com PS2 e o estado
GS experimental mantêm aceite próprio. [Método e limites](evidence/game-state-roundtrip.json).

C46 verifica 570 casos VIF e 164.224 bytes contra observações publicadas,
mais 84 contratos próprios de estado/formato. A base diverge em 58 casos.
Esse gate cobre transferência por DMA normal e registradores, com assinaturas
STCYCL da primeira lane. Preenchimento sem máscara, consumo parcial, chain/IRQ,
concorrência e timing permanecem abertos.
A telemetria desses trechos registra zero transferências de preenchimento
entre 31.189.204 comandos UNPACK.
Replays privados 2× preservam as 57 imagens e os comandos GS. CPU EE, RAM
e scratchpad coincidem com os snapshots C45; outras seções diferem em 11/14
bytes, sem atribuição por campo. Isso não estabelece equivalência completa
de estado ou aceitação de janela/áudio.
[Evidência e limites C46](evidence/vif-differential.json).

C49 confere 80 leituras de registradores VIF em UNPACK parcial contra o
núcleo original e elimina 48 diferenças de NUM, preservando os 570 casos
anteriores e 156 controles próprios. Boots GS/Metal de 600 frames em 2×
passam nos dois jogos; efeitos em gameplay, visibilidade parcial de memória
VU e timing continuam abertos. [Escopo](evidence/vif-partial-num.json).

A continuação V4_32 acrescenta 160 observações de registradores/ROW/memória,
iguais em 46.144 bytes com os dois modos EE originais. O histórico do oráculo
sob reset abortado permanece separado; esse gate não altera o runtime nem
homologa visibilidade física, timing ou gameplay. [Escopo](evidence/vif-stream.json).

O gate CLIP acrescenta 28 leituras VU0 publicadas e projeções VU1 nos caminhos
AOT/rápido/exato. Os 9.280 bytes coincidem, com controles de registro e
seleção. FCGET observa 12 bits; esse resultado não homologa estados, timing
ou jogos completos. [Escopo VU](evidence/vu-clip.json).

O teste de latência de Q confere 321 vetores de VU0 publicados, projeções
VU1 e controles de entrada. As sequências reproduzem as leituras antes e
depois de `WAITQ`. Flags de exceção, estado completo e timing dos jogos
continuam abertos. [C190](evidence/vu-fdiv-delay.json).

Treze operações EFU da VU1 passam 208 leituras publicadas em AOT e nos
dois intérpretes, incluindo 48 leituras de arctangente e 16 de `EEXP`.
Os operandos e a leitura após `WAITP` são fixados pela referência.
[C239](evidence/vu-efu-exp.json).

Sete sequências próprias verificam a visibilidade de P diante de
`WAITP`, do limite de `ESQRT`, de um salto e de `MSCNT`.
A referência de timing é PCSX2 com microVU1. A latência em console
físico e a progressão dos jogos têm critérios próprios.
[C234](evidence/vu-p-timing.json).

Os dois replays Metal 2× do slot 4 preservam ciclos, PCM e cartões nessa
revisão. O controle isolado de ERLENG reproduz os snapshots e as capturas
do C191. A comparação dos jogos permanece limitada a esses replays.
[C192](evidence/vu-efu-vector.json).

No replay GoW I 1× de 14.100 frames, o controle atual e C45/C46 mantêm as
117 capturas iguais; frame final e ciclos coincidem. Diferem 33 bytes: um em FPR7 e
32 em RAM EE. O executável histórico reproduz a vitória na Hydra; o controle
atual ainda mostra a Hydra ativa na última captura comparada (frame 65.280). A primeira revisão
curta testada divergente é C23, sem causa completa atribuída. A classificação
exige referência independente; isso não comprova incapacidade de progredir
nem autoriza reverter correções para satisfazer um roteiro antigo.
[Estados, mídia e fronteira](evidence/gow1-precision-replay.json).

Escala opt-in 1–8×: componentes passaram no Metal em todas as escalas;
capturas de cenas após load real dos dois jogos conferidas em 2×/3× e em
4096×3584 a 8×. **Acima de 1× é experimental.** C34 corrige o bilinear de fontes renderizadas
elegíveis. C164 verifica identidade de amostragem pontual UV/STQ e perspectiva STQ
sintéticas em 2–8×. [Amostragem](evidence/gs-point-triangle.json). GoW II no trecho
do banho em 2× mediu 47,9/47,8 FPS com falhas de áudio no C34; a meta de
60 FPS não foi atendida. [Condições e limites](performance.md#custo-da-filtragem-ampliada-c34).
Dimensões e igualdade na grade nativa
não certificam fidelidade ampliada. Desempenho sustentado, apresentação UHD,
múltiplos monitores e execução Linux/Windows permanecem abertos.
[Evidência C26 e controles](evidence/internal-resolution.json).

Evidência selecionada: [GoW I](evidence/gow1-shared-runtime.json),
[progressão GoW I e fronteira atual](evidence/gow1-progression.json),
[replay nativo das vigas](evidence/gow1-beam-replay.json),
[replay nativo do convés](evidence/gow1-deck-replay.json),
[segunda Hydra e controle independente](evidence/gow1-second-hydra.json),
[saves GoW I](evidence/gow1-save-cycle.json),
[interoperabilidade GoW I](evidence/gow1-save-interop.json),
[controle qualitativo no PCSX2](evidence/gow1-reference-control.json),
[GoW II/saves](evidence/gow2-save-cycle.json), [apresentação](evidence/gs-vsync.json).
Método: [testes diferenciais](differential-testing.md).
Próximos fechamentos: [plano](master-plan.md).
O [candidato macOS](distribution.md) distribui o framework; assinatura ad hoc
e testes sintéticos de instalação não certificam distribuição ou jogos.

GoW I: fullscreen nativo macOS com ⌃⌘F: entrada e saída confirmadas pelo usuário.
Esse ciclo não certifica uso prolongado, múltiplos monitores ou AV sync.
[Evidência](evidence/macos-fullscreen.json).

[C20: disponibilidade AppKit, controles e limites](evidence/presentation-lifecycle.json).

C48 verifica cadência estável em seis modos CRT contra o núcleo original e
restauração de seus eventos em fixtures próprias. Não altera clocks nem código
dos jogos e não fecha timing/AV sync ou a matriz por jogo.
[Escopo](evidence/video-timing.json).

## Bancada de generalização

A [M8](master-plan.md#m8--generalização) usa esta bancada.
Todos os candidatos abaixo estão **sem teste neste projeto**. A ordem é uma
recomendação de engenharia para diversificar mecanismos; GoW I/II continuam
na regressão. Os relatos do PCSX2 orientam cenários e investigação, sem
estabelecer que o problema ainda exista na revisão atual ou em nosso runtime.

| Ordem proposta | Jogo | Mecanismo e cenário inicial |
|---|---|---|
| 1 | Jak and Daxter | VIF e interação EE/VU: coletar orbs nos locais associados ao [relato de comandos VIF](https://github.com/PCSX2/pcsx2/issues/4759). Acrescentar movimento, salto e colisões no mesmo percurso. |
| 2 | Gran Turismo 4 — PAL, SCES_517.19 para o caso citado | Carregamento, cadência e GS: corrida/replay e frenagem na licença B-2. [Relato de sombras/luzes](https://github.com/PCSX2/pcsx2/issues/13921); o autor deixou de reproduzi-lo em gameplay numa revisão posterior, mantendo a diferença no dump. |
| 3 | Metal Gear Solid 3 | GS/channel shuffle e pós-processamento, [documentados pela equipe PCSX2](https://github.com/PCSX2/pcsx2/discussions/4109). Comparar cenas com os efeitos ativos, transições e HUD em 1× antes de ampliar a resolução. |
| 4 | Shadow of the Colossus — SCUS_974.72 para o caso citado | FPU, movimento e efeitos GS. O [relato sobre deriva ao carregar um ataque](https://github.com/PCSX2/pcsx2/issues/11528) inclui vídeo de hardware indicando comportamento original; esse movimento deve ser preservado quando confirmado. |

Para cada título, registrar a edição/ISO e as cenas antes do teste; partir
sem AOT prévio, construir pela CLI e alcançar gameplay. Conferir imagem,
áudio/AV sync, comandos e comportamento, salvar/carregar pelo menu e reabrir
pelo cache com o mesmo card. Esse é o contrato completo aplicado a cada
jogo; os cenários da tabela acrescentam cobertura específica de mecanismos.
Comparar movimento, colisões, câmera, IA e animação, além de imagem e som.
Registrar cadência original, FPS e velocidade de execução separadamente:
um jogo PAL ou com lógica de 30 FPS não recebe uma meta universal de 60 FPS.

Corrigir divergências no componente comum e repetir a regressão dos jogos
anteriores. Um resultado inesperado exige referência independente antes de
alterar a implementação: o comportamento original pode incluir limitações
visuais, oscilações de FPS e particularidades de física.
