// App menu for the SD boot loader (firmware/launcher/sdboot). It lists the
// .BIN files on the card; a tap asks the boot loader to load one. This sketch
// is itself LAUNCHER.BIN on the card, reloaded at every power-on.
//
// It only works with that boot loader: with the stock one a tap just restarts.
#include <TouchScreen.h>
#include <avr/eeprom.h>
#include <avr/wdt.h>

#include "display.h"
#include "sdfat.h"

#define XP 6
#define YP A1
#define XM A2
#define YM 7
#define TS_X_LEFT 200
#define TS_X_RIGHT 915
#define TS_Y_TOP 953
#define TS_Y_BOTTOM 197
#define MINPRESSURE 10
#define MAXPRESSURE 4000

TouchScreen ts(XP, YP, XM, YM, 300);

// Nicer names for the files build_sdcard.sh makes; others show their file name.
struct Title {
  char file[9];  // 8.3 name without the extension, padded with spaces
  char title[16];
};
const Title kTitles[] PROGMEM = {
    {"SANDTIME", "SAND TIMER"}, {"CALC    ", "CALCULATOR"},
    {"CARGAME ", "CAR GAME"},   {"CARDEAL ", "CAR DEALER"},
    {"PAINT   ", "PAINT"},      {"GOMOKU  ", "GOMOKU"},
    {"BOWLING ", "BOWLING"},    {"MARBLES ", "MARBLES"},
    {"VACUUM  ", "VACUUM"},     {"COOKING ", "YUMMY CHEF"},
    {"DRIVETST", "DRIVING TEST"}, {"DRIVE3D ", "3D DRIVING"},
    {"CHEFVAC ", "CHEF VACUUM"},  {"COOKCLN ", "COOK AND CLEAN"},
    {"KITCHEN ", "KITCHEN"},
    {"DRIVING ", "DRIVING"},
};

constexpr uint8_t kMaxApps = 30, kPerPage = 6;
constexpr int16_t kListTop = 36, kRowStep = 37, kRowHeight = 34;
constexpr int16_t kPageTop = 262, kPageHeight = 40;

char names[kMaxApps][8];
uint8_t appCount, page;

const uint8_t kGlyphs[][7] PROGMEM = {
    {14,17,17,31,17,17,17},  // A
    {30,17,17,30,17,17,30},  // B
    {15,16,16,16,16,16,15},  // C
    {30,17,17,17,17,17,30},  // D
    {31,16,16,30,16,16,31},  // E
    {31,16,16,30,16,16,16},  // F
    {15,16,16,23,17,17,15},  // G
    {17,17,17,31,17,17,17},  // H
    {31,4,4,4,4,4,31},  // I
    {7,2,2,2,2,18,12},  // J
    {17,18,20,24,20,18,17},  // K
    {16,16,16,16,16,16,31},  // L
    {17,27,21,17,17,17,17},  // M
    {17,25,21,19,17,17,17},  // N
    {14,17,17,17,17,17,14},  // O
    {30,17,17,30,16,16,16},  // P
    {14,17,17,17,21,18,13},  // Q
    {30,17,17,30,20,18,17},  // R
    {15,16,16,14,1,1,30},  // S
    {31,4,4,4,4,4,4},  // T
    {17,17,17,17,17,17,14},  // U
    {17,17,17,17,17,10,4},  // V
    {17,17,17,21,21,27,17},  // W
    {17,17,10,4,10,17,17},  // X
    {17,17,10,4,4,4,4},  // Y
    {31,1,2,4,8,16,31},  // Z
    {14,17,19,21,25,17,14},  // 0
    {4,12,4,4,4,4,14},  // 1
    {14,17,1,2,4,8,31},  // 2
    {14,17,1,6,1,17,14},  // 3
    {2,6,10,18,31,2,2},  // 4
    {31,16,30,1,1,17,14},  // 5
    {6,8,16,30,17,17,14},  // 6
    {31,1,2,4,8,8,8},  // 7
    {14,17,17,14,17,17,14},  // 8
    {14,17,17,15,1,2,12},  // 9
};

void drawText(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color) {
  for (; *s; s++, x += 6 * scale) {
    int8_t g = -1;
    if (*s >= 'A' && *s <= 'Z') g = *s - 'A';
    else if (*s >= '0' && *s <= '9') g = 26 + *s - '0';
    if (g < 0) continue;  // space
    for (uint8_t row = 0; row < 7; row++) {
      uint8_t bits = pgm_read_byte(&kGlyphs[g][row]);
      for (uint8_t col = 0; col < 5; col++) {
        if (bits & (0x10 >> col)) {
          displayFillRect(x + col * scale, y + row * scale, scale, scale, color);
        }
      }
    }
  }
}

void drawCentered(int16_t y, const char *s, uint8_t scale, uint16_t color) {
  drawText(120 - (int16_t)(strlen(s) * 6 - 1) * scale / 2, y, s, scale, color);
}

// The 3px frame hides the panel's edge flicker.
void clearScreen() {
  displayFillRect(0, 0, 240, 320, TFT_BLACK);
  displayFillRect(0, 0, 240, 3, TFT_WHITE);
  displayFillRect(0, 317, 240, 3, TFT_WHITE);
  displayFillRect(0, 0, 3, 320, TFT_WHITE);
  displayFillRect(237, 0, 3, 320, TFT_WHITE);
}

// Fills names[] from the card. False if the card cannot be read.
bool scanCard() {
  appCount = 0;
  if (!sdInit() || !fatMount()) return false;
  FatDir dir;
  FatFile file;
  fatRoot(&dir);
  while (appCount < kMaxApps && fatNext(&dir, &file)) {
    if (memcmp(file.name + 8, "BIN", 3)) continue;
    if (!memcmp(file.name, LAUNCHER_NAME, 11)) continue;
    if (file.size == 0 || file.size > APP_LIMIT) continue;
    memcpy(names[appCount++], file.name, 8);
  }
  return true;
}

void titleOf(uint8_t app, char *out) {
  for (const Title &t : kTitles) {
    if (!memcmp_P(names[app], t.file, 8)) {
      strcpy_P(out, t.title);
      return;
    }
  }
  memcpy(out, names[app], 8);
  uint8_t n = 8;
  while (n && out[n - 1] == ' ') n--;
  out[n] = 0;
}

void drawRow(uint8_t row, uint16_t color) {
  char title[16];
  titleOf(page * kPerPage + row, title);
  int16_t y = kListTop + row * kRowStep;
  displayFillRect(12, y, 216, kRowHeight, color);
  drawCentered(y + 10, title, 2, TFT_WHITE);
}

void drawMenu() {
  clearScreen();
  drawCentered(12, "SELECT APP", 2, TFT_YELLOW);
  for (uint8_t row = 0; row < kPerPage && page * kPerPage + row < appCount; row++) {
    drawRow(row, TFT_BLUE);
  }
  uint8_t pages = (appCount + kPerPage - 1) / kPerPage;
  if (pages > 1) {
    displayFillRect(12, kPageTop, 72, kPageHeight, TFT_DARKGREEN);
    drawText(25, kPageTop + 13, "PREV", 2, TFT_WHITE);
    displayFillRect(156, kPageTop, 72, kPageHeight, TFT_DARKGREEN);
    drawText(169, kPageTop + 13, "NEXT", 2, TFT_WHITE);
    char label[4] = {char('1' + page), ' ', char('0' + pages), 0};
    drawCentered(kPageTop + 13, label, 2, TFT_WHITE);
    for (uint8_t i = 0; i < 7; i++) {  // the slash between them
      displayFillRect(123 - i, kPageTop + 14 + 2 * i, 2, 2, TFT_WHITE);
    }
  }
}

bool readTouch(int16_t &x, int16_t &y) {
  TSPoint t = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);
  if (t.z < MINPRESSURE || t.z > MAXPRESSURE) return false;
  x = map(t.x, TS_X_LEFT, TS_X_RIGHT, 0, 240);
  y = map(t.y, TS_Y_TOP, TS_Y_BOTTOM, 0, 320);
  return true;
}

// Waits for the panel to be let go, then for a new touch.
void waitTap(int16_t &x, int16_t &y) {
  uint8_t lifted = 0;
  while (true) {
    bool down = readTouch(x, y);
    if (lifted >= 5 && down) return;
    if (!down && lifted < 5) lifted++;
    else if (down) lifted = 0;
    delay(20);
  }
}

void showMessage(const char *top, const char *bottom) {
  clearScreen();
  drawCentered(130, top, 2, TFT_RED);
  drawCentered(170, bottom, 2, TFT_WHITE);
  int16_t x, y;
  waitTap(x, y);
}

// Leaves the request in EEPROM and restarts into the boot loader.
void launch(uint8_t app) {
  char title[16];
  titleOf(app, title);
  clearScreen();
  drawCentered(120, "LOADING", 3, TFT_YELLOW);
  drawCentered(170, title, 2, TFT_WHITE);
  char file[11];
  memcpy(file, names[app], 8);
  memcpy(file + 8, "BIN", 3);
  eeprom_update_block(file, EE_NAME, 11);
  eeprom_update_byte(EE_MAGIC, 'A');
  eeprom_update_byte(EE_MAGIC + 1, 'P');
  wdt_enable(WDTO_15MS);
  while (true) {
  }
}

void setup() {
  displayInit();
  clearScreen();
  uint8_t error = eeprom_read_byte(EE_ERROR);
  eeprom_update_byte(EE_ERROR, LOAD_OK);
  if (error == LOAD_NO_CARD) showMessage("LOAD FAILED", "NO CARD");
  else if (error == LOAD_NO_FILE) showMessage("LOAD FAILED", "NO FILE");
  else if (error == LOAD_BAD_FILE) showMessage("LOAD FAILED", "BAD FILE");
  else if (error == LOAD_READ_ERROR) showMessage("LOAD FAILED", "READ ERROR");
  while (true) {
    if (!scanCard()) showMessage("NO SD CARD", "TAP TO RETRY");
    else if (!appCount) showMessage("NO APPS", "TAP TO RETRY");
    else break;
  }
  drawMenu();
}

void loop() {
  int16_t x, y;
  waitTap(x, y);
  uint8_t pages = (appCount + kPerPage - 1) / kPerPage;
  if (y >= kPageTop - 2 && pages > 1) {
    if (x < 95) page = page ? page - 1 : pages - 1;
    else if (x > 145) page = (page + 1) % pages;
    else return;
    drawMenu();
  } else if (y >= kListTop && y < kListTop + kPerPage * kRowStep) {
    uint8_t row = (y - kListTop) / kRowStep;
    uint8_t app = page * kPerPage + row;
    if (app >= appCount) return;
    drawRow(row, TFT_RED);
    delay(150);
    launch(app);
  }
}
