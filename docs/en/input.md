# Controls

[Português (Brasil)](../input.md) · **English**

The existing SDL poller sends buttons/axes to port-one SIO2. A connected
gamepad takes gameplay priority over the keyboard; disconnecting restores
keyboard input. The keyboard does not drive port two.

| Key | PS2 control |
|---|---|
| Arrows | D-pad and left stick |
| A / S | Square / Triangle |
| Z / X | Cross / Circle |
| Q / W | L1 / R1 |
| 1 / 2 | L2 / R2 |
| I / K | Right stick: up / down |
| J / L | Right stick: left / right |
| U / O | L3 / R3 |
| Enter / Backspace | Start / Select |
| F11 | Toggle fullscreen |

On macOS, with the game in a normal window, use **Control + Command + F
(⌃⌘F)** or the fullscreen option in the **Window** menu, provided by the
existing SDL/Cocoa integration.
The green window button also uses native fullscreen. F11 depends on
system keyboard/shortcut settings and may be intercepted by macOS.

Keyboard axes use endpoints 0/255 and center 128; opposite directions cancel.
Gamepad mappings retain the base's SDL/PS2 mapping. Synthetic validation
covers the poller and SIO2 bytes. The user confirmed fullscreen with ⌃⌘F in
GoW I and movement, jumping, attacks and pause with a Bluetooth DualShock 4
in GoW II on Mac. [Physical DualShock 4 test](../evidence/macos-dualshock4-physical.json).

## PS button on macOS

On a DualShock 4, **OPTIONS** is in-game **Start**. The system owns the
**PS** button and can use it to open Games, Game Overlay or Spotlight,
depending on macOS settings.

With the controller connected, open **System Settings → Game Controllers**
and look for the **Home Button** settings. If macOS offers the option,
disable its action while the game has focus. To disable the shortcut
throughout the Mac, turn off the system action. Availability varies with
the macOS version and controller. [Apple controller settings](https://support.apple.com/en-us/111099).

The SDL/SIO2 test confirms that PS preserves the in-game controller state
and that OPTIONS activates Start.

## Scripts

`--press` and `--axis` compose both sticks. Explicit axes override their
channel during the hold, release centers that channel, and the final event
boundary yields to live input.

```text
--press 10:lleft:40 --axis 20:rx:0:6
```

This holds the left stick left while operating the right stick.

In a headless Reloaded restore, the snapshot at frame `f` already contains
that vblank's input. The resumed segment applies new inputs starting at
`f+1`. When combining segments in one process, a multi-frame event starting
at `f` moves to `f+1` and keeps its original end. A one-frame event at `f`
has zero active samples after the restore. Preserve the release or stick
centering that the script would apply at `f+1`.

After restoring frame 22171, `--axis 22171:lx:39:16` matches
`--axis 22172:lx:39:15` in the verified single-process replay.
[Comparison](../evidence/gow1-hydra-mast-recovery.json).

`tests/window_input.cpp` covers keyboard/gamepad through SIO2;
`tests/script_input.cpp` uses real parsing/application and frame boundaries.
[Adaptations](CONTRIBUTIONS.md) · [Evidence](../evidence/scripted-input.json).
