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
Add/Sub/Mul/MAC retornam os bits brutos e o overflow em um `uint64_t`.

O overflow oculto de ACC acompanha a CPU e seu contexto de thread. Somente
instruções com destino ACC o atualizam; resultados em FPR preservam ACC e
seu histórico. FCR31 e aritmética VU mantêm seus caminhos anteriores.
Recriar o histórico apenas pelos bits de ACC seria incorreto: o mesmo valor
saturado pode vir de uma operação com ou sem overflow.

CMake compila a unidade em `ps2runtime`. Sua revisão invalida os objetos
runtime/AOT em conjunto; fonte e headers são conferidos após o build. O
receipt associa archive e headers somente após sucesso. A importação GS
recusa vínculo ausente/divergente. Atualize runners por `refresh-runtime`.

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
São conjuntos finitos: flags aritméticos completos, timing, VU e fidelidade
dos jogos continuam com critérios próprios.
