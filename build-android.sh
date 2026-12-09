#!/bin/bash
# Build the Android app (an .apk for yourself: it holds the game's code, made from your disc).   ./build-android.sh DISC.iso
# Needs ANDROID_HOME (the SDK: platform 35, build-tools, NDK) and JAVA_HOME. The converter (README.md) does the same without them.
set -e
cd "$(dirname "$0")"
[ -d "$ANDROID_HOME" ] && [ -x "$JAVA_HOME/bin/javac" ] || { echo "Set ANDROID_HOME and JAVA_HOME first: see docs/ANDROID.md"; exit 1; }
[ -f "$1" ] || { echo "Give your disc: ./build-android.sh DISC.iso"; exit 1; }
python3 thor/prepare_game.py "$1"
game="$(python3 thor/prepare_game.py --which "$1")"
ndk="$(ls -d "$ANDROID_HOME"/ndk/* | tail -1)"; out=build/android-$game; mkdir -p $out
cmake -S . -B $out/native -G Ninja -DGEN=gen-$game -DCMAKE_BUILD_TYPE=None -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-28 >/dev/null
ninja -C $out/native
"$ndk"/toolchains/llvm/prebuilt/*/bin/llvm-strip -o $out/lib.so $out/native/libinfinite-world.so
bash android/base-apk.sh $game $out/base.apk
python3 converter/apk.py $out/base.apk $out/lib.so $out/$game.apk
echo "Done: $out/$game.apk"
