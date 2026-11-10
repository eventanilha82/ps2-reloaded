# God of War I — M4

**Português (Brasil)** · [English](en/gow1-m4.md)

Em **10/11/2026**, o usuário corrigiu a direção de M4: GoW I deve usar a
mesma base de GoW II, **PS2 Web Recomp → wgpu → Metal** no macOS. PS2Recomp,
KIexster e Waffle permanecem referências de pesquisa. Seu ABI, renderer,
overrides e código gerado não são incorporados à integração.

## Caminho comum

O manifest `games/gow1.toml` usa `ps2-web-recomp-native`, estado experimental.
A CLI identifica a ISO e chama o mesmo `port.sh` existente: extrai o ELF,
recompila EE, descobre chamadas indiretas e captura/compila microprogramas VU.
O staging recebe as mesmas correções gerais de AA1, PCRTC, sampler, áudio,
input e persistência usadas por GoW II. Fontes upstream e ISO ficam intactos.

```sh
scripts/cargo.sh run --locked -p ps2-reloaded -- build "/games/God of War.iso"
scripts/cargo.sh run --locked -p ps2-reloaded -- verify gow1
scripts/cargo.sh run --locked -p ps2-reloaded -- run gow1
```

Os títulos compartilham recompilador/runtime/renderer, mas cada um mantém
seu código EE/VU recompilado, receipt e saves. O sucesso de GoW II não
certifica boot, menu, gameplay ou campanha de GoW I. O alvo multiplataforma
usa Metal no Mac e os backends disponíveis de wgpu nos outros sistemas;
a execução de jogos em Windows/Linux ainda não foi validada neste projeto.

## Validação inicial no M4

A ISO SCUS_973.99 foi lida sem alterações. O build gerou 103 unidades EE;
a exploração inicial completou 3.600 frames em Metal e compilou 316 entradas
VU. A rodada seguinte capturou 167 programas adicionais. `compile-vu gow1`
ampliou a cobertura para 500 entradas, incluindo 99 destinos de salto;
o runner final tem 137 unidades C++ e cabeçalho Mach-O ARM64 conferido.

Um boot novo percorreu **9.001 frames / 44.244.916.327 ciclos**, Metal 1×,
exit 0, parada real por `frame limit reached`. As capturas mostram o menu
New Game, a cinematic e **gameplay no navio com Kratos, inimigos e HUD**.
O snapshot privado de 9.000 também foi retomado por dois frames para inspeção.
Não houve alteração de código, atributos ou lógica do jogo.

A CLI `run gow1 --headless --frames 2 --timeout 30` também verificou hashes,
criou sua cópia de execução e encerrou pelo limite no Metal. GoW II manteve
os hashes do runner C17 e do card persistente normal. A janela de GoW I foi
aberta a pedido do usuário, sem captura de frames, para avaliação ao vivo.

Dez testes Rust, quatorze Python, fmt e Clippy passaram. Áudio ouvido,
save/load do próprio jogo, input físico, desempenho sustentado, timing,
fidelidade completa e campanha de GoW I continuam pendentes. Os 76,92 s do
controle headless com captura não são benchmark ou prova de 60 FPS.
[Evidência sanitizada](evidence/gow1-shared-runtime.json).

A tentativa restrita sem GPU foi interrompida. Um argumento inicial de
snapshot inválido e a primeira captura sem diretório não produziram evidência
visual válida; a repetição de 9.001 frames corrigiu o harness. Fontes, ISO,
código gerado, imagens, logs, snapshots e cards continuam privados em `.work/`.

## Diagnóstico histórico descartado como caminho de integração

Antes dessa decisão, um probe independente compilou somente o contexto GS
de PS2Recomp `c5a9d02573410a2085a4b4b831b0b68ba3515440`, com a pilha
KIexster `2d3c91dc173727058073c267bbfb27b3dab703a1`. O contexto falhou ao
carregar EGL de Linux; o CGL nativo informou OpenGL 4.1/GLSL 4.10, enquanto
aquele backend usava GLSL 4.30 e operações posteriores. A
[evidência histórica](evidence/gow1-platform.json) permanece para rastreabilidade.

Esse diagnóstico descreve a outra referência, não um requisito de GoW I
original ou do runtime escolhido. `probe-runtime` e suas dependências de
build foram retirados da CLI. Não é necessário atualizar OpenGL, adicionar
uma tradução OpenGL ou adaptar aquele renderer para continuar M4. Fontes e
binário GPL do experimento privado conservam seus notices e permanecem
separados dos runners PS2 Web MIT. [Licenças](../THIRD_PARTY.md).

## M4 encerrado — integração funcional inicial

O escopo original de M4 é integrar/reutilizar o runtime e validar gameplay.
A decisão posterior do usuário de usar PS2 Web para ambos os títulos substitui
KIexster como componente de integração. Esse escopo está entregue: build
ARM64, menu, cinematic, gameplay no navio, testes, logs e reprodução pela CLI.

O usuário também confirmou o desaparecimento da linha horizontal com C18,
a [correção geral de VSync](gs-vsync.md). A matriz de onze critérios continua
separada: saves do jogo, controle físico, escuta/sincronismo prolongados,
fidelidade/timing independentes e campanha seguem em M5/M6 e não foram
convertidos em sucesso. [Plano atualizado](master-plan.md).
