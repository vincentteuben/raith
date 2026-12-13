#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
pkg-config --atleast-version=3.2.2 sdl3 || { echo "SDL3 >= 3.2.2 required (audio gain fix)" >&2; exit 1; }
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT HUP INT TERM
git clone -q --no-checkout https://github.com/vincentteuben/PocketOS-Contracts.git "$OUT/contracts"
git -C "$OUT/contracts" checkout -q --detach 063d75f391faf867a241f6aace271fb7f73f171f
git clone -q --no-checkout https://github.com/vincentteuben/atum.git "$OUT/atum"
git -C "$OUT/atum" checkout -q --detach 235cc76ee0e51faa3487a875a4f2c26d9e31c93a
"${CXX:-c++}" -std=c++17 -O2 -g -Wall -Wextra -Werror -pedantic -DATUM_BURNER_NULL \
    -Iinclude -I"$OUT/contracts" -I"$OUT/atum/include" $(pkg-config --cflags sdl3) \
    tests-linux/acceptance.cpp "$OUT/atum/src/target/posix/bootloader.cpp" \
    $(pkg-config --libs sdl3) -o "$OUT/acceptance"
RAITH_TRACE_TEARDOWN=1 SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy "$OUT/acceptance" "$OUT/boot.bin" "$OUT/guest.rfs" </dev/null
