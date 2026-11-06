# Verificação nativa — macOS ARM64

**Português (Brasil)** · [English](en/RUNTIME_NOTES.md)

PS2 Reloaded está na fase CLI. Testes Wine/Win32 ou a GUI do template não
validam esta plataforma. Sessão: Apple M4, macOS 27.0, 5/11/2026.

## God of War II SCUS_974.81

Runner: `08a9bc7bbe3a96bcc39ad92acda134df8c37cea956fe74f1b0c5d4f37fd4cd7a`.
Escala interna 1×, áudio estéreo 48 kHz, ISO somente leitura, cards privados.

| Caminho | Resultado observado |
|---|---|
| Limite de frames | Combate: 900; filme: 1.800; motivo final `frame limit reached`, processo aguardado |
| Áudio nesses trechos | 720.000 e 1.440.032 frames estéreo consumidos; zero faltas de PCM |
| Minimizar/restaurar | Dois pares privados: worker sem faltas; GS na UI com duas em cada controle |
| Resize | Probe do host final mudou 800×600 → 960×720 com janela real |
| Fechamento SDL | SDL_QUIT injetado no poller real; motivo `window closed`, 148.000 frames estéreo drenados, processo aguardado |
| Botão do sistema | Clique físico não realizado; teste acima cobre evento SDL e shutdown |
| Refresh | `verify gow2` passou; 157 fontes/157 objetos mantiveram tamanho/mtime; backup anterior preservado |
| Tutorial | Frame 9.902 interno, 512×448, byte a byte igual ao anterior |
| Processos | Dezesseis PIDs registrados nos probes não existiam na conferência final |

Escuta, sincronismo prolongado, saída pelo menu do jogo, fullscreen, controle
físico, ciclo salvar→fechar→reabrir→carregar, suspend/resume, múltiplos
monitores e campanha permanecem pendentes. Não havia memory card persistente
real para comparar. A assinatura ad hoc é de desenvolvimento local;
distribuição e notarização não foram validadas.

O pipeline sintético nativo com Metal passou sem dados comerciais, incluindo
Exit, preservação de fontes/saves, adulteração, VU incremental e regressões
de GS, áudio e concorrência. Método e limites: [native-cadence.md](native-cadence.md).
Resultados: `evidence/native-smoke.json` e `evidence/native-cadence.json`.

## God of War I

Adaptador pendente. Resultados de GoW II não certificam o outro ABI/runtime.

## Atualização de persistência C12

Runner atual:
`0043705b1faacbfa422b9f45fe78e545cb7b3256d93d8a7ea7a9a1f12a785ba4`.
Atualização reaproveitou os 157 pares fonte/objeto EE/VU com tamanho/mtime
preservados e backup do runner. Oito casos SIO2/filesystem e a integração
Metal passaram; seis falhas foram reproduzidas na base. O diretório de saves
persistentes continuava vazio; os probes de jogo usam outro card privado.
Uma rodada de combate de 1.800 frames nesse runner consumiu todos os
1.440.000 frames estéreo, com zero faltas de PCM. Escuta/sincronismo e o
ciclo real de save point continuam pendentes. Não atribuir ao novo hash
os demais resultados de janela/filme da tabela anterior.
Detalhes: [memory-cards.md](memory-cards.md).

## Atualização PCRTC C15 — 6/11/2026

Runner `59414ee8ddfb2e2e1f177db974b0028811d7d3540906dd211caf686c58cb1c60`.
Refresh/verify passaram; 157 pares EE/VU mantiveram tamanho/mtime e saves
permaneceram vazios. C14 e C15 aplicados, blit original preservado.
Tutorial interno: 512×448, frame 9.902; limite 9.906 e ciclos iguais na base
e no novo. Combate: 900 frames, janela Metal, sem captura, SDL dummy;
720.000 frames PCM consumidos, zero faltas, limite 12.900 confirmado e
processo aguardado. Mediana do contador 56,9/s em ambos os builds; não é
medida de imagens únicas ou escuta física. [Evidência e limites](gs-pcrtc.md).
