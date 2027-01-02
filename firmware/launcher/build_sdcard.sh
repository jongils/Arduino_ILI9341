#!/bin/sh
# Builds every app into ./sdcard/*.BIN (in the repository root). Copy those
# files to the root of a FAT16/FAT32 card. Uploads nothing.
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$here/../..
out=$root/sdcard
objcopy=$(find "$HOME/.arduino15" -name avr-objcopy -type f | head -1)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$out"

# 28672 = the room under the 4 KB boot loader.
build() {
  arduino-cli compile --fqbn arduino:avr:uno --output-dir "$work/$1" "$2" >/dev/null
  "$objcopy" -I ihex -O binary "$work/$1/$(basename "$2").ino.hex" "$out/$1.BIN"
  size=$(wc -c <"$out/$1.BIN")
  echo "$1.BIN $size bytes"
  [ "$size" -le 28672 ] || { echo "$1 is too big" >&2; exit 1; }
}

build LAUNCHER "$here/menu"
for app in SANDTIME:sand_timer CALC:calculator CARGAME:car_game \
  CARDEAL:car_dealer PAINT:paint_touch_demo GOMOKU:gomoku BOWLING:bowling \
  MARBLES:marbles VACUUM:vacuum COOKING:cooking DRIVETST:driving_test \
  DRIVE3D:driving_3d CHEFVAC:chef_vacuum COOKCLN:cook_clean \
  KITCHEN:kitchen DRIVING:driving; do
  build "${app%:*}" "$root/firmware/examples/${app#*:}"
done
