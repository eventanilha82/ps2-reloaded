# Rascunhos locais para upstream

**Português (Brasil)** · [English](en/CONTRIBUTIONS.md)

Nenhum foi publicado. Todos se aplicam ao PS2 Web Recomp
`e026b971324068773eed88bf502437de9e581b6b`, sem patch de jogo.

## C1 — Shell portátil no macOS

Alvo: `scripts/port.sh`.

Trocar `${source_path,,}` por `$(printf '%s' "$source_path" | tr '[:upper:]'
'[:lower:]')`; evitar `set -u` nesse script com arrays vazios no Bash 3.2.
Manter `set -eo pipefail`. A alternativa seria exigir outro Bash, que não é
necessário para o pipeline. O teste integrado usa Bash do macOS e caminhos
com espaço, apóstrofo, acento e extensão ISO maiúscula.

Estado: validado com fixture sintética e build/exploração de GoW II SCUS_974.81.

## C2 — Embutir shaders com VERBATIM

Alvo: os dois `add_custom_command` de shaders em `CMakeLists.txt`.

Acrescentar `VERBATIM`. Sem a opção, Ninja gera argumentos `-DSRC` e `-DOUT`
com espaços parcialmente escapados, mas um apóstrofo no path abre uma quote
de shell: `unexpected EOF while looking for matching`. A falha foi reproduzida
no primeiro teste integrado; após o ajuste o mesmo caminho compila.

Estado: validado em build real ARM64 com SDL2/wgpu-native; sem alteração gráfica.

## C3 — Exit deve retornar ao host

Alvo: `runtime/src/kernel.cpp`, `case 0x04` da syscall.

Após `halt("Exit")`, marcar `c.pc |= kUnwind`. O código gerado retorna da
syscall apenas quando o PC muda. Sem unwind, o teste executa bytes após Exit
e pode terminar como missing code, apesar do primeiro diagnóstico dizer Exit.
O fixture inclui um store proibido após a syscall e verifica que ele não
acontece. Valores anteriores de RAM permanecem iguais. A análise do log agora
prioriza o motivo final de parada e não transforma um primeiro Exit em sucesso.

Estado: regressão reproduzida e corrigida no runner nativo; impacto em jogo
comercial ainda não verificado. Não altera lógica, física, IA ou clock do jogo.

As adaptações são aplicadas por funções com preimages exatos em
`crates/runtime-bridge/src/lib.rs`. O checkout upstream fica limpo. Os diffs
reproduzíveis estão em `patches/`; rever antes de atualizar o commit fixado.

## C4 — Assinatura local de executáveis no macOS

Taskgated encerrou CMake, Ninja e eerecomp com rejeição de assinatura nesta
máquina. O bootstrap normaliza assinaturas ad hoc das cópias locais; o port.sh
adaptado copia e assina o runner antes das explorações. Novos inodes evitam
alterar executáveis mapeados ou hard links de caches. É uma correção de
desenvolvimento local; distribuição/notarização continua pendente. Não há
alteração de lógica do jogo, entitlement inventado ou ferramenta global.

Uma nova rejeição do CMake ocorreu mesmo com assinatura ad hoc válida em
disco. O adaptador agora prepara ferramentas em novos inodes a cada build,
assinando o temporário antes da troca atômica. Cada execução do runner
também recebe uma cópia assinada, sem modificar o artefato cujo hash está
no receipt. A repetição de snapshots comerciais funcionou com cópias novas;
o teste sintético inclui execução depois de restaurar um artefato alterado.
O teste integrado reproduziu novamente a rejeição do eerecomp; a preparação
por build agora cobre CMake, Ninja, eerecomp e vurecomp.

## C5 — Cobertura VU no adaptador de GoW II

Alvo: integração PS2 Reloaded; referência para documentação do port.sh.

Um scan de 3.600 frames compilava principalmente a introdução. O perfil
na primeira arena mostrou o worker VU no interpretador; a captura upstream
encontrou 424 programas ausentes. Reutilizar `vurecomp` e relinkar produziu
590 entradas AOT (86 destinos de salto). O adaptador oferece `compile-vu`,
preserva o runner anterior em caso de erro e atualiza o receipt após sucesso.
GoW II explora 12.000 frames por padrão. Capturas de imagens são separadas
das medições de janela porque o upstream desativa workers nesse modo.

Estado: SCUS_974.81, Apple M4. Usuário reportou 20 → 60 FPS e áudio
aparentemente bom. Duas execuções do mesmo trecho de 1.800 frames levaram
89,34 e 32,49 s, incluindo startup (a primeira também tinha amostragem de
CPU). Sem novos misses VU no segundo trecho; pelo menos 152.100 amostras
de um teste separado não divergiram do interpretador upstream. Sem alteração
de relógio, física, lógica de combate ou algoritmo VU. Não é prova de campanha.

## C6 — AA1 geral no GS e precisão de atributos constantes

Alvo: raster.cpp, gpu.cpp e shaders GS. Linhas e triângulos precisam de
cobertura de borda, alpha de sete bits, interpolação e teste de Z sem escrita
nas bordas. Implementação própria em `patches/ps2-web-recomp-aa1.toml` e
`native/aa1_geometry.hpp`, sem condições por jogo. Inclui conservação de
atributos constantes e peso de fog 256−f. Validação: 1.600 geometrias e
53.869 fragmentos contra funções SW PCSX2 inalteradas em processo separado;
28.800 desenhos CPU e 28.800 Metal. Alpha/Z/RGB plano exatos; Gouraud admite
um nível. Não certifica todo GS ou hardware. Proveniência em `gs-aa1.md`.
Rascunho destinado ao PS2 Web; nada enviado ao PCSX2 ou outro upstream.

## C7 — Fila GS no macOS ARM64

Alvo: queue.cpp. APIs públicas de espera/despertar por endereço do macOS,
mantendo predicates, timeout e fallback. Dezoito casos exercitam wake,
timeout e cancelamento. Medições variaram também na base; não afirmar ganho
estável sem comparação do mesmo trecho e condições. Detalhes: `gs-queue.md`.

## C8 — Overflow antes da saturação do SPU2

Alvo: iop/spu2.cpp. Com 24 vozes positivas, mix × master em 32 bits inverte
sinal antes de clamp16: teste reproduziu −144 em vez de 32767. Produto e
diagnósticos passam a int64. Seis casos do mixer real passam com sanitizer
de overflow assinado. Preimages em `patches/ps2-web-recomp-spu2-wide.toml`.
Não foi provado que o limite fosse atingido na cinematic relatada.

## C9 — Transporte SDL sem descarte de blocos

Alvo: host/window.cpp. Ring SPSC e callback sem locks/alocação/espera/logs,
substituindo milhares de chamadas pequenas a SDL_QueueAudio. Backpressure,
prefill 64 ms, rampas transitórias 2,67 ms, drenagem limitada e estatísticas
fora do callback. PCM em regime estável preservado. Arquivos:
`native/audio_output.hpp` e `patches/ps2-web-recomp-host.toml`, conservando
o mapeamento de teclado. Testes: 200.000 frames concorrentes, ThreadSanitizer
e SDL dummy com 4.800 frames drenados sem perda/underrun. Latência,
sincronismo e escuta de sessões longas ainda precisam de avaliação.

## C10 — Não reconfigurar uma superfície válida após aquisição transitória

Alvo: `runtime/src/gs/gpu/gpu.cpp`. O C API fixado do wgpu-native informa
que `Occluded` conserva a validade da superfície; `Timeout` também pede
tentar novamente. Submeter trabalho já produzido e pular a apresentação,
sem `configure_surface()` nesses dois casos. Outdated/Lost/Error conservam
a recuperação anterior. Não alterar relógio, áudio ou shaders.

Regressão: `tests/gs_surface.cpp` usa Metal real e substitui apenas a
aquisição/configuração na fronteira do driver. Quinze casos verificam
tentativas repetidas, configurações e color/Z pendente. O código anterior
falha em Timeout/Occluded; o novo passa. Um par de 900 frames em GoW II
com minimizar/restaurar passou de 478 configurações/13 faltas de áudio
para uma configuração/duas faltas. Um par não é benchmark geral.
Estado: validado localmente; rascunho para PS2 Web Recomp, não publicado.

## C11 — Manter GS/Metal independente de eventos AppKit

Alvos: `host/window.cpp`, `runtime/src/gs/{gs.cpp,queue.hpp}`.
No caminho Metal do macOS com workers, manter SDL/AppKit no main e mover
o consumidor GS já existente para um único worker. Resize coalescido e
progresso passam por atômicos; não criar outra fila gráfica. Solicitar
estatísticas pelo FIFO existente e esperar sua conclusão evita acesso ao
GS pelo emulador durante o consumo. Encerrar e juntar o consumidor antes
de fechar áudio e janela. Fallback SDL e captura em uma thread conservados.

Regressões: `gs_stats.cpp` falha na base (`early=1 presents=0`) e passa
com o fence; `render_handoff.cpp` testa 200.000 publicações e resize
concorrente, também com ThreadSanitizer. Duas comparações limpas e em
ordem inversa, mesmo executável/cena/900 frames, registraram duas faltas
em cada controle com GS na UI e zero em ambos os testes do worker.
Pool RAII via API pública ObjC a cada iteração; teste sintético observa
destruição antes do fim da thread e falha no controle sem pool. Diagnóstico
real não reportou pool ausente nas três threads do host; avisos persistem
em outras threads do processo e não foram declarados resolvidos.
Estado: validação local restrita à primeira arena; escuta e campanha pendentes.
Relatório e limites: `native-cadence.md`. Nada publicado.

## C12 — Commit completo e confirmação de erros do memory card

Alvos: `runtime/src/iop/sio2.{cpp,hpp}` e `runtime/src/system.cpp`.
O flush anterior limpava `dirty` antes da escrita, truncava o destino e não
forçava dados pendentes no encerramento. Seis regressões reais foram
reproduzidas: retry perdido, card truncado por escrita parcial, alteração de
hard link, perda dentro do debounce, shutdown com sucesso apesar da falha e
aceitação de arquivo truncado. Persistência e reabertura comuns já passavam.

Helper estreito segue o contrato de troca de arquivo completo do SDK: criar
temporário exclusivo ao lado, conferir escrita/flush/sync/close e renomear.
Falha preserva o destino e mantém dados pendentes. O encerramento força o
commit; erro retorna não zero e motivo final `memory card write failed`.
Carregamento exige o formato raw de 8.650.752 bytes, sem conversão automática.
Os comandos SIO2 e dados do jogo são mantidos. Sem alteração de layout de
snapshot ou código do jogo. Upstream permanece limpo e os dois patches
possuem preimages exatos.

Oito casos SIO2/filesystem e a integração sintética Metal passaram, incluindo
refresh e VU incremental. Em 9/11, o jogo formatou/gravou o primeiro save
e um processo novo o carregou pelo menu, sem snapshot. Sobrescrita do slot 1
e novo carregamento passaram em cópia isolada. O PCSX2 existente carregou o
slot nativo e gravou um segundo slot; o runtime nativo recarregou ambos em
processos novos. Mais pontos/slots faltam. Não cobre Windows, outros formatos,
queda de energia ou kill no meio da gravação. Relatório: [memory-cards.md](memory-cards.md).
Estado: rascunho local, nada enviado ao upstream.

## C13 — Apresentação bilinear suave em escala interna nativa

Estado: experimento retirado por decisão do usuário, não proposto para envio.
O staging atual restaura o shader original, inclusive em stages antigos.
Os resultados abaixo são históricos e não certificam a saída composta PCRTC.

Alvo: `runtime/src/gs/gpu/blit.wgsl`. O blit endurecia o interior dos pixels
ampliados; a janela HiDPI desta máquina apresenta 512×448 em 1.920×1.440.
Aplicar reconstrução bilinear suave, conservando centros e clamp, como o
padrão BilinearSmooth do PCSX2. É uma escolha geral de apresentação, sem
detecção de fontes ou alteração dos dados/raster do jogo.

Sete casos com Metal real comparam o shader com um sampler linear do hardware.
O anterior passa na identidade e falha em 2×; o candidato passa em todos,
tolerância de um nível. Replay independente de quatro campos no PCSX2 SW
e comparação HiDPI do mesmo framebuffer estão em
[font-presentation.md](font-presentation.md). Não certifica hardware PS2,
todos os efeitos ou detalhe HD na fonte original. Rascunho não publicado.

## C14 — Prioridade do gamepad conectado

Alvo: `host/window.cpp`, poller existente da primeira porta. Enquanto houver
gamepad conectado nessa porta, ignorar input de gameplay do teclado. Sem
gamepad, manter todas as teclas e restaurá-las após desconexão. Mapeamento
SDL/PS2 e porta 2 permanecem existentes, sem remapear botões ausentes.

A base combinava os estados e uma tecla podia sobrescrever um eixo do
gamepad. O caso de prioridade do analógico direito falha na base; os dezoito
casos até os bytes SIO2 passam no candidato. Check normal passou. Teste
físico completo com controle substituto e campanha continuam pendentes.
O diagnóstico do DS4 anterior foi encerrado pelo usuário após os quatro
frontais responderem por ponte; nenhuma peça específica foi diagnosticada.
Estado: rascunho local, nada enviado ao upstream.

## C15 — Compor os dois circuitos de leitura do PCRTC

Alvos: GS.cpp/GPU.cpp, descritores e o compute pass `display` existente.
O runtime descartava o circuito 1 quando EN2 estava ativo. Caso próprio com
PMODE `0x8023` falha na base: azul em vez da mistura vermelho/azul.
Preservar buffers, formatos, retângulos, magnificação, MMOD/ALP/SLBG e
BGCOLOR capturado; os caminhos de CPU, captura e apresentação compartilham
o descritor. Sem filtro de fonte, mudança no jogo ou novo renderer.

Trinta e um casos explícitos em CPU e 547 CPU/Metal em cada escala 1×/2×/3×
passaram, incluindo todos os valores ALP e alphas de pixel contra o blender
fixo da GPU. Referências: manual GS Sony e PCSX2 separado. Alpha de feedback
e timing/entrelaçamento completo continuam pendentes. A referência final do
quadro estático e a precisão do sampler foram verificadas em C16.
Método e limites: [gs-pcrtc.md](gs-pcrtc.md). Estado: rascunho local, nada
enviado ao upstream.

## C16 — Precisão dos pesos no sampler GS

Alvo: `raster.cpp` e os dois shaders GS existentes. Pesos fracionários de
quatro bits e truncamento após os eixos horizontal/vertical substituem
interpolação float com arredondamento final. A fórmula inteira preserva
RGB/alpha constantes, coordenadas e código do jogo. Adaptação própria com
preimages/resultados em `patches/ps2-web-recomp-aa1.toml`.

A referência é o PCSX2 v2.8.2 já existente, em processo separado: 4.096
amostras RGBA próprias, UV/STQ, capturadas após a composição. A base falha
em 3.526; o candidato passa em CPU/Metal. A comparação do mesmo tutorial
em 1× reduz o erro médio do recorte de 1,536 para 0,119 nível por canal.
Restam diferenças; movimento, mipmaps e GS completo não são certificados.
[Método](gs-texture-filter.md). Check normal/nativo, pipeline Metal e ambos
os samplers passaram; runner aplicado e recaptura canônica idêntica ao
candidato. 157 pares EE/VU e saves preservados. Estado: rascunho local,
nada enviado ao upstream.

## C17 — Compor os analógicos na entrada por scripts

Alvo: `apply_presses` em `system.cpp` no runtime existente. A lista de
eixos centralizava os quatro canais, apagando as direções de `--press` e
retendo a entrada depois de terminar. Compor os grupos antes de aplicar os
eixos, conservar a precedência explícita durante o hold e liberar no limite
final. Sem alterações em lógica do jogo, clocks ou caminho de input físico.

Vinte verificações próprias usam parser/aplicação originais e pacotes SIO2
reais; treze divergem na base e zero no candidato. Check normal/nativo
passou; Metal completo, refresh e verify também passaram. Adaptação exata no
manifest de `system.cpp`, preservando o shutdown C12.
[Método](input.md), [evidência](evidence/scripted-input.json). Rascunho local,
nada enviado ao upstream.

## C18 — Evitar tearing na apresentação

Alvo: seleção de `g_present_mode` no `attach_surface` do GPU existente.
O Metal do M4 anuncia FIFO e Immediate; a base preferia Immediate, que pode
cortar a imagem durante a varredura. Preferir Mailbox anunciado, senão FIFO.
Não alterar o framebuffer interno, a lógica do jogo ou seus clocks.

Seis casos de capacidades exercitam a seleção real: três falham na base,
todos passam no fix. Os quinze casos de aquisição continuam passando com
trabalho Metal real. A revisão corrigiu a liberação de recursos entre casos;
a regressão final passou. Oito imagens de cinematic e ciclos finais ficaram
idênticos; janela de 1.200 frames consumiu todo o PCM, sem faltas. O usuário
confirmou que a linha sumiu. PCSX2 instalado forneceu comparação GS
qualitativa, sem boot/decoder independente. [Método e limites](gs-vsync.md),
[evidência](evidence/gs-vsync.json). Aplicado aos dois runners locais;
rascunho próprio não enviado ao upstream.
