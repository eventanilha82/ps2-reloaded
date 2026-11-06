# Teclado e controle

**Português (Brasil)** · [English](en/input.md)

O backend SDL existente envia os controles para a primeira porta do PS2.
O staging aplica `patches/ps2-web-recomp-host.toml` com SHA-256 e preimages
exatos; o checkout upstream permanece original.

| Tecla | Controle PS2 |
|---|---|
| Setas | Direcional e analógico esquerdo |
| A / S | Quadrado / Triângulo |
| Z / X | Cruz / Círculo |
| Q / W | L1 / R1 |
| 1 / 2 | L2 / R2 |
| I / K | Analógico direito para cima / baixo |
| J / L | Analógico direito para esquerda / direita |
| U / O | L3 / R3 |
| Enter / Backspace | Start / Select |
| F11 | Alternar fullscreen |

As teclas do analógico direito enviam extremos de eixo (0 ou 255); soltar
retorna ao centro (128). Direções opostas simultâneas se anulam. Nos builds
a partir de C14, um gamepad conectado tem prioridade sobre todo o input de
gameplay da porta 1; desconectar restaura o teclado. O teclado não controla
a porta 2. Os botões e eixos do gamepad mantêm o mapeamento upstream.
O runner local C12 anterior ainda usa combinação de teclado/gamepad até o
próximo refresh; não confundir a validação do fonte com esse binário.

`tests/window_input.cpp` substitui somente a entrada SDL por teclas e eixos
sintéticos, executa o poller do host preparado e lê os bytes produzidos pelo
SIO2 real. Dezoito casos cobrem direções, diagonal, soltura, opostos,
L3/R3, comandos anteriores, prioridade do gamepad, fallback após desconexão
e isolamento da porta 2. A base sem C14 falha na prioridade do analógico.
O teste não abre janela, conecta dispositivo físico ou usa dados de jogo.

Para reproduzir, após preparar um build nativo:

```sh
python3 scripts/gs_smoke.py --build-dir /caminho/do/build/native-gow2 --gpu
```

O teste integrado `scripts/native_smoke.py --gpu` também executa essa
validação. O DualShock 4 usado no diagnóstico apresentou falha nos frontais
durante acionamento normal; os quatro funcionaram por ponte na placa e
chegaram ao SDL/SIO2. O usuário encerrou essa investigação e usará outro
controle. Validação completa com o substituto, fullscreen e uso prolongado
durante a campanha continuam pendentes.
