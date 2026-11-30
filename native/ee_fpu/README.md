# Unidade numérica EE

**Português (Brasil)** · [English](README.en.md)

Integra `ADD/ADDA/SUB/SUBA/MUL/MULA/MADD/MADDA/MSUB/MSUBA` e os resultados
de `DIV.S/SQRT.S/RSQRT.S` ao runtime PS2 Web Recomp. A matemática inteira
**PS2Float**, do PCSX2 Dev Team, GitHubProUser67 e contribuidores, vem da
[PR #12001](https://github.com/PCSX2/pcsx2/pull/12001), na revisão fixada em
[`third_party/pins.toml`](../../third_party/pins.toml).

O bootstrap verifica `PS2Float.cpp`, `PS2Float.h` e `common/BitUtils.h`.
Rust deriva uma unidade C++ por [`source.json`](source.json), preservando
os corpos e avisos originais de Add/Sub, multiplicação Booth, composição MAC,
raiz/divisão e auxiliares de bits. Oito entradas C têm linkage explícito;
Add/Sub/Mul/MAC retornam a codificação nos bits 0–31, overflow no bit 32
e underflow no bit 33 de um `uint64_t`. Os corpos matemáticos permanecem originais.

O overflow oculto de ACC acompanha a CPU e seu contexto de thread. Somente
instruções com destino ACC o atualizam; resultados em FPR preservam ACC e
seu histórico. O adaptador EE substitui causas O/U e acumula SO/SU em
FCR31; I/D, seus sticky bits e a condição são preservados. ABS/NEG/MIN/MAX
limpam O/U sem alterar os resultados selecionados. O histórico de ACC
independe de FCR31.
Recriar o histórico apenas pelos bits de ACC seria incorreto: o mesmo valor
saturado pode vir de uma operação com ou sem overflow.

CMake compila a unidade em `ps2runtime`. Sua revisão invalida os objetos
runtime/AOT em conjunto; fonte e headers são conferidos após o build. O
receipt associa archive e headers somente após sucesso. A importação GS
recusa vínculo ausente/divergente. Atualize runners por `refresh-runtime`.

Na EFU da VU1, `ERCPR`, `ESQRT` e `ERSQRT` reutilizam divisão e raiz.
`ESADD`, `ERSADD`, `ELENG`, `ERLENG` e `ESUM` também usam a soma e, quando
necessário, a multiplicação. `ESIN` combina soma e multiplicação com os
coeficientes do microVU (© 2002–2026 PCSX2 Dev Team, GPL-3.0-or-later).
AOT e interpretador passam os operandos brutos e publicam a palavra de
resultado em P. Latência de Q e flags de EE têm suites próprias.
A latência de P ainda precisa de validação.
[Resultados de EFU](../../docs/evidence/vu-efu-sine.json) · [Pins](../../third_party/pins.toml).

Os snapshots atuais 24–33 transportam o histórico na CPU e nos campos de
thread. Leitores legados conservam seus tamanhos anteriores e inicializam
o histórico ausente em zero. Isso mantém leitura compatível, sem recuperar
informação que os arquivos antigos não continham. [Formatos e limites](../../docs/architecture.md#snapshots-e-threads-ee).

`ee_rsqrt.hpp` e o C++ derivado usam **GPL-3.0-or-later**, com os avisos
originais de PS2Float e BitUtils. [Termos](COPYING.GPLv3). O coordenador Rust
segue a licença do framework; downloads/builds ficam ignorados no Git.

[Regressões e proveniência](../../docs/evidence/ee-accumulator.json): 380
linhas numéricas publicadas em 430 contextos AOT, testes de histórico,
contexto e persistência. O gate de divisão mantém 359 casos/380 valores.
[Flags EE](../../docs/evidence/ee-arithmetic-flags.json): sete valores publicados
de FCR31 são separados dos contratos próprios de status, aliases e persistência.
São conjuntos finitos: flags aritméticos completos, timing, VU e fidelidade
dos jogos continuam com critérios próprios.
