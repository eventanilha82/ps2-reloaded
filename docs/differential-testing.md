# Validação diferencial

**Português (Brasil)** · [English](en/differential-testing.md)

Compare estados equivalentes com uma referência identificada. Fixe revisão,
estado inicial, dificuldade, save e inputs por frame. Tempo de inicialização,
FPS da janela e ciclos do host não medem diretamente timing PS2.

## Camadas

| Camada | O que verifica | Limite |
|---|---|---|
| Fixture MIPS própria | Delay slots, 64/128 bits, FPU e Exit por stores explícitos em RAM | Cobertura finita de instruções |
| AOT versus interpretador VU | Mesmo estado/entrada no runtime reutilizado | Pode compartilhar erros da base |
| GS independente | Geometria, alpha/Z, sampler e composição de entradas sintéticas | Não certifica o pipeline inteiro |
| Replay nativo contínuo versus retomado | Consistência do checkpoint com os mesmos inputs | Não é uma referência independente de PS2 |
| Replay de jogo | Comportamento com input/cena equivalentes | Exige alinhamento de estado e timing |
| Save real | Persistência e carregamento pelo jogo em novo processo | Snapshot não substitui esse ciclo |

`tests/synthetic.py` contém a fixture própria. O checkpoint EE começa em
`0x00100000`; `PS2_PEEK=102000,40` lê o resultado antes/depois de Exit.
Registre GPR/FPR/HI/LO/memória e trate separadamente bits internos de unwind.

## Consistência dos checkpoints

Antes de usar snapshots na comparação, confronte uma execução contínua com
a retomada do mesmo percurso. GoW I reproduziu CPU EE, RAM, scratchpad e
sete capturas após retomar no frame 7000. Isso valida esse checkpoint no
runner medido; não estabelece precisão em relação ao console.

O formato nativo v6 serializa algumas estruturas C++ como blocos. Seus
bytes de alinhamento podem variar entre processos. Conserve os hashes dos
arquivos integrais e identifique diferenças por campo; não altere dumps para
forçar igualdade. [Evidência e limites](evidence/gow1-state-replay.json).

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
