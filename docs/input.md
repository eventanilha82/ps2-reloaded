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
retorna ao centro (128). Direções opostas simultâneas se anulam. Com um
gamepad conectado, a tecla tem prioridade apenas no eixo acionado; a
soltura devolve esse eixo ao gamepad. O teclado não controla a porta 2.
Os botões e eixos do gamepad mantêm o mapeamento upstream.

`tests/window_input.cpp` substitui somente a entrada SDL por teclas e eixos
sintéticos, executa o poller do host preparado e lê os bytes produzidos pelo
SIO2 real. Dezesseis casos cobrem direções, diagonal, soltura, opostos,
L3/R3, comandos anteriores, combinação com gamepad e isolamento da porta 2.
O teste não abre janela, conecta dispositivo físico ou usa dados de jogo.

Para reproduzir, após preparar um build nativo:

```sh
python3 scripts/gs_smoke.py --build-dir /caminho/do/build/native-gow2 --gpu
```

O teste integrado `scripts/native_smoke.py --gpu` também executa essa
validação. Controle físico, fullscreen e uso prolongado durante a campanha
continuam sem validação interativa.
