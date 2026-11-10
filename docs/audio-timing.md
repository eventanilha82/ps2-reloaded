# Áudio, filas e cadência

**Português (Brasil)** · [English](en/audio-timing.md)

O SPU2 do runtime PS2 Web produz PCM estéreo a 48 kHz. O host SDL transporta
essas amostras para o dispositivo. Mixer, transporte e agendamento têm
responsabilidades separadas; uma falha em uma camada exige diagnóstico
nessa camada.

## Mixer e transporte

O mixer usa intermediários de 64 bits antes da saturação final, preservando
a polaridade em somas/produtos grandes. O transporte usa um ring SPSC com
16.384 frames de capacidade, índices atômicos e backpressure explícito.
Nenhum frame não lido é sobrescrito.

A reprodução inicia após 64 ms de PCM disponível. O callback não aloca,
bloqueia, dorme, registra logs nem chama APIs de dispositivo. Rampas curtas
atuam em início, falta e retomada; PCM estável não recebe ganho, compressão,
resampling ou time-stretch. O clock do dispositivo regula a fila de saída,
sem alterar os clocks emulados.

No encerramento, o produtor sinaliza fim antes da limpeza UI/GS. O callback
adquire o marcador EOF antes de ler o índice de escrita, tornando visíveis
todos os pushes anteriores. O consumidor drena a fila e o
host fecha o dispositivo com prazo limitado. Contadores separam written,
consumed, underruns, concealment, refills, stalls e fila final. Consumo
completo sozinho não comprova ausência de faltas ou sincronismo AV.

## UI e consumidor GS

SDL/AppKit permanecem na thread principal. Um consumidor do runtime existente
processa GS/Metal em worker no macOS; resize e progresso usam handoff atômico.
Estatísticas atravessam a mesma FIFO do trabalho renderizado. Pools de objetos
temporários são locais às threads/lotes.

A espera da fila usa APIs públicas do macOS sobre o mesmo contador atômico;
notificação, timeout e rechecagem compartilham o protocolo. Essa separação
reduz a interferência de resize/minimização na produção PCM. Foco, carga do
host e trabalho GPU ainda afetam uma execução; medições devem identificá-los.

## Estado e limites

GoW II tem confirmação auditiva limpa nos trechos observados. O controle
final GoW I de 9.001 frames consumiu todo o PCM sem underrun/concealment.
A regressão C19 valida EOF antes da limpeza UI/GS e publicação do último
PCM; a causa da falta original não foi estabelecida de forma conclusiva.
Escuta/AV sync de campanha, desempenho ampliado e reverb SPU2 permanecem
abertos. Reverb não está modelado; suavização do transporte não o substitui.

Implementação: `native/audio_output.hpp`, `native/render_handoff.hpp`,
`native/macos_autorelease.hpp` e adaptações host/SPU2/fila em `patches/`.
[Evidência](evidence/aa1-audio-validation.json) ·
[Cadência](evidence/native-cadence.json) · [Compatibilidade](compatibility.md).

[EOF e controle final](evidence/audio-shutdown.json).
