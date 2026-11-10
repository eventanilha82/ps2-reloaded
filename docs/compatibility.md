# Compatibilidade

**Português (Brasil)** · [English](en/compatibility.md)

Alvo validado: macOS ARM64 / Apple M4. Ambos os títulos usam PS2 Web Recomp
→ wgpu → Metal e escala interna padrão 1×. Reconhecimento de serial e hash
identificam a entrada; não certificam compatibilidade completa.

| Critério | GoW I — SCUS_973.99 | GoW II — SCUS_974.81 |
|---|---|---|
| Build | Compilado | Compilado |
| Executável ARM64 | Conferido | Conferido |
| Boot nativo | Executado | Executado |
| Menu | New Game funcional | New/Load funcionais |
| Gameplay | Inicial no navio | Dois encontros do Colosso e rota até a entrada de Eastern Ramparts |
| Renderização | Cinematic/gameplay observados; tearing corrigido; fidelidade completa aberta | AA1, PCRTC e sampler gerais; tutorial comparado em 1×; cenas/efeitos completos abertos |
| Áudio | Controle de 9.001 frames sem faltas PCM após correção de EOF; escuta/AV sync prolongados abertos | Escuta confirmada limpa em cinematics/combate; cobertura e AV sync prolongados abertos |
| Input | Scripts/teclado disponíveis; validação física pendente | Input observado e regressões SIO2; controle substituto pendente |
| Saves | Ciclo real ainda pendente | Bathhouse/Palace carregados pelo menu em processos novos; sobrescrita e dois slots em cópias isoladas |
| Timing | Comparação independente pendente | Comparação independente pendente |
| Campanha completa | Pendente | Pendente |

**M4 conclui integração funcional inicial de GoW I.** O checklist acima
continua sendo o critério de homologação por jogo. Fixtures sintéticas e
paradas por limite não demonstram campanha ou semântica PS2 completa.

Escalas 2×/3× têm validação sintética de componentes. 4K interno, desempenho
sustentado em resolução ampliada, múltiplos monitores e execução
Linux/Windows ainda exigem validação própria.

Evidência selecionada: [GoW I](evidence/gow1-shared-runtime.json),
[GoW II/saves](evidence/gow2-save-cycle.json), [apresentação](evidence/gs-vsync.json).
Método: [testes diferenciais](differential-testing.md).
Próximos fechamentos: [plano](master-plan.md).

GoW I: fullscreen nativo macOS com ⌃⌘F: entrada e saída confirmadas pelo usuário.
Esse ciclo não certifica uso prolongado, múltiplos monitores ou AV sync.
[Evidência](evidence/macos-fullscreen.json).
