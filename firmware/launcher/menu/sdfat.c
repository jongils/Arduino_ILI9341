#include "sdfat.h"

#include <avr/io.h>
#include <string.h>

uint8_t fatBuf[512];

// ---- SD card on the hardware SPI pins: CS D10, MOSI D11, MISO D12, SCK D13 ----
static bool blockAddressed;  // SDHC and up count sectors, older cards bytes

static uint8_t spi(uint8_t out) {
  SPDR = out;
  while (!(SPSR & _BV(SPIF))) {
  }
  return SPDR;
}

static void deselect(void) {
  PORTB |= _BV(2);
  spi(0xFF);
}

static uint8_t command(uint8_t cmd, uint32_t arg) {
  deselect();
  PORTB &= ~_BV(2);
  for (uint16_t n = 0; n < 60000u && spi(0xFF) != 0xFF; n++) {
  }
  spi(0x40 | cmd);
  for (int8_t shift = 24; shift >= 0; shift -= 8) spi(arg >> shift);
  spi(cmd == 0 ? 0x95 : 0x87);  // only CMD0 and CMD8 are checked
  uint8_t r, n = 10;
  do r = spi(0xFF);
  while ((r & 0x80) && --n);
  return r;
}

bool sdInit(void) {
  PORTB |= _BV(2);
  DDRB |= _BV(2) | _BV(3) | _BV(5);
  SPCR = _BV(SPE) | _BV(MSTR) | _BV(SPR1) | _BV(SPR0);  // 125 kHz to start
  SPSR = 0;
  for (uint8_t i = 0; i < 10; i++) spi(0xFF);
  uint8_t tries = 10;
  while (command(0, 0) != 1) {
    if (!--tries) return false;
  }
  bool v2 = command(8, 0x1AA) == 1;
  if (v2) {
    for (uint8_t i = 0; i < 4; i++) spi(0xFF);
  }
  uint16_t wait = 20000;  // cards may take most of a second
  do {
    command(55, 0);
    if (!--wait) return false;
  } while (command(41, v2 ? 0x40000000UL : 0) != 0);
  blockAddressed = false;
  if (v2 && command(58, 0) == 0) {
    blockAddressed = spi(0xFF) & 0x40;
    for (uint8_t i = 0; i < 3; i++) spi(0xFF);
  }
  if (!blockAddressed) command(16, 512);
  SPCR = _BV(SPE) | _BV(MSTR);  // 8 MHz
  SPSR = _BV(SPI2X);
  return true;
}

bool sdRead(uint32_t lba) {
  bool ok = false;
  if (command(17, blockAddressed ? lba : lba << 9) == 0) {
    uint8_t token;
    uint16_t n = 60000u;
    do token = spi(0xFF);
    while (token == 0xFF && --n);
    if (token == 0xFE) {
      for (uint16_t i = 0; i < 512; i++) fatBuf[i] = spi(0xFF);
      spi(0xFF);  // checksum, unused
      spi(0xFF);
      ok = true;
    }
  }
  deselect();
  return ok;
}

// ---- FAT ----
static bool fat32;
static uint8_t clusterSectors;
static uint32_t fatStart, dataStart, rootStart;  // rootStart: cluster on FAT32
static uint16_t rootSectors;

static uint16_t get16(uint16_t at) { return *(uint16_t *)(fatBuf + at); }
static uint32_t get32(uint16_t at) { return *(uint32_t *)(fatBuf + at); }

bool fatMount(void) {
  uint32_t start = 0;
  if (!sdRead(0)) return false;
  if (fatBuf[0] != 0xEB && fatBuf[0] != 0xE9) {  // partitioned card
    start = get32(446 + 8);
    if (!sdRead(start)) return false;
  }
  if (get16(11) != 512 || get16(510) != 0xAA55) return false;  // not FAT16/32
  clusterSectors = fatBuf[13];
  fatStart = start + get16(14);
  uint32_t fatSize = get16(22);
  fat32 = fatSize == 0;
  if (fat32) fatSize = get32(36);
  rootSectors = (get16(17) + 15) / 16;
  rootStart = fatStart + fatBuf[16] * fatSize;
  dataStart = rootStart + rootSectors;
  if (fat32) rootStart = get32(44);
  return clusterSectors != 0;
}

static void enterCluster(FatStream *s, uint32_t cluster) {
  s->cluster = cluster;
  s->sector = dataStart + (cluster - 2) * clusterSectors;
  s->left = clusterSectors;
}

bool fatRead(FatStream *s) {
  if (!s->left) {
    if (!s->cluster) return false;  // end of the FAT16 root area
    uint32_t c = s->cluster, next;
    if (fat32) {
      if (!sdRead(fatStart + c / 128)) return false;
      next = get32((c % 128) * 4) & 0x0FFFFFFFUL;
      if (next >= 0x0FFFFFF8UL) return false;
    } else {
      if (!sdRead(fatStart + c / 256)) return false;
      next = get16((c % 256) * 2);
      if (next >= 0xFFF8) return false;
    }
    if (next < 2) return false;
    enterCluster(s, next);
  }
  s->left--;
  return sdRead(s->sector++);
}

void fatOpen(const FatFile *f, FatStream *s) { enterCluster(s, f->cluster); }

void fatRoot(FatDir *d) {
  if (fat32) {
    enterCluster(&d->stream, rootStart);
  } else {
    d->stream.cluster = 0;
    d->stream.sector = rootStart;
    d->stream.left = rootSectors;
  }
  d->index = 16;
}

bool fatNext(FatDir *d, FatFile *f) {
  while (true) {
    if (d->index == 16) {
      if (!fatRead(&d->stream)) return false;
      d->index = 0;
    }
    const uint8_t *e = fatBuf + 32 * d->index++;
    if (e[0] == 0) return false;
    // Skip deleted entries, long names, folders, labels and hidden files.
    if (e[0] == 0xE5 || (e[11] & 0x1A)) continue;
    memcpy(f->name, e, 11);
    f->cluster = (uint32_t)*(const uint16_t *)(e + 20) << 16 |
                 *(const uint16_t *)(e + 26);
    f->size = *(const uint32_t *)(e + 28);
    return true;
  }
}

bool fatFind(const char *name, FatFile *f) {
  FatDir d;
  fatRoot(&d);
  while (fatNext(&d, f)) {
    if (!memcmp(f->name, name, 11)) return true;
  }
  return false;
}
