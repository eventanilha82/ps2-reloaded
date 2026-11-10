# Estado de engenharia

**Português (Brasil)** · [English](en/progress.md)

Estado atual: 10/11/2026. Esta página registra o checkpoint vigente;
implementação e decisões pertencem às páginas técnicas, evidências numéricas
a `evidence/`, e o histórico detalhado permanece no Git/estado privado.

| Área | Estado |
|---|---|
| M4 | Integração funcional inicial concluída: GoW I ARM64, menu/cinematic e gameplay no navio na base compartilhada |
| GoW II | Dois encontros e saves reais no banho/Palácio; progressão até a entrada de Eastern Ramparts |
| Gráficos | AA1, PCRTC, sampler e VSync gerais no runtime existente |
| Áudio | GoW II ouvido limpo; controle final GoW I de 9.001 frames sem faltas PCM |
| Input | Teclado/scripts com regressões SIO2; controle substituto pendente |
| Próxima etapa | M5: validação por jogo e diferencial; depois M6 resolução/desempenho e M7 distribuição |

## Checkpoint técnico

- C18 seleciona Mailbox anunciado ou FIFO; a linha horizontal da cinematic
  sumiu na avaliação do usuário. Imagens internas e ciclos foram preservados.
- Check normal/nativo e integração sintética Metal passaram; testes de
  áudio finais e ThreadSanitizer também. Revisão independente aprovou
  C18/C19, documentação, resultados e hashes implantados.
- C19 antecipa EOF ao fim do produtor e publica o último PCM antes de
  reconhecê-lo. Base falha com UI lenta; candidato drena todos os frames.
  O controle final GoW I encerrou pelo limite de 9.001 frames, exit 0, em
  150,91 s; consumiu 7.197.184 frames PCM, sem underrun/concealment/refill.
  A falta original não tem atribuição causal conclusiva; cobertura longa
  e sincronismo AV continuam na matriz.

- Refresh reutiliza fontes AOT e preserva saves. GoW II teve recompilação
  parcial de objetos; tamanho/mtime não são tratados como hashes de conteúdo.
- Branches retiradas têm bundle privado verificado; artefatos dispensáveis
  foram à Lixeira com inventário. Saves, ferramentas e builds ativos preservados.
- Créditos identificam PS2 Web/SDK/SDL/wgpu e as tabelas IPU Play! herdadas;
  notices de autoria permanecem preservados.

Evidências: [M4](evidence/gow1-shared-runtime.json),
[C18](evidence/gs-vsync.json), [manutenção](evidence/maintenance-2026-11-10.json).
[Compatibilidade](compatibility.md) · [Plano](master-plan.md) ·
[Renderização](rendering.md) · [Áudio/cadência](audio-timing.md).

[C19 e controle final](evidence/audio-shutdown.json).

Fullscreen nativo GoW I no macOS: o usuário confirmou entrada/saída por ⌃⌘F.
[Evidência e escopo](evidence/macos-fullscreen.json).
