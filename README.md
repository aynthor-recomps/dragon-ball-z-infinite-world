<div align="center">

# Dragon Ball Z: Infinite World

**A native port for the two screens of the AYN Thor, made on macOS first.**

**English** · [Português](README.pt-BR.md)

</div>

> [!IMPORTANT]
> **In development.** Fights already run on macOS, with your own disc. The Android app for the Thor comes next.

## 🎯 Goal

A working game on **macOS first**, then the same game on **Android, made for the two screens of the AYN Thor**. No emulator.

| Step | Status |
|:--|:--|
| 1. Build the port on macOS (Apple silicon) | 🟢 Done |
| 2. The bottom screen, with the game's own art | 🟢 Done; tested on macOS |
| 3. Play on macOS | 🟡 Fights work; gamepad, saves and the other modes still to be tested |
| 4. Android app, tested on a virtual Thor | ⚪ Next |
| 5. Play on a real AYN Thor | ⚪ Last |

## 📱 The bottom screen

Only the Thor uses it: on a Mac the game is one window. Its pictures come from your own disc.

| Button | What it shows |
|:--|:--|
| **Fight** | Both fighters, with health, ki and the clock at the top |
| **Skills** | Each fighter's capsules: what they do and how to use them |
| **Combos** | Each fighter's combos, button by button |
| **Extras** | Options changed by touch |
| **Pause** | Pauses and resumes the fight |

## ▶️ Try it on a Mac

1. Install the tools: `brew install cmake ninja sdl3`
2. Add the graphics library: see [macOS notes](docs/MACOS.md).
3. Put your own **USA** disc image (SLUS-21842) in the [disc](disc) folder.
4. Build and play:

```bash
./build-mac.sh
```

Press **F** for full screen. To see the Thor's bottom screen too, add `--thor` after the disc:

```bash
./build-mac.sh disc/game.iso --thor
```

## 🎮 Controls

A gamepad works like a PS2 controller. On the keyboard:

| PS2 | Key | PS2 | Key |
|:--|:--|:--|:--|
| D-pad | Arrows | Left stick | W A S D |
| △ ○ ✕ □ | I L K J | L1 / R1 | Q / E |
| START | Return | L2 / R2 | U / O |
| SELECT | Backspace | Full screen | F |

## 🙏 Credits and license

This is a fork of the **[PS Vita port](https://github.com/arielxflores/DBZ-Infinite-World-Vita) by [arielxflores](https://github.com/arielxflores)**, which did the hard part: recompiling the game. The people and projects behind it are in [its README](docs/VITA.md#credits).

License: [AGPL-3.0](LICENSE), like the original. Whoever receives the app must also get its source code.

Dragon Ball Z: Infinite World belongs to its owners. **No game files are included**, and this project is not affiliated with them or with AYN.
