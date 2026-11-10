# Compatibilidade observada

**Português (Brasil)** · [English](en/compatibility.md)

Sessões de 2026-11-04 a 10, macOS 27.0–27.2 ARM64, Clang 21, Rust 1.99.1.
Estado conferido em 10/11; registro cronológico, com a validação M3 em
[progressão e saves](gow2-m3.md).
[Checklist do plano mestre](master-plan.md).

| Critério | Fixture própria | God of War II | God of War I |
|---|---|---|---|
| 1. Build concluído | Testado | Compilado com SCUS_974.81 | Compilado com SCUS_973.99 na base PS2 Web Recomp |
| 2. Executável ARM64 | Cabeçalho Mach-O conferido | Mach-O ARM64 conferido | Mach-O ARM64 do jogo conferido |
| 3. Processo inicializado | Executado e encerrado | Executado com SDL2/wgpu/Metal no Apple M4 | 9.001 frames em Metal, parada pelo limite |
| 4. Menu funcional | Não se aplica | Seleção e início da introdução executados | New Game selecionado e cinematic inicial executada |
| 5. Gameplay funcional | Não se aplica | Dois encontros concluídos; saves no banho/Palácio; puzzle, elevador e cinematic até a entrada das vigas de Eastern Ramparts | Gameplay inicial no navio, com Kratos, inimigos e HUD |
| 6. Renderização correta | AA1, composição PCRTC e 4.096 valores RGBA por sampler CPU/Metal | Tutorial 1× comparado após a composição; diferenças residuais e replay completo pendentes | Não validada |
| 7. Áudio funcional | Mixer com sanitizer; ring concorrente e SDL dummy testados | Stereo 48 kHz; dez minutos no banho sem falta de PCM; usuário confirmou cinematics/tela limpas em sessão separada com 9.414.912 frames PCM consumidos sem falta; cobertura e sincronismo completos pendentes | Não validado |
| 8. Input funcional | Dezoito casos teclado/gamepad e vinte de scripts até bytes SIO2 | Ataques e respostas observados; C14/C17 aplicados; controle substituto pendente | Não validado |
| 9. Saves funcionais | Oito casos SIO2/filesystem: persistência, reabertura, falhas e encerramento | Ciclos reais no banho e em Rhodes Palace passaram; sobrescrita e interoperabilidade com o PCSX2 existente no banho passaram; demais pontos pendentes | Não validado |
| 10. Timing preservado | Sem alteração intencional; falta referência diferencial | Não validado | Não validado |
| 11. Campanha completa | Não se aplica | Não validada | Não validada |

GoW I agora usa PS2 Web Recomp → wgpu → Metal, por decisão do usuário.
Build/arquitetura e gameplay inicial não certificam gameplay completo ou campanha.
O diagnóstico EGL/GLSL pertence à outra referência e foi retirado do caminho
de integração. [M4 e evidência histórica](gow1-m4.md).

O teste sintético confere stores em RAM para delay slot, anulação de
branch-likely, 64 bits, FPU, LQ/SQ de 128 bits e não retorno de Exit. Os testes
VU upstream passam em código ARM64 nativo e Wasm. Isso não comprova todas as
instruções R5900, exceções, NaNs/denormals, alinhamento ou comportamento VU
completo. O replay de input maior terminou no PCSX2, sem comparação final ou alinhamento numérico. A referência AA1 executa
funções SW PCSX2 inalteradas num processo separado, com entradas sintéticas.

O runner com SDL2 e wgpu-native executou a introdução e a primeira arena
com Metal (`[gpu] Apple M4 ()`). Capturas privadas mostram ataques, contador
de hits, sangue e orbes. O usuário também confirmou gameplay na janela.
Isso não demonstra fidelidade de todos os efeitos ou de outras cenas.

Performance inicial: o usuário observou 15 FPS com captura de frames (o
upstream desativa workers nesse modo), depois 20 FPS sem captura e com
workers. Um trecho de 1.800 frames levou 89,34 s de parede, incluindo
inicialização e amostragem de CPU. O perfil apontou o worker VU no
interpretador; foram capturados 424 programas VU ausentes da cobertura
inicial. Após compilação incremental, o usuário informou 60 FPS e áudio
aparentemente bom. O mesmo trecho levou 32,49 s (média de 55,40 frames/s
incluindo inicialização e carga de snapshot, sem amostragem de CPU). Não
houve novos misses VU registrados nesses 1.800 frames. O teste anterior
tinha amostragem de CPU; trata-se de uma comparação de duas execuções,
não de um benchmark estatístico nem de tempo GPU medido.
O FPS informado pelo usuário vem do mostrador de apresentação da janela;
um contador independente dos quadros internos do jogo ainda está pendente.
Nenhum clock, física ou lógica de combate foi alterado.

Evidências: `evidence/gow2-source.json`, `evidence/gow2-audio-signal.json`
e `evidence/gow2-performance-{before,after}.json`. Em teste separado de
300 frames, `PS2_VU_CHECK` comparou pelo menos 152.100 chamadas amostradas
com o interpretador upstream, com zero divergências reportadas. Essa
referência compartilha o runtime e não equivale a comparação com hardware
PS2 ou PCSX2. Resultado em `evidence/gow2-vu-check.json`; resumo funcional
em `evidence/gow2-functional.json`. Capturas, áudio, snapshots e código
derivado permanecem em `.work/`.

Reconhecimento por BOOT2: GoW II possui IDs candidatos no manifest; GoW I
reconhece `SCUS_973.99` da configuração KIexster. A lista de hashes de revisões
validadas está vazia. `inspect` informa `fingerprinted-unverified`; build/run
continuam experimentais. Não foram importados hashes ou benchmarks de terceiros.

## Avaliação posterior de imagem e áudio

O usuário confirmou dificuldade de leitura do tutorial. A recaptura interna
mostra o Quadrado com contorno fraco/incompleto; o atlas decodificado da fonte
tem glifos definidos, e o símbolo usa geometria separada. Em captura equivalente,
2× melhora ambos. O teste 2× de combate teve queda de desempenho, fila SDL
a 0 ms e distorção ouvida pelo usuário; a escala padrão permanece em 1×.
A causa exata do resultado em 1× ainda exige referência PS2/PCSX2 alinhada.

O áudio da arena foi considerado aparentemente bom no teste anterior em 1×;
nas cinematics o usuário relata estalos. O produto do volume master não
estourou em 7.917.248 frames PCM da introdução. Sete programas VU adicionais
foram capturados e validados, sem incorporação ao build. Isso não identifica
a causa completa dos estalos. Metadados: `evidence/gow2-quality-review.json`.

4K é alvo solicitado para GoW I/II. A renderização interna 4K em tempo real
ainda não foi implementada/validada; o backend atual limita a escala a 3×.

## Histórico do protótipo do tutorial em 1×

O build padrão recebeu a adaptação AA1 documentada em [gs-aa1.md](gs-aa1.md).
O Quadrado e o Triângulo têm contorno completo no mesmo frame de 512×448,
sem mudança da fonte texturizada. Quinze casos sintéticos passaram em CPU
e Metal. Na primeira comparação de 600 frames sem instrumentação, ambos
executaram aproximadamente 60 frames/s. Rodadas posteriores oscilaram
também no anterior imutável; não demonstram 60 FPS sustentados em todas as
condições. Esse protótipo conservava o shader comum original. Foi substituído
pelo AA1 geral; os dois shaders agora recebem correções de interpolação/fog.

A cinematic continua com quedas breves e filas SDL vazias no trecho medido;
a causa dos estalos permanece em investigação. O áudio do jogo, o timing e
a fidelidade visual completa ainda não estão certificados. Dados em
`evidence/gow2-gs-aa1.json`.

A falha de notificação da fila GS no macOS foi reproduzida e corrigida;
dezoito casos de wake/timeout passaram. Isso não comprova o fim dos estalos.
Analógico direito e L3/R3 do teclado passaram em dezesseis casos com leitura
SIO2 real; o uso interativo durante a campanha permanece pendente.
Ver [gs-queue.md](gs-queue.md) e [input.md](input.md).

## AA1 geral e transporte de áudio

A pesquisa das 28 referências e a validação independente estão em
[aa1-audio-research.md](aa1-audio-research.md). Alpha, Z e RGB plano exatos
na matriz; RGB Gouraud admite um nível. Amostras da grade nativa passaram
também em 1.800 desenhos por escala 2× e 3×. Isso não certifica todas as
amostras ampliadas, texturas, efeitos ou desempenho em jogo.
O mixer usa intermediários largos e o callback aplica rampas apenas em
transições, preservando PCM estável. Resultados atuais:
`evidence/aa1-audio-validation.json`. Um trecho confirmado de cinematic,
frames 6.000→7.800, completou 30 segundos sem falta de PCM e com mediana
de apresentação 59,9/s. Todos os 1.440.032 frames estéreo foram consumidos.
No combate ainda foram observadas faltas de PCM e oscilações. Sem prova de
campanha, escuta de todo o filme ou áudio perfeito.

## Cadência nativa após separar UI e GS

O runner atual usa GS/Metal num consumidor independente da UI no macOS e
conserva a superfície após Timeout/Occluded. Em duas comparações curtas
de minimizar/restaurar, mesmo executável/cena/900 frames e ordem inversa,
o caminho com GS na UI registrou duas faltas de PCM em cada rodada; o worker,
zero em ambas. A mediana do contador GS ficou próxima de 60/s nos dois
caminhos, mas os mínimos melhoraram. Esse contador inclui comandos de
apresentação consumidos com janela oculta, não imagens únicas do jogo.

No runner de validação de cadência `08a9bc7bbe3a96bcc39ad92acda134df8c37cea956fe74f1b0c5d4f37fd4cd7a`,
os trechos finais de combate (900 frames) e cinematic (1.800 frames) tiveram
zero faltas de PCM, sem profiler/captura. A imagem interna 1× do tutorial
permaneceu byte a byte igual à anterior. Probe SDL privado validou dois
redimensionamentos e saída por `window closed`; botão físico e fullscreen
permanecem sem teste. Não certifica áudio perfeito, sincronismo ou campanha.
O refresh preservou tamanho/mtime das 157 fontes e 157 objetos do jogo,
reutilizando AOT; não havia memory card real para conferir conteúdo.
Método, diagnósticos ainda pendentes e testes sintéticos:
[native-cadence.md](native-cadence.md), `evidence/native-cadence.json`.

## Persistência de cards C12

Runner atual:
`0043705b1faacbfa422b9f45fe78e545cb7b3256d93d8a7ea7a9a1f12a785ba4`.
Oito casos SIO2/filesystem passaram, com seis regressões reproduzidas na base.
Uma nova rodada de combate de 1.800 frames consumiu todos os 1.440.000 frames
estéreo sem falta de PCM. O save point real continua pendente; dados e limites
em [memory-cards.md](memory-cards.md).

## Experimento de fontes e apresentação C13

Runner experimental, retirado do uso após a avaliação do usuário:
`1c7d632f388c29f4d5305f741e8f34295cf67f328009d2a6b6b99892b32223a1`.
Apresentação bilinear suave em HiDPI, com raster 1× preservado. Sete casos
contra sampler do hardware e replay de quatro campos no PCSX2 SW concluídos;
não equivalem a fidelidade completa do GS. O usuário confirmou áudio limpo
nos dois trechos de combate anteriores e som aparentemente correto na sessão
livre. [Método, números e limites](font-presentation.md).

O executável em uso voltou ao C12 acima. Em 6/11, a aplicação C13 foi retirada
do fonte e o staging passou a restaurar o blit original também sobre versões
antigas. Regressão e suíte sintética completa Metal passaram. O refresh de
GoW II encontrou Ninja local ausente e restaurou o executável anterior, sem
mudar receipt, 157 fontes/objetos EE/VU ou saves. Nova aplicação no runner
fica pendente; [evidência](evidence/presentation-withdrawal.json).

## Diagnóstico posterior do controle físico

O DualShock 4 segue parcialmente funcional. A captura IOKit independente
recebeu 11.699 relatórios Bluetooth e, em outro teste, 37.969 relatórios USB
de 64 bytes. Entradas de referência responderam; os quatro botões frontais
permaneceram em zero nos dois transportes nesses testes iniciais. USB de dados
confirmado no host. Posteriormente, o usuário relatou os quatro frontais
funcionando com pontes individuais orientadas entre 9 (GND) e 11/12/13/14.
O painel confirmou os quatro em SDL e SIO2. Isso valida essas entradas sob
ponte e aponta para película/contato, retorno comum ou assentamento, sem
identificar a peça defeituosa. Input físico normal completo, comparação em
outro aparelho e reparo continuam pendentes. Dados:
`evidence/controller-input-diagnostic.json`.

## Atualização PCRTC C15 — 6/11

O retry de refresh passou e `verify gow2` conferiu o runner
`59414ee8ddfb2e2e1f177db974b0028811d7d3540906dd211caf686c58cb1c60`.
C14 e composição dos dois circuitos C15 estão aplicados, com blit original.
Os 157 pares EE/VU mantiveram tamanho/mtime; saves continuavam vazios.
O mesmo tutorial foi recapturado em 512×448, agora com a mistura solicitada
pelo jogo. 31 casos CPU e 547 CPU/Metal em cada escala 1×/2×/3× passaram.
Um par de combate sem captura manteve a mesma mediana do contador e zero
faltas de PCM com áudio dummy. Referência final da cena, escuta/sincronismo,
save points e campanha continuam pendentes. [Método](gs-pcrtc.md).

## Precisão de texturas C16 — 7/11

Runner atual: `bf746e208d1331522c3b0c805e13f9cd8b404593b9302ae1d860ed0cf1ddbf32`.
Refresh e `verify gow2` passaram; 157 pares EE/VU e saves foram preservados.
Pesos de quatro bits e truncamento por eixo corrigem os samplers existentes
CPU/GS/AA1. A referência usa o PCSX2 v2.8.2 já instalado, em processo separado:
4.096 valores RGBA UV/STQ próprios, exatos em pontos e interiores AA1.
Metal foi conferido em 1×/2×/3×; o teste do jogo continua em 1×.

No mesmo tutorial pós-composição, o erro médio das letras caiu de 1,536
para 0,119 nível por canal. A recaptura canônica coincide com o candidato;
24 dos 19.344 pixels do recorte ainda diferem acima de dois níveis.
Automático e Off coincidiram nesse quadro estático; movimento, FFMD=1,
GS completo, escuta prolongada, save point e campanha seguem pendentes.
[Método e limites](gs-texture-filter.md).

## Composição de input C17 — estado em 8/11

Runner atual: `faebdb848f01e9dcc970c321ea32f65c05c195285157f5996474ab4aa8234be0`.
Scripts compõem direções do analógico esquerdo e eixos explícitos; a entrada
ao vivo é liberada depois do último evento. Vinte verificações de parser,
aplicação e SIO2 passaram; treze divergiram na base. Check normal/nativo,
integração Metal completa, refresh e verificação do jogo passaram em 7/11.
Os 157 pares EE/VU e os saves foram preservados.

A navegação pelo Colosso foi retomada com card privado, ainda sem save
gravado. O ciclo real de save point e o controle físico substituto continuam
pendentes; C17 não os certifica. [Método](input.md).

## Apresentação C18 — 10/11/2026

O usuário confirmou que a linha horizontal na abertura de GoW I sumiu após
sincronizar a apresentação. O controle de 1.200 frames consumiu todo o PCM
sem faltas; escuta prolongada, sincronismo AV e áudio completo de GoW I
continuam pendentes. Oito imagens internas e ciclos coincidiram antes/depois.
Isso valida esse defeito de apresentação, não toda a renderização. M4 fecha
somente integração funcional inicial. [C18 e limites](gs-vsync.md).
