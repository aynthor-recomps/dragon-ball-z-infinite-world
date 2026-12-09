<div align="center">

# Dragon Ball Z: Infinite World

**A native port for the two screens of the AYN Thor, made on macOS first.**

**English** · [Português](README.pt-BR.md)

</div>

> [!IMPORTANT]
> **In development.** Fights run on macOS and on a virtual AYN Thor, with your own disc. Next: a real Thor.

## 🎯 Goal

A working game on **macOS first**, then the same game on **Android, made for the two screens of the AYN Thor**. No emulator.

| Step | Status |
|:--|:--|
| 1. Build the port on macOS (Apple silicon) | 🟢 Done |
| 2. The bottom screen, with the game's own art | 🟢 Done; tested on macOS |
| 3. Play on macOS | 🟡 Fights work; gamepad and the other modes still to be tested |
| 4. Android app, tested on a virtual Thor | 🟢 Done |
| 5. Play on a real AYN Thor | ⚪ Next |

## 📱 The bottom screen

Only the Thor uses it: on a Mac the game is one window. Its pictures come from your own disc.

| Button | What it shows |
|:--|:--|
| **Home** | Pause, and four cheats: fill health and ki, speed, stop the timer, unlock everything |
| **Skills** | Both fighters' capsules, side by side, and the buttons to use them |
| **Combos** | Player 1's combos, button by button |

The game's own lists show the same □ △ ○ ✕ buttons instead of letters.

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

## 📲 On the Thor

See [Android notes](docs/ANDROID.md).

## 🎮 Controls

A gamepad works like a PS2 controller. On the keyboard:

| PS2 | Key | PS2 | Key |
|:--|:--|:--|:--|
| D-pad | Arrows | Left stick | W A S D |
| △ ○ ✕ □ | I L K J | L1 / R1 | Q / E |
| START | Return | L2 / R2 | U / O |
| SELECT | Backspace (hold: hacks) | Full screen | F |

## 💯 The full game, 100%

**Unlock all** frees everything at once: fighters, skills, stages, costumes, Fighter's Road, the whole story (30/30) and 9,999,999 Zenni.

| Where | How |
|:--|:--|
| **AYN Thor** | On the bottom screen, **Home**: tap **Unlock all** twice |
| **macOS** | Hold **SELECT** (Backspace on the keyboard), choose **Unlock all** and press ✕ (K) twice |

The screen refreshes by itself. In the story it goes back to the title: choose **Continue**, as **New Story** starts over. In a fight, it happens when the fight ends.

> [!WARNING]
> There is no undo. Save the game (Options → Save/Load) to keep it.

## 🙏 Credits and license

This is a fork of the **[PS Vita port](https://github.com/arielxflores/DBZ-Infinite-World-Vita) by [arielxflores](https://github.com/arielxflores)**, which did the hard part: recompiling the game. It also stands on the work of:

- [z3xox](https://github.com/z3xox): [Tenkaichi3Decomp](https://github.com/z3xox/Tenkaichi3Decomp) and the gold border art
- [Rage-lab](https://github.com/Rage-lab): the [study of the game's code](https://github.com/Rage-lab/Dragonball-Z-Infinite-World-Decomp)
- Grognougnou: the [codes](https://www.grognougnou.com/dragonballz-infinite-world-cheats.html) behind the cheats
- Everyone in [THIRD_PARTY.md](THIRD_PARTY.md)

License: [AGPL-3.0](LICENSE), like the original. Whoever receives the app must also get its source code.

Dragon Ball Z: Infinite World belongs to its owners. **No game files are included**, and this project is not affiliated with them or with AYN.
