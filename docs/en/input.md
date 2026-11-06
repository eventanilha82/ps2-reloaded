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
Opposite directions cancel. Builds from C14 give a connected gamepad priority
over all port-1 gameplay input; disconnecting restores keyboard input.
Keyboard does not drive port 2. Gamepad mappings retain upstream behavior.
The older local C12 runner still combines keyboard/gamepad until refreshed;
source validation does not validate that older executable.

`tests/window_input.cpp` substitutes only SDL input with synthetic states,
runs the real staged host poller and reads the real SIO2 response. Eighteen
cases cover directions, diagonal, release, opposites, L3/R3, previous controls,
gamepad priority, keyboard fallback after disconnection and port 2 isolation.
The base without C14 fails the right-stick priority case. No window/game data
is required.

After preparing a native build:

```sh
python3 scripts/gs_smoke.py --build-dir /path/to/build/native-gow2 --gpu
```

`scripts/native_smoke.py --gpu` includes these checks. The diagnostic DS4
failed normal face-button presses; all four worked through PCB bridges and
reached SDL/SIO2. The owner ended that investigation and will use another
controller. Full replacement-controller, fullscreen and prolonged campaign
validation remain pending.
