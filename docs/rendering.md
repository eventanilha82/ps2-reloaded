# Renderização

**Português (Brasil)** · [English](en/rendering.md)

O renderer é o GS do PS2 Web Recomp, com adaptações gerais de PS2 Reloaded.
CPU e shaders WGSL preservam o pipeline existente. O objetivo é reproduzir
as regras do GS em 1× antes de ampliar resolução; assets e código do jogo
permanecem originais.

## AA1 e interpolação

AA1 calcula cobertura de linhas e bordas de triângulos. A cobertura usa
alpha de sete bits, com teste de profundidade sem escrita de Z nas bordas;
o interior mantém sua escrita. Textura, Gouraud, fog, scissor, alpha test,
DATE, PABE, FBA e máscaras seguem o pipeline existente.

A implementação usa geometria própria em `native/aa1_geometry.hpp` e um
pipeline WGSL AA1 que conserva a ordem dos lotes. A interpolação por
diferenças conserva atributos constantes; fog usa pesos 256−f e f.
O shader comum recebe as mesmas correções de atributos/fog. Não há seleção
por jogo, ícone, frame ou coordenadas de tutorial.

## Amostragem de texturas

O filtro usa pesos fracionários de quatro bits e truncamento por eixo,
em vez de interpolação float com arredondamento apenas ao final. CPU e os
dois samplers WGSL aplicam a mesma regra, preservando cores/alpha constantes.
Isso melhora o texto texturizado sem trocar a fonte ou acrescentar um filtro
de apresentação. Precisão de sampler e AA1 resolvem mecanismos diferentes.

## Composição PCRTC

O scanout descreve os dois circuitos DISPLAY/DISPFB, formatos, offsets,
retângulos e magnificação. PMODE determina a seleção/mistura; MMOD, ALP,
SLBG e BGCOLOR capturado pertencem ao mesmo descritor. Captura e apresentação
usam a imagem composta, incluindo ambos os circuitos quando ativos.

## Superfície e VSync

Timeout/Occluded preservam a superfície e submetem o trabalho pendente.
Outdated/Lost/Error solicitam reconfiguração da superfície.
A política prefere Mailbox anunciado, senão FIFO. Ambos apresentam quadros
inteiros sincronizados; FIFO pode acrescentar espera, e Mailbox pode
descartar apresentações intermediárias. O clock emulado permanece igual.

No macOS, C20 consulta a disponibilidade publicada pelo AppKit antes de
adquirir a imagem. Durante transições/oclusão, o trabalho GS é submetido sem
apresentação; retomada e falhas preservam o delegate SDL.
[Mecanismo e limites de concorrência](audio-timing.md#ui-e-consumidor-gs).

## Resolução e limites

A escala interna multiplica a grade do GS; tamanho de janela/HiDPI controla
a apresentação. Ampliar a janela não cria detalhe na textura original.
O padrão é 1×; 2×/3× têm cobertura sintética. 4K, mipmaps, alpha de feedback,
entrelaçamento/timing completos e todas as cenas continuam em validação.
Não há filtro suave adicional de apresentação ativo.

Implementação: `patches/ps2-web-recomp-aa1.toml`, `ps2-web-recomp-display.toml`
e `ps2-web-recomp-presentation.toml`. [Mapa de adaptações](CONTRIBUTIONS.md).
Evidências: [AA1](evidence/aa1-audio-validation.json),
[PCRTC](evidence/gs-pcrtc.json), [sampler](evidence/gs-texture-filter.json),
[VSync](evidence/gs-vsync.json).
[Validação diferencial](differential-testing.md) · [Áudio/cadência](audio-timing.md).
