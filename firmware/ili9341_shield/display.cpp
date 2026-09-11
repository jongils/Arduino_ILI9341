#include "display.h"
#include <Arduino.h>
#include <math.h>

// Pins per docs/ICD.md: CS=A3, CD(RS)=A2, WR=A1, RD=A0, RESET=A4.
namespace {
constexpr uint8_t kPinRd = A0;
constexpr uint8_t kPinWr = A1;
constexpr uint8_t kPinCd = A2;
constexpr uint8_t kPinCs = A3;
constexpr uint8_t kPinReset = A4;

// Landscape orientation (MADCTL 0x28 below) to match how the physical
// board is actually viewed - see docs/known-issues.md.
constexpr int16_t kWidth = 320;
constexpr int16_t kHeight = 240;

// Toggles WR by re-resolving the port/bitmask on every call instead of
// caching a pointer (which is what both MCUFRIEND_kbv's and LCDWIKI_KBV's
// fast paths do). The extra per-call overhead is what gives this board
// enough margin to avoid the garbled writes documented in
// docs/known-issues.md.
inline void wrStrobe() {
  volatile uint8_t *wrOut = portOutputRegister(digitalPinToPort(kPinWr));
  uint8_t wrMask = digitalPinToBitMask(kPinWr);
  *wrOut &= ~wrMask;
  *wrOut |= wrMask;
}

inline void busWrite(uint8_t b) {
  PORTD = (PORTD & 0x03) | (b & 0xFC);
  PORTB = (PORTB & 0xFC) | (b & 0x03);
  wrStrobe();
}

void writeCommand(uint8_t cmd) {
  digitalWrite(kPinCd, LOW);
  busWrite(cmd);
}

void writeParam(uint8_t data) {
  digitalWrite(kPinCd, HIGH);
  busWrite(data);
}

void setAddrWindow(int16_t x1, int16_t y1, int16_t x2, int16_t y2) {
  writeCommand(0x2A); // column address set
  writeParam(x1 >> 8);
  writeParam(x1);
  writeParam(x2 >> 8);
  writeParam(x2);
  writeCommand(0x2B); // row address set
  writeParam(y1 >> 8);
  writeParam(y1);
  writeParam(y2 >> 8);
  writeParam(y2);
  writeCommand(0x2C); // memory write
}

// Register init sequence for this exact panel (power/gamma/VCOM values),
// taken from the manufacturer's own confirmed-working bring-up example
// rather than any library's generic ILI9341 table - see
// docs/known-issues.md for why the generic tables weren't sufficient.
void panelInit() {
  pinMode(kPinReset, OUTPUT);
  pinMode(kPinCs, OUTPUT);
  pinMode(kPinCd, OUTPUT);
  pinMode(kPinWr, OUTPUT);
  pinMode(kPinRd, OUTPUT);
  for (uint8_t p = 2; p <= 9; p++) {
    pinMode(p, OUTPUT);
  }
  digitalWrite(kPinRd, HIGH);

  digitalWrite(kPinReset, HIGH);
  delay(5);
  digitalWrite(kPinReset, LOW);
  delay(15);
  digitalWrite(kPinReset, HIGH);
  delay(15);

  digitalWrite(kPinCs, HIGH);
  digitalWrite(kPinWr, HIGH);
  digitalWrite(kPinCs, LOW);

  writeCommand(0xCB);
  writeParam(0x39);
  writeParam(0x2C);
  writeParam(0x00);
  writeParam(0x34);
  writeParam(0x02);

  writeCommand(0xCF);
  writeParam(0x00);
  writeParam(0xC1);
  writeParam(0x30);

  writeCommand(0xE8);
  writeParam(0x85);
  writeParam(0x00);
  writeParam(0x78);

  writeCommand(0xEA);
  writeParam(0x00);
  writeParam(0x00);

  writeCommand(0xED);
  writeParam(0x64);
  writeParam(0x03);
  writeParam(0x12);
  writeParam(0x81);

  writeCommand(0xF7);
  writeParam(0x20);

  writeCommand(0xC0); // power control
  writeParam(0x23);
  writeCommand(0xC1); // power control
  writeParam(0x10);
  writeCommand(0xC5); // VCOM control
  writeParam(0x3E);
  writeParam(0x28);
  writeCommand(0xC7); // VCOM control 2
  writeParam(0x86);
  writeCommand(0x36); // memory access control
  writeParam(0x28); // landscape (was 0x48/portrait) - see docs/known-issues.md
  writeCommand(0x3A); // pixel format
  writeParam(0x55);
  writeCommand(0xB1); // frame rate
  writeParam(0x00);
  writeParam(0x18);
  writeCommand(0xB6); // display function control
  writeParam(0x08);
  writeParam(0x82);
  writeParam(0x27);

  writeCommand(0x11); // exit sleep
  delay(120);

  writeCommand(0x29); // display on
  writeCommand(0x2C); // memory write (matches the manufacturer's exact
                       // sequence - see docs/known-issues.md)
  digitalWrite(kPinCs, HIGH);
}
} // namespace

void displayInit() {
  panelInit();
  displayFillRect(0, 0, kWidth, kHeight, TFT_BLACK);
}

void displayFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  digitalWrite(kPinCs, LOW);
  setAddrWindow(x, y, x + w - 1, y + h - 1);
  digitalWrite(kPinCd, HIGH);

  uint32_t count = (uint32_t)w * (uint32_t)h;
  uint8_t hi = color >> 8;
  uint8_t lo = color;
  for (uint32_t i = 0; i < count; i++) {
    busWrite(hi);
    busWrite(lo);
  }

  digitalWrite(kPinCs, HIGH);
}

void displayDrawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  displayFillRect(x, y, w, 1, color);            // top edge
  displayFillRect(x, y + h - 1, w, 1, color);     // bottom edge
  displayFillRect(x, y, 1, h, color);             // left edge
  displayFillRect(x + w - 1, y, 1, h, color);     // right edge
}

void displayFillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color) {
  for (int16_t dy = -r; dy <= r; dy++) {
    int16_t dx = (int16_t)sqrt((float)(r) * r - (float)dy * dy);
    displayFillRect(x0 - dx, y0 + dy, 2 * dx + 1, 1, color);
  }
}

void displayDrawDemoScreen() {
  displayFillRect(0, 0, kWidth, kHeight, TFT_BLACK);

  displayFillRect(10, 10, 100, 20, TFT_WHITE);   // title placeholder bar
  displayFillRect(10, 40, 100, 60, TFT_CYAN);    // outline placeholder
  displayFillRect(135, 45, 50, 50, TFT_MAGENTA); // circle placeholder

  for (int16_t x = 0; x < kWidth; x += 20) {
    displayFillRect(x, 130, 1, kHeight - 130, TFT_DARKGREY);
  }
  for (int16_t y = 130; y < kHeight; y += 20) {
    displayFillRect(0, y, kWidth, 1, TFT_DARKGREY);
  }
}

int16_t displayWidth() {
  return kWidth;
}

int16_t displayHeight() {
  return kHeight;
}
