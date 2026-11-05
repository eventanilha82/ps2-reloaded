# Keyboard and controller

[Português (Brasil)](../input.md) · [Documentation](README.md)

The existing SDL backend feeds PS2 controller port 1. The host patch uses
exact preimages/hashes in private staging; upstream files remain unchanged.

| Key | PS2 control |
|---|---|
| Arrows | D-pad and left analog stick |
| A / S | Square / Triangle |
| Z / X | Cross / Circle |
| Q / W | L1 / R1 |
| 1 / 2 | L2 / R2 |
| I / K | Right stick up / down |
| J / L | Right stick left / right |
| U / O | L3 / R3 |
| Enter / Backspace | Start / Select |
| F11 | Toggle fullscreen |

Right-stick keys send axis extremes 0/255; release returns to center 128.
Opposite directions cancel. With a gamepad connected, keyboard overrides
only the pressed axis; release returns that axis to the gamepad. Keyboard
does not drive port 2. Gamepad button/axis mappings retain upstream behavior.

`tests/window_input.cpp` substitutes only SDL input with synthetic states,
runs the real staged host poller and reads the real SIO2 response. Sixteen
cases cover directions, diagonal, release, opposites, L3/R3, previous controls,
gamepad coexistence and port 2 isolation. No window/game data is required.

After preparing a native build:

```sh
python3 scripts/gs_smoke.py --build-dir /path/to/build/native-gow2 --gpu
```

`scripts/native_smoke.py --gpu` includes these checks. A physical controller,
fullscreen and prolonged campaign input remain interactively unverified.
