[← Back](../README.md)

# Android notes

## Build the app

You need the Android SDK (platform 35, build-tools, NDK) and a JDK. The app holds the game's code, made from your disc, so **keep the .apk to yourself**.

```bash
export ANDROID_HOME=/path/to/sdk JAVA_HOME=/path/to/jdk
./build-android.sh /path/to/your.iso
```

The app is `build/android-GAME/GAME.apk`. The [converter](CONVERTER.md) does the same without these tools.

## Install and play

1. Copy the `.apk` and your own `.iso` to the Thor, and install the `.apk`.
2. Open the app and choose the `.iso`. It remembers it.

Saves, settings and the log are in `Android/data/io.github.aynthor_recomps.infiniteworld/files` (or `.budokai4`). Removing the app removes them.

## Virtual Thor

Make an Android 13 emulator with a 1920 × 1080 screen, then add the bottom one:

```bash
adb emu multidisplay add 1 1240 1080 320 0
```

## What each file does

| File | What for |
|:--|:--|
| [MainActivity.java](../android/src/io/github/aynthor_recomps/infiniteworld/MainActivity.java) | Choosing the disc, the two screens, buttons |
| [thor/app_android.c](../thor/app_android.c) | Graphics, sound, the bottom screen's picture |
| [thor/panel.c](../thor/panel.c) | What the bottom screen shows (the same on macOS) |

## Checked so far, on a virtual Thor

- Fights at 60 pictures a second, with both screens and touch.
- Choosing the disc, leaving the app and coming back, saving and loading.

Not checked: a real AYN Thor, its buttons and sound.
