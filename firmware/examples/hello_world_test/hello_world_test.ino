// Minimal display bring-up test for the 2.4" ILI9341 UNO shield.
// Confirms the panel initializes and MCUFRIEND_kbv can read a driver ID.
// See docs/ICD.md for the pin map (handled internally by MCUFRIEND_kbv).

#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>

MCUFRIEND_kbv tft;

void setup() {
  Serial.begin(9600);

  // confirmed as 0x9341 in earlier successful runs.
  // uint16_t id = 0x9341;
  uint16_t id = tft.readID();
  tft.reset(); // hardware-reset the panel; avrdude only resets the ATmega
  delay(1000); // small delay after reset
  // Bypassing readID() as a test: read-back over the 8-bit bus seems to be
  // unreliable on this board, while writes (used here) seem fine. ID

  Serial.print(F("Driver ID (read before reset): 0x"));
  Serial.println(id, HEX);

  tft.begin(id);
  tft.setRotation(0);
}

// Color cycle test: fills the whole screen with one color every 5s to
// check whether the corruption depends on color or is consistent.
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

void loop() {
  for (uint8_t i = 0; i < kColorCount; i++) {
    Serial.print(F("fillScreen: "));
    Serial.println(kColors[i].name);
    tft.fillScreen(kColors[i].color);
    delay(5000);
  }
}
