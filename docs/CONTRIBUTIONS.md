# Adaptações gerais do runtime

**Português (Brasil)** · [English](en/CONTRIBUTIONS.md)

As mudanças locais são aplicadas ao PS2 Web Recomp fixado por staging com
preimages exatos. O checkout upstream fica limpo; código/assets dos jogos
permanecem originais. Nada foi enviado ao upstream. C13 está retirado.

| ID | Área / Area | Decisão / Design | Implementação / Implementation |
|---|---|---|---|
| C1 | Bash 3.2 | Conversão de caixa e arrays vazios portáveis | [ps2-web-recomp-port-bash32.patch](../patches/ps2-web-recomp-port-bash32.patch) |
| C2 | CMake | VERBATIM conserva argumentos de shaders | [ps2-web-recomp-cmake-verbatim.patch](../patches/ps2-web-recomp-cmake-verbatim.patch) |
| C3 | Exit | Unwind interno impede retorno ao código convidado | [ps2-web-recomp-exit-unwind.patch](../patches/ps2-web-recomp-exit-unwind.patch) |
| C4 | macOS | Cópia assinada em inode novo e troca transacional | [sign_local_tools.py](../scripts/sign_local_tools.py) |
| C5 | VU AOT | Compile-vu incremental com integridade/rollback | [lib.rs](../crates/runtime-bridge/src/lib.rs) |
| C6 | GS AA1 | Cobertura geral, atributos constantes e fog | [ps2-web-recomp-aa1.toml](../patches/ps2-web-recomp-aa1.toml) |
| C7 | Fila GS / GS queue | Wait/wake pelo mesmo contador no macOS | [ps2-web-recomp-macos-queue.toml](../patches/ps2-web-recomp-macos-queue.toml) |
| C8 | SPU2 | Intermediários largos antes da saturação | [ps2-web-recomp-spu2-wide.toml](../patches/ps2-web-recomp-spu2-wide.toml) |
| C9 | PCM | Ring SPSC, prefill, backpressure e drenagem | [audio_output.hpp](../native/audio_output.hpp) |
| C10 | Superfície / Surface | Timeout/Occluded preservam superfície e trabalho | [ps2-web-recomp-aa1.toml](../patches/ps2-web-recomp-aa1.toml) |
| C11 | UI/GS | Consumidor separado e handoff atômico de resize/progresso | [ps2-web-recomp-host.toml](../patches/ps2-web-recomp-host.toml) |
| C12 | Cards | Commit completo, retry e erro de shutdown explícito | [ps2-web-recomp-card-io.toml](../patches/ps2-web-recomp-card-io.toml) |
| C13 | Apresentação / Presentation | Retirado: blit original permanece ativo | [ps2-web-recomp-presentation.toml](../patches/ps2-web-recomp-presentation.toml) |
| C14 | Gamepad | Prioridade na porta 1; teclado retorna ao desconectar | [ps2-web-recomp-host.toml](../patches/ps2-web-recomp-host.toml) |
| C15 | PCRTC | Composição dos dois circuitos num descritor comum | [ps2-web-recomp-display.toml](../patches/ps2-web-recomp-display.toml) |
| C16 | Sampler GS | Pesos de quatro bits e truncamento por eixo | [ps2-web-recomp-aa1.toml](../patches/ps2-web-recomp-aa1.toml) |
| C17 | Input | Composição dos dois sticks e soltura de scripts | [ps2-web-recomp-system.toml](../patches/ps2-web-recomp-system.toml) |
| C18 | VSync | Mailbox anunciado, senão FIFO | [ps2-web-recomp-aa1.toml](../patches/ps2-web-recomp-aa1.toml) |
| C19 | PCM EOF | Fim PCM sinalizado antes da limpeza UI/GS | [ps2-web-recomp-host.toml](../patches/ps2-web-recomp-host.toml), [audio_output.hpp](../native/audio_output.hpp) |
| C20 | AppKit/Metal | Disponibilidade da janela evita novas aquisições durante transições; GS continua | [macos_window.mm](../native/macos_window.mm), [evidência](evidence/presentation-lifecycle.json) |
| C21 | Relógio CDVD | Conversão completa UTC → GMT+9 antes do BCD, com virada de calendário em IOP/RPC | [ps2-web-recomp-rtc.toml](../patches/ps2-web-recomp-rtc.toml), [evidência](evidence/cdvd-clock.json) |
| C22 | Controle FPU | Aliases CFC1 e bits fixos/graváveis de FCR31 por observações publicadas de hardware | [ps2-web-recomp-fpu-control.toml](../patches/ps2-web-recomp-fpu-control.toml), [evidência](evidence/fpu-control.json) |
| C23 | DIV.S EE | Causas I/D e acumuladores SI/SD; resultado numérico C47 e VU preservada | [ps2-web-recomp-fpu-arithmetic.toml](../patches/ps2-web-recomp-fpu-arithmetic.toml), [evidência](evidence/fpu-div.json) |
| C24 | SQRT.S EE / cache AOT | Helper de estado, unidade numérica C47 e atualização por revisão do gerador; rollback força novo link | [headers](../patches/ps2-web-recomp-fpu-arithmetic.toml), [codegen](../patches/ps2-web-recomp-fpu-codegen.toml), [evidência](evidence/fpu-sqrt.json) |
| C25 | Flags RSQRT.S EE | Causas I/D independentes e SI/SD acumulados; cálculo numérico e VU preservados | [headers](../patches/ps2-web-recomp-fpu-arithmetic.toml), [evidência](evidence/fpu-rsqrt-flags.json) |
| C26 | Escala interna / Internal scale | Seleção opt-in 1–8×, limites por recurso e confirmação após init; >1× experimental, fidelidade de targets aberta | [planejamento / planning](../native/gpu_scale.hpp), [evidência / evidence](evidence/internal-resolution.json) |
| C27 | SDL2 / bootstrap | VERBATIM na cópia de headers e geração Wayland em staging privado; cache separado conserva o checkout | [SDL2-native.toml](../patches/SDL2-native.toml), [evidência / evidence](evidence/macos-package.json) |
| C28 | Raster GPU / GPU raster | Bins 16×16 divididos em quatro grupos 8×8; mesma ordem por pixel, validação de VRAM/subpixels e perfil medido | [GS](../patches/ps2-web-recomp-aa1.toml), [evidência / evidence](evidence/gpu-raster-scheduling.json) |
| C29 | Descritores GS / GS descriptors | Cálculo único na CPU para textura/frame/Z; mesmo layout lógico e decode, regressão em 13 formatos e fases 1–8× | [GS](../patches/ps2-web-recomp-aa1.toml), [evidência / evidence](evidence/gpu-format-descriptors.json) |
| C30 | Coerência do decode | Páginas físicas de 8 KiB; upload só libera páginas completamente substituídas, preservando fases em bases não alinhadas | [mapa](../native/vram_pages.hpp), [evidência](evidence/gpu-decode-pages.json) |
| C31 | Capacidade de cópia local | Origem congelada compacta ou física dentro do scratch reservado; histórico de display preservado | [GS](../patches/ps2-web-recomp-aa1.toml), [evidência](evidence/gpu-local-copy.json) |
| C32 | Ordem das cópias | Eleição da última escrita por campo; caminho direto provado, recursos e grupos verificados | [GS](../patches/ps2-web-recomp-aa1.toml), [evidência](evidence/gpu-copy-order.json) |
| C33 | Ordem dos uploads | Eleição por campo e chunks ordenados; conflitos físicos de 4 MiB com framebuffer/Z/texturas pendentes | [GS](../patches/ps2-web-recomp-aa1.toml), [evidência](evidence/gpu-upload-order.json) |

[Renderização](rendering.md), [áudio/cadência](audio-timing.md), [input](input.md)
e [cards](memory-cards.md) explicam comportamento e tradeoffs. Regressões
ficam em tests/: saídas arquiteturais sintéticas, SIO2/filesystem reais,
trabalho CPU/Metal e casos de ciclo de vida. Resultados/limites ficam em
evidence/. Um novo fix exige falha na base e regressão relevante.

## C22 — Rascunho para PS2 Web Recomp

Destino: `runtime/src/cop.cpp`. CFC1 retorna zero para aliases válidos e CTC1
aceita bits que o PS2 não conserva. Aplicar a seleção de leitura e a máscara
observadas pelo ps2autotests no acesso aos registradores, sem alterar ABI,
geração de código ou aritmética. Reproduzir com
`python3 scripts/ee_reference_smoke.py --suite fpu-control`: 77 divergências
antes, 77 casos corretos depois, com expectativas externas fixadas/licenciadas.
Estado: rascunho; envio depende de verificar um impacto específico em jogo.
Os loads reais dos jogos verificam integração, sem demonstrar esse impacto.

## C23 — Rascunho para PS2 Web Recomp

Destino: `runtime/include/ps2/fpu.hpp` e `generated.hpp`. Separar causas I/D
e acumular SI/SD em DIV.S, conservando o default VU existente. O resultado
numérico vigente usa C47; nearest permanece um contrato de conversão isolado,
insuficiente para representar a unidade do console.
Reproduzir com `python3 scripts/ee_reference_smoke.py --suite fpu-div`:
50/76 células divergentes antes, todas corretas depois. Valores vêm dos
36 casos publicados do ps2autotests; flags preenchidos são projeções do
contrato. Estado: rascunho, precisa verificar impacto específico em jogo
antes de envio. Nenhuma precisão exaustiva de divisor é afirmada.

## C24 — Rascunho para PS2 Web Recomp

Destino: `recomp/codegen.cpp` e headers FPU. SQRT.S deve chamar o helper que
atualiza I/D/SI e conserva o caminho VU anterior. Os 21 resultados SQRT
publicados pelo ps2autotests têm gate próprio; o resultado numérico vigente
usa C47. Estados preenchidos são
projeções do contrato. Reproduzir com
`python3 scripts/ee_reference_smoke.py --suite fpu-sqrt`: 34/46 células
divergentes antes, todas corretas depois. A integração Rust valida a origem,
usa cache separado e refaz EE por revisão; o teste cobre falha após link,
restauração com timestamp novo, retry e reutilização de objetos.
Estado: rascunho; impacto específico em jogo ainda precisa ser verificado
antes de envio. Precisão exaustiva permanece aberta.

## C25 — Rascunho para PS2 Web Recomp

Destino: `runtime/include/ps2/generated.hpp`, somente `fpu_rsqrt`.
Tratar sinal bruto de Ft e divisor zero como causas independentes, substituir
I/D e acumular SI/SD. O caso Ft=−0/Fs≠0 pode produzir ambas as causas.
Reproduzir com `python3 scripts/ee_reference_smoke.py --suite fpu-rsqrt-flags`:
37/47 células de estado divergentes antes, todas corretas depois; PCSX2
recompilador concorda. Numérico, VU e codegen ficam intactos; dois desvios
numéricos conhecidos permanecem abertos. Estado: rascunho; impacto específico
em jogo precisa ser verificado antes de envio.

## C28 — Rascunho para PS2 Web Recomp

Destino: `runtime/src/gs/gpu/gpu.cpp` e kernel `raster` em `gs.wgsl`.
Conservar bins 16×16 e emitir quatro grupos 8×8 por bin, com mapeamento
explícito de quadrantes. Isso reduz o grupo de 256 para 64 threads sem
alterar a ordem por pixel ou aumentar as listas na CPU. No perfil finito de
GoW II em 2×/M4, o raster passou de 19,594 para 18,050 ms; esse perfil separa
passes e não mede FPS final. Regressões verificam VRAM, subpixels e replays
de GoW I/II. [Método e limites](evidence/gpu-raster-scheduling.json).
Estado: rascunho; medir FPS com foco e outros adapters antes de propor um
padrão universal. Nenhum envio upstream realizado.

## C29 — Rascunho para PS2 Web Recomp

Destino: `gpu/gpu.cpp` e `load_setup` nos shaders comum/AA1. Calcular os
três descritores de endereço no preparo CPU, mantendo as regras de formato
e o default existentes. O shader carrega os campos; o registro passa de
25 para 40 palavras. Quatro replays ABBA mediram 11,2% menos tempo de raster
no intervalo instrumentado; FPS final continua aberto. A fixture compara
VRAM e todas as fases 1–8× em 13 formatos, com decode ligado/desligado e
controle negativo. [Evidência](evidence/gpu-format-descriptors.json).
Estado: rascunho; ampliar dispositivos e medir apresentação/áudio antes
de propor um padrão universal. Nenhum envio upstream realizado.

## C30 — Rascunho para PS2 Web Recomp

Destino: `gpu/gpu.cpp`. Bases de 256 bytes não coincidem sempre com as
páginas físicas de 8 KiB. Marcar/consultar todas as páginas intersectadas;
limpar o hint apenas para páginas físicas completamente substituídas por
uploads de todos os bits. Unir intervalos contíguos antes da limpeza evita
recusar decode desnecessariamente. A fixture reproduz sete falhas da base
e verifica dez cenários na VRAM inteira em 1–8×, incluindo wrap X/Y,
lacunas e controles positivos, com decode ligado e desligado.
[Evidência e limites](evidence/gpu-decode-pages.json).
Estado: rascunho com regressão sintética e integração verificadas; isolar
impacto específico em jogo antes do envio upstream.

## C31 — Rascunho para PS2 Web Recomp

Destino: `gpu/gpu.cpp` e kernels `copy_read`/`copy_write` nos shaders
comum/AA1. Cópias acima de 1.048.576 pixels podem sobrescrever o histórico
de display ou exceder o scratch. Conservar o snapshot compacto até esse
limite e congelar a VRAM física para cópias maiores; a escrita extrai os
campos normalizados do formato. A alocação permanece igual. A fixture
reproduz a corrupção e confere cinco casos de capacidade e 13 formatos de
origem em 1–8×, com sentinela do histórico e VRAM inteira, além de controle negativo.
[Evidência e limites](evidence/gpu-local-copy.json).
Estado: rascunho com regressão sintética e integração verificadas. Isolar
impacto específico em jogo antes do envio upstream.

## C32 — Rascunho para PS2 Web Recomp

Destino: `gpu/gpu.cpp` e kernels de cópia WGSL. A execução paralela não
define a última escrita quando pixels diferentes alcançam o mesmo campo.
Manter o caminho direto com uma prova suficiente de destinos distintos;
nos demais casos, limpar índices transitórios, eleger o maior índice de
destino por campo e aplicar apenas sua origem congelada. A reprodução
preservada da base diverge em seis de 13 formatos no Metal 2×;
`tests/gs_copy_order.cpp` verifica a regressão na implementação atual.
O buffer de até 32 MiB não depende da escala. Criação de buffers/grupos
é verificada, e uma falha não permite executar com o binding de decode.
[Evidência e limites](evidence/gpu-copy-order.json).
Estado: regressão sintética e integração verificadas. Isolar impacto
específico em jogo antes do envio upstream.

## C33 — Rascunho para PS2 Web Recomp

Destino: `gpu/gpu.cpp` e kernel `upload`. Destinos com alias não podem
receber valores de pixels diferentes em paralelo. Provar a injetividade
antes de agrupar; nos demais casos, eleger a última escrita por campo e
executar chunks conflitantes em dispatches ordenados. A separação lógica
entre retângulos ou chunks da mesma imagem não prova separação física.
Conflitos com framebuffer, Z e texturas pendentes usam endereços módulo
4 MiB. Reutilizar o buffer limitado de eleição de cópias locais.
[Evidência e limites](evidence/gpu-upload-order.json).
Estado: regressões sintéticas, integração nativa e replays verificados.
Isolar impacto específico em jogo antes do envio upstream.

## C34 — Rascunho para PS2 Web Recomp

Destino: estado GS, `gpu/gpu.hpp`, `gpu/gpu.cpp` e shaders comum/AA1.
O hint de páginas não distingue campos nativos, renderizados e desconhecidos.
Manter máscaras R/U por palavra física; uploads limpam campos substituídos,
desenhos marcam escritas efetivas e cópias transportam a classificação junto
à origem congelada. O bilinear de fontes renderizadas elegíveis consulta
texel e fase da origem em vez de reutilizar a fase do destino. A seleção
considera dependências por canal, AEM, paleta e taps com peso não nulo.
O C34 conserva POINT e feedback, serializa mapas em v7 e carrega
v6 ampliado como desconhecido. O controle legado reproduz o desvio bilinear
em 2×. O C164 resolve as divergências de identidade pontual registradas
no C34 ao avaliar o plano UV/STQ na grade inteira de subpixels.
[Amostragem pontual](evidence/gs-point-triangle.json).
[Evidência e limites](evidence/gpu-source-provenance.json).
Estado: regressões, revisão independente, integração e replays verificados.
Comparar cenas com referência e resolver o custo antes do envio upstream:
o trecho GoW II em 2× mediu 47,9/47,8 FPS com falhas de áudio no C34.
Nenhum envio upstream realizado.

## C35 — Rascunho para PCSX2

Destino proposto: revisão das convenções de expansão de pontos e das áreas
copiadas em backends GS com `multidraw_fb_copy`. Um backend wgpu experimental
reutiliza o frontend, cache, seletores e shaders do GS 2.8.2. Centralizar os
quads expandidos alinha sua posição ao ponto de hardware do Metal. A cópia de
feedback precisa cobrir a borda AA1 em pixels nativos, inclusive ao ampliar;
limites com um pixel físico de margem não bastam. A profundidade anterior
pode ser preservada por snapshots DS inteiramente na GPU.

Notas de portabilidade GLSL/Naga: a expansão AEM precisa acessar colunas
dinâmicas por um vetor temporário; o caminho FMT32 não deve ler colunas não
inicializadas. Ao retirar `depth_less`, conservar o built-in `gl_FragDepth`
sem a redeclaração simples que se torna uma saída de usuário. Os cálculos do
GS permanecem iguais. [Reproduções sintéticas e primeiro boot AOT](evidence/gs-wgpu-aot.json).

O envio principal→alfa mantém as máscaras, Z, AREF e barreiras da segunda
passagem. Constantes PS têm buffers distintos: escrever outro AREF no mesmo
buffer antes de submeter o encoder alteraria também a primeira passagem.
Snapshots RT/DS são compartilhados, mas atualizados nas barreiras corretas,
inclusive entre grupos sobrepostos. `no_color` omite o attachment de cor.
Oráculos próprios/Metal e três controles com defeitos inseridos verificam
esses contratos; ainda falta aceitar cenas e desempenho do jogo completo.

Fontes de profundidade nativas e `R32F` usam uma classe de bindings sem filtro,
incluída na identidade do pipeline e na seleção do sampler. Os caminhos
`texelFetch` do GS permanecem iguais; leituras comuns de `R32F` com filtro
linear são recusadas. Oráculos próprios/Metal e controles de layout, cache
e sampler verificam a distinção. O controle de cache provoca uma rejeição
fatal de validação na submissão do wgpu-native, capturada por um guard privado.

ColorClip mantém o target RGBA16Unorm pelo contrato de ownership do GS,
preservando inicialização, área acumulada, resolução antecipada e reciclagem.
RGB usa unidades inteiras de 16 bits; alfa conserva a escala de 8 bits.
Oráculos de words e pixels, lifecycle e quatro mutações privadas verificam
as transições. A normalização `gl_FragDepth` também cobre os seis conversores
DepthOutput: a redeclaração deixava Z=0,5, ocultando geometria posterior.
A fixture verifica profundidade e visibilidade posterior. Em GoW II, um load
real volta a exibir Kratos e o feixe; um frame é próximo, não idêntico, ao Metal.

Estado: **precisa de verificação em jogo e nos backends upstream**. O gate
sintético contra Metal passa; o diferencial estrito de pontos HW/SW mantém
18 diferenças. Isso não demonstra um defeito no hardware PS2 nem homologa
um patch para todos os backends. [Código/proveniência](../native/gs_wgpu/README.md)
e [controles e limites](evidence/gs-wgpu-assessment.json). Nenhum envio externo.

O contrato de apresentação empresta targets do host e mantém GS→COPY na
mesma submissão; os caminhos de skip ainda submetem trabalho GS. Uploads usam
páginas alinhadas, staging agrupado e faixas distintas até o enqueue. FIX é
estado dinâmico e não integra a identidade do pipeline; módulos VS/PS são
reutilizados por seletor. Passes HW compatíveis mantêm o encoder aberto;
cópias, clears e trocas de RT/DS encerram o passe, preservando a ordem e o
conteúdo de profundidade. São adaptações do device, preservando shaders,
clocks e lógica guest. [Controles e limites de integração](evidence/gs-wgpu-host.json).

O device reutiliza samplers em um domínio finito e devolve texturas temporárias
de feedback ao pool existente do GS. A chave conserva os defaults documentados
de filtro/endereço; comandos pendentes retêm seus recursos após a limpeza do
cache. A redução de criações tem aceite separado de FPS/áudio.
[Contrato e controles](rendering.md#reutilização-de-recursos-no-gswgpu).

## C36 — Rascunho para PCSX2

Destino: clear ColorClip do [GS/Metal na revisão fixada](https://github.com/PCSX2/pcsx2/blob/fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3/pcsx2/GS/Renderers/Metal/GSDeviceMTL.mm#L2433).
`GSVector4::cxpr(65535, 65535, 65535, 255)` seleciona armazenamento inteiro.
Literais float preservam RGB/65535 e alfa/255 na inicialização RGBA16Unorm.
C65 aplica a correção ao GS/Metal nativo e inclui regressão pelo frontend:
coberturas independentes, soma módulo256 e preservação de alfa mascarado.
[Mecanismo e limites atuais](rendering.md#clear-colorclip-no-metal).

A evidência C35/C36 conserva as 166.782 diferenças do controle Metal
daquela revisão. Esse resultado pertence ao artefato arquivado; o critério
do componente atual usa a receita e a regressão C65. Um efeito específico
nos jogos ainda não foi isolado. [C65](evidence/gs-metal-colorclip-clear.json) ·
[Controle anterior](evidence/gs-wgpu-aot.json).

## C37 — Ajuste Apple reutilizado do PCSX2

Origem: `GSMTLDeviceInfo.mm`, `GSDeviceMTL.mm` e `tfx.metal` da revisão fixada.
O backend Metal já seleciona `BROKEN_SHADER_DEPTH` para GPUs Apple, aplica
+2⁻³² no load de vértice antes de AA1 e −2⁻³² no fragment antes do floor, e
força shader depth para teste/escrita de Z. C37 porta essa regra ao device
wgpu e ao GLSL preparado; não reivindica autoria do mecanismo upstream.

A consulta usa o adapter emprestado do host, pois `DeviceGetAdapterInfo` não
é implementado no wgpu-native fixado. A seleção combina Metal e nome/vendor
Apple; nenhuma opção por jogo. Testes próprios cobrem Z constante/inclinado,
AA1 compacto e sobreposições, com readback físico/nativo. Controles removem
cada parte do par e a seleção de shader depth. O controle Metal com seu
workaround desativado reproduz exatamente o frame defeituoso do menu GoW I.

Estado: comparação finita em M4; fidelidade das demais cenas, fluidez/áudio
com foco e outros sistemas permanecem abertos. Não há envio upstream.
[Receipts, proveniência e diferenças restantes](evidence/gs-wgpu-apple-depth.json).

## C38 — Endereços de leitura inteira no GS/wgpu

Destino: adaptação de interface do TFX Vulkan reutilizado para wgpu.
O shader Metal converte coordenadas para tipos sem sinal e usa leituras
inteiras; os caminhos comparados saturam eixos negativos e devolvem zero
além do limite superior. A robustez WebGPU permite redirecionar um endereço
inválido para um texel válido. C38 explicita a regra depois de wrap/região,
com um helper compartilhado por quatro pontos de leitura de `Texture`.
Os ramos de framebuffer fetch, samplers filtrados e decodes GS são mantidos.

Fixture própria cobre limites, UV 12.4 máximo, padrões distintos por eixo,
região/canais, depth/R32F e bypass de framebuffer fetch em 1×/2×/4×.
Controles por ponto de leitura e por política inferior mantêm seus resultados
separados. A equivalência finita não certifica casts extremos, todas as cenas,
FPS/áudio ou outras plataformas. [Receipts e limites](evidence/gs-wgpu-integer-loads.json).
Nenhum envio upstream.

## C39 — Regiões de profundidade no device GS/wgpu

Destino: nosso adaptador da API de GPU, preservando o GS reutilizado.
Uma cópia parcial de `Depth32FloatStencil8` para buffer era recusada pela
validação WebGPU. C39 lê a fonte inteira e seleciona a região no segundo
trecho, de buffer para `R32F`, preservando os bits de profundidade.
O scratch escala com a fonte; não há novo shader ou conversão pela CPU.

Fixtures próprias comparam regiões e guardas a expectativas analíticas e
ao Metal, incluindo clear pendente, destinos deslocados e padding de linhas.
Controles introduzem origens erradas. Cobertura de cenas e aceite de FPS/áudio
continuam separados. [Evidência](evidence/gs-wgpu-depth-regions.json).
Nenhum envio upstream.

## C40 — Coordenadas AA1 no device GS/wgpu

Destino: nossa adaptação de shaders do GS reutilizado. A expansão de linhas
`LineAA1` conserva o sistema original do Metal; a inversão de Y passa do
load de vértice para a atribuição da posição de saída. Duas substituições
com preimage/hash mantêm os outros seletores e as fórmulas existentes.

A grade própria detecta diferenças de geometria/interpolação em linhas
curtas, com cobertura ligada ou desligada e Always/GEQUAL. O mesmo binário
falha antes, passa com a adaptação e reproduz as falhas ao desativá-la.
RGBA é comparado integralmente; o Z bruto confirma seed e ausência de
escrita. Cobertura finita não certifica todos os backends nem FPS/áudio.
[Evidência](evidence/gs-wgpu-aa1-coordinates.json). Nenhum envio upstream.

## C41 — Sessão GS/AOT e limite do Freeze v9

Destino: nossa fronteira de integração; possível aviso ao PCSX2 sobre o estado
FIFO. `AotSession` reutiliza os caminhos GIF, FIFO e Freeze/Defrost originais,
com propriedade de thread, exclusão global e envelope fixado. Não modifica
o frontend nem os arquivos upstream.

Rascunho: Freeze v9 serializa `m_tr.total/start/end/write` e não `m_tr.buff`.
Uma leitura A parcial, seguida de leitura B e Defrost de A, devolve B no trecho
que dependia do cache omitido. A fixture própria reproduz o caso com zero ou
um qword já consumido. Nossa sessão recusa esse save/load e preserva a leitura
atual; completar o FIFO é pré-condição para salvar.

Estado: mecanismo isolado no conjunto sintético Metal/wgpu M4; impacto em
save states do PCSX2 completo não foi estabelecido. Snapshots de jogos,
primitivas incompletas e histórico GPU têm aceite separado. Omitir o guard
reproduz a falha; omitir comandos de scissor é detectado pelos padrões próprios.
O controle sem Defrost aborta e não constitui execução completa.
[Evidência e escopo](evidence/gs-wgpu-aot-session.json). Nenhum envio externo.

## C42 — Build reproduzível do host GS/AOT

Destino: integração PS2 Reloaded. Rust importa o AOT já compilado de cada
jogo e o grafo CMake do GS. Um lote de oito adaptações exatas liga o consumidor
da fila GS à sessão C41, preservando a ordenação/efeitos CPU do GIF e o
runtime/host SDL existente. Device, superfície e serviços têm propriedade
explícita e encerramento na thread GS, sem depender do host sintético.

O cache experimental inclui fontes, SDL, AOT, headers e receipt do componente.
Uma mudança de header após configurar impede instalar o resultado; restaurar
o arquivo permite retry e reutilização dos objetos. Receipt/runner normal e
cards ficam fora dos destinos de escrita. Staging valida o lote completo
antes de substituir arquivos privados.

Estado: build e replays amostrados dos dois títulos em macOS ARM64;
adoção, FPS/áudio com foco, restore GoW I e outras plataformas abertos.
[Contrato](development.md#build-experimental-do-runner-gs),
[evidência](evidence/gs-wgpu-aot-build.json). Nenhum envio externo.

## C43 — Quantização do clear RTA

Destino: PCSX2 GS/HW; rascunho, impacto em jogos ainda não isolado.
`TryTargetClear` usa `min(A * 2, 255)` para alfa inteiro até 128, enquanto
a escrita TFX usa `A / 128`. Para 94, os bytes UNORM8 são 188 e 187; a
conversão de volta à VRAM pode transformar 188 em 95. Proposta: quantizar
o clear com `(A * 255 + 64) / 128` dentro do guard existente. Só 65–127 mudam;
Ad, AA1, formatos e máscaras mantêm seus caminhos.

Uma cópia derivada da unidade GS é preparada com hashes completos; não
altera o checkout. Fixtures próprias comparam clear/TFX, RGBA físico e VRAM
para todos os alfas em 1×/2×/4×. Histórico 1× passa; reversão no mesmo binário
reproduz a falha. O teste estrito ampliado continua falhando, e o restore
GoW I mantém suas diferenças. [Mecanismo](rendering.md#alfa-dos-clears-rta-no-gs-experimental),
[evidência](evidence/gs-rta-clear.json). Nenhum envio externo.

## C44 — Histórico de dimensões no snapshot GS

Destino: integração GS/AOT e API de cache PCSX2; rascunho com escopo limitado.
O Freeze v9 não conserva o histórico de dimensões BP/BW/PSM. Recriar os targets
com alturas diferentes altera a normalização das coordenadas. O envelope GS 2
transporta chave/dimensões/idade e conserva a ordem MRU; valida antes da mutação
e aplica o histórico depois de Defrost. O formato 1 permanece legível sem ele.
A API exporta/importa a lista existente, sem modificar a política do cache.

A fixture observa os targets realmente criados após GIF próprio, com controle
que omite apenas o histórico, além de MRU/expiração e arquivos inválidos.
GoW I 1× tem imagens amostradas e GS final iguais após load; GoW II conserva
uma diferença curta no primeiro frame. Pixels GPU/entrelaçamento e estados
gerais não estão homologados. [Contrato](rendering.md#histórico-de-dimensões-nos-snapshots),
[evidência](evidence/gs-target-history.json). Nenhum envio externo.

## C45 — Resultado RSQRT EE e coerência AOT

Destino: PS2 Web Recomp/runtime e integração de build; rascunho, sem envio externo.
O cálculo anterior diverge em duas das 39 linhas RSQRT publicadas pelo
ps2autotests. Proposta: reutilizar a unidade numérica inteira PS2Float original,
do PCSX2 Dev Team, GitHubProUser67 e contribuidores, sob GPL-3.0-or-later.
Uma função C numérica alimenta o helper EE; flags C25 e aritmética VU mantêm
seus contratos. [Origem e termos](../native/ee_fpu/README.md).

Nossa integração verifica dois arquivos fixados e deriva uma unidade interna
sem alterar os corpos matemáticos. A revisão de conteúdo recompila runtime/AOT
juntos. Receipt bem-sucedido associa archive e headers; o consumidor GS recusa
vínculos ausentes ou divergentes, inclusive após refresh falho.

A fixture numérica passa 125 slots/2.064 bytes, com controle anterior de 14
diferenças e 47 casos de flags preservados. Falhas pré-compilação/pós-link,
header alterado tardiamente, retry, cache aquecido e card próprio com dados
são conferidos. O cruzamento amplo entre modelos é evidência complementar,
sem novas medições físicas. Estados/timing e desempenho dos jogos exigem
validação própria. [Método](differential-testing.md#resultado-numérico-rsqrt-ee),
[evidência](evidence/fpu-rsqrt-runtime.json).

## C46 — Transferências VIF e estado pendente

Destino: runtime PS2 Web Recomp; rascunho, sem envio externo. O decoder atual
diverge em 58 dos 570 casos VIF publicados pelo ps2autotests: WL=0, atualização
de ROW em MODE=3 e observabilidade de UNPACK sem payload. A correção usa os
mesmos loops e armazenamento, normaliza a largura do ciclo e conserva os
valores brutos dos registradores. V4_5 mantém a exceção de MODE; o shadow EE
aplica a atualização ROW necessária ao consumidor VU.

A fixture própria envia os pacotes por DMA normal e compara todos os bytes
do mailbox com observações fixadas, sem um modelo para gerar expectativas.
Controles separados de modo, estado pendente e despacho de papéis usam o
decoder/fila/serializador reais, com reversões negativas de shadow e V4_5.
A receita verifica preimage/resultado e faz substituição atômica no staging,
preservando o checkout. Consumo parcial, IRQ/stalls, concorrência e timing
continuam fora do alcance homologado. [Método](differential-testing.md#transferências-dmavif).

## C47 — Resultados DIV/SQRT da unidade EE

Destino: runtime PS2 Web Recomp; rascunho, sem envio externo. DIV.S e SQRT.S
passam pelas funções inteiras PS2Float já presentes na extração C45, com
novas entradas C e os mesmos corpos matemáticos. Flags e VU conservam seus
contratos; revisão de compilação e hashes GS/CMake mantêm o vínculo AOT.

`python3 scripts/ee_reference_smoke.py --suite fpu-divunit` verifica 359 casos
e 380 resultados contra colunas de console publicadas pelo yaps2: 77 casos/81
valores divergentes na base, zero na candidata. Vinte e uma sequências
SQRT→DIV leem também a raiz intermediária. O produtor verifica duas fontes
fixadas e preserva o notice GPL. A extração não usa expectativas de modelos.
Impacto específico em jogo, timing e precisão exaustiva permanecem abertos.
[Método](differential-testing.md#resultados-da-unidade-de-divisão-ee),
[evidência](evidence/ee-divunit-results.json).

## C48 — Cadência CRT e prazos de eventos

Destino: runtime PS2 Web Recomp; rascunho, sem envio externo. O período EE
respeita `SetGsCrt` e os overrides PAL/NTSC existentes. O próximo vblank parte
do prazo agendado; o atraso de um bloco não altera os períodos seguintes.
O load usa o timestamp do evento e os campos CRT já serializados, sem novo
layout ou alteração dos clocks, do código dos jogos ou do ABI AOT.

Seis modos possuem observações independentes do núcleo original. O gate
`python3 scripts/video_timing_smoke.py` verifica 30 execuções finitas e dois
ciclos de snapshot; fase inicial, hardware completo e AV sync dos jogos
permanecem fora desse aceite.
[Método](differential-testing.md#cadência-de-vídeo-por-modo-crt) ·
[Evidência](evidence/video-timing.json).

## C49 — NUM em UNPACK parcial

Destino: runtime PS2 Web Recomp; rascunho, sem envio externo. O contador
pendente considera os vetores representados pelo payload já recebido,
preservando a codificação NUM de VIF0, o decoder e os estados existentes.

    python3 scripts/ee_reference_smoke.py --suite vif-partial

Oitenta casos próprios contra ambos os modos EE do núcleo original:
48→0 diferenças, 23.104 bytes conferidos. O gate VIF anterior mantém 570 casos;
156 controles próprios verificam modo, estado parcial e despacho de papéis.
Dois boots GS/Metal de 600 frames passam; impacto em gameplay, visibilidade
VU e timing exigem validação própria.
[Método](differential-testing.md#num-durante-unpack-parcial) ·
[Evidência](evidence/vif-partial-num.json).

## C50 — Telemetria do GS/Metal

Destino: integração PS2 Reloaded; rascunho local, sem envio externo. O host
ativa `SetGPUTimingEnabled` do GS fixado, conserva o callback de apresentação
e drena apenas os intervalos restantes no proprietário do GS. Um acumulador
atômico alimenta o handoff SDL. O contador fica fora do snapshot e não adiciona
esperas GPU por frame. O GS/wgpu continua declarando ausência de suporte.

O target explícito `ps2_reloaded_gs_runtime_checks` verifica trabalho Metal,
pixels, dupla contagem, consultas, save/load e reinicialização sem CPU guest.
A comparação finita dos jogos preserva imagens, comandos, ciclos e estado final;
foco, título da janela, FPS/áudio e ganho de desempenho exigem medição própria.
[Contrato](performance.md#tempo-dos-comandos-gsmetal) · [Evidência](evidence/gs-metal-timing.json).

## C51 — Componente SPU2 e histórico ADPCM

Destino: integração PS2 Reloaded; possível relato ao PCSX2 sobre Freeze/Thaw.
Rascunho local, precisa de validação nos jogos e na revisão atual upstream;
nenhum envio externo. DSP, ADSR, interpolação, reverb e DMA são do PCSX2 Dev
Team e contribuidores, GPL-3.0-or-later. Nossa ponte liga RAM/registradores
IOP vivos, jobs de hardware, PCM e build verificado, sem mudar esses cálculos.

Rascunho: no pin `fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3`,
`ThawIt` limpa o cache decodificado e fornece `SBuffer` não nulo às vozes.
`GetNextDataBuffered` não decodifica enquanto esse ponteiro está presente.
Uma entrada ADPCM própria, com reverb, retomada na amostra 95 diverge em
456 valores PCM. O núcleo original independente reproduz o efeito; conservar
o bloco real referenciado e a relação nula/não nula remove a diferença de PCM,
RAM inteira e estado original dentro do processo. Não é diagnóstico causal
dos estalos anteriormente ouvidos nem afirmação sobre o hardware PS2.

A candidata conserva também IRQs e PCM pendentes. Gate reproduzível: 20 entradas,
120 arquivos estritos, 115 checks IOP reais e duas retomadas em processos novos.
O SPU2 dos jogos não mudou. Espelhamento IOP, cobertura DSP/MMIO ampliada,
EOF, estado de jogo, pacote, escuta, AV sync e desempenho permanecem abertos.
[Implementação e uso](audio-timing.md#componente-dsp-original-em-arm64) ·
[Evidência](evidence/spu2-runtime-bridge.json).

A ligação privada aos dois AOTs chega ao menu em 600 frames, com PCM. As
diferenças de imagens e timing em relação ao mixer anterior permanecem sem
expectativa independente de jogo; não são aceitas como melhora nem corrigidas
por ajuste de clock. [Controle](evidence/spu2-game-linkage.json).

## C52 — Estado e reavaliação DICR/DICR2

Destino: PS2 Web Recomp; rascunho local, sem envio externo. A adaptação geral
calcula o resumo de IRQ, aplica a máscara do canal ao registrar uma conclusão
DMA e reavalia escritas de palavra em DICR/DICR2. Conserva o bypass SIF e W1C;
concluir com o canal desabilitado não deixa um pedido espúrio para uma
habilitação posterior. Prazos DMA, clocks, jogo e formato de estado permanecem.

O núcleo original fixado fornece 792 expectativas de leitura/I_STAT e
5.148 sequências de conclusão, ack e habilitação posterior. Os oito streams
completos coincidem; o controle sem máscara conserva 2.508 diferenças de
entrega imediata e 874 após habilitação. Outros 24 casos com controlador e
contador SPU2 conferem prazos, registradores e RAM inteira. A varredura de seis
canais da escrita segue esse pin; despacho HLE, MMIO parcial e controlador
físico completo permanecem abertos. O novo DSP continua separado do produto.
[Método](differential-testing.md#dicrdicr2-do-iop) ·
[Evidência](evidence/iop-dma-irq.json).

## C53 — Finalização do produtor PCM

Destino: PS2 Web Recomp; rascunho local, sem envio externo. O loop de execução
finaliza o produtor SPU2 antes do dump WAV e do EOF do host. O mixer anterior
emite lotes completos; a candidata original entrega o lote parcial já calculado,
uma única vez. A finalização não executa DSP adicional, não avança clocks e
não muda ganho ou formato de estado. A implementação permanece sem adoção
pelos jogos até os demais critérios de integração/escuta.

O gate usa o transporte existente e contagens próprias de 0–31 e 4.064–4.095
amostras: todos os resíduos de 32, idempotência, WAV e drenagem. PCM é
comparado ao prefixo de tamanho conhecido da captura original congelada,
com os mesmos estímulos; não há alinhamento temporal ou tolerância.
[Contrato](audio-timing.md#finalização-do-produtor-pcm) ·
[Evidência](evidence/spu2-producer-eof.json).

## C54 — Seleção SPU2 no build e no estado

Destino: PS2 Web Recomp (interface runtime) e PS2 Reloaded (orquestração);
rascunho local, sem envio externo. Rust seleciona o mixer explicitamente,
associa a escolha ao cache e ao receipt, e verifica o relato do código ligado.
O CMake substitui as duas unidades IOP correspondentes. GS/Metal usa snapshot
v12 com web-recomp e v13 com pcsx2; o cabeçalho recusa outra combinação antes
do payload CPU/RAM. O padrão e os memory cards permanecem.

CLI real com ELF/ISO próprios verifica build, recursos independentes,
execução em 1×/2×/4×, restore, recusas e preservação após rebuild falho.
Receipts históricos sem SPU2 foram lidos/executados pela CLI nova. Loads dos
dois GoWs preservam 20 imagens e PCM da candidata anterior; quatro recusas
cruzadas v12/v13 antecedem o loop. Não é aceite de FPS/áudio, campanha ou
migração de snapshots privados antigos. [Evidência](evidence/spu2-build-selection.json).

## C55 — Identidade de boot no artefato GS

Implementação própria no publicador Rust. A cópia do ELF mantém o nome de
origem em `disc/<nome>`; `boot_elf_name` participa da origem verificada por
hash. Isso conserva o `argv[0]` montado pelo runtime PS2 Web. O arquivo tem
namespace próprio, nomes são componentes únicos, e a validação recusa links
no diretório. Publicação continua atômica; origens antigas conservam seu layout.

Um programa MIPS próprio observa argc/argv antes de `SetGsCrt`: a versão
anterior recebe BOOT.ELF no GS e o nome correto no boot normal. A regressão
verifica os dois caminhos pela CLI e preserva o gate de snapshots v12/v13.
O pacote atualizado, os jogos e o estado completo mantêm critérios próprios.
[Evidência e limites](evidence/native-gs-boot-identity.json).

## C56 — Estado físico dos targets GS/Metal

Destino: ponte GS/AOT própria de PS2 Reloaded; rascunho local, sem envio.
O Freeze v9 conserva VRAM nativa e omite os targets com amostras ampliadas;
Defrost/Reset limpa esses targets do cache. O envelope GS3 transporta cor RGBA8, planos f32/u8 de Z/stencil,
metadados, ordem, épocas, transferências e os quatro caminhos GIF expandidos.
Criação e política de cache continuam no frontend original; cópias Metal
preservam os bits dos planos. O getter de inventário é somente leitura na
árvore ativa auditada; nenhum arquivo original é reescrito.

A ponte valida geometria, formatos, limites, Zstd e vínculo GIF/Freeze antes
da mutação. GS1/2 são lidos sem inventar histórico; GS/wgpu conserva GS2 e
máquina/áudio conserva v12/v13. Não há regra por jogo ou espera por frame.
O gate nativo inclui continuação Metal original, passe parcial, 96 históricos,
recusas rehashed e envelope real >16 MiB; omitir apenas o binding GIF faz
falhar os quatro controles. Dois replays 2× conservam 61/61 imagens pós-load,
estado final inteiro e PCM. Interlace, vértices parciais, cenas prolongadas,
AV sync e aceite interativo permanecem abertos.
[Contrato](rendering.md#estado-físico-dos-targets-gsmetal) ·
[Evidência](evidence/gs-metal-target-state.json).

O ZIP local C56 também recompila ambos os jogos fora do checkout e reproduz
esse gate com snapshots GS3 próprios. Atualização manual preserva dados,
AOT próprio e artefato GS2 anterior. O ambiente usa dependências preparadas;
assinatura de distribuição, instalação limpa e desempenho mantêm aceite próprio.
[Qualificação do pacote](evidence/macos-gs3-package.json).

## C57 — Primitivas pendentes no estado GS/Metal

Destino: ponte GS/AOT própria; rascunho local, sem envio. O Freeze v9 não
transporta os vértices em montagem. GS4 acrescenta dados tipados dos buffers,
cursores e histórico XY, vinculados a PRIM. Um accessor na árvore auditada
reutiliza o crescimento original, sem mudar layout de classe, montagem ou
raster. A validação exclui o checksum do payload e precede Defrost; formatos
anteriores continuam legíveis sem reconstruir dados que não continham.

Transporte qualificado com geometria própria e regressão finita dos dois
jogos em 2×. O gate salvar/execução contínua permanece reprovado no GS
original; fidelidade global, timing e aceite interativo continuam abertos.
[Contrato](rendering.md#primitivas-pendentes-nos-snapshots) ·
[Evidência](evidence/gs-primitive-state.json).

## C58 — centros de texel no readback pontual

**Estado:** rascunho local, não enviado.

Em escalas inteiras pares, a reconstrução pontual pode cair numa fronteira
entre texels físicos. C58 desloca a coordenada para o centro do texel escolhido
pelo contrato `floor(N/2)`, tornando a leitura independente do recorte de
download. Reutiliza o passe existente; a receita fixa o arquivo por hashes.

A fixture usa texturas físicas próprias e expectativas escalares RGBA32/Z32
em 1×–8×, incluindo exterior do recorte. Replays dos dois GoWs em 2×
conferem imagem, estado e PCM. Fidelidade geral e demais formatos permanecem
com aceite próprio. [Dados e limites](evidence/gs-readback-center.json).

## C59 — interrupções VIF e MARK

**Estado:** rascunho local, não enviado; impacto específico em jogo não
demonstrado pelo oráculo de componentes.

Destino: `runtime/src/vif.cpp`. Separar INT de VIS/parada para `MARK(I)`,
conservar MRK até escrita EE em MARK e expor VPS de decodificação quando
um comando seguinte estiver bloqueado. A adaptação é geral, por opcode,
sem alterar lógica do jogo, clocks, ABI ou formato de estado.

Reproduzir com `python3 scripts/ee_reference_smoke.py --suite vif-irq`: seis
observações publicadas de console, oito palavras divergentes na base e zero
após a correção. O gate VIF contém 360 controles de estado/papéis com
ASan/UBSan. Diferenças da referência em FIFO/reset são mantidas separadas;
chain, backpressure, fronteiras e timing exigem cobertura adicional.
[Método](differential-testing.md#interrupções-vif-e-mark) ·
[Evidência](evidence/vif-interrupts.json).

## C60 — Condição de desvio DMA

Rascunho para PS2 Web Recomp, não enviado. Destino: `runtime/src/cop.cpp`.
`cpcond0` retorna true incondicionalmente; BC0F/T/FL/TL deixam de observar um
canal selecionado ainda incompleto. Ler D_PCR.CPC0–9 e D_STAT.CIS pelos
handlers MMIO existentes; true significa que todas as flags selecionadas estão
ativas. Prioridades e máscaras de interrupção não participam. Edições FCR,
clocks, ABI, scheduler DMA e layout serializado permanecem intactos.

Reproduzir com `python3 scripts/ee_reference_smoke.py --suite cpcond`:
seis observações publicadas da condição e oito contratos próprios de desvio,
delay e annul; seis palavras divergentes na base e zero após a correção.
O núcleo original coincide nos dois modos EE; controles MMIO/estado têm
escopo próprio. Impacto específico em jogo e timing DMA completo seguem abertos.
[Método](differential-testing.md#condição-de-desvio-dma) ·
[Evidência](evidence/dma-condition.json).

## C61 — Histórico de layouts nos uploads

Rascunho para PCSX2, não enviado. Destino: `GSState::Write`, na revisão
fixada em `fd9d310`. O histórico EE→GS combina retângulos por DBP, mantendo
o descritor antigo. Incluir DBW/DPSM na condição de união evita descrever
um upload novo com o formato ou a largura anterior. Transferências com
a mesma chave preservam a união e a ordem; sem regra por jogo ou asset.

A receita `patches/pcsx2-gs-upload-history.toml` fixa preimage e resultado.
O teste interno `--upload-history-only` do componente nativo usa IMAGE/HWREG:
94 checks, 34 falhas na base e zero corrigidas. O builder real reproduz o
positivo; replays 2× dos dois GoWs preservam imagens, PCM e GS4. Impacto
visual específico em jogo não isolado. Retângulos são hints de preload;
cobertura completa, aliases e as falhas estritas existentes mantêm aceite
próprio. [Mecanismo](rendering.md#histórico-de-layouts-nos-uploads) ·
[Evidência](evidence/gs-upload-history.json).

## C62 — Inicialização dos índices Metal

Rascunho para PCSX2, não enviado. Na revisão `fd9d310`, o blit que preenche
`m_expand_index_buffer` escreve um recurso `Untracked` sem uma dependência
para a primeira leitura indexada. Marcar esse buffer como `Tracked` usa a
ordenação do Metal, conservando índices/shaders e sem acrescentar espera CPU.
A receita altera apenas essa opção e confere preimage/resultado.

Reproduzir a cópia própria com `--metal-init-only`. O alvo opcional
`ps2_reloaded_gs_metal_init_checks` atrasa a inicialização na GPU, fora da
produção. No Apple M4, seis reversões erram os 4.096 pixels; seis corrigidas
e três controles de produção passam. O builder real e os replays 2× dos
GoWs preservam imagens, PCM e GS4 frente ao C61. A causa única de uma falha
histórica e o aceite gráfico geral não são inferidos desses controles.
[Mecanismo](rendering.md#inicialização-dos-índices-no-metal) ·
[Evidência](evidence/gs-metal-initialization.json).

## C63 — União exata das regiões sujas

Rascunho para PCSX2, não enviado. Destino: `GSTextureCache::AddDirtyRectTarget`
na revisão `fd9d310`. A decisão de coalescer recorta os dois operandos ao
`m_valid`, mas une os originais. Uma região externa pode colapsar na borda e
incluir um intervalo nunca escrito. Comparar os operandos originais mantém
os critérios existentes de união no mesmo domínio do resultado.

A receita de readback contém as duas substituições com hashes. Reproduzir
no componente Metal com `--dirty-union-only`: 84 cenários próprios e oracle
escalar; a reversão falha e a correção passa. O arquivo participa da identidade
Rust do componente. Replays 2× preservam as imagens amostradas, PCM, ciclos e
GS4 dos dois GoWs. Impacto específico nos jogos e aceite geral seguem abertos.
[Mecanismo](rendering.md#união-exata-de-regiões-sujas) ·
[Evidência](evidence/gs-dirty-union.json).

## C64 — Invalidação de uploads parciais

Rascunho para PCSX2, não enviado. Destino: `GSState::FlushWrite` na revisão
`fd9d310`. A altura conservadora pode incluir pixels sem payload recebido.
A correção invalida os spans efetivamente entregues, calculados pelo cursor
original; preserva o swizzler único e a invalidação antiga nos casos sem
alinhamento, com destino divergente, direção não admitida ou wrap.

A receita de uploads reproduz C61/C64 com hashes completos. O teste
`--upload-spans-only` distingue ledger lógico de 13 formatos e imagens físicas
CT32 em 1×–4×; reversão falha e correção passa. As fontes do teste participam
da identidade do componente. Os replays 2× dos GoWs mantêm o aceite finito
registrado na evidência; não demonstram reparo visual específico nem FPS.
[Mecanismo](rendering.md#pixels-entregues-por-upload-parcial) ·
[Evidência](evidence/gs-upload-spans.json).

## C65 — Clear ColorClip nativo

Correção de tipo no divisor do clear adiado, aplicada à base C64. Reutiliza
o device Metal e seus shaders. O teste nativo diferencia a entrada adiada
da mesma cor materializada e deriva a soma por coberturas originais do GS.
O build vincula o include de regressão à identidade do componente.
[Contrato e validação](evidence/gs-metal-colorclip-clear.json).

## C66 — Coerência de targets no GS/Metal

Correções gerais sobre o GS fixado: cobertura física conservadora, proteção
dos bits CPU pendentes, sincronização antes de `Map`, crescimento ordenado
e permissão de descarte baseada na escrita atual. Reutiliza geometria,
shaders, swizzlers e formatos de estado existentes; as receitas consolidadas
reproduzem os hashes finais sem alterar o checkout original.

`--partial-growth-only` diferencia a C65 da implementação corrigida em
48 cenários de 1×–4×. Nearest conserva campos por amostra; filtragem usa
referência independente com os shaders originais. A opção H4 ForceBilinear
mantém a semântica Alpha8 do fallback, distinta da conservação literal de
nibbles. O build e os replays dos GoWs têm aceite finito próprio.
[Mecanismo](rendering.md#upload-filtrado-e-coerência-da-vram) ·
[Evidência](evidence/gs-target-coherence.json).

## C67 — Seleção lógica MIN/MAX EE

Chave unsigned preserva codificações de zero, subnormais e expoente estendido
nos helpers escalares EE. O gerador existente seleciona os helpers novos;
VU, comparações e flags conservam sua implementação. Receitas validam
preimages/resultados e acionam a revisão AOT existente; o staging CMake GS
acompanha o fingerprint EE sem alterar a lógica gráfica.

Implementação: [headers](../patches/ps2-web-recomp-fpu-arithmetic.toml) e
[gerador](../patches/ps2-web-recomp-fpu-codegen.toml). Expectativas numéricas:
ps2autotests fixado, ISC. [Gate e limites](evidence/fpu-minmax.json).

## C68 — Estado de threads EE por campos

A receita do kernel substitui o POD de threads por campos explícitos nos
novos formatos e mantém a leitura legada. Uma política compartilhada escolhe
os identificadores por família, sem mudar headers AOT, guest, renderer ou DSP.
A preparação comum cobre builds e refresh; a identidade GS inclui a política.
A regressão usa o kernel real com padrões por campo, padding variável,
truncamento em todos os bytes, valores `wait` inválidos e mapas de threads.

[Implementação](../patches/ps2-web-recomp-thread-state.toml) ·
[Contrato](architecture.md#snapshots-e-threads-ee) ·
[Evidência](evidence/kernel-thread-fields.json).

## C69 — Staging de execução limitado

Integração Rust própria: o mesmo staging por jogo recebe um arquivo novo,
assinado/verificado antes da troca pelo SDK. O bundle é reutilizado por
identidade e cada log conserva sua origem; artefatos e cards permanecem
separados. Sem mudança no código recompilado ou no renderer.
[Contrato](development.md#staging-de-execução-no-macos) ·
[Regressão](../tests/test_launch_staging.py) · [Escopo](evidence/launch-staging.json).

## C71 — Histórico de ociosidade no GS5

API de dados em `GSRenderer.h` expõe os contadores já existentes do VSync
anterior. O codec transporta os dois campos antes dos targets e restaura
depois da validação/Defrost; detecção de ociosidade, envelhecimento, layout
da classe e shaders permanecem originais. A receita tem hashes completos e
participa da identidade da árvore ativa e do componente.

Metal lê GS1–4 e Vulkan lê GS4 com os limites do histórico ausente. Os testes
separam desenho de IMAGE, reproduzem a falha omitindo um campo e conservam
recusa de truncamento/trailing data. O build informa GS5 e confere o envelope
real no smoke de integração. [Contrato](rendering.md#histórico-de-frames-ociosos-nos-snapshots) ·
[Evidência](evidence/gs-idle-frame-history.json).

## C83 — Feedback de anexos no Vulkan

`GSDeviceVK::UpdateHWPipelineSelector` conserva os flags de feedback para
framebuffer fetch mesmo sem pedidos de barreira explícita do frontend.
Reutiliza os predicados, descritores, subpasses e shaders originais. Sem fetch,
o ramo anterior é preservado. A receita com hashes integra staging e cache;
uma fixture própria compartilhada verifica cor/transparência/DATE em todos os
pixels. [Implementação](../patches/pcsx2-gs-vulkan-feedback.toml) ·
[Contrato](rendering.md#feedback-do-destino-no-vulkan) ·
[Escopo](evidence/gs-vulkan-feedback.json).

## C191 — EFU escalar na VU1

`ERCPR`, `ESQRT` e `ERSQRT` usam as entradas PS2Float já vinculadas em
`ps2runtime`. O intérprete e o código AOT compartilham o helper existente.
O staging verifica o header e o código do interpretador e inclui ambos na
revisão do build. A regressão cobre 48 resultados de P após `WAITP` e `MFP`.
[Aritmética](../patches/ps2-web-recomp-fpu-arithmetic.toml) ·
[Interpretador](../patches/ps2-web-recomp-vu-efu.toml) ·
[Evidência](evidence/vu-efu-scalar.json).

## C192 — EFU vetorial na VU1

`ESADD`, `ERSADD`, `ELENG` e `ERLENG` usam as entradas de multiplicação,
soma, divisão e raiz já vinculadas. `ESUM` preserva o resultado de cada
soma intermediária no formato PS2. O cálculo compartilhado publica a
palavra bruta em P. A regressão do C191 passa a cobrir 128 resultados.
[Aritmética](../patches/ps2-web-recomp-fpu-arithmetic.toml) ·
[Evidência](evidence/vu-efu-vector.json).
