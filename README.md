<div align="center">

# Dragon Ball Z: Infinite World

**A native port for the two screens of the AYN Thor, made on macOS first.**

**English** · [Português](README.pt-BR.md)

</div>

> [!IMPORTANT]
> **In development, not playable yet.** The macOS app builds and opens both screens, but the game itself has not been run: that needs the disc.

## 🎯 Goal

A working game on **macOS first**, then the same game on **Android, made for the two screens of the AYN Thor**. No emulator.

| Step | Status |
|:--|:--|
| 1. Build the port on macOS (Apple silicon) | 🟢 Done |
| 2. Two screens at the Thor's resolutions, sound and controls | 🟡 Built; sound and controls still to be tested in the game |
| 3. Make the game's code from the disc and play on macOS | ⚪ Waiting for the disc |
| 4. Android app, tested on a virtual Thor | ⚪ Next |
| 5. Play on a real AYN Thor | ⚪ Last |

## 📱 The bottom screen

| Fight | Extras |
|:-:|:-:|
| ![Health, ki and fatigue of both players](docs/thor/bottom-fight.png) | ![Options changed by touch](docs/thor/bottom-extras.png) |
| Health, ki and fatigue of both players | Options changed by touch |

*Made-up numbers.*

## ▶️ Try it on a Mac

1. Install the tools: `brew install cmake ninja sdl3`
2. Add the graphics library: see [macOS notes](docs/MACOS.md).
3. Put your own **USA** disc image (SLUS-21842) in the [disc](disc) folder.
4. Build and play:

```bash
./build-mac.sh
```

No disc yet? See just the two screens:

```bash
./build-mac.sh --preview
```

## 🎮 Controls

A gamepad works like a PS2 controller. On the keyboard:

| PS2 | Key | PS2 | Key |
|:--|:--|:--|:--|
| D-pad | Arrows | Left stick | W A S D |
| △ ○ ✕ □ | I L K J | L1 / R1 | Q / E |
| START | Return | L2 / R2 | U / O |
| SELECT | Backspace | Bottom screen | Click |

## 🙏 Credits and license

This is a fork of the **[PS Vita port](https://github.com/arielxflores/DBZ-Infinite-World-Vita) by [arielxflores](https://github.com/arielxflores)**, which did the hard part: recompiling the game. The people and projects behind it are in [its README](docs/VITA.md#credits).

License: [AGPL-3.0](LICENSE), like the original. Whoever receives the app must also get its source code.

Dragon Ball Z: Infinite World belongs to its owners. **No game files are included**, and this project is not affiliated with them or with AYN.
