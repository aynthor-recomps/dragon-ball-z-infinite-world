#!/bin/bash
# A game's Android app without its native library.   android/base-apk.sh GAME OUT.apk   (GAME: infinite-world or budokai4)
set -e
cd "$(dirname "$0")/.."
[ -d "$ANDROID_HOME" ] && [ -x "$JAVA_HOME/bin/javac" ] || { echo "Set ANDROID_HOME and JAVA_HOME first: see docs/ANDROID.md"; exit 1; }
game="$1"; apk="$2"
bt="$(ls -d "$ANDROID_HOME"/build-tools/* | sort -V | tail -1)"; jar="$(ls "$ANDROID_HOME"/platforms/android-3*/android.jar | sort -V | tail -1)"
pkg=io.github.aynthor_recomps.${game/infinite-world/infiniteworld}
out="$(mktemp -d)"; mkdir $out/classes $out/dex
"$JAVA_HOME/bin/javac" -nowarn --release 11 -cp "$jar" -d $out/classes $(find android/src -name '*.java')
PATH="$JAVA_HOME/bin:$PATH" "$bt/d8" --release --min-api 28 --lib "$jar" --output $out/dex $(find $out/classes -name '*.class')
"$bt/aapt2" compile --dir android/res-$game -o $out/res.zip
"$bt/aapt2" link ${IW_DEBUG:+--debug-mode} -I "$jar" --manifest android/AndroidManifest.xml --rename-manifest-package $pkg -o $out/raw.apk $out/res.zip
(cd $out/dex && zip -q ../raw.apk classes.dex)
"$bt/zipalign" -f -p 4 $out/raw.apk "$apk"
rm -r "$out"
