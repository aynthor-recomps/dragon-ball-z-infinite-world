[← Back](../README.md)

# macOS notes

## Graphics library (ANGLE)

The game draws with OpenGL ES, as Android does. On a Mac that comes from [ANGLE](https://github.com/google/angle), which is not in this repository. Put an Apple silicon build with Metal here:

```text
thor/angle/include/            ANGLE's include folder
thor/angle/lib/libEGL.dylib
thor/angle/lib/libGLESv2.dylib
```

Both libraries must have `@rpath/` names (`install_name_tool -id @rpath/libEGL.dylib libEGL.dylib`, then `codesign -fs -`).

## What each file does

| File | What for |
|:--|:--|
| [thor/app_sdl.c](../thor/app_sdl.c) | macOS app: window, graphics, sound and controls |
| [thor/panel.c](../thor/panel.c) | The bottom screen, in plain C, so Android can reuse it |
| [thor/art.c](../thor/art.c) | The bottom screen's pictures, read from your disc |
| [thor/plat_common.c](../thor/plat_common.c) | Threads, files and clock |
| [thor/prepare_game.py](../thor/prepare_game.py) | Makes the game's code from your disc |
| [thor/stub_game.py](../thor/stub_game.py) | Stand-ins for the game's code, for `--preview` |

## Changes to the original port

- 64-bit ARM: the Vita's 32-bit ARM assembly is left out, and the original's portable C is used instead.
- The picture is drawn for the Thor's 1920 × 1080 top screen instead of the Vita's 960 × 544.
- The game tells the bottom screen about the fight at each step (`runtime/ux.c`).

## If something goes wrong

The log is in `data/log.txt`.

## Checked so far, on an M4

- Fights run at full speed; two runs of 7 minutes without a freeze.
- The bottom screen's health, ki, clock, skills, combos and pause, against the game's own.
- All 42 fighters' pictures on the bottom screen.

Not checked: a real gamepad, saving and loading, and the game from start to end.
