[← Back](../README.md)

# Converter notes

Everything is made on the player's own device, from their own disc. The converter holds a C compiler ([zig](https://ziglang.org)), this port's sources and the libraries, and nothing of the game's.

1. [thor/prepare_game.py](../thor/prepare_game.py) finds out which game the disc is and turns its program into C.
2. [converter/core.py](../converter/core.py) compiles it, and puts it together with the port for macOS, Windows or Android.
3. For Android, [converter/apk.py](../converter/apk.py) adds it to an app and signs it, with a key made on that device.

| File | What for |
|:--|:--|
| [converter/app.py](../converter/app.py) | The window, on macOS and Windows |
| [converter/launcher.py](../converter/launcher.py) | Without the window, for a launcher: `--prepare` builds the game in one folder, `--play` starts it |
| [converter/android](../converter/android) | The Android app: the same Python, on the device |
| [converter/make_kit.py](../converter/make_kit.py) | Gathers what the converter needs |
| [converter.yml](../.github/workflows/converter.yml) | Builds the macOS and Windows converters on GitHub |

Budokai 4 is a mod of the European game, which keeps its things at other addresses: [config/budokai4.map](../config/budokai4.map) says where.

If a conversion fails, the details are in `error.txt`:

| System | Folder |
|:--|:--|
| macOS | `~/Library/Application Support/aynthor-recomps/converter` |
| Windows | `%LOCALAPPDATA%\aynthor-recomps\converter` |

That folder only makes the next conversion quicker: it can be deleted. Its `key.json` signs your .apk files; without it, a game converted again will not install over the old one.
