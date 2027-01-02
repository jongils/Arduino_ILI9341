// Read-only SD card + FAT16/FAT32 root directory, small enough for a boot
// loader. Shared by the launcher sketch and firmware/launcher/sdboot.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// What the launcher asks of the boot loader, kept at the top of EEPROM.
#define EE_MAGIC ((uint8_t *)1008)  // two bytes, "AP", when a request waits
#define EE_NAME ((uint8_t *)1010)   // 11 bytes, 8.3 name of the app to load
#define EE_ERROR ((uint8_t *)1021)  // why the last load failed, 0 if it did not
#define EE_DIRTY ((uint8_t *)1022)  // 1 while flash holds a half-written app

#define APP_LIMIT 0x7000u  // the boot loader starts here
#define LAUNCHER_NAME "LAUNCHERBIN"

enum { LOAD_OK, LOAD_NO_CARD, LOAD_NO_FILE, LOAD_BAD_FILE, LOAD_READ_ERROR };

typedef struct {
  uint32_t cluster, sector;
  uint16_t left;  // sectors left in the current run
} FatStream;

typedef struct {
  char name[11];  // 8.3 without the dot, padded with spaces
  uint32_t cluster, size;
} FatFile;

typedef struct {
  FatStream stream;
  uint8_t index;  // entry within the sector in fatBuf
} FatDir;

extern uint8_t fatBuf[512];

bool sdRead(uint32_t lba);  // one sector into fatBuf
bool sdInit(void);
bool fatMount(void);
void fatRoot(FatDir *d);
bool fatNext(FatDir *d, FatFile *f);  // files only; fatBuf must stay untouched
bool fatFind(const char *name, FatFile *f);
void fatOpen(const FatFile *f, FatStream *s);
bool fatRead(FatStream *s);  // next sector into fatBuf

#ifdef __cplusplus
}
#endif
