// Minimal display bring-up test for the 2.4" ILI9341 UNO shield: fills the
// whole screen with one color after another, 5s each, to check that the
// panel initializes and that full-screen writes come out clean.
//
// Uses this project's own register-level display driver (display.h/.cpp).
// An earlier version used MCUFRIEND_kbv, which only gave a white or garbled
// screen on this panel - see docs/known-issues.md.

#include "display.h"

struct NamedColor {
  const char *name;
  uint16_t color;
};

const NamedColor kColors[] = {
    {"BLACK", TFT_BLACK},     {"WHITE", TFT_WHITE},
    {"RED", TFT_RED},         {"GREEN", TFT_GREEN},
    {"BLUE", TFT_BLUE},       {"CYAN", TFT_CYAN},
    {"MAGENTA", TFT_MAGENTA}, {"YELLOW", TFT_YELLOW},
};
const uint8_t kColorCount = sizeof(kColors) / sizeof(kColors[0]);

void setup() {
  Serial.begin(9600);
  displayInit();
}

void loop() {
  for (uint8_t i = 0; i < kColorCount; i++) {
    Serial.print(F("fill: "));
    Serial.println(kColors[i].name);
    displayFillRect(0, 0, displayWidth(), displayHeight(), kColors[i].color);
    delay(5000);
  }
}
