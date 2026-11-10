# Checklist do plano mestre

**Português (Brasil)** · [English](en/master-plan.md)

Estado conferido em **10/11/2026**, conforme os marcos M0–M7 do pedido
original. Concluído significa que o escopo indicado tem evidência; testes
sintéticos, gameplay inicial e campanha continuam sendo níveis distintos.

| Marco | Estado | Entregue | Falta para fechar |
|---|---|---|---|
| M0 — Pesquisa e auditoria | Concluído na auditoria inicial | Referências, revisões/licenças, matriz REUSE/ADAPT e arquitetura mínima | Reavaliar componentes quando surgir uma necessidade concreta; não é auditoria integral de todo código upstream |
| M1 — Runtime nativo | Concluído no macOS ARM64 | Runner existente compilado, execução nativa no M4/Metal e testes próprios sem ISO comercial | Outros sistemas ficam em M7; isso não certifica toda a semântica do PS2 |
| M2 — Launcher Rust | Concluído no escopo CLI inicial | SDK fixado, `inspect/build/run/verify`, manifests, logs, caminhos de saves, refresh de runtime e VU incremental | GUI e pacote para usuário final ficam fora deste marco CLI |
| M3 — God of War II | Rodada funcional consolidada; homologação parcial | Dois encontros concluídos, dois save points, puzzle/elevador/cinematic até Eastern Ramparts, áudio ouvido limpo e interoperabilidade no banho | Demais cenas e save points, controle substituto, sessões longas, timing e campanha |
| M4 — God of War I | Concluído no escopo de integração funcional inicial | Base PS2 Web comum; build ARM64, menu, cinematic e gameplay no navio; 500 entradas VU, controle de 9.001 frames e VSync validado; [M4](gow1-m4.md) | Escopo original de integração entregue; homologação completa de GoW I continua na matriz e em M5/M6 |
| M5 — Testes diferenciais | Parcial | AA1, sampler e scanout independentes; tutorial 1× e replay qualitativo de input de 361 frames | Estados EE/FPU/memória e comportamento de física, colisões, IA, animações, timing e cenas em movimento |
| M6 — Otimização e melhorias | Parcial | Cobertura VU AOT, diagnóstico de CPU/cadência, GS separado da UI, correções gerais em 1× e testes sintéticos 2×/3× | FPS de imagens únicas, profiling GPU real, desempenho sustentado, 2×/3× em jogo e 4K; widescreen/VSync/HiDPI completos |
| M7 — Distribuição | Pendente | Build de desenvolvimento macOS e infraestrutura Git/CI privada | Pacotes, assinatura/notarização, validação de usuário final e runtimes Linux x86_64/Windows x86_64 |

## Os onze critérios de GoW II

- [x] Build concluído para a edição local SCUS_974.81.
- [x] Executável ARM64 gerado e conferido.
- [x] Processo nativo inicializado com SDL2/wgpu/Metal.
- [x] Menus e início da introdução executados.
- [x] Gameplay inicial observado; não equivale à campanha completa.
- [ ] Renderização correta em todas as cenas. AA1, PCRTC e sampler têm testes;
  o tutorial alinhado melhorou, mas restam diferenças e validação temporal.
- [ ] Áudio validado ao longo do jogo. Cinematics/tela tiveram confirmação
  auditiva em sessão sem falta de PCM; escuta/sincronismo prolongados faltam.
- [ ] Input físico completo validado com o controle substituto. Teclado,
  poller SDL e composição por scripts possuem regressões SIO2.
- [x] Dois save points reais: processos novos, sem snapshot, carregaram
  Rhodes Bathhouse e Rhodes Palace pelo menu. Sobrescrita e dois
  slots passaram em cópias isoladas, incluindo ida e volta com o PCSX2
  existente; mais pontos e mais slots faltam. [Evidência e limites](gow2-m3.md).
- [ ] Timing preservado demonstrado por comparação independente.
- [ ] Campanha completa validada.

## Base de engenharia entregue

- [x] Reutilizar SDK, recompiladores e runtimes existentes; manter a lógica do jogo.
- [x] ISO/ELF de entrada somente leitura e artefatos comerciais ignorados em `.work/`.
- [x] Dependências fixadas, adaptações de fonte com preimages/resultados auditados.
- [x] Rebuild/refresh reutilizam o código AOT existente e preservam saves; objetos invalidados podem recompilar, conforme o registro de cada atualização.
- [x] Documentação PT/EN, evidências sanitizadas, commits focados e CI em repositório privado.
- [x] Execução final de GoW II independente de PCSX2/Wine; PCSX2 usado como referência.

C17 está implementado, testado e aplicado no runner local: vinte verificações
de entrada por scripts passaram, após treze divergências na base. É uma
correção do host; não comprova input físico nem persistência de save point.

## Ordem dos próximos fechamentos

Em 10/11 o usuário pediu consolidar M3 e avançar para GoW I. Essa prioridade
mantém os critérios de homologação de GoW II abertos, sem waivers.

1. Ampliar a homologação de GoW I: saves reais, escuta prolongada, input físico e comparação independente, usando a base comum já integrada.
2. Retomar a progressão de GoW II a partir dos saves preservados e repetir a persistência nos próximos pontos.
3. Validar o controle substituto e sessões longas de áudio/sincronismo.
4. Ampliar cobertura de cenas e comparação independente de comportamento/timing em GoW II.
5. Consolidar 2×/3× e avançar para 4K com medições reais.
6. Preparar distribuição e validar cada plataforma anunciada.

M5/M6 já foram antecipados onde necessários para corrigir M3; seus resultados
parciais não fecham os demais marcos. Não há percentual global de conclusão:
campanha de cada jogo e distribuição têm escopos diferentes.

Fontes do estado: [compatibilidade](compatibility.md), [progresso](progress.md),
[input](input.md), [cards](memory-cards.md),
[precisão das texturas](gs-texture-filter.md) e [notas de execução](RUNTIME_NOTES.md).

## Fechamento de M4 e próximos marcos

M4 do pedido original exige integração, reuso de runtime e gameplay. A
seleção posterior explícita de PS2 Web Recomp para ambos os títulos substitui
a integração KIexster prevista inicialmente. Build/ARM64, menu, cinematic,
gameplay, testes, logs e instruções reproduzíveis estão entregues; por isso
M4 fecha em 10/11 no escopo funcional inicial. Isso não marca como completos
os onze critérios de homologação de cada jogo, nem equivale a campanha.

- **M5:** comparar estados/comportamento com referência independente; ampliar
  cenas, timing, física, animações e fidelidade; validar saves reais de GoW I,
  controle substituto e escuta/sincronismo prolongados dos dois jogos.
- **M6:** medir CPU/GPU/VU e frame time; otimizar a base existente, validar
  2×/3× e avançar para 4K, mantendo os clocks originais. Reverb SPU2 e demais
  lacunas de fidelidade continuam identificadas, sem importar DSP sem teste.
- **M7:** pacote macOS ARM64, assinatura/notarização e experiência de usuário;
  depois builds/execução próprios em Linux x86_64 e Windows x86_64.

A homologação restante de M3/GoW II continua registrada sem waiver.
[Compatibilidade](compatibility.md) · [Organização e desenvolvimento](development.md).
