# Cadência nativa e áudio — 5/11/2026

**Português (Brasil)** · [English](en/native-cadence.md)

O consumidor GS/Metal existente agora executa separado da UI SDL no macOS.
Falhas transitórias de aquisição conservam a superfície. A mudança busca
impedir que eventos de janela atrasem o pipeline que produz áudio; não muda
o mixer, o ganho, a frequência de amostragem ou o relógio do jogo.

## Diagnóstico e referências

O perfil inicial mostrou esperas em `CAMetalLayer.nextDrawable` no mesmo
main thread que processava SDL/AppKit. O modo efetivo já era **Immediate**;
desligar VSync não era uma correção nova para esta configuração.
O [header fixado do wgpu-native 29.0.1.1](https://github.com/gfx-rs/wgpu-native/blob/v29.0.1.1/ffi/wgpu.h)
descreve `Occluded` como transitório, com superfície ainda válida. O runtime
reconfigurava a superfície a cada falha, incluindo `Timeout`/`Occluded`.
A [API Surface 29.0.1](https://docs.rs/wgpu/29.0.1/wgpu/struct.Surface.html)
documenta sincronização durante configuração; isso não deve ocorrer como
resposta a toda janela temporariamente invisível.

A [referência de loop Metal da Apple](https://github.com/apple/game-porting-toolkit/blob/main/game-porting-skills/skills/presenting-metal-drawables/references/render-loop-detail.md)
orienta separar o trabalho gráfico do processamento da UI. Usamos o GS,
shaders, wgpu e FIFO já existentes. Nenhum renderer ou compilador foi criado.

## Implementação

- `gpu.cpp`: submeter trabalho pendente e pular a apresentação em
  Timeout/Occluded. Demais falhas conservam a recuperação anterior.
- `window.cpp`: SDL/AppKit permanece no main; um único consumidor processa
  GS/wgpu no caminho Metal com workers. Resize entrega o último par completo
  de dimensões; progresso é publicado por atômicos. O fallback SDL e a
  captura em uma thread continuam disponíveis.
- `gs.cpp`/`queue.hpp`: estatísticas atravessam o FIFO existente e aguardam
  o consumidor. Antes, a thread de emulação podia acessar o GS concorrentemente.
  O novo tipo foi acrescentado ao fim do enum, preservando os IDs anteriores.
- Pools locais de objetos temporários usam a API pública Objective-C.
  O consumidor é acordado e juntado antes de fechar áudio e SDL. O worker
  VU infinito conserva o ciclo de vida upstream, encerrado com o processo.

Patches têm preimages e resultados SHA-256 exatos, aplicados somente no
staging privado. Checkouts, código do jogo e dependências fixadas preservados.
Rascunhos de contribuição: C10 e C11 em [CONTRIBUTIONS.md](CONTRIBUTIONS.md).

## Comparações controladas

Apple M4, macOS 27 ARM64, GoW II SCUS_974.81, escala interna 1×.
Cada teste carrega o mesmo snapshot da arena, executa 900 frames, minimiza
na terceira amostra do título e restaura na sexta. Memory cards privados.
Sem captura de frames, profiler ou diagnóstico de pools nestas comparações.

Primeiro, mantendo o host idêntico e alterando só a recuperação de superfície:

| Política de aquisição | Configurações | Faltas de PCM | Estado → limite |
|---|---:|---:|---:|
| Anterior | 478 | 13 | 16,865 s |
| Transitórios preservam superfície | 1 | 2 | 15,830 s |

Depois, um **mesmo executável de teste**, com o fence e os mesmos pools,
seleciona GS na UI ou no worker. Ordem A→B, depois B→A:

| Caminho | Mínimo do contador GS/s | Mediana | Faltas de PCM | Estado → limite |
|---|---:|---:|---:|---:|
| UI, rodada A | 29,8 | 59,9 | 2 | 15,847 s |
| Worker, rodada A | 59,0 | 59,9 | 0 | 14,961 s |
| Worker, rodada B | 58,9 | 59,95 | 0 | 14,962 s |
| UI, rodada B | 30,0 | 60,0 | 2 | 15,866 s |

Os dois testes do worker produziram e consumiram exatamente 720.000 frames
estéreo, sem descarte ou ocultação de faltas pelo ring. Todos pararam pelo
limite de frames; não houve missing code no trecho. Os hooks de alternância,
minimizar/restaurar e contadores de superfície são privados e não entram no
runner padrão.

São dois pares curtos, não um benchmark estatístico de campanha. Os próprios
SDL_Minimize/Restore medidos retornaram em menos de um milissegundo; a
evidência aponta para o processamento de UI/eventos, não para atribuir toda
a pausa a essas chamadas isoladas. Resultados numéricos:
[evidence/native-cadence.json](evidence/native-cadence.json).

O runner padrão final,
`08a9bc7bbe3a96bcc39ad92acda134df8c37cea956fe74f1b0c5d4f37fd4cd7a`,
também completou combate de 900 frames (14,974 s) e cinematic de 1.800
(29,985 s), sem captura/profiler e sem falta de PCM. Mediana GS 59,9/s em
ambos. Consumiu todos os 720.000/1.440.032 frames estéreo. Recaptura interna
do tutorial em 512×448 manteve exatamente o frame anterior. Um probe privado
do host final redimensionou duas vezes e injetou SDL_QUIT, encerrando por
`window closed` com todo o PCM drenado. Não foi clique físico no botão.
Preservados tamanho/mtime dos 157 C++ e 157 objetos EE/VU; não havia card
persistente real. Notas por caminho: [RUNTIME_NOTES.md](RUNTIME_NOTES.md).

## Regressões e limites

`gs_surface.cpp` usa Metal real e substitui só aquisição/configuração na
fronteira do driver: quinze casos verificam tentativas repetidas e trabalho
color/Z já enfileirado. O anterior falha nos transitórios; o novo passa.
`gs_stats.cpp` retorna cedo na base e passa com o fence. Handoff de progresso
e resize passou com 200.000 publicações e ThreadSanitizer. Objetos sintéticos
Objective-C são destruídos antes do fim da thread com pool, contra zero no
controle sem pool. O pipeline integrado com Metal também passou.

Um diagnóstico separado não registrou pools ausentes nas threads main,
emulação e renderização do host. Ainda registrou 2.533 avisos em onze outras
threads do processo. Não identificamos conclusivamente todas essas threads
nem declaramos vazamentos do driver resolvidos. Essa rodada tinha logs e
carga de compilação e não é usada para medir desempenho.

O contador do título mede comandos GS de apresentação consumidos, incluindo
frames com janela oculta. Não mede imagens únicas do jogo ou dos filmes.
O percentual GPU é uma estimativa extrapolada do runtime, não utilização
real do hardware; valores acima de 100% não comprovam saturação.
Zero faltas de PCM não certifica escuta, sincronismo ou ausência de falhas
posteriores ao callback SDL. Cinematics, save points, campanha, controle
físico, replay diferencial completo e resolução interna 4K seguem sujeitos
às validações específicas em [compatibility.md](compatibility.md).

## Régua do projeto

O objetivo aceito é igualar ou superar as referências **por capacidade
demonstrada**: fidelidade em 1×, áudio, timing, cobertura, saves e resolução.
O resultado precisa vir de correções gerais no runtime existente, métricas
comparáveis e regressões reproduzidas. Não declarar superioridade geral
com base em boot, FPS do título ou em um trecho bem executado. O próximo
passo funcional é validar controles e salvar → fechar → reabrir → carregar,
seguido de ampliar a cobertura de cenas e comparar fontes/efeitos. GoW I
mantém adaptador próprio; escalas maiores e 4K exigem dimensões internas,
cadência e áudio medidos, além de uma saída com mais pixels.

Ao encerrar a sessão, a rotina do SDK removeu 39 binários/objetos duplicados
próprios após dry run: cerca de 799,4 MiB. Preservados runner padrão, backup
anterior, cache Cargo, ferramentas, EE/VU aquecido e todas as evidências.
