// SD boot loader for the ATmega328P, 4 KB at 0x7000 (BOOTSZ=00, BOOTRST).
//
//   power on / reset button : load LAUNCHER.BIN from the card, run it
//   launcher's request      : load the app it named, run it
//   USB (DTR reset)         : STK500 upload at 115200, as optiboot does
//
// Only pages that differ are rewritten, to spare the flash.
#include <avr/boot.h>
#include <avr/eeprom.h>
#include <avr/io.h>
#include <avr/pgmspace.h>
#include <avr/wdt.h>
#include <string.h>
#include <util/delay.h>

#include "sdfat.h"

static uint8_t resetCause __attribute__((section(".noinit")));

// A watchdog reset leaves the watchdog running: stop it before anything else.
void early(void) __attribute__((naked, used, section(".init3")));
void early(void) {
  resetCause = MCUSR;
  MCUSR = 0;
  wdt_disable();
}

static void restart(void) {
  wdt_enable(WDTO_15MS);
  while (1) {
  }
}

static bool runnable(void) {
  return pgm_read_word(0) != 0xFFFF && eeprom_read_byte(EE_DIRTY) != 1;
}

static void runApp(void) {
  asm volatile("jmp 0");
  __builtin_unreachable();
}

// Writes one page if flash differs. False if it does not read back the same.
static bool writePage(uint16_t addr, const uint8_t *data) {
  if (addr >= APP_LIMIT) return true;
  if (!memcmp_P(data, (const void *)addr, SPM_PAGESIZE)) return true;
  eeprom_update_byte(EE_DIRTY, 1);
  eeprom_busy_wait();
  boot_page_erase(addr);
  boot_spm_busy_wait();
  for (uint8_t i = 0; i < SPM_PAGESIZE; i += 2) {
    boot_page_fill(addr + i, data[i] | data[i + 1] << 8);
  }
  boot_page_write(addr);
  boot_spm_busy_wait();
  boot_rww_enable();
  return !memcmp_P(data, (const void *)addr, SPM_PAGESIZE);
}

static uint8_t load(const char *name) {
  FatFile f;
  FatStream s;
  if (!sdInit() || !fatMount()) return LOAD_NO_CARD;
  if (!fatFind(name, &f)) return LOAD_NO_FILE;
  if (f.size == 0 || f.size > APP_LIMIT) return LOAD_BAD_FILE;
  uint16_t size = f.size;
  fatOpen(&f, &s);
  for (uint16_t addr = 0; addr < size; addr += 512) {
    if (!fatRead(&s)) return LOAD_READ_ERROR;
    uint16_t have = size - addr;
    if (have < 512) memset(fatBuf + have, 0xFF, 512 - have);
    // Every app starts with a jump to its reset code.
    if (addr == 0 && *(uint16_t *)fatBuf != 0x940C) return LOAD_BAD_FILE;
    for (uint16_t at = 0; at < 512 && at < have; at += SPM_PAGESIZE) {
      if (!writePage(addr + at, fatBuf + at)) return LOAD_READ_ERROR;
    }
  }
  eeprom_update_byte(EE_DIRTY, 0);
  return LOAD_OK;
}

// ---- Serial upload (the part of STK500 that avrdude's "arduino" uses) ----
#define IN_SYNC 0x14
#define OK 0x10

static bool lost;  // the other end went quiet

static uint8_t get(void) {
  for (uint32_t n = 0; n < F_CPU / 16; n++) {  // about a second
    if (UCSR0A & _BV(RXC0)) return UDR0;
  }
  lost = true;
  return 0;
}

static void put(uint8_t c) {
  while (!(UCSR0A & _BV(UDRE0))) {
  }
  UDR0 = c;
}

static void skip(uint8_t n) {
  while (n--) get();
}

// Returns if nobody talks; restarts into the app after a session.
static void serial(void) {
  UCSR0A = _BV(U2X0);
  UBRR0 = F_CPU / 8 / 115200 - 1;
  UCSR0B = _BV(RXEN0) | _BV(TXEN0);
  uint16_t address = 0;
  bool talked = false;
  lost = false;
  while (1) {
    uint8_t c = get();
    if (lost) break;
    uint16_t length = 0;
    uint8_t type = 0;
    if (c == 0x64 || c == 0x74) {  // program or read a page
      length = get() << 8;
      length |= get();
      type = get();
      if (c == 0x64) {
        for (uint16_t i = 0; i < length; i++) {
          uint8_t b = get();
          if (i < SPM_PAGESIZE) fatBuf[i] = b;
        }
      }
    } else if (c == 0x55) {  // load address, in words
      address = get();
      address |= get() << 8;
      address <<= 1;
    } else if (c == 0x42) {
      skip(20);
    } else if (c == 0x45) {
      skip(5);
    } else if (c == 0x56) {
      skip(4);
    } else if (c == 0x41) {
      type = get();
    }
    if (get() != ' ' || lost) break;  // not STK500: give up
    put(IN_SYNC);
    talked = true;
    if (c == 0x64 && type == 'F') {
      if (length < SPM_PAGESIZE) {
        memset(fatBuf + length, 0xFF, SPM_PAGESIZE - length);
      }
      writePage(address, fatBuf);
    } else if (c == 0x74) {
      for (uint16_t i = 0; i < length; i++) put(pgm_read_byte(address + i));
    } else if (c == 0x75) {  // signature
      put(0x1E);
      put(0x95);
      put(0x0F);
    } else if (c == 0x41) {
      put(type == 0x81 ? 8 : type == 0x82 ? 0 : 3);
    } else if (c == 0x56) {
      put(0);
    }
    put(OK);
    if (c == 0x51) break;  // leave programming mode
  }
  UCSR0B = 0;
  if (talked) {
    eeprom_update_byte(EE_DIRTY, 0);
    _delay_ms(5);  // let the last reply leave
    restart();
  }
}

int main(void) {
  bool asked = eeprom_read_byte(EE_MAGIC) == 'A' &&
               eeprom_read_byte(EE_MAGIC + 1) == 'P';
  // A restart after loading or uploading: go straight to the app.
  if ((resetCause & _BV(WDRF)) && !asked && runnable()) runApp();

  // Keep the LCD deselected and out of reset, so the picture stays up.
  PORTC = _BV(0) | _BV(1) | _BV(2) | _BV(3) | _BV(4);
  DDRC = PORTC;

  if ((resetCause & _BV(EXTRF)) && !(resetCause & _BV(PORF))) serial();

  char name[11];
  memcpy(name, LAUNCHER_NAME, 11);
  if ((resetCause & _BV(WDRF)) && asked) {
    eeprom_read_block(name, EE_NAME, 11);
  }
  eeprom_update_byte(EE_MAGIC, 0);  // one attempt per request

  uint8_t error = load(name);
  if (memcmp(name, LAUNCHER_NAME, 11)) {
    eeprom_update_byte(EE_ERROR, error);
    if (error) load(LAUNCHER_NAME);  // back to the menu, which reports it
  }
  if (runnable()) restart();  // restarting gives the app untouched hardware

  // Nothing to run: wait for an upload or a card.
  while (1) {
    serial();
    if (load(LAUNCHER_NAME) == LOAD_OK) restart();
  }
}
