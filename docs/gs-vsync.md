# Apresentação sincronizada — C18

**Português (Brasil)** · [English](en/gs-vsync.md)

Em 10/11/2026, o usuário percebeu uma linha horizontal dividindo a imagem
na queda de Kratos na abertura de GoW I. A apresentação selecionava
`Immediate` quando Metal oferecia FIFO e Immediate. Esse modo pode trocar
a imagem durante a varredura do monitor e produzir tearing.

A política geral agora prefere Mailbox quando anunciado pelo driver e usa
FIFO nos demais casos. Ambos apresentam quadros inteiros sincronizados;
Immediate e FIFO Relaxed ficam fora da seleção. O código continua no
renderer PS2 Web existente, com preimage/resultado auditados no manifest.
A correção é nossa e compartilhada pelos títulos; não foi enviada ao upstream.

## Evidência

- Consulta real ao Metal/wgpu-native fixado: FIFO e Immediate disponíveis;
  o algoritmo anterior selecionava Immediate. O runner corrigido registra
  `presentation: fifo (vsync)` no M4.
- Seis cenários de capacidades exercitam `attach_surface` real com a
  fronteira de superfície simulada e shaders/GPU reais. A base falha em
  três cenários; o fix passa nos seis. Os quinze casos anteriores de
  Timeout/Occluded/Outdated/Lost/Error continuam passando.
- O mesmo snapshot de cinematic avançou 240 frames antes/depois. Oito
  capturas 640×480 ficaram byte a byte idênticas; ambos encerraram em
  3.540 frames / 17.402.911.353 ciclos pelo limite. A imagem interna e os
  ciclos não mudaram; a política atua na apresentação ao monitor.
- Um trecho de 1.200 frames em janela, sem captura, encerrou normalmente
  pelo limite em 20,52 s. Todos os 960.032 frames PCM escritos foram
  consumidos; zero underruns, concealment, refills ou write stalls.
- O usuário confirmou: **a linha sumiu** na apresentação sincronizada.
  Depois foi aberta uma sessão normal, sem limite, para avaliar a cinematic.

O PCSX2 v2.8.2 já instalado reproduziu um dump GS privado de 210 campos,
com um campo mantido para inspeção, em Software 640×480/1×. A comparação
pela interface foi qualitativa: houve captura de UI, mas F8 não gerou um
PNG interno. O dump começa na saída do runtime nativo; isso compara a etapa
GS/PCRTC, não constitui boot independente ou validação do decoder IPU.
Nenhuma versão adicional do PCSX2 foi instalada ou compilada.

Testes normais e integração sintética Metal passaram. A cobertura observada
não certifica todas as taxas de monitor, latência, VRR, Windows/Linux ou
campanha. FIFO pode introduzir espera/latência de apresentação; Mailbox pode
descartar apresentações intermediárias. Não há alteração de clock do jogo.

[Evidência sanitizada](evidence/gs-vsync.json) ·
[Rascunho C18](CONTRIBUTIONS.md#c18--evitar-tearing-na-apresentação)

Referência: [modos de apresentação wgpu](https://docs.rs/wgpu/latest/wgpu/enum.PresentMode.html).

A sessão normal posterior terminou por `window closed` em 3.990 frames /
19.614.838.886 ciclos, exit 0. Consumiu os 3.188.384 frames PCM escritos,
mas registrou um underrun, 44.576 frames de concealment e 43 callbacks de
refill. Esse trecho mais longo não repete o resultado de zero faltas do
controle curto; áudio completo de GoW I continua aberto.
