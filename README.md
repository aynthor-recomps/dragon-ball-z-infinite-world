<div align="center">

# Dragon Ball Z: Infinite World and Budokai 4

**Native ports for macOS, Windows and the two screens of the AYN Thor. No emulator.**

**English** · [Português](README.pt-BR.md)

Part of [**AYN Thor Dual-Screen Games**](https://github.com/aynthor-recomps/aynthor-dualscreen-recomps), a list of every native dual-screen game for the Thor.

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

### 2. On a Mac or PC

Unzip the download and open **DBZ Converter**. It takes three steps, shown at the top of its window.

**Step 1: what do you want to make?** This is the only choice to think about:

| Choose | When | What you get |
|:--|:--|:--|
| **Install on this Mac / PC** | You want to play on this computer | The game, installed, with its own icon |
| **Make an .apk** | You want to play on the AYN Thor or another Android | A file to copy there and install |

<img src="docs/images/desktop-1-what.png" width="640" alt="Step 1: Install on this Mac, or Make an .apk">

**Step 2: choose your `.iso`.** The orange label on top keeps showing what you are making.

<img src="docs/images/desktop-2-game.png" width="640" alt="Step 2: Choose the .iso">

**Step 3: convert.** The converter tells you which game it found, with its icon. Click **Convert** (for an .apk it first asks where to save it).

<img src="docs/images/desktop-3-convert.png" width="640" alt="Step 3: the game found, and Convert">

It takes a few minutes:

<img src="docs/images/desktop-4-progress.png" width="640" alt="Building the game">

**When it ends:**

| Installed on this computer | An .apk for Android |
|:--:|:--:|
| <img src="docs/images/desktop-5-installed.png" width="400" alt="Ready to play"> | <img src="docs/images/desktop-5-apk.png" width="400" alt="Your .apk is ready"> |
| Click **Play**. It is also in Applications (Mac) or the Start menu (PC). | Copy the `.apk` and your `.iso` to the Thor, install the `.apk`, open the game and choose the `.iso`. |

The two games install side by side, each with its own saves.

<details>
<summary>My computer blocks the converter</summary>

It is not signed with a paid certificate, so the first time:

- **Mac**: try to open it, then go to System Settings → Privacy & Security → **Open Anyway**. If it asks to use your files or drive, allow it.
- **Windows**: click **More info** → **Run anyway**.

</details>

### 2. Or right on Android

No computer needed: the converter makes the game on the device and installs it.

1. Install **DBZ-Converter-Android.apk** and open it. Tap **Choose your game** and pick your `.iso`.
2. It shows the game it found. Tap **Convert and install**. The first time, Android asks to let it install apps: allow it and come back.
3. Keep it open for a few minutes. When Android asks, tap **Install**.
4. Tap **Play**, and choose the same `.iso` in the game.

| 1. Choose your .iso | 2. Convert and install |
|:--:|:--:|
| <img src="docs/images/android-1-home.png" width="400" alt="Choose your game"> | <img src="docs/images/android-2-found.png" width="400" alt="Convert and install"> |
| **3. Wait** | **4. Play** |
| <img src="docs/images/android-3-progress.png" width="400" alt="Building the game"> | <img src="docs/images/android-4-done.png" width="400" alt="Ready to play"> |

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
