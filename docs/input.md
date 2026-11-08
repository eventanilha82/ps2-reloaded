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
O refresh de 6/11 aplicou C14 ao runner local junto de C15. A validação
física completa continua pendente do controle substituto.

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

## Entrada por scripts de teste

C17 corrige a aplicação de `--press` e `--axis` no host existente. A lista
de eixos centralizava os quatro canais a cada frame, apagando as direções
do analógico esquerdo solicitadas por `--press`; isso ocorria até quando o
evento do analógico direito ainda não tinha começado. Também sobrescrevia
a entrada ao vivo depois do último evento.

Os dois grupos agora compõem um estado de eixos. Um eixo explícito tem
precedência durante seu hold; a fronteira final o solta e a entrada ao vivo
volta a controlar o pad. Exemplo: `--press 10:lleft:40 --axis 20:rx:0:6`
mantém o analógico esquerdo à esquerda durante a esquiva do direito.

`tests/script_input.cpp` usa o parser, a aplicação de input do runtime e
respostas SIO2 reais, com frames controlados. São vinte verificações de
combinação, soltura, sobreposição, retorno ao input ao vivo e isolamento da
porta 2. A base diverge em treze; o candidato passa em todas. Não usa jogo
ou dispositivo físico. Adaptação exata de `system.cpp` no mesmo manifest
de staging que conserva o shutdown C12: `ps2-web-recomp-card-shutdown.toml`.
Evidência: [scripted-input.json](evidence/scripted-input.json).
