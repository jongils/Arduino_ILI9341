// Starter firmware for the Arduino UNO + 2.4" ILI9341 parallel shield.
// Features: demo display screen, touch input, backlight ON/OFF toggle.
// See docs/hardware-spec.md and docs/ICD.md for the hardware this targets.

#include "display.h"
#include "touch.h"
#include "backlight.h"

namespace {
constexpr int16_t kButtonW = 90;
constexpr int16_t kButtonH = 30;
constexpr int16_t kButtonY = 5;

int16_t buttonX; // right-aligned to the display width, set in setup()

void drawBacklightButton() {
  uint16_t fill = backlightIsOn() ? TFT_DARKGREEN : TFT_MAROON;
  tft.fillRect(buttonX, kButtonY, kButtonW, kButtonH, fill);
  tft.drawRect(buttonX, kButtonY, kButtonW, kButtonH, TFT_WHITE);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  tft.setCursor(buttonX + 10, kButtonY + 11);
  tft.print(backlightIsOn() ? F("LIGHT: ON") : F("LIGHT: OFF"));
}

bool touchInButton(const TouchPoint &p) {
  return p.x >= buttonX && p.x <= buttonX + kButtonW &&
         p.y >= kButtonY && p.y <= kButtonY + kButtonH;
}
} // namespace

void setup() {
  Serial.begin(9600);

  displayInit();
  touchInit();
  backlightInit();

  buttonX = tft.width() - kButtonW - 10;

  displayDrawDemoScreen();
  drawBacklightButton();
}

void loop() {
  TouchPoint p = touchRead();
  if (!p.valid) {
    return;
  }

  if (touchInButton(p)) {
    backlightToggle();
    drawBacklightButton();
    delay(200); // crude debounce against repeated toggles on one press
  }
}
