# Unidade numérica EE

**Português (Brasil)** · [English](README.en.md)

Integra os resultados numéricos de `DIV.S`, `SQRT.S` e `RSQRT.S` ao runtime
PS2 Web Recomp usando
o modelo inteiro **PS2Float**, do PCSX2 Dev Team, GitHubProUser67 e
contribuidores. A origem é a [PR #12001](https://github.com/PCSX2/pcsx2/pull/12001),
na revisão fixada em [`third_party/pins.toml`](../../third_party/pins.toml).

O bootstrap usa a CLI pronta para baixar e verificar dois arquivos abertos.
Rust deriva uma unidade C++ conforme [`source.json`](source.json): mantém os
corpos de raiz/divisão originais e coloca classe e auxiliares em um namespace
interno. Três entradas C recebem operandos `uint32_t` e devolvem o resultado bruto.
As flags FCR31 continuam no helper EE; a aritmética VU permanece na base.

CMake compila a unidade dentro de `ps2runtime`. A revisão de conteúdo participa
dos comandos de compilação; o AOT recebe as mesmas definições pelo target.
Após o build, os headers e a fonte derivada são conferidos. O receipt associa
o archive AOT ao inventário de headers somente após sucesso. A importação GS
recusa um vínculo ausente ou divergente, inclusive depois de um refresh falho.

`ee_rsqrt.hpp` e o C++ derivado usam **GPL-3.0-or-later**; os avisos originais
acompanham a extração. [Termos completos](COPYING.GPLv3). O coordenador Rust
segue a licença do framework. Fontes baixadas e builds ficam nas áreas
ignoradas; nenhum código de jogo é incluído neste componente.

Contratos e validação: [testes diferenciais](../../docs/differential-testing.md).
O [gate da unidade EE](../../docs/evidence/ee-divunit-results.json) verifica
359 casos/380 valores contra observações publicadas de SCPH-90000. O teste
mantém flags, comportamento VU e timing fora dessa alegação numérica.
