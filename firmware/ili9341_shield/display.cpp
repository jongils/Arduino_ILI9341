#include "display.h"
#include <Adafruit_GFX.h>

MCUFRIEND_kbv tft;

void displayInit() {
  // Hardware-reset the panel first: an avrdude upload only resets the
  // ATmega, not the LCD controller, so a prior sketch can leave it in a
  // bad state that persists across re-flashing (see docs/known-issues.md).
  tft.reset();

  // readID()'s register read-back over the 8-bit bus proved unreliable on
  // this board (intermittently caused garbled/white-screen init) while
  // writes are fine, so the confirmed driver ID is hardcoded instead of
  // relying on readID(). See docs/known-issues.md.
  uint16_t id = 0x9341;
  tft.begin(id);
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
}

void displayDrawDemoScreen() {
  tft.fillScreen(TFT_BLACK);

  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.println(F("ILI9341 Shield"));

  tft.drawRect(10, 40, 100, 60, TFT_CYAN);
  tft.fillCircle(160, 70, 25, TFT_MAGENTA);

  for (int16_t x = 0; x < tft.width(); x += 20) {
    tft.drawFastVLine(x, 120, tft.height() - 120, TFT_DARKGREY);
  }
  for (int16_t y = 120; y < tft.height(); y += 20) {
    tft.drawFastHLine(0, y, tft.width(), TFT_DARKGREY);
  }
}
