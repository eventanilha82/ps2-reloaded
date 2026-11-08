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
The November 6 refresh deployed C14 with C15 to the local runner. Full
physical validation still awaits the replacement controller.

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

## Scripted test input

C17 fixes application of `--press` and `--axis` in the existing host.
An axis event list centered all four channels on every frame, erasing
left-stick directions from `--press`, even before the right-stick event
started. It also overwrote live input after the last event.

Both groups now compose one axis state. Explicit axes take precedence
during their hold; the final boundary releases them and live input resumes.
For example, `--press 10:lleft:40 --axis 20:rx:0:6` keeps leftward movement
during a right-stick dodge.

`tests/script_input.cpp` uses the real parser, runtime input application
and SIO2 responses at controlled frames. Twenty checks cover composition,
release, overlap, return to live input and port-two isolation. Baseline
mismatches thirteen; the candidate passes all twenty. No game or physical
device is used. Exact `system.cpp` adaptation shares the staging manifest
that preserves C12 shutdown: `ps2-web-recomp-card-shutdown.toml`.
Evidence: [scripted-input.json](../evidence/scripted-input.json).
