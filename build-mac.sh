#!/bin/bash
# Build and open the macOS version.   ./build-mac.sh [DISC.iso [--thor]]   (or put the .iso in disc/)
# --thor also shows the bottom screen of the AYN Thor.
# Without a disc: ./build-mac.sh --preview shows the two screens with made-up numbers.
set -e
cd "$(dirname "$0")"
command -v cmake >/dev/null && command -v ninja >/dev/null || { echo "Install the tools first: brew install cmake ninja sdl3"; exit 1; }
[ -f thor/angle/lib/libEGL.dylib ] || { echo "Missing ANGLE in thor/angle: see docs/MACOS.md"; exit 1; }
if [ "$1" = "--preview" ]; then
    python3 thor/stub_game.py
    cmake -S . -B build/preview -G Ninja -DGEN=gen-stub >/dev/null
    ninja -C build/preview
    exec build/preview/infinite-world --preview
fi
iso="$1"
if [ -z "$iso" ]; then
    for f in disc/*.iso disc/*.ISO; do [ -f "$f" ] && iso="$f" && break; done
fi
[ -f "$iso" ] || { echo "No disc found. Put your .iso in the disc folder, or try: ./build-mac.sh --preview"; exit 1; }
iso="$(cd "$(dirname "$iso")" && pwd)/$(basename "$iso")"
python3 thor/prepare_game.py "$iso"
game="$(python3 thor/prepare_game.py --which "$iso")"
cmake -S . -B build/mac-$game -G Ninja -DGEN=gen-$game >/dev/null
ninja -C build/mac-$game
data=data
[ "$game" = infinite-world ] || data=data/$game
mkdir -p $data
ln -sfn "$iso" $data/disc.iso
[ -n "$IW_BUILD_ONLY" ] || IW_DATA=$data exec build/mac-$game/infinite-world "${@:2}"
