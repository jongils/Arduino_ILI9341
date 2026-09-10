#include "touch.h"
#include "display.h"
#include <TouchScreen.h>

namespace {
constexpr uint8_t kPinYP = A3;
constexpr uint8_t kPinXM = A2;
constexpr uint8_t kPinYM = 9;
constexpr uint8_t kPinXP = 8;

// Raw ADC calibration range - adjust per physical panel if touch feels off.
constexpr int16_t kRawMinX = 150;
constexpr int16_t kRawMaxX = 920;
constexpr int16_t kRawMinY = 120;
constexpr int16_t kRawMaxY = 940;

constexpr int16_t kMinPressure = 10;
constexpr int16_t kMaxPressure = 1000;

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
  point.x = map(raw.x, kRawMinX, kRawMaxX, tft.width(), 0);
  point.y = map(raw.y, kRawMinY, kRawMaxY, tft.height(), 0);
  return point;
}
