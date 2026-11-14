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

```sh
python3 scripts/ee_reference_smoke.py
python3 scripts/capture_ee_reference.py --pcsx2 '<executável instalado>' --bios '<BIOS existente>'
```

A coleta abre janelas breves da referência e encerra seus processos após a
leitura; usa cópia privada da BIOS e saída em `.work/`. Ela não atualiza o
oráculo congelado. Mudanças de fixture ou referência exigem nova captura e
revisão independente. O caminho foi validado no macOS ARM64.

FCR31/exceções, divisão inexata, limites de rounding/overflow/underflow, VU,
DMA/VIF/IOP, estados de jogos e timing exigem cobertura própria.
[Resultados e limites](evidence/ee-differential.json).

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
