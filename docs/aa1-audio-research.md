# AA1 e áudio: pesquisa e implementação

**Português (Brasil)** · [English](en/aa1-audio-research.md)

Revisão em 5 de novembro de 2026: 28 referências registradas e 347 arquivos de
fonte ou documentação, com consulta a HEADs atuais. Revisões, arquivos, hashes
e URLs estão em [evidence/aa1-audio-upstreams.json](evidence/aa1-audio-upstreams.json).
A revisão cobre arquivos selecionados; não certifica todos os projetos nem
estabelece que nossa implementação seja a melhor em todos os casos.

O protótipo restrito do tutorial foi substituído por AA1 geral no GS existente.
Também foram corrigidos overflow no mixer e descontinuidades no transporte
SDL. Não há alteração da ISO, da lógica EE/VU ou dos assets, nem condições por
serial, tutorial, frame ou coordenadas do jogo.

## Práticas aproveitadas

- **PCSX2:** cobertura de linhas e triângulos, endpoints, alpha de sete bits,
  interpolação e teste de Z sem escrita nas bordas. O [PR de AA1](https://github.com/PCSX2/pcsx2/pull/13681)
  teve follow-ups de cantos/extremidades. Usamos uma revisão fixa recente do
  SW como referência independente, em processo separado. Implementação e
  limites em [gs-aa1.md](gs-aa1.md).
- **Waffle/Tobiichi/KIexster:** preservar PCM, investigar clock, interleaving,
  pacotes duplicados e refill. [Descartar blocos gera estalos](https://github.com/Waffle565/God-Of-War-Native-Port/blob/514f89186f1926edaf4807696a59557679c7d517/docs/sound.md).
  [Comparar áudio de FMV com a origem](https://github.com/YYOzcan/Tobiichi-Port/blob/471c83180a8df575cff4abd3fae6c043b5096925/docs/FMV_Y_AUDIO.md)
  é mais informativo do que aplicar um filtro geral.
- **Vnnc1:** [intermediários largos no mix](https://github.com/Vnnc1/gow-native-pc/blob/d28a63d3fd0f2a412ff9018b52d2a9a3cbdb18fd/engine/patches/24-audio-mix-overflow.patch).
  Reproduzimos o bug equivalente no nosso mixer antes de corrigir.
- **SDL:** callback com formato explícito e sem trabalho bloqueante; [tamanho
  da fila não prova o que chegou ao DAC](https://wiki.libsdl.org/SDL2/SDL_GetQueuedAudioSize).
  Medir falta de PCM no callback e drenar a fila no encerramento.
- **Akita:** reutilizar correções comunitárias, fixar revisões, tornar patches
  reproduzíveis e preservar arquivos do usuário. Os launchers PC não fornecem
  semântica GS. A atualização do SDK v0.4.3 foi comparada: recursos/PE e
  antivírus Windows, sem AA1 ou SPU2 macOS. Nosso build mantém o pin v0.4.2.

## Áudio implementado

**Overflow real:** o produto do mix pelo master usava 32 bits antes de
saturar. Com 24 vozes positivas, o teste do mixer real gerou **−144** onde
deveria saturar em **32767**. O produto e diagnósticos agora usam int64.
Seis casos passam com sanitizer de overflow assinado. O trecho de cinematic
anteriormente auditado não ultrapassava esse limite: esta correção não é
apresentada como causa comprovada dos estalos relatados.

**Transporte:** a base chamava SDL_QueueAudio em blocos de 32 frames, cerca de
1.500 chamadas/s, e podia descartar blocos acima de 500 ms enfileirados.
O ring SPSC tem capacidade de 16.384 frames; inicia com 3.072 frames, **64 ms**
em 48 kHz. O pacing usual de 80 ms foi preservado. Fila cheia aplica
backpressure, sem descarte. O callback não aloca, não usa mutex, não espera
nem imprime logs. Rampas de até 128 frames, **2,67 ms**, atuam no início,
interrupção, retomada e fim. PCM em regime permanece idêntico: sem filtro
contínuo, mudança de ganho, resampling ou alteração de clock emulado.
A margem de 64 ms tem custo de latência e deve ser reavaliada com sessões
mais longas antes de uma configuração final de baixa latência.

O fechamento drena com prazo de 250 ms. `[audio-output]` registra written,
consumed, callbacks, underruns, concealed_frames, refill_callbacks,
write_stalls, peak_frames e queued_frames somente após parar as threads.
`underruns` mede falta de PCM no callback, não xrun no DAC. Suavizar uma falta
não cria amostras: produção persistentemente abaixo de 48 kHz exige corrigir
throughput/sincronização. Reverb, interpolação de vozes e MMIX ainda não têm
validação completa; não foram escondidos com um filtro.

## Pista adicional: compensação temporal

O [AudioStream atual do PCSX2](https://github.com/PCSX2/pcsx2/blob/1ccd6a8dc3574771c138849039d71951a3a1c175/pcsx2/Host/AudioStream.cpp)
usa SoundTouch para ajustar tempo sem mudar pitch, controlado pela ocupação
da fila, com média, histerese e adaptação do alvo. Isso é diferente de um
filtro de suavização. Pode compensar oscilações de velocidade, com custo de
latência e processamento do sinal. Não foi copiado nem ativado no produto:
primeiro estamos distinguindo a cinematic do combate e medindo a produção.
Se a falta persistir com throughput insuficiente, esta é uma alternativa
concreta a validar junto da otimização GS. Não se deve prometer PCM idêntico
quando um time-stretcher estiver ativo. A fonte adicional, revista no arquivo
já verificado do PCSX2, foi acrescentada ao inventário.

Nas medições de janela desta rodada o host registrou `focus=0`. Esse dado
não demonstra App Nap ou sua causalidade: a [documentação da Apple](https://developer.apple.com/library/archive/documentation/Performance/Conceptual/power_efficiency_guidelines_osx/AppNap.html)
inclui reprodução de áudio e desenho entre os fatores de atividade. Não
foram alteradas preferências globais de energia, prioridade ou privacidade.
Comparações de desempenho devem controlar foco e carga do host antes de
atribuir toda diferença ao shader.

## Todas as referências

| Projeto | Revisão auditada | Conclusão aplicável |
|---|---|---|
| [akitaonrails/rea-launcher-sdk](https://github.com/akitaonrails/rea-launcher-sdk/tree/ff00ab96b04789c6b92a2a54c75ad58315da1f2c) | `ff00ab96b0` | Staging reproduzível, revisões fixas e preservação do usuário. v0.4.3 é voltada a PE/recursos/antivírus Windows, sem solução GS/SPU2. |
| [morluto/rea](https://github.com/morluto/rea/tree/71f680d7c1aa7a45ba0325fe87b104744b0c105f) | `71f680d7c1` | Engenharia reversa e tradução; não é um renderer ou transporte de áudio. |
| [ReverseEngineeringAI/Reverse-Engineer-Anything](https://github.com/ReverseEngineeringAI/Reverse-Engineer-Anything) | `indisponivel` | URL indisponível (404); nenhum código ou resultado atribuído. |
| [snuri00/ps2-web-recomp](https://github.com/snuri00/ps2-web-recomp/tree/e026b971324068773eed88bf502437de9e581b6b) | `e026b97132` | Nossa base MIT. AA1 era ignorado na rasterização; mixer e transporte SDL corrigidos neste trabalho. |
| [KIexster/god-of-war-recomp](https://github.com/KIexster/god-of-war-recomp/tree/2d3c91dc173727058073c267bbfb27b3dab703a1) | `2d3c91dc17` | Replay GS, diagnóstico de FMV/PCM e clock são pistas úteis; ABI/runtime GoW I distintos. |
| [ran-j/PS2Recomp](https://github.com/ran-j/PS2Recomp/tree/e5636981a1c9de368f6b71e819c3dc188dfedbf4) | `e5636981a1` | Comparar semântica SPU2/DMA e clock; não transplantar runtime inteiro para GoW II. |
| [akitaonrails/rea-colin-mcrae](https://github.com/akitaonrails/rea-colin-mcrae/tree/bda60c50211c6502f5feca3469872c5bd488059e) | `bda60c5021` | Launcher PC: wrappers comunitários, configuração, saves e artefatos separados. Não implementa o GS do PS2. |
| [akitaonrails/rea-colin-mcrae-3](https://github.com/akitaonrails/rea-colin-mcrae-3/tree/be7cc9c22f11d64ec8e83a8a2120c8aeb7611c14) | `be7cc9c22f` | Launcher PC: wrappers comunitários, configuração, saves e artefatos separados. Não implementa o GS do PS2. |
| [akitaonrails/rea-colin-mcrae-4](https://github.com/akitaonrails/rea-colin-mcrae-4/tree/653ba1bfb3ef3e134db7d4d08a293274985b19b4) | `653ba1bfb3` | Launcher PC: wrappers comunitários, configuração, saves e artefatos separados. Não implementa o GS do PS2. |
| [akitaonrails/rea-dirt](https://github.com/akitaonrails/rea-dirt/tree/42a405b48a6402c620e1739571a5947dbce23cf7) | `42a405b48a` | Launcher PC: wrappers comunitários, configuração, saves e artefatos separados. Não implementa o GS do PS2. |
| [akitaonrails/rea-outrun-2006](https://github.com/akitaonrails/rea-outrun-2006/tree/2be0ca138158cb509b00569b7a397dc8c69d8ae4) | `2be0ca1381` | Launcher PC: wrappers comunitários, configuração, saves e artefatos separados. Não implementa o GS do PS2. |
| [akitaonrails/rea-sega-rally-revo](https://github.com/akitaonrails/rea-sega-rally-revo/tree/d57a070bc6d24f303f046b24b0c3f4338e730a9f) | `d57a070bc6` | Launcher PC: wrappers comunitários, configuração, saves e artefatos separados. Não implementa o GS do PS2. |
| [akitaonrails/rea-screamer-trilogy](https://github.com/akitaonrails/rea-screamer-trilogy/tree/fc4800bde8b22ab61cb312d8bd5276a8a119fecf) | `fc4800bde8` | Launcher PC: wrappers comunitários, configuração, saves e artefatos separados. Não implementa o GS do PS2. |
| [N64Recomp/N64Recomp](https://github.com/N64Recomp/N64Recomp/tree/598ce2080004a5672d604dceadbda436045307b7) | `598ce20800` | Tradução estática e separação de runtime. Não resolve semântica GS do PS2. |
| [pablocpas/OpenCMR2](https://github.com/pablocpas/OpenCMR2/tree/e688d7b3af1cac96a774533ca8777c958e26f748) | `e688d7b3af` | Integração nativa e gerenciamento de janela/áudio; outro motor, sem AA1 de GS. |
| [HarbourMasters/Shipwright](https://github.com/HarbourMasters/Shipwright/tree/d4bf6528a3bb242bc5d862e4f1ab2b6d385c157b) | `d4bf6528a3` | Práticas de ciclo de vida/áudio/configuração; não é implementação PS2. Sem código incorporado. |
| [PCSX2/pcsx2](https://github.com/PCSX2/pcsx2/tree/1ccd6a8dc3574771c138849039d71951a3a1c175) | `1ccd6a8dc3` | Principal referência AA1: cobertura SW, endpoints, alpha, profundidade e follow-ups de cantos. Ferramenta de teste separada. |
| [jpd002/Play-](https://github.com/jpd002/Play-/tree/1f27232772e484bfb79364b751b84f41f4c87481) | `1f27232772` | Estados GS e caminhos SPU2 como comparação. Nos arquivos selecionados, não foi encontrada solução AA1 completa para transplantar. |
| [NationalSecurityAgency/ghidra](https://github.com/NationalSecurityAgency/ghidra/tree/4cfb27ded8c4d62ccf177e08fa7a3699cc672072) | `4cfb27ded8` | Análise e extração; não renderiza nem entrega áudio. |
| [gfx-rs/wgpu](https://github.com/gfx-rs/wgpu/tree/66d5a64f2e0d81619bcc1be87f3155c24a94ddc1) | `66d5a64f2e` | Validação de pipeline/Metal e leitura do framebuffer; AA1 GS precisa de implementação explícita. |
| [libsdl-org/SDL](https://github.com/libsdl-org/SDL/tree/87f0e4a25fc5a4146cde74f6f6d934df36eba080) | `87f0e4a25f` | Callback e formato explícito, contadores e limites de observação do áudio enfileirado. |
| [llvm/llvm-project](https://github.com/llvm/llvm-project/tree/9fc8061eb7b7866c8ab2fff6cfe8edf09f10cb97) | `9fc8061eb7` | Compilação ARM64 e sanitizers; não é uma solução de AA1 ou sincronização SPU2. |
| [YYOzcan/Tobiichi-Port](https://github.com/YYOzcan/Tobiichi-Port/tree/471c83180a8df575cff4abd3fae6c043b5096925) | `471c83180a` | Correlacionar PCM do FMV, conferir interleaving, refill e pacotes antes de alterar decoder. |
| [CodeAbhi826/God-Of-War-Recomp](https://github.com/CodeAbhi826/God-Of-War-Recomp/tree/ea5f61bf61f3faf972a816cf9ba2309b0f9876ef) | `ea5f61bf61` | Fork Android/Vulkan; referências de dispositivo e áudio, não uma troca pronta para Metal/GoW II. |
| [Waffle565/God-Of-War-Native-Port](https://github.com/Waffle565/God-Of-War-Native-Port/tree/514f89186f1926edaf4807696a59557679c7d517) | `514f89186f` | Evitar descarte de blocos; investigar clock/produção. VU nativo precisa de equivalência, não só velocidade. |
| [Jakeschincariol/console-skill](https://github.com/Jakeschincariol/console-skill/tree/a508929f1e8f5dd6f54afe489fd74340df3b6f74) | `a508929f1e` | Método de investigação e evidência por console; não contém um renderer AA1 pronto. |
| [Vnnc1/gow-native-pc](https://github.com/Vnnc1/gow-native-pc/tree/d28a63d3fd0f2a412ff9018b52d2a9a3cbdb18fd) | `d28a63d3fd` | Pista concreta de overflow no mix/master. Bug equivalente reproduzido e corrigido localmente. |
| [cxldsakeb/GoW2-nativo-PS2](https://github.com/cxldsakeb/GoW2-nativo-PS2/tree/5145dad446d2deb9276238e8d646c915bce988fb) | `5145dad446` | Notas de clock/IOP/ADMA e testes específicos de GoW II; conferir premissas antes de portar. |

## Evidência e limites

- 1.600 geometrias e 53.869 fragmentos de borda, com coordenadas/cobertura
  exatas contra funções SW PCSX2 inalteradas, compiladas separadamente.
- 28.800 desenhos CPU e 28.800 Metal, sem divergências nos critérios da matriz.
  O modelo de pixels aplica regras GS aos fragmentos independentes; não executa
  todo o pixel shader PCSX2. Alpha/Z/RGB plano exatos; Gouraud admite um nível.
- 200.000 frames concorrentes de áudio sem perda; ThreadSanitizer limpo.
  SDL dummy recebeu e drenou todos os 4.800 frames sem underrun.
- Seis casos do mixer SPU2 real com sanitizer, incluindo a falha anterior.

No jogo, um checkpoint confirmado visualmente dentro do filme permitiu medir
30 segundos (frames 6.000→7.800): 1.440.032 frames estéreo produzidos e
consumidos, zero underruns/refill/concealment, mediana de apresentação 59,9
por segundo. Isso não significa 60 imagens únicas do filme: ele pode repetir
campos/quadros. Não há confirmação auditiva nova nem prova de todo o filme.
As medições a partir do antigo snapshot 9.000 atravessam o combate e não
podem ser atribuídas inteiramente à cinematic. No combate ainda houve
23 faltas em 600 frames e 32 em 900. A compensação temporal e o custo do GS
continuam sendo próximos alvos medidos, sem declarar o áudio todo resolvido.

Resultados finais e testes no jogo em
[evidence/aa1-audio-validation.json](evidence/aa1-audio-validation.json).
Fixtures públicos são sintéticos; nenhum dado comercial foi incorporado.
A referência SW contém limitações próprias: não é um oráculo de hardware.
Não houve replay completo de GS em PCSX2 ou teste em PS2 real. Texturas
constantes dos testes não certificam CLUT, perspectiva e Z variável.

As fontes de texto exigem investigar amostragem/composição separadamente.
2×/3× têm caminho de upscale, mas precisam de cenas reais e medições.
4K ainda não foi habilitado. Campanha, saves reais e sessões longas de áudio
continuam sendo marcos distintos de boot, gameplay e testes sintéticos.
