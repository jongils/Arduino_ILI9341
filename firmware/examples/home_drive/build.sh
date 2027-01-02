#!/bin/sh
# Builds this sketch with the size flags it needs to fit the UNO. Without them
# (the IDE, or a plain arduino-cli compile) it is too big.
#
#   ./build.sh           compile
#   ./build.sh upload    compile and upload to /dev/ttyACM0 (PORT to change)
set -e
here=$(cd "$(dirname "$0")" && pwd)
F="-mcall-prologues -mrelax -fno-inline-small-functions -fno-move-loop-invariants \
-fno-tree-scev-cprop -fno-split-wide-types -fno-tree-ter -fno-tree-loop-optimize \
-mstrict-X -fno-tree-dominator-opts -fipa-pta -frename-registers"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
arduino-cli compile --fqbn arduino:avr:uno --output-dir "$out" \
  --build-property "compiler.c.extra_flags=$F" \
  --build-property "compiler.cpp.extra_flags=$F" \
  --build-property "compiler.c.elf.extra_flags=$F" "$here"
if [ "$1" = upload ]; then
  arduino-cli upload -p "${PORT:-/dev/ttyACM0}" --fqbn arduino:avr:uno --input-dir "$out" "$here"
fi
