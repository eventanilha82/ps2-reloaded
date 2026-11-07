# Composição dos circuitos de vídeo do GS

**Português (Brasil)** · [English](en/gs-pcrtc.md)

C15 corrige a composição PCRTC no runtime existente. O código anterior
escolhia o circuito 2 quando EN2 estava ativo e descartava o circuito 1.
Um caso próprio com vermelho, azul e `PMODE=0x8023` produzia `FFFF0000`,
quando a mistura documentada exige `FF7F0080` (RGBA em palavra little-endian).
Isso é uma falha geral de scanout; não comprova por si só a causa de toda
baixa legibilidade relatada no tutorial.

## Implementação

O descritor comum decodifica `PMODE`, `DISPFB1/2`, `DISPLAY1/2` e `BGCOLOR`.
Os dois circuitos conservam seus próprios buffers, formatos, deslocamentos
e magnificação. A mistura considera EN1/EN2, MMOD, ALP e SLBG. O alpha fixo
usa 255 como unidade; o alpha do framebuffer é expandido e limitado antes
da mistura. Os formatos 16/16S/24/32 bits têm seus alphas de leitura próprios.
O RGB é arredondado para o inteiro mais próximo.

CPU, captura assíncrona e apresentação Metal usam a mesma descrição de
scanout. Na GPU, a operação fica no compute pass `display` que já existia,
sem novo renderer, readback na apresentação ou filtro posterior. `BGCOLOR`
acompanha os registradores capturados na fila. O shader de apresentação
original continua intacto. A lógica do jogo, atlas, glifos e coordenadas de
desenho não são alterados; não há condição por título ou região da tela.

As adaptações ficam em manifests com preimages e resultados SHA-256;
`runtime-bridge` as reproduz no staging privado. O checkout fixado permanece
inalterado. Os manifests AA1/render-owner incorporam a mudança dos arquivos
que já adaptavam; o novo manifest display contém os descritores de cabeçalho.

## Validação sintética

`tests/gs_display.cpp` não usa dados comerciais nem código PCSX2. São 31
casos explícitos em CPU e 547 por execução CPU/Metal, em cada escala 1×,
2× e 3×. Cobrem seleção, alpha, formatos, offsets, retângulos independentes,
magnificação, DBY, background capturado e limites do scratch existente.

A referência numérica usa uma passagem separada de rasterização com o
blender fixo da GPU. Seu shader fornece apenas cores e alpha, sem repetir
a equação RGB do compositor. Todos os 256 valores de ALP e os 256 alphas de
pixel são comparados nos caminhos CPU/GPU, com tolerância de um nível RGB.
Casos manuais exigem valores exatos. A captura assíncrona e a apresentação
executam trabalho Metal real; apenas a aquisição de superfície é substituída
por Timeout, evitando uma janela de teste. Nenhum arquivo de jogo é linkado.

Reprodução integrada, após bootstrap:

```sh
./scripts/check.sh
python3 scripts/native_smoke.py --gpu
```

O teste integrado também planta uma política obsoleta no staging, substituindo
o symlink atomicamente. O refresh deve restaurar o blit original sem alterar
o upstream, as fontes/objetos EE/VU ou o marcador de save da fixture.

## Referências e limites

- [GS User's Manual 6.0, Sony](https://raw.githubusercontent.com/ninjadynamics/PS2Docs/3a6e97416b0e23c4e94288515adef521cf077682/GS_Users_Manual.pdf), páginas 85–88 e 155: circuitos de leitura/mistura e PMODE. PDF SHA-256 `daf72c776f6e27721149f28dc46ad47443e560b22a04f3d8ff4bcf74f254bf12`.
- [PCSX2 v2.8.2, merge.glsl](https://github.com/PCSX2/pcsx2/blob/v2.8.2/bin/resources/shaders/opengl/merge.glsl) e [GSRenderer.cpp](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/GS/Renderers/Common/GSRenderer.cpp): referências separadas, sem código GPL incorporado ao runtime MIT.

Os dumps PCSX2 `fr...` usados antes são saídas de `GetOutput`, anteriores à
mistura PCRTC. O erro de framebuffer medido em C13 não valida a composição
final. A comparação independente após a mistura continua necessária.

AMOD/alpha de feedback, timings completos de CRT e todos os modos de
entrelaçamento não são certificados. A saída do host continua opaca, como
antes. A expansão/mistura temporal existente foi preservada, sem declará-la
equivalente ao PS2. Canvas maior que a capacidade do scratch é recusado.
Testes sintéticos em 2×/3× não comprovam desempenho do jogo ou resolução 4K.

## Aplicação no GoW II — 6/11/2026

Check normal, `check.sh --native` e pipeline sintético completo com Metal
passaram. O check nativo inclui três regressões EE, dez VU nativas e dez VU
em Wasm. [Evidência CPU](evidence/native-smoke-cpu.json) e
[Metal](evidence/native-smoke.json). O refresh
real também passou: 157 fontes e 157 objetos EE/VU mantiveram tamanho/mtime,
o receipt confere com o executável e o diretório de saves foi preservado.
Ele continuava vazio; isso não valida um save point real. C14 foi aplicado
junto da atualização. Runner:
`59414ee8ddfb2e2e1f177db974b0028811d7d3540906dd211caf686c58cb1c60`.

O mesmo snapshot do tutorial avançou de 9.900 a 9.906, com captura interna
no frame 9.902. Antes e depois: Metal, 512×448, parada pelo limite e o mesmo
total de ciclos guest. O jogo configura ambos os circuitos, ALP 128/255 e
leituras do mesmo buffer deslocadas por uma linha. A mistura agora afeta
a imagem inteira, incluindo as letras, conforme esses registradores.
O atlas e o raster não foram substituídos. A diferença entre capturas não
é uma medida de erro contra referência independente nem prova de campanha.

Evidência sanitizada: [gs-pcrtc.json](evidence/gs-pcrtc.json). Capturas,
snapshots, executáveis e cards de teste permanecem privados em `.work/`.

## Referência pós-composição — 7/11

Foi capturado o resultado composto no PCSX2 já existente, com um quadro
mantido e prefixo original de comandos. Essa referência confirmou a melhora
C15 e isolou C16 no sampler de texturas. Automático/Off produziram a mesma
PNG desse quadro; movimento, FFMD=1 e todos os modos continuam pendentes.
[Método e resultados](gs-texture-filter.md).
