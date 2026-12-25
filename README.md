<div align="center">

<img src="converter/icons/infinite-world-256.png" width="80"> <img src="converter/icons/budokai4-256.png" width="80">

# Dragon Ball Z: Infinite World and Budokai 4

**Native on the AYN Thor (both screens), Android, macOS and Windows. No emulator.**

<a href="https://recomplauncher.com/game/dragon-ball-z-infinite-world"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

**English** · [Português](README.pt-BR.md)

<img src="docs/images/hero.jpg" alt="The game on an AYN Thor: the fight on top, skills below" width="100%">

</div>

## Contents

- [Download](#download)
- [What's better than an emulator](#whats-better-than-an-emulator)
- [AYN Thor models](#ayn-thor-models)
- [How to install](#how-to-install)
- [Controls and extras](#controls-and-extras)
- [What's new](#whats-new)
- [Credits and license](#credits-and-license)

## Download

| Your device | Converter |
|:--|:--|
| **AYN Thor** or another Android | [DBZ-Converter-Android.apk](https://github.com/aynthor-recomps/dragon-ball-z-infinite-world/releases/latest/download/DBZ-Converter-Android.apk) |
| **Mac** (Apple silicon, macOS 13+) | [DBZ-Converter-macOS.zip](https://github.com/aynthor-recomps/dragon-ball-z-infinite-world/releases/latest/download/DBZ-Converter-macOS.zip) |
| **Windows** 10 or 11 (64-bit) | [DBZ-Converter-Windows.zip](https://github.com/aynthor-recomps/dragon-ball-z-infinite-world/releases/latest/download/DBZ-Converter-Windows.zip) |

You need your own disc image (`.iso`) of **Infinite World (USA)** or **Budokai 4** (the fan mod, version 0.5.8.5). The converter turns it into the game on your own device. **No game files are included.**

## What's better than an emulator

- 🎮 **Native code**: the PS2 game translated to ARM and x86. Full speed, 60 fps, little battery.
- 🖥️ **Drawn at your screen's resolution**: 1080p on the Thor, sharp text and edges.
- 📱 **The Thor's bottom screen**: pause, cheats, both fighters' skills and player 1's combos, always in view.
- 🔘 **PlayStation buttons** (□ △ ○ ✕) in the game's own lists.
- 🔓 **Unlock all** in two taps: every fighter, skill, stage and costume, the whole story, 9,999,999 Zenni.
- ⚙️ **Options**: picture size, HUD position, resolution (100 to 70%) for slower devices.

## AYN Thor models

| Model | Chip | RAM | Status |
|:--|:--|:--|:--|
| **Thor Max** | Snapdragon 8 Gen 2 | 16 GB | 🟢 Same chip as the tested Thor |
| **Thor Pro** | Snapdragon 8 Gen 2 | 12 GB | 🟢 Same chip as the tested Thor |
| **Thor** (base) | Snapdragon 8 Gen 2 | 8 GB | 🟢 Tested: 60 fps, both games |
| **Thor Lite** | Snapdragon 865 | 8 GB | 🟡 Should run at 60 fps (see below), not tested on one yet |

On the 8 Gen 2, fights at 1080p use about 5% of the processor and the GPU never makes the game wait. The Lite's chip is about half as fast, which still leaves plenty to spare. Memory is no concern: the PS2 had 32 MB, and on the Thor the game's textures take under 40 MB. If a Lite ever slows down, set **Resolution** to 90% or 80% on the bottom screen.

Other Android devices: 64-bit, Android 9 or later, with a **controller** (there are no touch buttons). With one screen, only the bottom panel is missing.

## How to install

**On the Thor, no computer needed:**

1. Install **DBZ-Converter-Android.apk** and open it. Tap **Choose your game** and pick your `.iso`.
2. Tap **Convert and install**. If Android asks to allow installing apps, allow it and come back.
3. Wait a few minutes with the converter open, then tap **Install**.
4. Tap **Play** and choose the same `.iso`. Keep the `.iso`: the game reads it.

**On a Mac or PC:** unzip, open **DBZ Converter**, choose **Install on this computer** (or **Make an .apk** for the Thor), pick the `.iso` and click **Convert**.

<details>
<summary>Pictures of each step</summary>

| Android: choose the .iso | Android: convert and install |
|:--:|:--:|
| <img src="docs/images/android-1-home.png" width="360"> | <img src="docs/images/android-2-found.png" width="360"> |
| **Mac / PC: what to make** | **Mac / PC: convert** |
| <img src="docs/images/desktop-1-what.png" width="360"> | <img src="docs/images/desktop-3-convert.png" width="360"> |

</details>

<details>
<summary>My computer blocks the converter</summary>

It has no paid certificate. **Mac**: System Settings → Privacy & Security → **Open Anyway**. **Windows**: **More info** → **Run anyway**.

</details>

> [!WARNING]
> The converted game holds code from your disc: keep it to yourself.

## Controls and extras

A gamepad works like a PS2 controller. **Unlock all**: on the Thor, bottom screen → **Home** → tap **Unlock all** twice. On a Mac or PC, hold **SELECT** (Backspace) → **Unlock all** → ✕ twice. There is no undo: save the game first if you want to keep your progress.

<details>
<summary>Keyboard</summary>

| PS2 | Key | PS2 | Key |
|:--|:--|:--|:--|
| D-pad | Arrows | Left stick | W A S D |
| △ ○ ✕ □ | I L K J | L1 / R1 | Q / E |
| START | Return | L2 / R2 | U / O |
| SELECT | Backspace (hold: extras) | Full screen | F |

</details>

## What's new

- **1.1**: fixed the blue guard (immune mode) that could turn itself on in a fight and drain your ki. Convert your disc again to get it. On Android, the sticks have a dead zone and more controllers' triggers work.
- **1.0**: first release.

## Credits and license

Based on the [PS Vita port](https://github.com/arielxflores/DBZ-Infinite-World-Vita) by [arielxflores](https://github.com/arielxflores), which recompiled the game. Thanks also to [z3xox](https://github.com/z3xox) ([Tenkaichi3Decomp](https://github.com/z3xox/Tenkaichi3Decomp), the gold border art), [Rage-lab](https://github.com/Rage-lab/Dragonball-Z-Infinite-World-Decomp), Grognougnou ([cheat codes](https://www.grognougnou.com/dragonballz-infinite-world-cheats.html)) and everyone in [THIRD_PARTY.md](THIRD_PARTY.md).

License: [AGPL-3.0](LICENSE). Build it yourself: [macOS](docs/MACOS.md) · [Android](docs/ANDROID.md) · [converter](docs/CONVERTER.md).

Dragon Ball Z belongs to its owners, and Budokai 4 to its fan team. Part of [AYN Thor Dual-Screen Games](https://github.com/aynthor-recomps/aynthor-dualscreen-recomps). Not affiliated with them or with AYN.
