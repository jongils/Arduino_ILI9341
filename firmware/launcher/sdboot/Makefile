# Builds sdboot.hex, the 4 KB SD boot loader. Uses the Arduino AVR toolchain.
TOOLS ?= $(dir $(shell find $(HOME)/.arduino15 -name avr-gcc -type f | head -1))
CC = $(TOOLS)avr-gcc
OBJCOPY = $(TOOLS)avr-objcopy
SIZE = $(TOOLS)avr-size
CFLAGS = -mmcu=atmega328p -DF_CPU=16000000UL -Os -flto -std=gnu11 -Wall \
         -ffunction-sections -fdata-sections -fno-inline-small-functions \
         -mrelax -I../menu
LDFLAGS = -Wl,--section-start=.text=0x7000 -Wl,--gc-sections

all: sdboot.hex

sdboot.elf: main.c ../menu/sdfat.c ../menu/sdfat.h
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ main.c ../menu/sdfat.c

sdboot.hex: sdboot.elf
	$(OBJCOPY) -O ihex $< $@
	@$(SIZE) $< | awk 'NR==2 { n=$$1+$$2; print "boot loader:", n, "of 4096 bytes"; exit n>4096 }'

clean:
	rm -f sdboot.elf sdboot.hex
