# AA1 geral no GS

**Português (Brasil)** · [English](en/gs-aa1.md)

O tutorial de GoW II expôs uma função ausente: AA1, o antialiasing de linhas
e bordas de triângulos do GS. O primeiro protótipo atendia apenas triângulos
planos sem textura. Ele foi substituído por uma implementação geral no
rasterizador existente, sem detecção de jogo, frame, ícone ou coordenadas.
ISO, código EE/VU e assets são preservados.

## Comportamento

- Linhas: cobertura dos dois pixels adjacentes e término por diamante.
- Triângulos: interior normal e bordas externas na ordem de referência.
- Alpha de cobertura quantizado em sete bits; aplicado depois da textura
  quando ABE está desligado ou o alpha resultante é 128.
- Bordas fazem teste de profundidade sem escrever Z. Interior conserva sua
  escrita. Alpha test, DATE, PABE, FBA, FBMSK, scissor e ZMSK seguem o pipeline.
- Gouraud, textura e fog nas bordas. Interpolação em forma de diferenças
  conserva atributos constantes: alpha 128 não vira 127 por cancelamento.
  Fog usa pesos 256−f e f.
- Pipeline AA1 separado, mantendo ordem de lotes. O shader comum também recebe
  as correções de interpolação e fog; já não é byte a byte upstream.

CPU usa `native/aa1_geometry.hpp`; Metal usa WGSL. Em 2×/3× também se avalia
uma faixa entre amostras nativas. Essa ampliação é uma melhoria de resolução,
não comportamento do PS2. 4K permanece pendente.

## Referência independente e reprodução

`scripts/aa1_reference.py` baixa uma revisão fixa do PCSX2, verifica seu
SHA-256 e compila funções **inalteradas** do rasterizador SW com GSVector
ARM64 em uma ferramenta privada separada. Gera fatos numéricos de entradas
sintéticas próprias, sem BIOS/ISO/assets. Nenhum código PCSX2 é linkado no
produto ou nos testes normais. `tests/fixtures/aa1-reference.json` registra
revisão, arquivo, funções extraídas e hashes.

São 1.600 linhas/triângulos e 53.869 fragmentos de borda exatos na cobertura
e coordenadas. `scripts/gs_reference_smoke.py` usa o runtime real e prevê
framebuffer/Z aplicando regras GS aos fragmentos independentes. **Não executa
o pixel shader completo do PCSX2.** Há 28.800 desenhos CPU; GPU usa 1.800 por
padrão ou 28.800 com `--full`. Alpha/Z/RGB plano exatos; Gouraud admite um
nível por canal RGB. `--scale 2`/`3` confere a grade nativa dentro do framebuffer
ampliado, sem certificar todas as amostras fracionárias.

```sh
./scripts/check.sh
python3 scripts/native_smoke.py --gpu
python3 scripts/aa1_reference.py
python3 scripts/gs_reference_smoke.py --build-dir <build/native-id> --gpu --full
```

A reprodução opcional da referência exige rede e compilador ARM64.
`patches/ps2-web-recomp-aa1.toml` registra hashes e preimages. Rust valida e
aplica somente no staging privado. Build, compile-vu e refresh-runtime usam
a mesma adaptação; refresh reutiliza EE/VU e preserva saves/backup do runner.

## Limites

Referências: [PR AA1](https://github.com/PCSX2/pcsx2/pull/13681) e
[rasterizador SW fixado](https://github.com/PCSX2/pcsx2/blob/1ccd6a8dc3574771c138849039d71951a3a1c175/pcsx2/GS/Renderers/SW/GSRasterizer.cpp).
O próprio SW registra dúvidas de precisão em alguns limites. Não houve
replay completo no PCSX2 nem teste em hardware. Texturas constantes dos
testes não certificam CLUT, perspectiva, Z variável ou todos os estados GS.
O corpus concentra coordenadas próximas ao viewport sintético de 64×64;
não certifica extremos de coordenadas/offset e overflow intermediário na GPU.

As letras do tutorial são texturas distintas; AA1 não substitui a investigação
de fontes. O histórico do protótipo em `evidence/gow2-gs-aa1.json` não descreve
a implementação geral atual. Pesquisa e áudio: [aa1-audio-research.md](aa1-audio-research.md).
