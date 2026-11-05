# Notificação da fila no macOS

**Português (Brasil)** · [English](en/gs-queue.md)

Na revisão fixada do runtime, `Ring::post` notificava um contador atômico,
mas `Ring::wait_for_work` esperava uma condition variable no macOS. Um
consumidor ocioso podia receber trabalho e continuar dormindo até o timeout.
O flag de espera também era limpo pelo produtor, sem acordar essa espera.

`patches/ps2-web-recomp-macos-queue.toml` faz publicação e espera usarem o
mesmo endereço e o mesmo mecanismo de wake. A adaptação usa as APIs públicas
`os_sync_wait_on_address`, `os_sync_wait_on_address_with_timeout` e
`os_sync_wake_by_address_all`, disponíveis no macOS 14.4+. `Ring::post`
reutiliza `Ring::wake`; as rotas Linux/Wasm preservam seus mecanismos.
O adaptador Rust valida SHA-256 e preimages e aplica o patch no staging.

O teste `tests/gs_queue.cpp` estaciona um consumidor, publica trabalho e
exige que ele acorde antes do timeout de segurança. O fonte original falha
nessa condição no macOS. Dezoito casos no runtime adaptado verificam
dezesseis wakeups com payload, duração de timeout e a espera genérica.

Isso corrige uma falha demonstrada de sincronização. Ainda não comprova o
fim dos estalos: houve filas SDL vazias nas cinematics medidas. Uma fila
vazia no ponto de produção não é uma contagem exata de underruns do hardware.
Não foram alterados ganho, volume, mixer, taxa de amostragem ou clocks do jogo.

As medições de desempenho oscilaram também com o executável anterior
imutável. Os resultados de cada rodada estão separados na evidência, sem
atribuir uma melhora de áudio ou estabilidade de 60 FPS à correção da fila.
A escuta do trecho e a investigação das esperas continuam pendentes.

Referência: [documentação Apple de wake por endereço](https://developer.apple.com/documentation/os/os_sync_wake_by_address_all)
e o header público `os/os_sync_wait_on_address.h` do SDK usado no build.


Atualização de 5/11: o host passou a usar ring SPSC e callback SDL com
contadores de falta de PCM. No trecho confirmado de cinematic 6.000→7.800,
30 s completaram sem falta de amostras; no combate ainda houve faltas.
A troca de transporte e a correção de overflow são independentes desta fila GS.
Ver [aa1-audio-research.md](aa1-audio-research.md) e a evidência associada.
