#!/bin/bash
# Build the Android app (an .apk for yourself: it holds the game's code, made from your disc).   ./build-android.sh [DISC.iso]
# Needs ANDROID_HOME (the SDK: platform android-35, build-tools, NDK) and JAVA_HOME. Run ./build-mac.sh once before, or give the disc.
set -e
cd "$(dirname "$0")"
[ -d "$ANDROID_HOME" ] && [ -x "$JAVA_HOME/bin/javac" ] || { echo "Set ANDROID_HOME and JAVA_HOME first: see docs/ANDROID.md"; exit 1; }
[ -z "$1" ] || python3 thor/prepare_game.py "$1"
[ -f gen-thor/table.c ] || { echo "Give your disc the first time: ./build-android.sh DISC.iso"; exit 1; }
ndk="$(ls -d "$ANDROID_HOME"/ndk/* | tail -1)"; bt="$(ls -d "$ANDROID_HOME"/build-tools/* | tail -1)"; jar="$ANDROID_HOME/platforms/android-35/android.jar"
out=build/android; mkdir -p $out/apk/lib/arm64-v8a $out/classes
cmake -S . -B $out/native -G Ninja -DGEN=gen-thor -DCMAKE_BUILD_TYPE=None -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-28 >/dev/null
ninja -C $out/native
"$ndk"/toolchains/llvm/prebuilt/*/bin/llvm-strip -o $out/apk/lib/arm64-v8a/libinfinite-world.so $out/native/libinfinite-world.so
"$JAVA_HOME/bin/javac" -nowarn --release 11 -cp "$jar" -d $out/classes $(find android/src -name '*.java')
PATH="$JAVA_HOME/bin:$PATH" "$bt/d8" --release --min-api 28 --lib "$jar" --output $out/apk $(find $out/classes -name '*.class')
"$bt/aapt2" compile --dir android/res -o $out/res.zip
"$bt/aapt2" link ${IW_DEBUG:+--debug-mode} -I "$jar" --manifest android/AndroidManifest.xml -o $out/raw.apk $out/res.zip
(cd $out/apk && zip -qr ../raw.apk classes.dex lib)
"$bt/zipalign" -f -p 4 $out/raw.apk $out/infinite-world.apk
key="$HOME/.android/debug.keystore"; mkdir -p "$HOME/.android"
[ -f "$key" ] || "$JAVA_HOME/bin/keytool" -genkeypair -keystore "$key" -storepass android -keypass android -alias androiddebugkey -keyalg RSA -validity 10000 -dname "CN=Android Debug" >/dev/null 2>&1
PATH="$JAVA_HOME/bin:$PATH" "$bt/apksigner" sign --ks "$key" --ks-pass pass:android $out/infinite-world.apk
echo "Done: $out/infinite-world.apk"
