# Verificação nativa — macOS ARM64

**Português (Brasil)** · [English](en/RUNTIME_NOTES.md)

PS2 Reloaded está na fase CLI. Testes Wine/Win32 ou a GUI do template não
validam esta plataforma. Sessão: Apple M4, macOS 27.0, 5/11/2026.
As atualizações datadas abaixo identificam o runner de cada resultado.

## God of War II SCUS_974.81

Runner: `08a9bc7bbe3a96bcc39ad92acda134df8c37cea956fe74f1b0c5d4f37fd4cd7a`.
Escala interna 1×, áudio estéreo 48 kHz, ISO somente leitura, cards privados.

| Caminho | Resultado observado |
|---|---|
| Limite de frames | Combate: 900; filme: 1.800; motivo final `frame limit reached`, processo aguardado |
| Áudio nesses trechos | 720.000 e 1.440.032 frames estéreo consumidos; zero faltas de PCM |
| Minimizar/restaurar | Dois pares privados: worker sem faltas; GS na UI com duas em cada controle |
| Resize | Probe do host final mudou 800×600 → 960×720 com janela real |
| Fechamento SDL | SDL_QUIT injetado no poller real; motivo `window closed`, 148.000 frames estéreo drenados, processo aguardado |
| Botão do sistema | Clique físico não realizado; teste acima cobre evento SDL e shutdown |
| Refresh | `verify gow2` passou; 157 fontes/157 objetos mantiveram tamanho/mtime; backup anterior preservado |
| Tutorial | Frame 9.902 interno, 512×448, byte a byte igual ao anterior |
| Processos | Dezesseis PIDs registrados nos probes não existiam na conferência final |

Escuta, sincronismo prolongado, saída pelo menu do jogo, fullscreen, controle
físico, ciclo salvar→fechar→reabrir→carregar, suspend/resume, múltiplos
monitores e campanha permanecem pendentes. Não havia memory card persistente
real para comparar. A assinatura ad hoc é de desenvolvimento local;
distribuição e notarização não foram validadas.

O pipeline sintético nativo com Metal passou sem dados comerciais, incluindo
Exit, preservação de fontes/saves, adulteração, VU incremental e regressões
de GS, áudio e concorrência. Método e limites: [native-cadence.md](native-cadence.md).
Resultados: `evidence/native-smoke.json` e `evidence/native-cadence.json`.

## God of War I

Mesma base PS2 Web Recomp → wgpu → Metal de GoW II. Build ARM64, menu,
cinematic e primeiro gameplay no navio executaram. Áudio, saves, input físico,
fidelidade completa, timing e campanha continuam em validação própria; [M4](gow1-m4.md).

## Atualização de persistência C12

Runner atual:
`0043705b1faacbfa422b9f45fe78e545cb7b3256d93d8a7ea7a9a1f12a785ba4`.
Atualização reaproveitou os 157 pares fonte/objeto EE/VU com tamanho/mtime
preservados e backup do runner. Oito casos SIO2/filesystem e a integração
Metal passaram; seis falhas foram reproduzidas na base. O diretório de saves
persistentes continuava vazio; os probes de jogo usam outro card privado.
Uma rodada de combate de 1.800 frames nesse runner consumiu todos os
1.440.000 frames estéreo, com zero faltas de PCM. Escuta/sincronismo e o
ciclo real de save point continuam pendentes. Não atribuir ao novo hash
os demais resultados de janela/filme da tabela anterior.
Detalhes: [memory-cards.md](memory-cards.md).

## Atualização PCRTC C15 — 6/11/2026

Runner `59414ee8ddfb2e2e1f177db974b0028811d7d3540906dd211caf686c58cb1c60`.
Refresh/verify passaram; 157 pares EE/VU mantiveram tamanho/mtime e saves
permaneceram vazios. C14 e C15 aplicados, blit original preservado.
Tutorial interno: 512×448, frame 9.902; limite 9.906 e ciclos iguais na base
e no novo. Combate: 900 frames, janela Metal, sem captura, SDL dummy;
720.000 frames PCM consumidos, zero faltas, limite 12.900 confirmado e
processo aguardado. Mediana do contador 56,9/s em ambos os builds; não é
medida de imagens únicas ou escuta física. [Evidência e limites](gs-pcrtc.md).

## Precisão de texturas C16 — 7/11/2026

Runner `bf746e208d1331522c3b0c805e13f9cd8b404593b9302ae1d860ed0cf1ddbf32`.
Check normal/nativo, pipeline completo Metal e teste integrado de pontos/AA1
passaram. `verify gow2` conferiu ISO, ELF e executável; a primeira tentativa
expirou em 30 s e foi aguardada, a segunda passou com prazo de 180 s.
O refresh preservou os 157 pares EE/VU em tamanho/mtime, manteve o receipt
consistente e preservou os saves
persistentes, ainda vazios. O backup C15 permanece privado.

Captura interna Metal 1×: frame 9.902, 512×448; SHA do candidato reproduzido
exatamente. Parada no limite 9.906, 48.693.531.739 ciclos, processo aguardado.
Comparação com o PCSX2 já instalado, após composição; método e limites em
[precisão de texturas](gs-texture-filter.md). Sem certificação de movimento,
FFMD=1, campanha ou ciclo real salvar→fechar→reabrir→carregar.

Par de combate sem captura, janela Metal e SDL dummy: 900 frames por build,
limite 12.900 e 63.409.652.408 ciclos em ambos, processos aguardados.
Medianas do contador 58,9/s C15 e 58,8/s C16; 720.000 frames PCM consumidos
por execução, zero faltas. Amostra curta, sem escuta física ou benchmark
estatístico; startup/cache diferentes.

## Entrada por scripts C17 — 7/11/2026

Runner `faebdb848f01e9dcc970c321ea32f65c05c195285157f5996474ab4aa8234be0`.
Check normal/nativo e integração Metal completa passaram. Vinte verificações
de parser/aplicação/pacotes SIO2: treze divergências na base, zero no fix.
Refresh e `verify gow2` passaram; 157 pares EE/VU conservaram tamanho/mtime,
com backup C16 e saves preservados. O diretório persistente ainda estava vazio.
O input físico e o formato de snapshots não mudaram. A navegação para o
save point continua com card privado, sem validação de persistência real
até concluir a gravação e o carregamento pelo menu em processo novo.
[Método e limites](input.md).

## Save point e sessão longa — 9/11/2026

O mesmo runner C17 concluiu a primeira luta do Colosso e chegou ao banho de
Rhodes. Save real pelo jogo e carregamento pelo menu em processo novo,
sem snapshot, passaram em card de teste e no caminho persistente normal.
A CLI Rust também usou o card persistente e encerrou pelo limite de 300 frames.
Nenhum save existente foi substituído. A progressão posterior chegou à
escalada após o evento do pé do Colosso; a segunda luta continua pendente.

Controle contínuo desde Load: 21.811 frames sem restaurar snapshot, frame
21.600 idêntico e 107.208.469.263 ciclos iguais à rota assistida. Parada por
limite, sem certificação independente de timing ou campanha.

Em cópia isolada, sobrescrita do slot 1 e novo carregamento pelo menu também
passaram (0:09:59 → 0:10:07); o card normal permaneceu intacto. Outros pontos,
múltiplos slots e interrupção durante gravação não foram validados.

SDL/Metal sem captura: 36.001 frames, 601,06 s, 28.800.800 frames PCM escritos
e consumidos, zero faltas/concealment/write stalls, fila final zero. Cena
ambiente parada em defesa; não certifica escuta, combate prolongado ou AV sync.
Visibilidade não confirmada: o Mac estava bloqueado na tentativa posterior
de operar o PCSX2 v2.8.2 existente. A referência usou cópias privadas de
BIOS/card/configuração e chegou ao limite de 600 s do supervisor, sem
validar interoperabilidade ou comparação visual. Originais intactos.

Runner/card/BIOS reconferidos por hash. Nenhuma versão extra do PCSX2
instalada. Controle substituto, reverb SPU2, timing e campanha ainda abertos.
[Método, evidência e limites](gow2-m3.md).

## Retomada da referência e escuta — 9/11/2026

Sessão nativa posterior: usuário confirmou cinematics/tela com som limpo;
9.414.912 frames PCM escritos/consumidos sem falta, sem captura. Saída normal
por `window closed`, 11.772 frames, 57.865.839.089 ciclos, exit 0.

Após desbloqueio manual, a cópia do card nativo carregou pelo menu no PCSX2
v2.8.2 existente. O jogo gravou um segundo slot vazio; processos nativos novos
carregaram os slots 2 e 1 sem snapshot. Card persistente normal preservado;
validação restrita a dois slots no primeiro save point. O calendário do mesmo
slot difere nove horas com configurações regionais ainda não alinhadas.

Replay de travessia preparado, ainda não executado: o Mac voltou a bloquear
antes de abri-lo. A última sessão da referência encerrou pelo supervisor aos
1.800 s. Isso não prova timing, imagem, física ou progressão adicional.
[Registro e limites atuais](gow2-m3.md).

Continuação posterior: escalada concluída e segunda luta alcançada por
input normal no mesmo C17, incluindo travessia pelo gancho e magia. Nove
rodadas Metal encerraram pelo limite solicitado; uma tentativa sem adaptador
WebGPU atingiu timeout no fallback software e foi excluída. Snapshots/capturas
privados; sem escuta ou benchmark. Conclusão da luta, próximo save point e
comparação independente continuam pendentes. [Registro](progress.md).

Após novo desbloqueio, o replay `.p2m2` de 361 frames declarados executou
no PCSX2 instalado e alcançou a mesma plataforma do banho que no nativo.
Verificação qualitativa, com snapshots não alinhados numericamente; não é
prova de timing ou imagem do mesmo frame. Encerramento normal da referência,
exit 0, sessão de 448,08 s. [Método](differential-testing.md).

Controle posterior sem restaurar snapshots: menu Load → segunda luta,
25.711 frames, 126.377.764.712 ciclos, parada pelo limite, exit 0. Frame
25.200 idêntico à rota assistida e mesmos ciclos finais. Consistência local,
sem certificação independente de timing ou conclusão da luta.

## Segunda luta e save do Palácio — 9/11/2026

O mesmo C17 concluiu o segundo encontro do Colosso, incluindo os dois QTEs e
a fuga L1/R1. Load → entrada de Rhodes Palace também passou sem snapshots:
42.681 frames, 209.788.868.562 ciclos, limite solicitado, exit 0. A comparação
nativa das capturas finais foi idêntica; não certifica timing independente.
O save seguinte, Rhodes Palace / Normal / 0:23:25, foi gravado em slot vazio
da cópia privada e carregado em boot novo. O slot inicial também recarregou;
ambas as leituras preservaram o hash. O card normal permaneceu intacto.
Não houve nova escuta, benchmark ou mudança no runtime. M3 e a campanha
continuam abertos. [Evidência e limites](gow2-m3.md).

## M3 consolidado e gate de GoW I — 10/11/2026

GoW II: um boot novo repetiu o save do Palácio até a entrada das vigas sem
snapshots: 35.421 frames, 174.104.558.266 ciclos, Metal, parada pelo limite.
Imagem/ciclos coincidiram com a rota assistida e o card permaneceu intacto.
O replay maior rodou no PCSX2 instalado; falta alinhamento numérico e captura
final. [Resultados e pendências M3](gow2-m3.md).

GoW I: o diagnóstico anterior da referência PS2Recomp/KIexster encontrou
o bloqueio EGL/GLSL. Em seguida, o usuário corrigiu a direção para a mesma
base PS2 Web Recomp → wgpu → Metal de GoW II. O probe saiu da CLI e dos
pins ativos; seu resultado permanece histórico. A base comum já compilou
o runner ARM64 e explorou 3.600 frames em Metal até o limite, com 316
entradas VU capturadas/compiladas. [Integração M4](gow1-m4.md).

`scripts/check.sh --native` e `PS2_GS=off python3 scripts/native_smoke.py --gpu`
passaram, com a comparação Metal sintética. Isso não fecha campanha, escuta
prolongada, controle físico ou equivalência completa de cenas/timing.

## Estado consolidado C18 e M4 — 10/11/2026

M4 fechado como integração funcional inicial de GoW I: 137 unidades C++,
500 entradas VU, menu/cinematic/gameplay e controle de 9.001 frames Metal.
A matriz de aceitação completa permanece aberta por jogo.

C18 está aplicado aos runners canônicos: GoW I
`993e7b104e47b8906a5df39d1a03ca9459353df8fe7e493417a7055ddb3c0cde`;
GoW II `62b9ec8f98213126dd9a477461b30ddbf3c296ceefaea46350ec3b6330d115af`.
No refresh GoW I, 137 pares fonte/objeto conservaram tamanho/mtime. GoW II
manteve as 157 fontes e os tamanhos dos objetos; o log registra 19 compilações
EE/VU, enquanto 74 objetos diferem em mtime do inventário anterior. A causa
dessa diferença não foi estabelecida; hash completo dos objetos não foi
concluído. Saves persistentes não foram reescritos pelo refresh.

Seis casos de apresentação e quinze de aquisição passaram em Metal, incluindo
a liberação final dos recursos de teste. O controle da cinematic terminou
pelo limite com ciclos/imagens iguais; janela de 1.200 frames sem captura
consumiu 960.032 frames PCM sem faltas. Usuário confirmou que a linha sumiu.
A sessão normal posterior encerrou com exit 0. [C18](gs-vsync.md),
[evidência](evidence/gs-vsync.json), [próximos marcos](master-plan.md).
