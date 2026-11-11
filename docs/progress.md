# Estado de engenharia

**Português (Brasil)** · [English](en/progress.md)

Checkpoint: 10/11/2026. Decisões e mecanismos ficam nas páginas técnicas;
números e limites em `evidence/`; histórico detalhado no Git/estado privado.

| Área | Estado |
|---|---|
| M4 | Integração funcional inicial de GoW I concluída: ARM64, menu/cinematic e gameplay no navio |
| M5 | Em execução: validação por jogo, persistência, cenas, input e timing |
| GoW II | Dois encontros e saves reais no banho/Palácio; progressão até a entrada de Eastern Ramparts |
| Gráficos | AA1, PCRTC, sampler e VSync gerais no runtime existente |
| Áudio/UI | C20 preserva trabalho GS durante indisponibilidade AppKit; controles e limites na evidência |
| Input | Teclado/scripts com regressões SIO2; controle físico substituto pendente |
| Próximo fechamento | Save/load real de GoW I; ampliar progressão e comparação de estados/timing |

## Contratos vigentes

- GoW I e II compartilham PS2 Web Recomp → wgpu → Metal. Fontes AOT,
  receipts e saves são próprios de cada título; refresh preserva persistência.
- C18 mantém apresentação sincronizada. C19 publica EOF ao fim do produtor
  e torna o último PCM visível antes da drenagem.
- C20 sinaliza disponibilidade pelo AppKit e evita novas aquisições quando
  a janela não pode apresentar. GS compute/readback continuam; callbacks
  de falha preservam a recuperação SDL. Aquisições já iniciadas não são canceladas.
- Escuta limpa nos trechos observados não certifica AV sync prolongado.
  Builds, gameplay inicial, saves e campanha mantêm critérios separados.

[Matriz por jogo](compatibility.md) · [Plano M0–M7](master-plan.md) ·
[Renderização](rendering.md) · [Áudio/cadência](audio-timing.md).

Evidências: [integração GoW I](evidence/gow1-shared-runtime.json),
[saves GoW II](evidence/gow2-save-cycle.json), [C18](evidence/gs-vsync.json),
[C19](evidence/audio-shutdown.json), [C20](evidence/presentation-lifecycle.json).
Fullscreen macOS por ⌃⌘F: [confirmação do usuário e escopo](evidence/macos-fullscreen.json).
