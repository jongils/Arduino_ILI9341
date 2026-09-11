#include "touch.h"
#include "display.h"
#include <Arduino.h>
#include <TouchScreen.h>

namespace {
// Verified on the physical board with MCUFRIEND_kbv's diagnose_Touchpins
// example - differs from the wiring assumed in earlier docs/examples.
constexpr uint8_t kPinYP = A1;
constexpr uint8_t kPinXM = A2;
constexpr uint8_t kPinYM = 7;
constexpr uint8_t kPinXP = 6;

// Raw ADC calibration range - adjust per physical panel if touch feels off.
constexpr int16_t kRawMinX = 150;
constexpr int16_t kRawMaxX = 920;
constexpr int16_t kRawMinY = 120;
constexpr int16_t kRawMaxY = 940;

// Verified on the physical board: untouched reads z=0, real touches ranged
// roughly 400-3600 (much higher than the commonly-cited ~1000 ceiling).
constexpr int16_t kMinPressure = 10;
constexpr int16_t kMaxPressure = 4000;

TouchScreen ts(kPinXP, kPinYP, kPinXM, kPinYM, 300);
} // namespace

void touchInit() {
  // TouchScreen manages its own pin modes per-read; nothing to do up front.
}

TouchPoint touchRead() {
  TSPoint raw = ts.getPoint();

  // getPoint() leaves XM/YP as inputs; restore them for the LCD bus.
  pinMode(kPinXM, OUTPUT);
  pinMode(kPinYP, OUTPUT);

  TouchPoint point{false, 0, 0};
  if (raw.z < kMinPressure || raw.z > kMaxPressure) {
    return point;
  }

  point.valid = true;
  point.x = map(raw.x, kRawMinX, kRawMaxX, displayWidth(), 0);
  point.y = map(raw.y, kRawMinY, kRawMaxY, displayHeight(), 0);
  return point;
}
