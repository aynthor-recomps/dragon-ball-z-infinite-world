<div align="center">

# Dragon Ball Z: Infinite World and Budokai 4

**Native ports for macOS, Windows and the two screens of the AYN Thor. No emulator.**

**English** · [Português](README.pt-BR.md)

</div>

## ⬇️ Play

You need your own disc image (`.iso`) of one of these. The converter tells them apart by itself:

| Game | Version | Icon |
|:--|:--|:--:|
| **Infinite World** | USA (SLUS-21842) | <img src="converter/icons/infinite-world-256.png" width="48"> |
| **Budokai 4** | The fan-made mod (tested: 0.5.8.5) | <img src="converter/icons/budokai4-256.png" width="48"> |

### 1. Download the converter

| Your device | Download |
|:--|:--|
| Mac (Apple silicon, macOS 13 or later) | [DBZ-Converter-macOS.zip](https://github.com/aynthor-recomps/dragon-ball-z-infinite-world/releases/latest/download/DBZ-Converter-macOS.zip) |
| Windows 10 or 11 (64-bit) | [DBZ-Converter-Windows.zip](https://github.com/aynthor-recomps/dragon-ball-z-infinite-world/releases/latest/download/DBZ-Converter-Windows.zip) |
| AYN Thor or another Android | [DBZ-Converter-Android.apk](https://github.com/aynthor-recomps/dragon-ball-z-infinite-world/releases/latest/download/DBZ-Converter-Android.apk) |

### 2. Convert on a Mac or PC

1. Unzip the download and open **DBZ Converter**.
2. Click **Choose the game** and pick your `.iso`.
3. Click **Convert**.
4. Choose where to play:
   - **Install on this Mac / PC**: when it ends, click **Play**.
   - **Make an .apk for the AYN Thor**: copy the `.apk` and the `.iso` to the Thor, install the `.apk`, open it and choose the `.iso`.

It takes a few minutes. The games install side by side, each with its own saves.

<details>
<summary>My computer blocks the converter</summary>

It is not signed with a paid certificate, so the first time:

- **Mac**: try to open it, then go to System Settings → Privacy & Security → **Open Anyway**. If it asks to use your files or drive, allow it.
- **Windows**: click **More info** → **Run anyway**.

</details>

### 2. Or convert right on Android

1. Install **DBZ-Converter-Android.apk** and open it.
2. Choose your `.iso` and tap **Convert and install**. Let it install apps when Android asks.
3. Keep it open until it ends, then tap **Play** and choose the same `.iso`.

You can remove the converter afterwards, but keep the `.iso`: the game reads it.

> [!WARNING]
> The converted game holds code from your disc: **keep it to yourself**. The converter has none.

### Other Android devices

Any 64-bit ARM device with Android 9 or later should run it, but **a controller is required** (no touch buttons). With one screen, only the bottom panel is missing.

## 🚦 What was tested

| Where | Infinite World | Budokai 4 |
|:--|:--|:--|
| Mac (M4) | 🟢 Fights | 🟢 Fights |
| Windows | ⚪ Not yet | 🟡 Fights, through Wine; not on a real PC yet |
| Virtual AYN Thor | 🟢 Fights | 🟡 Opens; fights not tested yet |
| Real AYN Thor or phone | ⚪ Not yet | ⚪ Not yet |

## 📱 The bottom screen

Only the Thor uses it: on a Mac or PC the game is one window. Its pictures come from your own disc.

| Button | What it shows |
|:--|:--|
| **Home** | Pause, and four cheats: fill health and ki, speed, stop the timer, unlock everything |
| **Skills** | Both fighters' capsules, side by side, and the buttons to use them |
| **Combos** | Player 1's combos, button by button |

The game's own lists show the same □ △ ○ ✕ buttons instead of letters.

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
| **Mac or PC** | Hold **SELECT** (Backspace on the keyboard), choose **Unlock all** and press ✕ (K) twice |

The screen refreshes by itself. In the story it goes back to the title: choose **Continue**, as **New Story** starts over. In a fight, it happens when the fight ends.

> [!WARNING]
> There is no undo. Save the game (Options → Save/Load) to keep it.

## 🛠️ Build it yourself

See the [macOS](docs/MACOS.md), [Android](docs/ANDROID.md) and [converter](docs/CONVERTER.md) notes.

## 🙏 Credits and license

This is a fork of the **[PS Vita port](https://github.com/arielxflores/DBZ-Infinite-World-Vita) by [arielxflores](https://github.com/arielxflores)**, which did the hard part: recompiling the game. It also stands on the work of:

- [z3xox](https://github.com/z3xox): [Tenkaichi3Decomp](https://github.com/z3xox/Tenkaichi3Decomp) and the gold border art
- [Rage-lab](https://github.com/Rage-lab): the [study of the game's code](https://github.com/Rage-lab/Dragonball-Z-Infinite-World-Decomp)
- Grognougnou: the [codes](https://www.grognougnou.com/dragonballz-infinite-world-cheats.html) behind the cheats
- Everyone in [THIRD_PARTY.md](THIRD_PARTY.md)

License: [AGPL-3.0](LICENSE), like the original. Whoever receives the app must also get its source code.

Dragon Ball Z: Infinite World belongs to its owners, and Budokai 4 to its fan team too. **No game files are included**, and this project is not affiliated with them or with AYN.
