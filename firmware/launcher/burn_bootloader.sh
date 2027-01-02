#!/bin/sh
# Writes the SD boot loader with an ISP programmer. This ERASES the whole chip
# and replaces the stock boot loader.
#
#   ./burn_bootloader.sh                 another Arduino running ArduinoISP
#                                        on /dev/ttyACM0
#   ./burn_bootloader.sh -c usbasp       a USBasp
#   ./burn_bootloader.sh restore [...]   put the stock Uno boot loader back
set -e
here=$(cd "$(dirname "$0")" && pwd)
avr=$(dirname "$(find "$HOME/.arduino15" -path '*tools/avrdude*/bin/avrdude' | head -1)")
conf=$avr/../etc/avrdude.conf
if [ "$1" = restore ]; then
  shift
  hex=$(find "$HOME/.arduino15" -name optiboot_atmega328.hex | head -1)
  hfuse=0xDE  # 512 byte boot section
else
  make -C "$here/sdboot" >/dev/null
  hex=$here/sdboot/sdboot.hex
  hfuse=0xD8  # 4 KB boot section, reset starts there
fi
[ $# -gt 0 ] || set -- -c stk500v1 -P /dev/ttyACM0 -b 19200
run() { "$avr/avrdude" -C "$conf" -p atmega328p "$@"; }
run "$@" -e -U lock:w:0x3F:m -U efuse:w:0xFD:m -U hfuse:w:$hfuse:m -U lfuse:w:0xFF:m
run "$@" -U flash:w:"$hex":i -U lock:w:0x0F:m
