# Plano mestre

**Português (Brasil)** · [English](en/master-plan.md)

| Marco | Estado | Escopo |
|---|---|---|
| M0 — Pesquisa/arquitetura | Concluído na fase inicial | Seleção de base/SDK, proveniência e contratos mínimos |
| M1 — Runtime nativo | Concluído no macOS ARM64 | Ferramentas e runner nativo existentes integrados |
| M2 — Launcher Rust | Concluído no escopo CLI | Inspect/build/run/verify, manifests, supervisão, integridade, VU incremental e refresh |
| M3 — GoW II | Integração funcional entregue; homologação parcial | Gameplay e dois save points; progressão completa ainda aberta |
| M4 — GoW I | Concluído como integração funcional inicial | Mesma base PS2 Web, build ARM64, menu/cinematic e gameplay no navio |
| M5 — Validação diferencial | Parcial | Oráculos EE/FPU com dados externos e componentes GS/input/saves; estados de jogos, comportamento e timing a ampliar |
| M6 — Otimização/qualidade | Parcial | AOT VU, correções gerais, launcher release medido e escala 1–8× opt-in; profiling sustentado e fidelidade ampliada abertos |
| M7 — Distribuição | Preparação parcial | Candidato CLI macOS; assinatura/notarização e validação própria Linux/Windows abertas |

M4 original exige integrar, reutilizar runtime e validar gameplay. A base
comum PS2 Web foi selecionada pelo proprietário para os dois títulos.
Fechar integração preserva os critérios completos de aceitação na
[matriz por jogo](compatibility.md).

## Próxima sequência

O objetivo do plano é concluir até M7. Cada marco exige evidência reproduzível:
M5 pela matriz por jogo e comparações independentes; M6 por medições no
caminho final em 1×/2×/3×/4K; M7 por pacotes testados, assinatura/notarização
macOS e execução própria em Linux/Windows. Acesso, hardware ou credenciais
ausentes mantêm o critério correspondente pendente.

A prioridade M6 é estabilizar o GS/Metal reutilizado no macOS ARM64, mantendo
EE/VU AOT e o host SDL/áudio do PS2 Web Recomp. Rust seleciona Metal no macOS,
Vulkan no Linux e Direct3D 12 no Windows; somente o builder macOS ARM64 está
implementado. Seleção de alvo não comprova build ou execução. GS/wgpu permanece
experimental até validar o substituto nos dois jogos e nas transições de janela.

A prova anterior GS/wgpu preserva o frontend, cache, seletores e shaders do GS.
A apresentação usa targets emprestados pelo host, e uploads agrupados
preservam faixas de vértices, índices e constantes até a submissão.
Passes HW compatíveis reutilizam o encoder, encerrado antes de cópias,
clears e trocas de RT/DS. O componente passa nas fixtures; a avaliação do usuário
em 2× indica a melhor versão observada, ainda com travadas/falhas de áudio.
A sessão atual de 4.500 frames registrou 21 faltas, com foco nas 78 amostras
do host. A prova usa
um subconjunto do GS e não equivale ao backend
Metal completo. Aceitar 2×, ampliar cenas e validar transições precede novas
medições em 4×. Os runners vigentes são preservados até o aceite técnico.
O próximo diagnóstico separa custo de CPU, execução GPU, compilação de pipelines
e esperas de apresentação; perfis headless não certificam FPS/áudio com foco.
Nenhum limite de resolução/desempenho da API wgpu foi estabelecido. C37 porta o ajuste de profundidade
Apple do Metal; C38 explicita os limites das leituras inteiras, e C39 preserva
regiões de profundidade por cópias GPU válidas. Os replays em 2× mantêm
comandos GS iguais ao controle. C40 conserva as coordenadas de expansão AA1;
a comparação de 57 imagens registra delta máximo 2 em GoW I (antes 35) e 3
em GoW II, cujas capturas são preservadas. Diferenças residuais, cobertura
e aceite de janela/áudio continuam abertos.
[Evidência atual](evidence/gs-wgpu-aa1-coordinates.json).
C41 publica a sessão GS/AOT e seu codec fixado. C42 acrescenta o build do
host por Rust/CMake com AOT existente e conserva as 57 amostras 2×.
O runner é experimental e separado; adoção, estado completo e aceite de
janela/áudio permanecem abertos. [Contrato](evidence/gs-wgpu-aot-build.json).
C44 conserva o histórico de dimensões nos snapshots novos e elimina a diferença
isolada do replay GoW I 1×. O primeiro frame GoW II e os históricos ampliados
continuam abertos. [Critérios e limites](evidence/gs-target-history.json).
[Fronteira, dependências e critérios](architecture.md#backend-gráfico-por-hardware--em-avaliação).
Os alvos
no Apple M4 são 2×/4× a 60 FPS e 8× próximo de 50 FPS no trecho de referência;
são metas de comparação, ainda sem aceitação. Widescreen fica no radar para
investigação posterior: manter proporções, HUD e enquadramento exige validar
o modo original do jogo e a projeção; esticar a saída não atende ao critério.

1. **M5:** ampliar a comparação independente do percurso, de cenas e áudio/AV sync
   nos dois títulos. Ampliar pontos de save e escrita nativa em outros slots de GoW I; a troca
   bidirecional com PCSX2 está coberta em Shipwrecked Vessel. Resolver a diferença
   de calendário exibido; validar controle físico substituto quando
   disponível. Com transferências FCR31 e conjuntos finitos DIV.S/SQRT.S cobertos,
   flags RSQRT e os 125 slots numéricos C45 verificados, ampliar demais flags
   aritméticos e limites numéricos; comparar estados EE/FPU/memória dos jogos e comportamento de
   física, colisões, IA, animação e timing. C46 acrescenta 570 casos VIF e
   84 controles próprios. Ampliar preenchimento de dados sem máscara, consumo
   parcial, DMA chain/IRQ e concorrência sem inferir precisão completa desse
   conjunto finito. [VIF e limites](evidence/vif-differential.json).
   CLIP acrescenta 28 leituras VU0 publicadas e projeções VU1 AOT/interpretadores;
   demais flags/instruções VU, estado completo e timing continuam abertos.
   [Escopo VU](evidence/vu-clip.json).
   Revalidar a trajetória GoW I após as revisões DIV/SQRT EE: o controle atual
   e C45/C46 mantêm as 117 imagens, o frame final e os ciclos iguais. O roteiro
   histórico termina em
   outra situação de combate. A comparação independente deve decidir a
   fidelidade; estado serializado e mídia externa são entradas separadas.
   [Fronteira de precisão](evidence/gow1-precision-replay.json).
   A segunda Hydra e a transição submersa foram revalidadas no C47 e na
   referência original por comandos de controle. Checkpoints distintos
   não estabelecem igualdade de estado/timing.
   [Progressão e limites](evidence/gow1-hydra-c47.json).
   C48 alinha a cadência estável em seis modos CRT com a referência original e
   impede acumular atraso dos blocos. Fase da troca de modo, timers/blanking
   completos e timing/AV sync dos jogos continuam abertos.
   [Cadência e limites](evidence/video-timing.json).
   C47 amplia a unidade numérica EE com 359 casos/380 valores de console
   publicados; DIV/SQRT usam os corpos inteiros já reutilizados. Estados,
   timing e progressão dos jogos continuam com aceite próprio.

2. **M6:** concluir o build experimental GS/Metal e seu aceite, preservando o
   frontend GS, a execução AOT e o host de janela/áudio. Provar feedback/shaders, áudio nas transições de janela, desempenho
   comparável e demais cenas/jogos antes de adotar a alternativa.
   [Integração e pendências](evidence/gs-aot-proof.json).
   O primeiro gate de componente passou sem iniciar CPU guest:
   [pixels e estado em 1×/2×/4×](evidence/gs-hardware-proof.json).
   Medir CPU/GPU/VU e frame time no caminho final, mantendo clocks.
   C34 não atingiu 60 FPS em 2× no trecho de GoW II medido, com falhas de áudio;
   [medições e limites do controle](performance.md#custo-da-filtragem-ampliada-c34).
   Validar 2×/3× em jogo, avançar para 4K e tratar
   lacunas como reverb SPU2 com referência e teste próprios. A seleção 1–8× e
   o raster 4096×3584 estão conferidos em cargas reais dos dois jogos; antes
   de aceitar qualidade ampliada, comparar C34 em cenas de referência, resolver
   o controle POINT/STQ em 3× e validar efeitos. [C26](evidence/internal-resolution.json),
   [origem e filtro C34](evidence/gpu-source-provenance.json).

   Validar contagens e capacidade das listas de bins antes da alocação;
   cargas extremas precisam de divisão ou recusa explícita, preservando a ordem.

   A preparação usa launcher release mantendo verificação integral;
   [método e escopo medido](performance.md). Isso não substitui profiling
   do jogo ou aceitação de resolução ampliada.

3. **M7:** pacote macOS ARM64, assinatura/notarização e experiência de usuário;
   depois build/execução e suporte próprios em Linux x86_64 e Windows x86_64.
   O [pacote CLI local](distribution.md) prepara dependências fixadas sem
   recompilar Rust na instalação de consumo; a distribuição exige Developer ID
   e notarização efetivos, ainda pendentes.

Retomar GoW II dos saves preservados para ampliar progressão/persistência.
A campanha de cada título é uma entrega independente; não há percentual
único de conclusão. [Decisões](research.md) · [Desenvolvimento](development.md).
