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

## Fidelidade SPU2

O transporte está separado da precisão do mixer. O diagnóstico offline atual
conserva diferenças estritas de MMIX/VMIX, saída entre núcleos e envelope.
A referência é o SPU2 do PCSX2 fixado; oito entradas ADPCM próprias observam
512 frames cada, sem CPU convidada, janela ou áudio físico. Um observador
com o mesmo corpo do mixer preserva 40 arquivos do controle original;
a captura final ocorre antes do filtro DC e do transporte.

O núcleo 1 fica com master/MMIX zerados nas oito entradas. A saída final da
referência é zero, mas o runtime emite áudio em sete casos. Também há
diferenças no barramento seco e ENVX; igualdade dos casos de silêncio não
homologa a forma de onda. As expectativas são amostras capturadas e comprimidas
sem perda, com hashes; nenhuma diferença recebe alinhamento, ganho ou tolerância.

O diagnóstico reproduzível exige um build AOT normal existente:

```sh
python3 scripts/spu2_routing_probe.py --build-dir <diretorio-cmake-native>
```

No estado atual, retorna **1** e grava o comparativo em `.work/spu2-routing/`.
A falha fica fora da suíte de regressões aprovadas; os testes unitários validam
a integridade do leitor/comparador, sem declarar o mixer correto.

Estados existentes dos dois jogos mostram reverb habilitado no núcleo 1 com
volume de efeito não nulo. A próxima correção precisa qualificar roteamento
seco/molhado, passagem entre núcleos e reverb em conjunto, reutilizando DSP
original. Interpolação/envelope, timing, escuta e AV sync mantêm aceite próprio.
O diagnóstico não altera o produto nem atribui os estalos anteriores a essa
lacuna. [Amostras, controles e limites](evidence/spu2-routing.json).

### Reutilização do DSP original em ARM64

Uma prova privada compila oito unidades SPU2 originais sem executar as CPUs do
PCSX2. Oito entradas de roteamento e doze de saída entre núcleos/reverb preservam
120 arquivos da referência, incluindo RAM inteira, buses, ENVX e PCM pré-transporte.
Controles isolam o enable de reverb e a seleção de canais. Essa prova usa
um frontend de memória; DMA/IRQ, scheduler, estado e integração Rust/CMake do
produto continuam abertos. O mixer vigente ainda falha no diagnóstico acima.
[Implementação observada e limites](evidence/spu2-native-component.json).

## UI e consumidor GS

SDL/AppKit permanecem na thread principal. Um consumidor do runtime existente
processa GS/Metal em worker no macOS; resize e progresso usam handoff atômico.
Estatísticas atravessam a mesma FIFO do trabalho renderizado. Pools de objetos
temporários são locais às threads/lotes.

A espera da fila usa APIs públicas do macOS sobre o mesmo contador atômico;
notificação, timeout e rechecagem compartilham o protocolo. Essa separação
reduz a interferência de resize/minimização na produção PCM. Foco, carga do
host e trabalho GPU ainda afetam uma execução; medições devem identificá-los.

C20 publica a disponibilidade da janela a partir do AppKit. Durante a
transição de fullscreen, minimização, oclusão ou fechamento, o GS submete
seu trabalho sem adquirir uma nova imagem de apresentação. Isso evita
esperas de `nextDrawable` nesse estado; no wgpu fixado, a aquisição mantém
um lock da fence que também participa da submissão GPU.

Os callbacks de fullscreen suspendem antes de chamar o SDL e retomam após
seu callback de conclusão, incluindo falhas. Notificações cobrem minimização,
oclusão e fechamento. Ao sair, o monitor restaura o delegate original.
Nenhum clock, prefill, ganho ou PCM muda. Uma aquisição já iniciada não é
cancelada; ainda existe uma corrida entre consultar o estado e adquirir.
Concluir o callback SDL também não confirma que o worker já aplicou o resize;
esse handoff continua separado.

Contrato da versão fixada: [aquisição](https://github.com/gfx-rs/wgpu/blob/v29.0.3/wgpu-core/src/present.rs#L154)
e [submissão](https://github.com/gfx-rs/wgpu/blob/v29.0.3/wgpu-core/src/device/queue.rs#L1121).

## Estado e limites

Uma sessão GoW II com captura externa registrou uma falta curta; o trace sem
captura e os ciclos finais foram limpos. A causa dessa falta permanece aberta.
Contadores não estabelecem percepção auditiva nem sincronismo AV.

GoW II tem confirmação auditiva limpa nos trechos observados. O controle
C19 GoW I de 9.001 frames consumiu todo o PCM sem underrun/concealment.
A regressão C19 valida EOF antes da limpeza UI/GS e publicação do último
PCM; a causa da falta original não foi estabelecida de forma conclusiva.
Escuta/AV sync de campanha, desempenho ampliado e reverb SPU2 permanecem
abertos. Reverb não está modelado; suavização do transporte não o substitui.

Implementação: `native/audio_output.hpp`, `native/render_handoff.hpp`,
`native/macos_window.mm`, `native/presentation_state.hpp`,
`native/macos_autorelease.hpp` e adaptações host/SPU2/fila em `patches/`.
[Evidência](evidence/aa1-audio-validation.json) ·
[Cadência](evidence/native-cadence.json) · [Compatibilidade](compatibility.md).

[EOF e controle final](evidence/audio-shutdown.json).

[Disponibilidade de apresentação — C20](evidence/presentation-lifecycle.json).
