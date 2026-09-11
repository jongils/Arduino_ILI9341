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

// Raw ADC calibration, measured directly on this board by touching visible
// corner markers (see docs/known-issues.md). The axes are swapped versus
// what's typically assumed: raw X tracks the screen's vertical position,
// and raw Y tracks the screen's horizontal position.
constexpr int16_t kRawXTop = 927;    // raw X reading at the top edge (screen y=0)
constexpr int16_t kRawXBottom = 200; // raw X reading at the bottom edge
constexpr int16_t kRawYLeft = 948;   // raw Y reading at the left edge (screen x=0)
constexpr int16_t kRawYRight = 199;  // raw Y reading at the right edge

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
  point.x = map(raw.y, kRawYLeft, kRawYRight, 0, displayWidth());
  point.y = map(raw.x, kRawXTop, kRawXBottom, 0, displayHeight());
  return point;
}
