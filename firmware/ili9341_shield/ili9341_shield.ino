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
bool wasTouchingButton = false;
unsigned long lastToggleMs = 0;
constexpr unsigned long kToggleCooldownMs = 400;

void drawBacklightButton() {
  // Color-only indicator for now (green = on, red = off) - text rendering
  // is temporarily dropped while verifying the display fix, see
  // docs/known-issues.md.
  displayFillRect(buttonX, kButtonY, kButtonW, kButtonH,
                   backlightIsOn() ? TFT_DARKGREEN : TFT_MAROON);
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

  buttonX = displayWidth() - kButtonW - 10;

  displayDrawDemoScreen();
  drawBacklightButton();
}

void loop() {
  TouchPoint p = touchRead();
  bool touchingButton = p.valid && touchInButton(p);

  // Edge-detect the press AND enforce a cooldown: resistive touch readings
  // are noisy enough that edge-detection alone re-triggered on jitter
  // while a finger was held down. The cooldown absorbs that noise.
  unsigned long now = millis();
  if (touchingButton && !wasTouchingButton && (now - lastToggleMs) > kToggleCooldownMs) {
    backlightToggle();
    drawBacklightButton();
    lastToggleMs = now;
  }
  wasTouchingButton = touchingButton;

  delay(20); // slow the touch polling rate
}
