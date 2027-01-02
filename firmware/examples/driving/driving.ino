// Driving, portrait: the license test course (driving_test) and the 3D school
// and night race (driving_3d) in one app, picked from a menu. Each round comes
// back to the menu.
//
// Together their text would not fit in RAM, so all fixed text stays in flash:
// drawText and drawCentered take PSTR() strings, the R versions take RAM ones.
#include <avr/pgmspace.h>
#include <string.h>

#include "display.h"
#include "shared.h"

TouchScreen ts(XP, YP, XM, YM, 300);

// ---- 5x7 font: A-Z then 0-9. ----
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

void drawGlyph(int16_t x, int16_t y, char c, uint8_t scale, uint16_t color) {
  int8_t g = -1;
  if (c >= 'A' && c <= 'Z') g = c - 'A';
  else if (c >= '0' && c <= '9') g = 26 + c - '0';
  if (g < 0) return;  // space
  for (uint8_t row = 0; row < 7; row++) {
    uint8_t bits = pgm_read_byte(&kGlyphs[g][row]);
    for (uint8_t col = 0; col < 5; col++) {
      if (bits & (0x10 >> col)) {
        displayFillRect(x + col * scale, y + row * scale, scale, scale, color);
      }
    }
  }
}

void drawText(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color) {
  for (char c; (c = pgm_read_byte(s)); s++, x += 6 * scale) drawGlyph(x, y, c, scale, color);
}

void drawTextR(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color) {
  for (; *s; s++, x += 6 * scale) drawGlyph(x, y, *s, scale, color);
}

static int16_t centeredX(size_t length, uint8_t scale) {
  return 120 - (int16_t)(length * 6 - 1) * scale / 2;
}

void drawCentered(int16_t y, const char *s, uint8_t scale, uint16_t color) {
  drawText(centeredX(strlen_P(s), scale), y, s, scale, color);
}

void drawCenteredR(int16_t y, const char *s, uint8_t scale, uint16_t color) {
  drawTextR(centeredX(strlen(s), scale), y, s, scale, color);
}

bool pressed(int16_t &y) {
  TSPoint t = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);
  if (t.z < MINPRESSURE || t.z > MAXPRESSURE) return false;
  y = map(t.y, TS_Y_TOP, TS_Y_BOTTOM, 0, 320);
  return true;
}

// 0 for the license test, 1 for the 3D school, 2 for the night race.
uint8_t menu() {
  displayFillRect(0, 0, 240, 320, TFT_BLACK);
  drawCentered(40, PSTR("DRIVING"), 5, TFT_YELLOW);
  displayFillRect(20, 110, 200, 55, TFT_DARKGREEN);
  drawCentered(130, PSTR("LICENSE TEST"), 2, TFT_WHITE);
  displayFillRect(20, 180, 200, 55, TFT_BLUE);
  drawCentered(200, PSTR("3D SCHOOL"), 2, TFT_WHITE);
  displayFillRect(20, 250, 200, 55, TFT_MAROON);
  drawCentered(270, PSTR("AKINA RACE"), 2, TFT_YELLOW);

  uint8_t lifted = 0;
  int16_t y;
  while (true) {  // first let go, then touch a button
    bool down = pressed(y);
    if (lifted >= 5 && down) {
      if (y >= 245) return 2;  // no lower edge: the bottom is hard to touch
      if (y >= 180 && y < 235) return 1;
      if (y >= 110 && y < 165) return 0;
    }
    if (!down && lifted < 5) lifted++;
    else if (down) lifted = 0;
    delay(20);
  }
}

void setup() {
  displayInit();
}

void loop() {
  uint8_t pick = menu();
  if (pick == 0) playCourse();
  else playSchool3d(pick == 2);
}
