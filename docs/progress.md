# Estado de engenharia

**Português (Brasil)** · [English](en/progress.md)

Atualizado em 29/11/2026. As páginas técnicas registram decisões e mecanismos.
Os resultados e seus limites ficam em `evidence/`.

Direção do produto: um fluxo genérico ISO→AOT→execução→save/load→cache.
GoW I/II são a base de regressão para M5–M7.
A [bancada M8](compatibility.md#bancada-de-generalização) diversifica
motores e mecanismos com uma terceira ISO comercial.

| Área | Estado |
|---|---|
| Suíte nativa | Headers alinhados ao runner, controle RSQRT vinculado à receita vigente e retomada CRT no formato 24. `check.sh --native` passou os 189 testes base, 18 suítes diferenciais e 30 execuções CRT. Revisão independente aprovada. [Escopo](evidence/native-suite-requalification.json) |
| Candidato M7 | ZIP ARM64 `1c055c0` extraído fora do checkout. Bootstrap público, ISO própria→EE/VU AOT→GS/Metal 1×/2× e retomadas integrais passam. O teste incluído verifica quadros, escalas, descoberta e timeout. CLI, compiladores originais e inventário preservados. Assinatura ad hoc. [Mac](evidence/macos-stock-bootstrap-consumer.json) · [Bloqueio CI Linux/Windows](evidence/macos-m7-candidate.json) |
| GoW I — The Hydra Attacks | Reloaded e PCSX2 chegam ao altar e gravam o slot 4 em replays contínuos desde o slot 3. A montagem do replay de referência foi corrigida para aplicar os comandos no quadro certo. As duas gravações carregam pelo menu nos dois runtimes. [Nativo](evidence/gow1-the-hydra-attacks.json) · [Referência](evidence/gow1-pcsx2-continuous-hydra.json) |
| GoW I — Timing no altar da Hydra | Boots independentes cancelam o diálogo de save e chegam aos mesmos baús. Ambos registram +480 vblanks e +480 entradas do último job. Os intervalos EE diferem em dois ciclos. Fase absoluta e RAM divergem. [Escopo](evidence/gow1-hydra-altar-timing.json) |
| GoW I — VU AOT até Poseidon | Com 514 gravações, o candidato zera 390.743 chamadas interpretadas até o menu de save e 14.501 na carga do slot 4 pelo menu. Os pares em 2× conservam estado inteiro, PCM, ciclos, imagens amostradas e card. [Escopo](evidence/gow1-vu-poseidon.json) |
| GoW I — Convés dos arqueiros | A partir do slot 3, o nativo supera o puzzle da caixa, sobe e atravessa o corredor até a passarela, com estado final igual ao replay retomado. Um replay contínuo no núcleo original do PCSX2 sobe o convés dos arqueiros, atravessa a cabine e chega à mesma passarela. [Referência](evidence/gow1-pcsx2-archer-walkway.json) No candidato VU, dois replays 2× zeram 50.894 e 75.072 chamadas interpretadas, com estado, PCM, ciclos e capturas idênticos. [Escopo](evidence/gow1-archer-deck.json) |
| Flags aritméticos EE | O/U/SO/SU usam o status já calculado pelo modelo. Sete valores publicados e 19 controles próprios conferidos; nos dois GoWs em 2×, ciclos/PCM/imagens coincidem e o estado muda apenas nos flags esperados. Retomadas inteiras e CLI release em cache conferidas. Física/timing independente, campanhas e AV/FPS abertos. [Escopo](evidence/ee-arithmetic-flags.json) |
| Primeiro build no Mac | ZIP de origem limpa `28e176fc`: bootstrap em extração nova e builds GoW II→GoW I desde as ISOs, com checkout/Homebrew/rede negados no build. Cache 1×/2× por título e reabertura GoW II 2×; 2.879 entradas conservadas nas aberturas. Consumidor sem `card.ps2` materializado; cards originais externos preservados. Host preparado/áudio dummy; instalação em outro Mac, AV/FPS e confiança Apple abertos. [Escopo](evidence/macos-fresh-install.json) |
| VU AOT GoW II | Candidato com 631 gravações e 708 funções. Na arena do Colosso em 2×, chamadas interpretadas de 753 e 853 para zero em duas rotas. Estado inteiro, PCM, ciclos, imagem e card coincidem em cada par. Janela, áudio físico e desempenho mantêm validação própria. [Escopo](evidence/vu-aot-gow2.json) |
| GoW II — Eastern Ramparts | Reloaded e PCSX2 cruzam a ponte desde o slot 3 e voltam à escadaria após derrota. A referência drena os orbs na primeira carga e valida uma rota separada que reabastece vida e magia antes da travessia. [Save](evidence/gow2-eastern-ramparts-save.json) · [Reinício](evidence/gow2-pcsx2-arena-restart.json) · [Primeira carga](evidence/gow2-pcsx2-blade-transfer.json) · [Reabastecimento](evidence/gow2-pcsx2-refilled-arena.json) |
| GoW II — primeira carga com magia | Com retomadas da rota reabastecida, PCSX2 drena os orbs e mantém magia. No replay recomposto desde o boot, a mão permanece na arena. Mesmo limite de quadros e ciclos, 24 capturas comuns e 11 membros do estado final divergentes após a fronteira. [Comparação](evidence/gow2-pcsx2-refilled-first-charge.json) |
| GoW II — Return from Hades | Um boot contínuo AOT + GS/Metal a partir de Eastern Ramparts vence o Colosso, escapa da estátua e volta de Hades. O slot 4 gravado no altar e os três anteriores carregam pelo menu em processos novos. O núcleo original PCSX2 2.8.2 também carrega o slot 4 e chega ao altar. [Return from Hades](evidence/gow2-return-from-hades.json) |
| Cobertura de cópias do GS | Metal 1×/2×/4× preserva o gradiente e a lacuna nativa das fixtures. O replay em Hades perde as linhas em 2×/4× e conserva ciclos e PCM. O controle de GoW I com o mesmo runtime conserva imagem e estado em 2×. [Escopo](evidence/gs-sprite-copy-coverage.json) |
| Aritmética EE/ACC | 380 linhas numéricas publicadas em 430 contextos/13.888 bytes, preservadas no gate atual. Histórico na CPU/contexto, registros atuais/legados e máquina inteira própria conferidos; formatos 24–33 preservados. Flags completos, VU, jogos/timing e FPS mantêm aceite próprio. [Contrato numérico](evidence/ee-accumulator.json) |
| Superfície Metal | Suspensão usa o ramo original de apresentação pulada e conserva a camada até a parada do owner. Teste com fila AppKit ocupada e NSView sem janela confirma progresso GS/VRAM, resize e primeiro quadro após restaurar em 1×/2×/4×. Na regressão C111, as retomadas 2× dos GoWs mantiveram estado, PCM, ciclos, imagens e cards. Áudio/minimizar/fullscreen reais seguem abertos. [Mecanismo](evidence/metal-surface-lifecycle.json) · [Jogos](evidence/metal-surface-games.json) |
| Entrada ISO | Os dois builds recebem o ELF já validado, corrigindo divergência de caixa/barras em `BOOT2`. Mesma ISO própria passou de falha de extração a execução normal; GS/Metal próprio 1×/2× preserva pixels, EE/VU e cache. Jogos/AV/FPS e outros hosts mantêm aceite próprio. [Escopo](evidence/generic-boot-binding.json) |
| Build genérico | Perfis automáticos para títulos sem cadastro; IDs/opções dos GoWs preservados. ISO própria passou por descoberta EE/VU, AOT e GS/Metal em 2×/1×, com FIFO/VU literais, verificação e AOT em cache preservado. Terceiro jogo real e AV/FPS continuam abertos; o fluxo próprio Linux/Windows está qualificado separadamente. [Escopo](evidence/generic-iso-profile.json) |
| Windows | Fluxo público ISO→EE/VU AOT→GSDevice12 aprovado na CI Windows x86_64/WARP com ambos os mixers: registro/run/verify, 11 execuções por mixer, recursos locais, três controles de integridade, rebuild interrompido e cache SHA/mtime. Boot/FIFO/VU, estados integrais, Win32/áudio dummy e nove casos SIO2/card por mixer conferidos. Jogos, AV/GPU físicos, FPS, ciclo incremental e entrega de consumo continuam abertos. [Escopo](evidence/windows-aot-host.json) · [Contrato](development.md#prova-do-host-aot-windows) |
| Diagnóstico de ferramentas | Doctor público conferido nos três alvos: 11 casos de inspetor, 11 chamadas reais no Mac, corrupções/aliases no Windows e cache antes/depois do AOT no Linux; SHA/mtime e ausência de state preservados. [Escopo](evidence/native-tool-diagnostics.json). [Contrato](development.md#diagnóstico-das-ferramentas) |
| Contratos da CLI | Mac: projeto/precedência, frames/escala 1×/3×/8× e deadline reais. Continuação nativa direta com ambos os mixers: VU 1→0, dump completo EE/IOP/SPU2 e ciclos iguais, corrupção recusada, cancelamento/retry e inputs anteriores preservados. Jogos/AV/FPS, matriz completa e repetição Linux/Windows permanecem abertos. [Matriz](cli-validation.md) · [Incremental](evidence/native-incremental.json) · [Execução](evidence/cli-options.json) |
| Candidatos de distribuição | Payload conferido no check normal pelo mesmo validador do pacote. CLI release gerada/extraída nos três hosts. Linux consome ISO própria com dependências novas, Vulkan/X11 virtual e estados integrais. Mac consome GoW I/II pelos pacotes GS/Metal fora do checkout: AOT novo, VU incremental/refresh, duas sequências comparadas e cache 1×/2× com card preservado; GoW I inclui ZIP/recibo retidos e cópia recebida verificada. Hosts preparados; assinatura Mac ad hoc. Consumo Windows, instalação limpa, AV/FPS e confiança de distribuição continuam abertos. [Comum](evidence/framework-packages.json) · [Mac](evidence/macos-native-consumer.json) · [Pacote GoW II](evidence/macos-gow2-consumer.json) |
| Feedback Vulkan C83 | Leitura do destino conserva anexos/subpass com framebuffer fetch: 24 casos literais Metal e 48 Linux ARM64 passam; base falhava nos nove casos DATE. Menu GoW I restaurado com fetch ativo, com diferenças residuais em relação ao Metal; fidelidade/Linux AV/FPS separados. [Escopo](evidence/gs-vulkan-feedback.json) |
| Alinhamento GIF C81 | Ponte conserva o alinhamento SIMD do GS para payloads VIF: 96 casos em Metal e Linux x86 sob QEMU; seis estados anteriores por backend e replays 2× dos GoWs preservados. Qualificação comercial Linux e aceite AV/FPS separados. [Escopo](evidence/gs-transfer-alignment.json) |
| Build ISO nativo | Fluxo com ISO própria aprovado no Mac e na CI Linux x86_64/Lavapipe: descoberta EE/VU, AOT, registro, execução e retomada integral; efeito VU37/controle0. Linux acrescenta 172 checks GS e X11 virtual normal/com aquecimento. Importação legada dos GoWs conserva replays curtos 2×; jogos Linux e AV/FPS físicos continuam abertos. [Escopo](evidence/native-iso-build.json) |
| GoWs — ISO direto | Mac/GS-Metal/PCSX2 SPU2: os dois títulos completam descoberta até combate, AOT, VU incremental, refresh e abertura pelo cache. GoW I acrescenta duas sequências de input, com estado inteiro/PCM/ciclos/imagens preservados e VU interpretada zerada em ambas. Comparações finitas em 2×; física/timing independente, campanhas e AV/FPS continuam abertos. [GoW I](evidence/gow1-native-iso-lifecycle.json) · [GoW II](evidence/gow2-native-iso-lifecycle.json) |
| Capacidade de estado nativo C78 | Metal/Vulkan compartilham teto de 576 MiB, com codec e limites internos preservados. Estados pouco compressíveis 1×/4×, mutação/restore, resave integral e continuação em processo novo conferidos no Mac e Linux ARM64/Vulkan por software; três limites da ponte e regressão 2× dos GoWs passam. Máquina inteira grande, jogos Linux e AV/FPS mantêm aceite próprio. [Escopo](evidence/native-state-capacity.json) |
| Pedidos de snapshot C77 | Encerramento atende save no ponto seguro, fecha a fila e informa erros/cancelamentos. Host original: 18 casos próprios no Mac; ambos os GoWs em 2× conservam estado inteiro, PCM, ciclos e imagens após save na parada/retomada. Campanhas, janela/áudio e desempenho continuam abertos. [Contrato e limites](evidence/state-request-lifecycle.json) |
| Cobertura VU GoW I C76 | Candidato GS/Metal com 408 gravações e 507 entradas AOT, conservando as 500 anteriores. Retomadas curtas 2×: 156/676/806→0/0/0 chamadas VU1 interpretadas; 601 frames: 15.626→0. Estado inteiro, WAV/PCM, ciclos e imagens amostradas idênticos. Progressão, FPS e adoção continuam abertos. [Escopo](evidence/vu-aot-gow1.json) |
| M4 | Integração funcional inicial de GoW I concluída: ARM64, menu/cinematic e gameplay no navio |
| MIN/MAX EE C67 | Ordenação lógica sem flush de entrada: 72 linhas publicadas, 432 contextos AOT e mailbox integral. Base: 18→0 divergências de resultado; flags/VU preservam o contrato anterior. AOT/GS novos dos GoWs em perfis isolados; retomadas 2× conservam estado salvo, ciclos, quatro imagens amostradas e hashes PCM. [Escopo](evidence/fpu-minmax.json) |
| Estado de threads EE C68 | Campos explícitos de 756 bytes e leitura legada; 10.784 controles próprios. Nos dois GoWs em 2×, estado novo/antigo retomado coincide com estado final contínuo inteiro, ciclos, imagens amostradas e PCM. Portabilidade integral e aceite global abertos. [Escopo](evidence/kernel-thread-fields.json) |
| Histórico ocioso GS5 C71 | Dois campos do VSync anterior preservam a idade do cache após load. Controles separados de desenho/IMAGE em Metal e Vulkan; ambos os GoWs em 2× conservam estado final GS5 inteiro, ciclos, duas imagens amostradas e WAV/PCM nas execuções comparáveis. Escuta, janela, FPS e campanhas continuam abertos. [Escopo](evidence/gs-idle-frame-history.json) |
| Staging macOS C69 | Um executável de execução por jogo, renovado/assinado por abertura; bibliotecas reaproveitadas por identidade e origem por log. Dois lançamentos reais de EE/GoW I/II conservam o payload, sem crescimento na segunda sessão. Instalação/recuperação globais abertas. [Escopo](evidence/launch-staging.json) |
| M5 | Em execução: validação por jogo, persistência, cenas, input e timing |
| M7 | Reparo manual macOS conferido após SIGKILL e falha de gravação; pacote íntegro reaplicado no mesmo caminho, com cache/AOT/cards preservados e GoW II em boots 1×/2× sem rebuild. Mac preparado, ad hoc; instalação limpa, confiança Apple e demais alvos abertos. [Escopo](evidence/macos-update-recovery.json) |
| GS/Vulkan C70 | Componente original em Linux ARM64/Lavapipe: 64 checks de desenho, FIFO, estado e planos D32/S8. GS/Metal conserva 17.305 casos sem falhas; 502 inputs preservados. Builder Rust e os mesmos 64 checks aprovados na CI Linux x86_64/Lavapipe; jogos e desempenho Linux abertos. [Escopo](evidence/gs-vulkan-component.json) |
| Readback CT/Z | Oito layouts em 1×–4×: conversão/fase, máscara de 24 bits e VRAM inteira conferidas em 768 recortes; suíte estrita aprovada. Só teste e documentação; crescimento/dirty/aliases e cenas abertos. [Escopo](evidence/gs-native-readback.json) |
| Campos CT24/H8 | Escritas RGB24/Alpha8 em targets CT32 conferidas em 1×–4×; complemento, crescimento, consumidor e FIFO. Regressão permanente de 80 cenários e suíte estrita aprovadas; executáveis dos jogos preservados. Fidelidade ampliada e aceite interativo abertos. [Escopo](evidence/gs-layout-fields.json) |
| Crescimento CT16/CT16S | 16 cenários sintéticos em 1×–4× com nearest cobrem IMAGE parcial/completa, crescimento entre páginas, cópia para CT32 e os dois FIFOs. A inversão de um bit do payload é detectada em cinco comparações por cenário. [Escopo](evidence/gs-ct16-growth.json) |
| Coerência GS/Metal C66 | Campos CPU/GPU, crescimento e cobertura conservadora no opt-in. Flush estrito aprovado; retomadas 2× dos dois GoWs conservam 61/61 imagens, estado final inteiro, ciclos e PCM, com controles. Fidelidade geral e aceite de janela/FPS permanecem abertos. [Escopo](evidence/gs-target-coherence.json) |
| M6 | Prioridade GS/Metal no macOS; seleção por alvo e build experimental Rust/CMake. CLI opt-in qualificada; adoção, transições e aceite dos dois jogos pendentes; GS/wgpu experimental |
| Investigação de pixels GPU — anterior a C56 | Contrafactual privado de cor recupera o primeiro frame 2× dos dois GoWs e 96 históricos próprios em 1×/2×/4×; controle de subpixels volta a falhar. Prova privada anterior à integração C56 abaixo; cobertura ampliada mantém aceite próprio. [Escopo](evidence/gs-target-pixels.json) |
| Identidade de boot C55 | Nome ELF/argv[0] original preservado por origem; contrato legado e controles de caminho. Programa MIPS e artefatos corrigidos dos dois jogos conferidos no ZIP. [Contrato](evidence/native-gs-boot-identity.json) · [Pacote](evidence/macos-native-gs-update.json) |
| Build GS/Metal C47 | Rust/CMake importa AOT coerente dos dois jogos; 8.490 casos próprios/871.375.320 verificações sem falhas em 1×/2×/4×. Load real e dez capturas 1024×896 por jogo, com teardown explícito e cards preservados; foco/FPS/áudio e adoção pendentes. [Escopo](evidence/gs-metal-build.json) |
| Estado físico GS/Metal C56 | GS3 conserva cor/Z/stencil, cache e GIF; 8.893 casos próprios sem falhas. GoW I/II em 2×: 61/61 imagens pós-load, estado final inteiro, ciclos e PCM iguais à execução contínua. Capacidade acima de 16 MiB conferida; entrelaçamento, campanhas, escuta/FPS e timing independente abertos. [Escopo](evidence/gs-metal-target-state.json) |
| Readback pontual C58 | Fase física explícita no passe original; 576 comparações RGBA32/Z32 em 1×–8× com exterior preservado. Gate GS/Metal e replays 2× dos dois jogos conferidos; formatos/interações restantes e aceite interativo abertos; C66 confere Flush estrito. [Escopo](evidence/gs-readback-center.json) |
| Clear ColorClip C65 | Divisores float preservam RGB e alfa no clear adiado do GS/Metal. Regressão nativa em 1×–4× e builds/replays dos dois jogos conferidos; aceite geral permanece aberto; C66 confere o Flush estrito. [Escopo](evidence/gs-metal-colorclip-clear.json) |
| Uploads parciais C64 | Invalidação pelos pixels recebidos, swizzler original e fallbacks preservados. Ledger de 13 formatos e RGBA físico CT32 em 1×–4×: reversão com 2.534 diferenças/asserts e correção sem falhas. Builds/replays 2× dos GoWs conferidos; coerência geral e aceite interativo abertos. [Escopo](evidence/gs-upload-spans.json) |
| Regiões sujas C63 | União exata dentro/fora de `m_valid`, sem preencher gaps. 84 cenários próprios; reversão com 581 falhas e correção sem divergências. Builder e replays 2× dos GoWs preservam imagens/PCM/ciclos/GS4; interações ampliadas e aceite interativo abertos. [Escopo](evidence/gs-dirty-union.json) |
| Índices Metal C62 | Dependência do primeiro desenho indexado rastreada pela GPU. Reversão controlada falha em seis processos; correção passa nos seis e em três controles de produção. Builder/replays 2× dos dois jogos preservam imagens, PCM e GS4; gate estrito conferido em C66; aceite geral permanece aberto. [Escopo](evidence/gs-metal-initialization.json) |
| Histórico de uploads C61 | GS opt-in separa destinos por DBP/DBW/DPSM, preservando união compatível e ordem. Regressão IMAGE/HWREG: 34→0 falhas em 94 checks; builder real e replays 2× dos dois jogos conferidos. C66 confere Flush estrito; aceite interativo permanece aberto. [Escopo](evidence/gs-upload-history.json) |
| Primitivas pendentes C57 | GS4 conserva vértices, cursores e ring XY. Transporte em 918 casos e 61 imagens pós-load por GoW conferidos; C66 complementa a coerência de cache e passa no conjunto estrito de Flush. Fidelidade geral e aceite M6 permanecem abertos. [Transporte](evidence/gs-primitive-state.json) · [Coerência](evidence/gs-target-coherence.json) |
| Seleção SPU2 C54 | Build Rust/CMake opt-in, cache/receipt/log, v12/v13 e receipt histórico. Replays GS2 registraram diferença no primeiro frame; C56 a resolve nos dois intervalos medidos, com estado final inteiro e PCM iguais. Pacote local conferido; escuta, AV sync e adoção padrão abertos. [Build](evidence/spu2-build-selection.json) · [Estado e limites](evidence/spu2-game-state-roundtrip.json) |
| Finalização PCM C53 | 64 contagens próprias iguais ao PCM original: todos os resíduos de 32, WAV, idempotência e drenagem do transporte existente. Clocks/DSP preservados; escuta, AV sync e adoção ainda pendentes. [Escopo](evidence/spu2-producer-eof.json) |
| IOP DICR/DICR2 C52 | Resumo, máscara de conclusão e reavaliação: 792 escritas e 5.148 sequências de conclusão/ack/habilitação iguais ao núcleo original. Prazos/RAM em 24 casos DMA conferidos. Boots preservam 19 capturas/PCM; saves carregados pelos menus. HLE e MMIO parcial abertos. [Escopo](evidence/iop-dma-irq.json) |
| Reuso SPU2 ARM64 C51 | Componente experimental Rust/CMake sobre RAM/DMA/scheduler IOP reais: 20 entradas/120 arquivos iguais à referência, 115 checks e duas retomadas em processos novos. Estado conserva blocos ADPCM em consumo e PCM pendente; ASan parcial sem achados. Espelhamento IOP e aceite dos jogos abertos; mixer vigente preservado. [Escopo](evidence/spu2-runtime-bridge.json) |
| Ligação SPU2/jogos — privada | AOT/GS/Metal de ambos conclui boots de 600 frames até o menu com PCM não nulo. Somente 2/10 imagens GoW I e 3/9 GoW II coincidem com o mixer anterior; controle repetido GoW I é idêntico. Timing independente, gameplay, estado, escuta e adoção abertos. [Escopo](evidence/spu2-game-linkage.json) |
| Fidelidade SPU2 | Oito entradas próprias contra o mixer original; diferenças MMIX/VMIX, passagem entre núcleos e ENVX preservadas. Comparador retorna 1; produto inalterado. Reverb habilitado nos dois estados de jogo inspecionados; DSP/escuta/AV sync abertos. [Método](audio-timing.md#fidelidade-spu2) · [Falhas](evidence/spu2-routing.json) |
| Timing GS/Metal C50 | Tempo dos comandos pela API original; 63 controles próprios em 1×/2×/4×. Replays 2× dos dois jogos preservam 20 capturas, comandos, ciclos e snapshots finais completos. Sem aceite de FPS/áudio/janela. [Escopo](evidence/gs-metal-timing.json) |
| Bibliotecas GS/Metal | Oito dylibs e avisos por hash, com load paths relativos e assinatura ad hoc; programa próprio em 1×/2×/4×, 13 controles negativos e cópia fora do projeto. GoW I/II completam boots de 600 frames em 2× com Homebrew/cache GS negados. Sem aceite de janela/FPS/áudio real ou pacote final. [Escopo](evidence/macos-gs-libraries.json) |
| Entradas GS no pacote | Archive/shaders por hash, build/replays fora do checkout e execução sem Homebrew/cache GS. Programa próprio em 1×/2×/4× e DSP original conferidos no ZIP atualizado; dependências preparadas. Janela/FPS/áudio físico e instalação limpa abertos. [Escopo](evidence/macos-native-gs-update.json) |
| CLI GS nativo | `build-gs` e `verify/run --native-gs`: publicação atômica, recursos próprios e dez controles de recusa. Programa próprio em 1×/2×/4×; builds/boots finitos de GoW I/II em 2×, sem janela e com áudio dummy. Aceite de FPS/áudio permanece aberto. [Escopo](evidence/gs-native-cli.json) |
| Captura EE e rotinas GoW I | Hook/breakpoint qualificados com programa próprio. Uma rotina real coincide nas 171 palavras e nos 32 MiB com a mesma entrada; outra difere em 13 palavras/oito bytes, com diferença SQRT SSE/PS2Float isolada. Sem aceite global de estado/timing. [Método](evidence/ee-pc-alignment.json) · [Rotinas](evidence/gow1-leaf-state.json) |
| Rotinas AOT GoW II | Mesma entrada original e archive normal: uma rotina coincide em 171 palavras/32 MiB; outra difere em nove palavras/seis bytes. SQRT e DIV isoladas em 1 ULP; controles alteram 12 bytes de saída por rotina. Hardware, estado global e timing abertos. [Escopo](evidence/gow2-leaf-state.json) |
| Cadência CRT C48 | Seis modos comparados com o núcleo original; 30 execuções AOT e dois ciclos de estado. Erro acumulado zero nos intervalos medidos; fase inicial, timers completos e timing/AV sync dos jogos pendentes. [Escopo](evidence/video-timing.json) |
| Condição DMA C60 | Constante BC0 substituída pelas flags selecionadas. Seis observações publicadas e oito contratos de delay/annul: 6→0 palavras divergentes, 352 bytes iguais. 196.914 controles MMIO/estado passam. Ambos os GoWs preservam 20 imagens amostradas/WAV em 2×; estados brutos diferem apenas em padding de Thread. Timing independente segue aberto. [Escopo](evidence/dma-condition.json) |
| Interrupções VIF C59 | Seis observações de console, MASK/STAT completos: oito palavras divergentes na base e zero na correção. Estado, MRK/MII/STC/INTC e papéis em 360 controles ASan/UBSan. GoWs em 2×/3.001 frames preservam 20 capturas e WAV; estados diferem em MRK/padding. FIFO/chain/timing mantêm aceite próprio. [Escopo](evidence/vif-interrupts.json) |
| Seletor VIF em fill | Mínimo V4-32 no runtime atual: 16 fluxos/32 observações por programa, controles ROW e comando seguinte. A referência depende do word seguinte no seletor X0; latch físico/correção abertos. Decoder e gate estrito preservados. [Escopo](evidence/vif-fill-selection.json) |
| Formatos VIF — diagnóstico | 3.984 fluxos/7.968 observações; AOT mantém 2.652 observações/31.367 palavras divergentes. Crivo C++/JIT identifica W indeterminado e limites do buffer compartilhado; 30.951 palavras ainda diferem onde ambos concordam. Sem mudança de runtime ou expectativas. [Matriz](evidence/vif-formats.json) · [Crivo](evidence/vif-reference-engines.json) |
| Continuação VIF | 80 streams/160 observações; 46.144 bytes iguais em AOT e ambos os modos EE originais. Memória/ROW sem reset intermediário; histórico de UNPACK abortado isolado no oráculo, sem alteração de runtime. Console físico/timing abertos. [Escopo](evidence/vif-stream.json) |
| VIF NUM parcial C49 | 80 casos próprios contra os dois modos EE do núcleo original: 48→0 divergências; 23.104 bytes iguais. Gates anteriores: 570 casos e 156 controles de estado/papéis sem falhas. Dois boots GS/Metal 2× de 600 frames; gameplay/timing e visibilidade parcial VU abertos. [Escopo](evidence/vif-partial-num.json) |
| Saves | GS/Metal: Shipwrecked Vessel e The Hydra Attacks em GoW I. Bathhouse, Palace, Eastern Ramparts e Return from Hades em GoW II. Save/load pelos menus, com leitura pelo núcleo original e retorno ao gameplay em boots novos. Cards canônicos preservados; filesystem completo, estado/timing globais e campanhas abertos. [GoW I](evidence/gow1-save-slot-interop.json) · [Troca GoW II](evidence/gow2-save-slot-interop.json) · [Eastern Ramparts](evidence/gow2-eastern-ramparts-save.json) |
| Revalidação GoW I C47 | Segunda Hydra e transição ao trecho submerso observadas no nativo e na referência original com input gravado. Checkpoints/frames distintos; não há igualdade de estado ou timing. [Escopo](evidence/gow1-hydra-c47.json) |
| Prova GS por hardware | PCSX2 2.8.2 sem CPU guest: 184.320 comparações de pixels, readback físico/nativo e freeze/defrost; sem jogo ou medição de FPS |
| Prova GS + AOT | Fixtures: 65.319 verificações por escala em 1×/2×/4×; replay contínuo/retomado com estado inteiro igual. GoW II em 2×/4× observado pelo usuário; corte de áudio na troca de janelas e desempenho da correção permanecem abertos |
| Avaliação GS + wgpu | 39 casos sintéticos/60.672 pixels conferidos no M4: pipelines GS, textura, blending, feedback ordenado, DATE por cópia e profundidade; três controles detectam cópia congelada. Backend completo, variantes, cenas e FPS pendentes |
| Fixture device GS + wgpu C35 | 14.431 casos/33.220.622 verificações sem falhas em 1×/2×/4×; grade curta AA1 C40 em 2×. Controles estritos mantêm 18 diferenças de pontos HW/SW e 166.782 de clear Metal |
| Recursos GS/wgpu | Cache limitado de samplers e reutilização do pool GS para feedback RT/DS. Gate ampliado: 33.223.222 verificações sem falhas; mipmaps e reutilização suja com comandos pendentes. 57 capturas 2× e comandos dos dois jogos preservados; avaliação com foco indica melhora, ainda sem aceite de fluidez/áudio |
| Comandos Metal — prova privada | Agrupamento no wgpu reduz 51.001→2.402 buffers no trecho medido. Tempo −8,2% contra o protótipo de alocação adiada: janela headless de 600 frames, duas amostras por variante. 57 capturas/comandos preservados; biblioteca padrão e aceite de FPS/áudio permanecem separados |
| Cobertura VU AOT — prova privada | O recompilador existente acrescenta 18 programas de GoW II: 7.985→0 chamadas por falta de programa no replay. Snapshot serializado de 42 MB, sete imagens retomadas e 27 do boot preservados. Custo médio −41,1% no trecho headless 2× de 600 frames, duas amostras por versão e variação entre execuções. Build vigente, fidelidade completa e aceite de FPS/áudio permanecem separados |
| AOT GS + wgpu | GoW II carrega Rhodes Bathhouse pelo host SDL/áudio existente. Avaliação atual em 2×: melhor versão até agora segundo o usuário, ainda com travadas/falhas de áudio; 21 faltas em 4.500 frames e foco nas 78 amostras. Sem aceite sustentado. Controle GS/Metal em 2× aprovado no trecho; integração continua experimental |
| Profundidade Apple C37 | Ajuste do Metal/PCSX2 portado ao GLSL antes de AA1, com seleção pela identidade do adapter |
| Leituras inteiras C38 | Saturação inferior por eixo e zero no limite superior, conforme o Metal observado. GoW I em 2×: delta máximo cai de 62 para 1 nos três frames comparados; GoW II preserva os três frames anteriores. Comandos GS iguais; headless não certifica FPS/áudio |
| Regiões de profundidade C39 | 348 resultados por backend com bits f32, padding, guardas e clear pendente conferidos. A API recebe a fonte inteira; a região é selecionada no buffer GPU |
| Sessão GS/AOT C41 | Fronteira pública de propriedade/GIF/FIFO/estado e 57 capturas 2× preservadas. Recusa leitura FIFO pendente; histórico de dimensões tratado em C44. Estado geral, produto/janela/áudio abertos |
| Clear RTA C43 | Quantização do clear alinhada à escrita TFX. Domínio completo de alfa em 1×/2×/4×; histórico 1× conferido. Históricos ampliados permanecem abertos |
| Histórico GS C44 | Novo snapshot conserva dimensões/MRU/idade. GoW I 1×: 107 capturas retomadas e GS final iguais; GoW II: GS final igual, primeiro frame com delta 1. Formatos antigos legíveis; estado geral aberto |
| Referência de estado GS | Metal direto conserva o mesmo histórico nativo da fixture. Controle GoW II reproduz o efeito do primeiro frame em 1×/2×; intervenção sem load isola a classe de cache associada a targets. Históricos ampliados continuam reprovados |
| Build GS/AOT C42 | Rust/CMake compila runtime/host com AOT existente dos dois jogos; staging auditado, grafo GS exportado e cache separado. 57 capturas 2× preservadas; adoção, estado completo e FPS/áudio com foco abertos |
| Coordenadas AA1 C40 | 6.920 casos próprios em 2×; RGBA estrito, visibilidade e seed Z. Controle no mesmo binário: 540 diferenças antes, zero com a adaptação e 540 na reversão; apenas a conversão de coordenadas muda |
| Cenas GS/wgpu | 30 amostras GoW I e 27 GoW II em 2×, com comandos GS coincidentes. C40 reduz o delta máximo de GoW I de 35 para 2; GoW II mantém as 27 capturas e delta máximo 3. Diferenças residuais, FPS/áudio e cobertura ampliada permanecem abertos |
| Recursos GS + wgpu | Quatro shaders preparados em Rust com hashes de cada etapa; header embutido e checado pelo CMake. Gate repetido sem arquivos GLSL externos |
| Build GS + wgpu | Rust verifica 2.934 originais intactos e uma árvore ativa coerente com quatro adaptações. Fontes/includes/PCH conferidos antes/depois do build; exporta targets para o runner C42 |
| Resolução interna | Seleção 1–8× e capturas 4096×3584 conferidas; C34 trata o bilinear de targets elegíveis. >1× permanece experimental, com identidade POINT/STQ, efeitos e FPS sustentado abertos |
| Oráculo EE | Fixture própria com 52 casos; 896 bytes iguais no AOT nativo e nos dois modos EE do PCSX2 2.8.2; gate reproduzível, timing e estados de jogos abertos |
| Referência sem janela | Core original PCSX2 2.8.2, frontend privado e 1.338 fontes/headers usados conferidos. Ambos os modos EE reproduzem os 896 bytes congelados; replay GoW I de 300 frames repete dez capturas, com oito diferenças no controle de input neutro. Referência x86_64/Rosetta; sem equivalência AOT, aceite de timing ou desempenho. [Escopo](evidence/pcsx2-headless-reference.json) |
| Controle FPU | C22: 77 casos e 1.296 bytes iguais às observações de PS2 publicadas pelo ps2autotests; recompilador PCSX2 concorda, interpretador diverge; aritmética/exceções abertas |
| Divisão EE | C23: 76 casos/1.280 bytes; 36 resultados de hardware publicados, flags por contrato e variantes próprias; regressões de conversão e VU preservada |
| Raiz EE / cache | C24: 46 casos/800 bytes; todos os 21 resultados SQRT publicados; upgrade de gerador, falha/rollback/retry e cache aquecido verificados |
| Flags RSQRT EE | C25: 47 casos/816 bytes de FCR31 verificados; resultado numérico tem gate separado C45 |
| Resultado RSQRT EE C45 | PS2Float integrado em novos builds/refreshes: 14→0 diferenças em 125 slots/2.064 bytes, com os 47 casos de flags preservados. Revisão coerente runtime/AOT, vínculo archive/13 headers, falha/rollback/retry e cache aquecido conferidos. Replays privados 2× dos dois jogos preservam 57 imagens/comandos GS; RAM muda em 40/64 bytes. Runners normais e candidata gráfica preservados; sem medição de FPS/áudio. [Escopo](evidence/fpu-rsqrt-runtime.json) |
| Resultado DIV/SQRT EE C47 | Corpos PS2Float já reutilizados expostos por entradas C; flags/VU preservadas. Gate de 359 casos/380 valores: 77→0 casos e 81→0 valores divergentes, 5.808 bytes conferidos. Inclui 21 sequências SQRT→DIV com leitura intermediária; observações de terceiros. GoW I conclui replay privado e GoW II carrega pelo menu; equivalência de cenas/estado e timing abertas. [Escopo](evidence/ee-divunit-results.json) |
| Transferências VIF C46 | 58→0 casos divergentes em 570 observações publicadas/164.224 bytes. Mais 84 controles próprios de V4_5, estado pendente e papéis EE/VU; controles negativos detectam 4/22 falhas. Staging privado e fonte original conferidos; replays 2× preservam 57 imagens/comandos GS e regiões EE dos snapshots C45. Demais seções diferem em 11/14 bytes. Replays não exercitam preenchimento; valores sem máscara, consumo parcial, concorrência e timing abertos. [Escopo](evidence/vif-differential.json) |
| CLIP VU | 16 programas/28 leituras FCGET publicadas em VU0 e projeções VU1 separadas. AOT/rápido/exato: 9.280 bytes iguais; controles confirmam registro e seletores. Sem mudança de runtime ou homologação de 24 bits/timing. [Escopo](evidence/vu-clip.json) |
| Snapshots normais C47 | GoW I/II: contínuo/retomado em trechos de 1.200 frames, snapshot final inteiro, ciclos e dez imagens pós-corte iguais por jogo. Controle de liberação de input detecta mudança de estado/imagens. Consistência finita v7; precisão PS2 e GS experimental permanecem separados. [Escopo](evidence/game-state-roundtrip.json) |
| Progressão histórica GoW I | Dois primeiros encontros da Hydra/QTE e rota até Shipwrecked Vessel, desde checkpoints; nado, rede, vigas e cinematic dos arqueiros concluídos |
| Replay histórico GoW I | Convés até a vitória na segunda Hydra: 14.100 frames sem loads intermediários; snapshot final inteiro e 117 capturas iguais aos nove segmentos |
| Precisão EE em GoW I | Controle atual/C45-C46: 14.100 frames, 117 capturas iguais; frame final e ciclos coincidem; 33 bytes de estado diferentes. O roteiro antigo tem outro desfecho no controle atual; primeira etapa curta divergente C23. Card novo/formatado não explica a diferença observada; referência independente pendente. [Escopo](evidence/gow1-precision-replay.json) |
| Referência GoW I | PCSX2 2.8.2: rota até o convés, um baú e início da segunda Hydra observados; comparação qualitativa, sem equivalência de frames/estados; combate de referência não concluído |
| GoW II | Bathhouse, Palace e Eastern Ramparts carregam no nativo e na referência. O nativo vence o Colosso e grava Return from Hades após atravessar Hades. Nativo e referência abrem o slot 4 no altar. [Return from Hades](evidence/gow2-return-from-hades.json) |
| Gráficos | AA1, PCRTC, sampler e VSync gerais no runtime existente |
| Raster GPU | C28: quatro grupos 8×8 por bin 16×16; VRAM/subpixels 1–8× e replays de ambos os jogos preservados; perfil GPU medido, comparação de FPS com foco ainda aberta |
| Descritores GPU | C29: cálculo único por setup; 13 formatos/decode e fases 1–8× conferidos no Metal; replays dos dois jogos preservados, FPS sustentado aberto |
| Coerência de decode | C30: páginas físicas e wrap X/Y; dez cenários em 1–8×/decode on-off, gates nativos e replays de ambos os jogos preservados |
| Capacidade de cópia | C31: snapshots dentro do scratch reservado; 144 casos em Metal 1–8× e replays de ambos os jogos, sem alteração de cards ou código gerado |
| Ordem das cópias | C32: 184 cópias em Metal 1–8×, controles de recursos e retorno ao decode, gates nativos e replays dos dois jogos verificados; cards e código gerado preservados |
| Ordem dos uploads | C33: 432 cenários Metal em 1–8×, 92 pares CPU, quatro controles de encerramento e replays dos dois jogos; cards e 588 arquivos AOT preservados |
| Origem e amostragem | C34: regressões de mecanismo e estados verificadas; GoW II em 2× mediu 47,9/47,8 FPS com falhas de áudio. Controle parcial em 59,8; protocolo ABBA completo não atendido |
| Áudio/UI | C20 preserva trabalho GS durante indisponibilidade AppKit; controles e limites na evidência |
| Input | Teclado/scripts com regressões SIO2; controle físico substituto pendente |
| Relógio CDVD | C21 conserva o calendário GMT+9. A diferença GoW I de nove horas foi isolada na versão/fuso OSD, com o mesmo card intacto; padrão do produto preservado. [Causa e limites](evidence/osd-calendar.json) |
| Próximo fechamento | Validar GS/Metal em 2× com foco, áudio e transições nos dois jogos; ampliar 4× após esse aceite. Ampliar fases CRT e estados/timing dos jogos na M5 |

## Contratos vigentes

- GoW I e II compartilham PS2 Web Recomp → wgpu → Metal. Fontes AOT,
  receipts e saves são próprios de cada título; refresh preserva persistência.
- A prioridade é estabilizar o GS/Metal do PCSX2 no macOS com EE/VU AOT e
  o host SDL/áudio existente. Rust seleciona o backend por alvo; Vulkan/Linux
  e D3D12/Windows têm componente e pipeline público ISO→AOT→GS qualificados
  com programas próprios na CI x86_64. Jogos, AV/GPU físicos, desempenho e
  pacotes Linux/Windows mantêm qualificação própria.
  GS/wgpu permanece experimental; os runners vigentes são preservados até
  o aceite do substituto nos dois jogos, nas transições e no desempenho.
- C18 mantém apresentação sincronizada. C19 publica EOF ao fim do produtor
  e torna o último PCM visível antes da drenagem.
- C20 sinaliza disponibilidade pelo AppKit e evita novas aquisições quando
  a janela não pode apresentar. GS compute/readback continuam; callbacks
  de falha preservam a recuperação SDL. Aquisições já iniciadas não são canceladas.
- Escuta limpa nos trechos observados não certifica AV sync prolongado.
  Builds, gameplay inicial, saves e campanha mantêm critérios separados.

Apresentação, uploads, caches e passes HW: [contratos, controles e limites](evidence/gs-wgpu-host.json).
Profundidade Apple e replays por jogo: [C37](evidence/gs-wgpu-apple-depth.json).
Leituras inteiras e comparação atual: [C38](evidence/gs-wgpu-integer-loads.json).
Regiões de profundidade e cobertura ampliada: [C39](evidence/gs-wgpu-depth-regions.json).
Coordenadas AA1 e cenas atuais: [C40](evidence/gs-wgpu-aa1-coordinates.json).
Fronteira de sessão e estado: [C41](evidence/gs-wgpu-aot-session.json).
Build e integridade do host AOT: [C42](evidence/gs-wgpu-aot-build.json).
Histórico de dimensões e restore: [C44](evidence/gs-target-history.json).
Referência Metal e reconstrução de cache: [controles e limites](evidence/gs-state-reference.json).
Reutilização de recursos e prova de agrupamento Metal: [contrato e evidência](evidence/gs-resource-reuse.json).
Cobertura VU AOT: [GoW II e custo headless](evidence/vu-aot-coverage.json) ·
[GoW I no GS/Metal](evidence/vu-aot-gow1.json).

[Matriz por jogo](compatibility.md) · [Plano mestre](master-plan.md) ·
[Renderização](rendering.md) · [Áudio/cadência](audio-timing.md).

Evidências: [integração GoW I](evidence/gow1-shared-runtime.json),
[prova isolada GS/Metal](evidence/gs-hardware-proof.json),
[prova experimental GS + AOT](evidence/gs-aot-proof.json),
[avaliação GS + wgpu](evidence/gs-wgpu-assessment.json),
[boot AOT GS/wgpu e adaptações GLSL](evidence/gs-wgpu-aot.json),
[EE/FPU/memória independente](evidence/ee-differential.json),
[controle FPU C22](evidence/fpu-control.json),
[divisão EE C23](evidence/fpu-div.json),
[raiz EE/cache C24](evidence/fpu-sqrt.json),
[flags RSQRT C25](evidence/fpu-rsqrt-flags.json),
[resultado RSQRT/cache C45](evidence/fpu-rsqrt-runtime.json),
[transferências VIF C46](evidence/vif-differential.json),
[CLIP e caminhos VU](evidence/vu-clip.json),
[precisão EE no replay GoW I](evidence/gow1-precision-replay.json),
[resolução interna C26](evidence/internal-resolution.json),
[agendamento do raster C28](evidence/gpu-raster-scheduling.json),
[descritores GS C29](evidence/gpu-format-descriptors.json),
[coerência das páginas C30](evidence/gpu-decode-pages.json),
[capacidade de cópia C31](evidence/gpu-local-copy.json),
[ordem das cópias C32](evidence/gpu-copy-order.json),
[ordem dos uploads C33](evidence/gpu-upload-order.json),
[origem e amostragem C34](evidence/gpu-source-provenance.json),
[pacote macOS e bootstrap C27](evidence/macos-package.json),
[replay de estados GoW I](evidence/gow1-state-replay.json),
[progressão GoW I](evidence/gow1-progression.json),
[replay das vigas GoW I](evidence/gow1-beam-replay.json),
[replay do convés GoW I](evidence/gow1-deck-replay.json),
[segunda Hydra e controle independente](evidence/gow1-second-hydra.json),
[saves GoW I](evidence/gow1-save-cycle.json),
[interoperabilidade GoW I](evidence/gow1-save-interop.json),
[controle de referência GoW I](evidence/gow1-reference-control.json),
[saves GoW II](evidence/gow2-save-cycle.json), [C18](evidence/gs-vsync.json),
[C19](evidence/audio-shutdown.json), [C20](evidence/presentation-lifecycle.json).
Fullscreen macOS por ⌃⌘F: [confirmação do usuário e escopo](evidence/macos-fullscreen.json).
