# Fontes do tutorial e apresentação em 1×

**Português (Brasil)** · [English](en/font-presentation.md)

**Experimento C13 retirado.** O usuário rejeitou a suavização de apresentação
como solução para fidelidade GS. Este documento conserva a investigação
histórica. Em 6/11, o staging passou a restaurar o blit original fixado,
inclusive sobre um shader antigo materializado. A regressão falha com C13
e passa com a restauração; a suíte sintética completa com Metal passou.
A composição PCRTC tem [correção geral e testes próprios](gs-pcrtc.md).
Em 7/11, a [comparação pós-composição](gs-texture-filter.md) confirmou a
melhora e revelou a precisão incorreta do sampler. C16 corrige esse caminho
interno em 1×. A validação usa o PCSX2 já instalado; movimento/deinterlace
completo seguem pendentes.

O usuário confirmou áudio limpo nos dois trechos curtos de combate e voltou
a apontar baixa qualidade/suavização nas letras das orientações. O problema
relatado era a aparência das letras, diferente da antiga ausência de contorno
dos símbolos corrigida pelo AA1.

## Comparação da mesma cena

O frame interno 9.902 permanece **512×448, escala 1×**, SHA-256
`f2eaf5dded78956b235d609883f1938e5cfb2fabddb739c8a2e55dbd3d80d212`.
Quatro campos de comandos GS da mesma cena foram reproduzidos no renderer
software do PCSX2 oficial v2.8.2, sem boot independente, BIOS ou card do usuário.
Não equivale a uma captura de hardware PS2 ou validação do jogo inteiro.
As imagens `fr...` usadas vieram de `GSRendererSW::GetOutput`, antes da
mistura PCRTC. A comparação de framebuffer não valida a saída composta final.

O gravador privado conserva os valores decodificados, incluindo Q, e importa
a VRAM inicial sem alteração. Uma textura quadriculada própria, enviada por
GIF e desenhada por sprite, validou o replay. Protótipos reiniciavam Q entre
pacotes ou serializavam UV/FOG com 64 bits; esses campos de GSVertex têm
32 bits. Foram corrigidos antes da comparação final. Uma importação lógica
PSMCT32 também chegou ao mesmo resultado da importação direta corrigida;
isso não demonstra diferença nos layouts de VRAM dos runtimes. Executáveis,
estados, dumps e imagens do jogo ficam somente em `.work/`.

No campo equivalente, a região das letras tem erro absoluto médio de
**1,58 nível por canal**, numa faixa de 0–255, frente ao PCSX2. Há diferenças:
não é equivalência byte a byte nem certificação de todo o GS. A comparação
mostra que a forma recortada das letras já está em grande parte no raster
original em 1×; o atlas não foi substituído.

## Diferença na janela HiDPI

O monitor observado tem 4.480×2.520 pixels e área lógica 2.240×1.260.
A janela padrão de 960×720 pontos usa 1.920×1.440 pixels de apresentação.
Essas dimensões não são resolução interna do jogo.

O blit upstream conserva áreas de cor constante dentro de pixels ampliados,
reduzindo a transição bilinear às bordas. Esse filtro mais duro evidencia
degraus nas letras. O
[padrão do PCSX2 v2.8.2 é BilinearSmooth](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/Pcsx2Config.cpp#L719).

C13 testou bilinear suave no **shader de apresentação existente**. O ajuste era
geral: não detecta fonte, HUD, título ou endereço do jogo. Preserva o raster,
texturas, AA1, resolução interna, clocks e transporte de áudio. Não cria
detalhe de fonte HD; muda a reconstrução dos pixels ao ampliar a imagem.

## Verificação

O [teste histórico de C13](https://github.com/eventanilha82/ps2-reloaded/blob/15de868cd7d4ad290e19e3fd74583c9c3454d693/tests/gs_presentation.cpp)
comparava o blit real com um sampler bilinear do
hardware, em texturas offscreen e com pixels sintéticos próprios. Sete casos
cobrem identidade 1:1, escalas inteiras e fracionárias, redução, proporções
diferentes e clamp. O anterior passa na identidade e falha em 2×; o novo passa
nos sete casos, tolerância de um nível. A referência não reimplementa a fórmula
de interpolação em CPU.

O mesmo framebuffer do tutorial foi apresentado offscreen em 1.920×1.440.
Na região de orientações, o filtro anterior difere do sampler suave em
95.418 de 281.688 pixels, acima da tolerância. O novo tem **zero pixels acima
de um nível**; o erro médio por canal é 0,035. Isso comprova a política de
ampliação, sem alegar igualdade completa com a saída do console.

Resultados e limites: [font-presentation.json](evidence/font-presentation.json).
Uma primeira montagem do teste usou um buffer sem COPY_DST; foi corrigida
antes de comparar base/candidato. A regressão registrada usa buffers válidos.
Esses sete casos foram retirados do check atual junto da política rejeitada.
O check atual exige que o staging restaure o original byte a byte, inclusive
sobre uma versão antiga, sem alterar o checkout upstream.

Composição dos dois circuitos PCRTC, deinterlace e fidelidade completa de
texturas/efeitos continuam sendo problemas distintos para validação geral.
