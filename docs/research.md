# Decisões de engenharia

**Português (Brasil)** · [English](en/research.md)

O objetivo é integrar e melhorar uma base de recompilação existente,
preservando a lógica original. A implementação privilegia poucos componentes,
contratos explícitos e correções gerais verificáveis.

| Decisão | Motivo e consequência |
|---|---|
| PS2 Web Recomp para GoW I e II | Reutiliza recompiladores, runtime, scripts e host nativo. Mantém uma base de melhorias; código gerado, receipts e saves continuam por jogo. |
| CLI Rust com REA Launcher SDK | Usa identificação, arquivos, locks, caminhos e logs prontos; a ponte controla ferramentas/processos por sua interface existente. |
| Runtimes e shaders reutilizados | A tradução EE/VU permanece no PS2 Web Recomp. O GS experimental reutiliza frontend, cache e shaders do PCSX2; nosso componente mapeia sua interface de GPU, sem recriar as decisões do GS. |
| wgpu-native → Metal no Mac | Aproveita o backend nativo da base e evita depender das limitações de OpenGL no macOS. Portabilidade de API não comprova execução em outros sistemas. |
| GS do PCSX2 2.8.2 sobre wgpu — adaptação própria C35 | Conserva frontend, cache, seletores e shaders; o device mapeia recursos, ColorClip/profundidade e apresentação pelo host. Uploads agrupados, FIX dinâmico e cache VS/PS seguem os contratos do backend Metal. O componente é parcial; cadência/áudio em 2× e integração de produto mantêm aceite aberto. [Mecanismo](CONTRIBUTIONS.md#c35--rascunho-para-pcsx2), [evidência](evidence/gs-wgpu-host.json). |
| Fronteira GS/AOT — integração própria C41 | Uma sessão sobre o frontend existente conserva GIF/FIFO/registradores e explicita propriedade de thread e estado fixado. Recusa FIFO pendente omitido pelo Freeze v9; snapshots de jogos e integração de produto têm aceite separado. [Contrato](rendering.md#sessão-gs-e-snapshots-aot), [evidência](evidence/gs-wgpu-aot-session.json). |
| Histórico de dimensões GS — integração própria C44 | O snapshot conserva dimensões nativas, MRU e idade já calculados pelo cache. Restaura depois do Defrost, sem alterar a política do GS. Fontes e headers usam uma árvore ativa coerente com duas adaptações auditadas. [Contrato e limites](rendering.md#histórico-de-dimensões-nos-snapshots). |
| Clear RTA — correção geral C43 | O clear otimizado usa a quantização UNORM8 da escrita TFX. Uma cópia de fonte com preimage/resultado substitui uma única unidade GS; árvore original intacta. [Mecanismo e limites](rendering.md#alfa-dos-clears-rta-no-gs-experimental). |
| Telemetria GS/Metal — integração C50 | Reutiliza a API de tempo dos command buffers e o handoff do host. Métrica assíncrona, sem novas esperas por frame ou estado serializado. [Contrato](performance.md#tempo-dos-comandos-gsmetal), [rascunho](CONTRIBUTIONS.md#c50--telemetria-do-gsmetal). |
| Build GS/AOT — integração própria C42 | Importa AOT existente e targets GS exportados; reutiliza runtime/host PS2 Web com staging auditado e cache separado. Headers, SDL e bibliotecas participam da identidade/verificação antes e depois do build. [Contrato](development.md#build-experimental-do-runner-gs), [rascunho](CONTRIBUTIONS.md#c42--build-reproduzível-do-host-gsaot). |
| Coordenadas AA1 — adaptação própria C40 | Mantém a expansão de linhas no sistema original do GS/Metal e converte Y na saída. RGBA, visibilidade e seed Z têm fixture própria; duas substituições com hashes, sem regra por jogo. [Mecanismo](rendering.md#coordenadas-de-linhas-no-gswgpu), [evidência](evidence/gs-wgpu-aa1-coordinates.json). |
| Cópias regionais de Z — adaptação própria C39 | Lê a subresource de profundidade inteira e seleciona a região no buffer GPU, preservando f32 e o exterior do destino. [Mecanismo](rendering.md#cópias-de-profundidade-no-gswgpu), [evidência](evidence/gs-wgpu-depth-regions.json). |
| Endereço de texel — adaptação própria C38 | Explicita saturação inferior e zero no limite superior das leituras inteiras, conforme o Metal observado. A política de robustez da API deixa de determinar esse resultado. [Mecanismo](rendering.md#leituras-inteiras-no-gswgpu), [evidência](evidence/gs-wgpu-integer-loads.json). |
| Profundidade Apple — adaptação C37 do Metal do PCSX2 | Porta o par de bias VS/PS e a seleção de shader depth por adapter. Mantém a ordem antes de AA1 e hashes no preparo; não é uma descoberta nova do driver nem uma correção por jogo. [Mecanismo](rendering.md#profundidade-apple-no-gswgpu-experimental), [evidência](evidence/gs-wgpu-apple-depth.json). |
| Clear ColorClip Metal — descoberta própria C36 | Literais inteiros em `GSVector4::cxpr` produzem bits inteiros, não divisores float. A fixture isola a saturação do clear; nosso device usa divisores float. Impacto no jogo não isolado; [rascunho precisa de verificação](CONTRIBUTIONS.md#c36--rascunho-para-pcsx2). |
| Staging e patches com hash | Upstream fixado e limpo; cada adaptação valida preimage e resultado. Um bump exige reauditoria explícita. |
| Melhorias no mecanismo geral | AA1, PCRTC, sampler, áudio e VSync são comportamentos do runtime; não dependem de identificar jogo, tela, ícone ou coordenadas. |
| DICR/DICR2 — correção geral C52 | Reutiliza o runtime IOP existente; resumo de IRQ, máscara de conclusão e reavaliação de escrita seguem observações dos handlers originais, com controles/máscaras/W1C. Clocks e estado preservados. [Método](differential-testing.md#dicrdicr2-do-iop), [rascunho](CONTRIBUTIONS.md#c52--estado-e-reavaliação-dicrdicr2). |
| Seleção SPU2 — integração própria C54 | Orquestração Rust/CMake, identidade efetiva e estado por mixer; backend anterior preservado como padrão. [Contrato](audio-timing.md#seleção-spu2-e-snapshots), [rascunho](CONTRIBUTIONS.md#c54--seleção-spu2-no-build-e-no-estado). |
| Finalização PCM — correção geral C53 | Finaliza o produtor antes do EOF do host; entrega apenas o lote já calculado, sem novos ciclos ou ganho. [Contrato](audio-timing.md#finalização-do-produtor-pcm), [rascunho](CONTRIBUTIONS.md#c53--finalização-do-produtor-pcm). |
| SPU2 por camada — integração própria C51 | Reutiliza DSP/DMA/estado originais, com RAM e scheduler IOP vivos. Snapshot conserva blocos decodificados em consumo e PCM pendente; não recria DSP. Gate próprio separado do mixer vigente; adoção exige jogos, AV sync e pacote. [Contrato](audio-timing.md#componente-dsp-original-em-arm64), [rascunho](CONTRIBUTIONS.md#c51--componente-spu2-e-histórico-adpcm). |
| Disponibilidade AppKit | Estado atômico da janela controla novas aquisições Metal; GS/PCM continuam durante transições e o delegate SDL mantém sua recuperação. |
| AOT incremental | Descoberta e `compile-vu` ampliam cobertura sem refazer todo o pipeline; misses e paradas permanecem observáveis. |
| Saves fora do build | Persistência não depende da sobrevivência do staging; substituição completa e retry evitam commit parcial. |
| Calendário CDVD completo | C21 aplica GMT+9 ao instante antes de obter dia/mês/ano e codificar BCD. As duas interfaces compartilham a regra; fuso de exibição e OSD continuam separados. |
| Controle FPU por observações de hardware | C22 corrige aliases de leitura e bits fixos/graváveis de FCR31 no runtime existente. Expectativas derivadas do ps2autotests fixado (ISC); PCSX2 recompilador concorda, interpretador diverge. Exceções aritméticas continuam abertas. [Método](differential-testing.md#registradores-de-controle-fpu). |
| Divisão EE — flags C23 | Substitui causas I/D e acumula SI/SD, com estado inicial e aliases verificados. O resultado numérico vigente usa C47; VU conserva seu helper. [Método](differential-testing.md#divisão-ee). |
| Raiz EE e revisão AOT — adaptação própria (C24) | SQRT.S passa pelo helper de estado; o resultado numérico vigente usa C47. O recompilador existente é preparado em cache separado; uma revisão do gerador refaz EE a partir do ELF/entries originais, preserva VU e força o link após rollback. [Método](differential-testing.md#raiz-quadrada-ee-e-cache-aot). |
| Precisão antes de ampliação | 1× é a referência; 2×/3× e 4K exigem medições de fidelidade, frame time e áudio. |
| Estado RSQRT separado da aproximação numérica (C25) | Sinal bruto de Ft e divisor zero atualizam I/D de forma independente; SI/SD acumulam. A evidência sustenta corrigir flags sem promover uma composição numérica por coincidir num conjunto finito. [Método](differential-testing.md#flags-rsqrt-ee). |
| Transferências VIF — correção própria C46 | Mantém o decoder existente; WL=0, MODE3/ROW, V4_5 e registradores pendentes seguem observações publicadas e contratos separados. Staging privado e identidade canônica do oráculo. [Método e limites](differential-testing.md#transferências-dmavif), [rascunho](CONTRIBUTIONS.md#c46--transferências-vif-e-estado-pendente). |
| VIF NUM parcial — correção própria C49 | O contador usa o payload já recebido; decoder, AOT e estado preservados. Oráculo de registradores do núcleo original, com memória VU/timing separados. [Método](differential-testing.md#num-durante-unpack-parcial), [rascunho](CONTRIBUTIONS.md#c49--num-em-unpack-parcial). |
| Unidade numérica EE — integração C45/C47 | Reutiliza os corpos inteiros PS2Float sob GPL para DIV/SQRT/RSQRT; flags e VU separadas. Fontes, revisão de compilação e vínculo AOT/headers impedem mistura de runtimes. [Gate e limites](differential-testing.md#resultados-da-unidade-de-divisão-ee), [cache](differential-testing.md#resultado-numérico-rsqrt-ee). |
| Oráculo CLIP VU | Reutiliza os programas/assembler ISC do ps2autotests e transporte EE/DMA próprio. Separa 28 leituras VU0 publicadas de projeções VU1; controles provam AOT/interpretadores sem modificar o runtime. [Método](differential-testing.md#clip-e-leitura-de-flags-da-vu). |
| Oráculo VIF com continuação | Mantém o comando até o payload completo e observa registradores/ROW/memória. O diagnóstico de reset abortado preserva divergências do núcleo original separadamente; nenhuma correção de produto é inferida desse histórico. [Método](differential-testing.md#continuação-de-unpack-por-dma). |
| Validação por camadas | Fixtures isolam mecanismos; jogos validam integração; comparação independente avalia comportamento/timing. Um nível não substitui os demais. |
| Capacidade de cópia local — adaptação própria (C31) | Snapshot compacto quando cabe; snapshot físico da VRAM para retângulos maiores. Preserva origem congelada e histórico de display sem aumentar o scratch. [Mecanismo](rendering.md#cópias-locais-e-capacidade), [rascunho](CONTRIBUTIONS.md#c31--rascunho-para-ps2-web-recomp). |
| Ordem das cópias — adaptação própria (C32) | Uma prova suficiente mantém destinos distintos no caminho direto; colisões elegem a última escrita por campo antes de aplicar a origem congelada. Recursos e grupos são verificados antes da execução. [Mecanismo](rendering.md#ordem-das-cópias-locais), [rascunho](CONTRIBUTIONS.md#c32--rascunho-para-ps2-web-recomp). |
| Uploads ordenados — adaptação própria (C33) | Agrupamento exige destinos físicos distintos; aliases elegem a última escrita, e barreiras com desenhos usam interseção circular da VRAM. [Mecanismo](rendering.md#uploads-e-ordem-física), [rascunho](CONTRIBUTIONS.md#c33--rascunho-para-ps2-web-recomp). |
| Origem por campo — adaptação própria (C34) | Máscaras R/U acompanham bits efetivamente escritos e cópias. O filtro bilinear de targets elegíveis usa a grade física da origem; caminhos nativos e visibilidade do feedback são preservados. Estados v7 mantêm a classificação. [Mecanismo](rendering.md#origem-dos-pixels-e-filtro-ampliado), [rascunho](CONTRIBUTIONS.md#c34--rascunho-para-ps2-web-recomp). |

**KISS:** uma responsabilidade por módulo e página. **Pragmático:** medir o
problema e usar a menor mudança geral que o resolva. **Qualidade:** conservar
semântica, proveniência e limites de validação; ampliar cobertura quando a
execução exigir. Precisão, latência, integridade e cobertura dão critérios
concretos para avaliar qualidade.

Implementação: [arquitetura](architecture.md), [renderização](rendering.md),
[áudio/cadência](audio-timing.md), [cards](memory-cards.md).
Estado: [compatibilidade](compatibility.md) e [plano](master-plan.md).
Autoria e versões: [créditos](credits.md) e [pins](../third_party/pins.toml).
