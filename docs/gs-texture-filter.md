# Precisão da amostragem de texturas do GS

**Português (Brasil)** · [English](en/gs-texture-filter.md)

C16 corrige a precisão do sampler bilinear no rasterizador CPU e nos dois
shaders GS existentes. O runtime usava pesos float e arredondava o resultado
final. O GS usa quatro bits fracionários nos pesos e trunca a interpolação
após cada eixo. Pequenas diferenças por leitura se acumulavam nos passes da
cena. A correção usa interpolação inteira, mantendo atlas, coordenadas,
primitivas e lógica do jogo. O blit de apresentação continua original.

## Referência independente

Foi reutilizado o PCSX2 v2.8.2 já existente, executável SHA-256
`10e7cc1b3180b5a9f48923f3dfc3900019cc8c0df7e280a0ea61190b86961390`.
Nenhum novo PCSX2 foi instalado ou compilado. Configurações e saídas da
comparação ficaram em uma pasta privada. O renderer Software executou sob
Rosetta e a composição usou Metal; isso não é uma execução em hardware PS2.

O gerador próprio [gs_texture_fixture.py](../scripts/gs_texture_fixture.py)
envia pontos e texturas 2×2 pelo protocolo GS. Oito padrões exercitam todos
os 256 pares de pesos, com UV 12.4 e STQ em meios passos entre frações UV.
Uma grade grava RGB diretamente; outra usa RGB constante 128 sobre zero,
de modo que o RGB visível revela o alpha filtrado. Assim são obtidas 4.096
amostras RGBA de capturas reais do motor do PCSX2, sem implementar o filtro
no gerador dos valores esperados. O stream é inteiramente sintético.

O comando usado foi **Ferramentas → Salvar Quadro Único de Despejo do GS**.
A PNG vem de `SaveSnapshotToMemory`, depois da composição, em resolução
interna sem correção de proporção. Os antigos dumps `fr...` de `GetOutput`
ficam antes dessa etapa. A aquisição desktop não participa da medição.

Os valores numéricos ficam em `tests/fixtures/texture-filter-reference.txt`;
proveniência, parâmetros e hashes estão no JSON ao lado. Não há código
PCSX2 linkado ao produto. Referências de implementação consultadas:
[GSDrawScanline.cpp](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/GS/Renderers/SW/GSDrawScanline.cpp)
e [GSVector4i.h](https://github.com/PCSX2/pcsx2/blob/v2.8.2/pcsx2/GS/GSVector4i.h).

## Regressão e aplicação

O mesmo teste de desenhos reais do runtime divergiu em 3.526/4.096 amostras
na base, tanto em CPU quanto em Metal. Exemplo UV: `80008080` em vez de
`7F007F7F`. A implementação candidata passou nas 4.096 comparações RGBA
exatas em CPU/Metal, incluindo as execuções ampliadas. A mesma referência
também é desenhada em interiores de triângulos AA1 com textura constante e
blend identidade, exercitando o segundo shader sem confundir a precisão da
textura com a cobertura da borda. O teste integrado confere a escala efetiva
retornada pelo runtime, além dos pixels.

As adaptações reproduzíveis ficam em `patches/ps2-web-recomp-aa1.toml`,
com preimage e resultado SHA-256 para `raster.cpp`, `gs.wgsl` e
`gs_aa1.wgsl`. Não se escreve no checkout fixado. A operação continua no
sampler existente, sem filtro de fonte, condição por jogo ou novo renderer.

Reprodução após bootstrap:

```sh
./scripts/check.sh --native
python3 scripts/native_smoke.py --gpu
python3 scripts/gs_texture_fixture.py --output .work/texture-reference-inputs
```

O último comando só produz entradas sintéticas para o PCSX2 já disponível.
O metadata fixa o SHA do stream; a regeneração produziu bytes idênticos.

## Tutorial em 1×

A comparação usa o mesmo frame 9.902 em 512×448. Um prefixo original de
comandos GS é preservado e o quadro é mantido para a captura; os campos de
CSR alternam, sem novos desenhos. `pcrtc_antiblur=false` conserva a mistura
do jogo e `pcrtc_offsets=false` alinha a grade interna de 512 pixels, sem
redimensionar as imagens comparadas. Isso não valida todo o canvas CRT.

Na referência instalada, automático e desligado produziram a mesma PNG
desse quadro estático. Os registradores de leitura permanecem constantes
nos quatro campos gravados. O teste não certifica movimento, transições, FFMD=1 ou todos os métodos de entrelaçamento.

| Versão | Erro médio RGB da imagem | Erro médio no recorte das fontes |
|---|---:|---:|
| C12, antes da composição correta | 5,764 | 6,076 |
| C15, composição dos dois circuitos | 4,187 | 1,536 |
| C16, sampler aplicado ao runner | 0,447 | 0,119 |

Valores por canal, escala 0–255. No recorte de 19.344 pixels, 24 ainda
diferem em mais de dois níveis; máximo 32. Restam diferenças de raster,
cor e cobertura. Não é equivalência byte a byte ou prova de campanha.
O candidato e o runner atualizado pararam em 9.906 com o mesmo total de ciclos guest;
esses tempos de captura não servem como benchmark.

Check normal, `check.sh --native`, pipeline completo com Metal e regressão
integrada dos dois samplers passaram. O runner aplicado é
`bf746e208d1331522c3b0c805e13f9cd8b404593b9302ae1d860ed0cf1ddbf32`.
`verify gow2` passou; o refresh preservou tamanho/mtime dos 157 pares EE/VU,
receipt válido e caminho/conteúdo dos saves. O diretório persistente estava vazio.
A recaptura canônica reproduziu byte a byte a imagem do candidato, SHA-256
`1148620a8cb96543adfecb2e3dcd67800761d11cec4cd2ff7f331ad788364f6f`.

Evidências: [referência final](evidence/gs-postmerge-reference.json) e
[sampler](evidence/gs-texture-filter.json). Imagens/estados comerciais ficam
somente em `.work/`. O ciclo real de save point continua separado.

Um par de combate sem captura, com janela Metal e SDL dummy, executou
900 frames por build. Mediana do contador de apresentação: 58,9/s no C15 e
58,8/s no C16; ambos consumiram 720.000 frames PCM sem falta. Parada em
12.900 com os mesmos 63.409.652.408 ciclos, processos aguardados. É uma
amostra sequencial com startup/cache diferentes, sem medida de imagens únicas,
escuta física ou demonstração de desempenho estatístico.
