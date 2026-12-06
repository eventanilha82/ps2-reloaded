# Controles

**Português (Brasil)** · [English](en/input.md)

O poller SDL existente entrega botões/eixos ao SIO2 da primeira porta.
Um gamepad conectado tem prioridade sobre o teclado no gameplay da porta 1;
desconectar restaura o teclado. O teclado não controla a porta 2.

| Tecla | Controle PS2 |
|---|---|
| Setas | Direcional e analógico esquerdo |
| A / S | Quadrado / Triângulo |
| Z / X | Cruz / Círculo |
| Q / W | L1 / R1 |
| 1 / 2 | L2 / R2 |
| I / K | Analógico direito: cima / baixo |
| J / L | Analógico direito: esquerda / direita |
| U / O | L3 / R3 |
| Enter / Backspace | Start / Select |
| F11 | Alternar fullscreen |

No macOS, com o jogo em uma janela normal, use **Control + Command + F
(⌃⌘F)** ou a opção de tela cheia do menu **Window (Janela)**, fornecidas
pelo SDL/Cocoa existente. O botão verde também usa o fullscreen nativo.
F11 depende da configuração do
teclado/atalhos do sistema e pode ser interceptado pelo macOS.

Eixos do teclado usam extremos 0/255 e centro 128; opostos se anulam.
Botões/eixos do gamepad mantêm o mapa SDL/PS2 da base. A validação sintética
cobre poller e bytes SIO2. O usuário confirmou o fullscreen com ⌃⌘F em
GoW I e movimento, pulo, ataque e pausa com um DualShock 4 Bluetooth em
GoW II no Mac. [Teste físico do DualShock 4](evidence/macos-dualshock4-physical.json).

## Botão PS no macOS

No DualShock 4, **OPTIONS** corresponde a **Start** no jogo. O botão
**PS** fica reservado ao sistema e pode abrir o app Jogos, a sobreposição
ou o Spotlight conforme os ajustes do macOS.

Com o controle conectado, abra **Ajustes do Sistema → Controles de
Videogame** e procure **Botão de Início**. Se o macOS oferecer a opção,
desative a ação enquanto o jogo estiver em foco. Para desativar o atalho em
todo o Mac, selecione a ação desativada do sistema. A disponibilidade varia
com a versão do macOS e o controle. [Ajustes de controle da Apple](https://support.apple.com/pt-br/111099).

O teste SDL/SIO2 confirma que PS preserva o estado do controle do jogo e
que OPTIONS aciona Start.

## Scripts

`--press` e `--axis` compõem o estado dos dois analógicos. Um eixo explícito
sobrescreve o canal durante seu hold; a soltura centraliza esse canal e o
fim dos eventos devolve o pad à entrada ao vivo.

```text
--press 10:lleft:40 --axis 20:rx:0:6
```

O exemplo mantém o analógico esquerdo à esquerda enquanto aciona o direito.

Na retomada headless do Reloaded, o estado salvo no quadro `f` já contém
o input daquele vblank. O trecho retomado aplica novos comandos a partir
de `f+1`. Ao juntar trechos em um processo, uma entrada de vários quadros
que começava em `f` passa a começar em `f+1`, com o mesmo fim. Uma entrada
de um quadro em `f` tem zero amostras ativas após a retomada. Preserve a
soltura ou a recentralização que o roteiro aplicaria em `f+1`.

Ao retomar o quadro 22171, `--axis 22171:lx:39:16` equivale a
`--axis 22172:lx:39:15` no replay em processo único conferido.
[Comparação](evidence/gow1-hydra-mast-recovery.json).

`tests/window_input.cpp` cobre teclado/gamepad até SIO2;
`tests/script_input.cpp` usa parser/aplicação reais e limites de frames.
[Adaptações](CONTRIBUTIONS.md) · [Evidência](evidence/scripted-input.json).
