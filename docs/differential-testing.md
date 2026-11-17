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
| Controle FPU contra observações de hardware | 77 casos próprios de CFC1/CTC1 e 1.296 bytes comparados a resultados publicados do ps2autotests | Dados de terceiros; nosso ELF não foi executado em console físico |
| Divisão EE | 76 casos/1.280 bytes: 36 resultados DIV.S publicados, dois estados iniciais de flags e aliases de destino | Flags projetados pelo contrato; variantes próprias não executadas em console físico |
| Raiz EE | 46 casos/800 bytes: todos os 21 resultados SQRT.S publicados, flags preenchidos e aliases de destino | Flags por contrato; ELF próprio não executado em console físico |
| Flags RSQRT EE | 47 casos/816 bytes de FCR31 e canários; dois seeds, aliases e sequência I→D→normal | Projeções do contrato; não verifica o resultado numérico |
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

Exceções aritméticas, divisão inexata, limites de rounding/overflow/underflow,
VU, DMA/VIF/IOP, estados de jogos e timing exigem cobertura própria.
[Resultados e limites](evidence/ee-differential.json).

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

## Divisão EE

C23 adapta os headers no staging, validando seus hashes e separando os dois
níveis de symlinks dos builds anteriores. `DIV.S` substitui as causas I/D,
acumula SI/SD e preserva condição e O/U. Zero sobre zero indica operação
inválida; valor não zero sobre zero indica divisão por zero. A conversão
binary64 → formato EE arredonda para o valor mais próximo, com empate para
o par, conservando a faixa de expoentes existente. A VU mantém a conversão
anterior por padrão. O layout da CPU e dos snapshots permanece o mesmo.

O oráculo fixa **todos os 36 resultados DIV.S** do
[muldiv.expected publicado](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/muldiv.expected),
com [proveniência e licença](credits.md). Flags com estado inicial preenchido
são expectativas derivadas do contrato, confirmadas no recompilador PCSX2;
não são observações diretas nossas de hardware. O programa próprio inclui
quatro casos em que o destino coincide com um operando.

```sh
python3 scripts/ee_reference_smoke.py --suite fpu-div
```

O gate exige o bloco completo e verifica também 15 conversões exatas,
empates/sinal/carry/saturação e a separação de rounding EE/VU. Antes de C23,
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
acumula SI e usa conversão nearest no EE. O sinal bruto do operando determina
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

RSQRT e precisão exaustiva permanecem abertos. A caracterização separada de
39 resultados RSQRT publicados encontrou duas diferenças numéricas no
helper atual; elas não são ocultadas pelo gate SQRT.
[Evidência C24](evidence/fpu-sqrt.json).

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
`fp::rsqrt`, VU, codegen e revisão do gerador continuam iguais. Os dois
desvios numéricos entre 39 resultados publicados permanecem abertos; a
composição alternativa que coincidiu nesse conjunto não foi adotada sem
evidência geral suficiente. [Escopo e evidência C25](evidence/fpu-rsqrt-flags.json).

Uma observação privada executou as 39 linhas numéricas publicadas (34 pares
brutos distintos) no caminho AOT completo. Os 125 slots incluem destino
distinto, aliases, branch delay e dois loops de quatro iterações com contador
final conferido. O gate numérico **falhou em 14 slots**, todos nas duas linhas
já divergentes: Fs/Ft `3F800000/41C80000` e `3F800000/7F800001`.
Aliases e formas de controle são projeções, não novas capturas de hardware.
FCR31 foi somente observado; isso não amplia o oráculo de flags nem constitui
uma regressão automática aprovada. Gerador/logs privados, hashes, paradas e
limites estão na mesma evidência. O runtime permanece inalterado.

## Modelo numérico RSQRT

A prova privada reutiliza o modelo inteiro `PS2Float` da
[PR PCSX2 #12001](https://github.com/PCSX2/pcsx2/pull/12001), na revisão fixada
em `third_party/pins.toml`. Seu cálculo usa raiz e divisão radix-2 de 25 passos;
somente o resultado numérico chega ao helper EE. As flags continuam sob C25,
com o sinal bruto de Ft e o teste de zero independentes. VU permanece igual.
Os 96 resultados publicados de DIV/SQRT/RSQRT coincidem com o modelo. AOT
reduz as 14 divergências a zero nos mesmos 125 slots; a fixture de flags
mantém todos os 816 bytes. Isso não amplia o conjunto observado em hardware.

Uma extração privada conserva os corpos matemáticos originais e limita a
interface a uma função C numérica. Classe e auxiliares ficam internos a uma
única unidade C++; não há stubs de host ou símbolos globais do PCSX2. Ela
repete os controles 96/125/47. O cruzamento de 1.069.312 pares com o port C
relacionado não encontra diferenças, mas continua sendo comparação entre
modelos. O código original usa GPL-3.0-or-later; a declaração LGPL no port C
não é usada como autorização para integrar esse port ao runtime.

Nos replays 2× dos dois jogos, as 57 imagens amostradas e os comandos GS são
iguais ao controle atual. Os snapshots diferem em 50/78 bytes, incluindo
40/64 bytes de RAM EE; não são classificados como mero padding. A medição
ABBA usa o modelo original completo, sem capturas ou cálculo duplo, no mesmo
binário: duas amostras por modo e variação maior que o delta médio de −0,46%.
O custo é inconclusivo e não qualifica a extração menor. Adoção exige staging,
cache e gates integrados; o runtime vigente e o aceite de FPS/áudio continuam
separados. [Recibos, condições e limites](evidence/fpu-rsqrt-model.json).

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
