// Simple 4-function calculator for the 2.4" ILI9341 UNO shield.
// Portrait orientation, same as firmware/examples/sand_timer. A readout
// across the top shows the current entry/result; a 4x5 button grid below
// it provides digits 0-9, ".", "C" (clear), + - x / and "=".
//
// Uses this project's own register-level display driver (display.h/.cpp)
// - see docs/known-issues.md for why a display library isn't used here.
// Touch calibration below is the same portrait-orientation measurement
// used by sand_timer (same board, same orientation) - re-measure with
// the corner-marker method (docs/known-issues.md) if touches feel off.
//
// The readout shows the whole expression as it's typed (e.g. "5+3"), not
// just the current operand - exprBuf mirrors the literal button presses.
// A separate value-based accumulator (displayValue/accumulator/pendingOp)
// tracks the actual arithmetic in parallel, and its result replaces
// exprBuf's text only when "=" is pressed.

#include "display.h"
#include <TouchScreen.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

#define YP A1
#define XM A2
#define YM 7
#define XP 6

#define TS_X_LEFT 200   // raw X reading at the left edge (screen x=0)
#define TS_X_RIGHT 915  // raw X reading at the right edge
#define TS_Y_TOP 953    // raw Y reading at the top edge (screen y=0)
#define TS_Y_BOTTOM 197 // raw Y reading at the bottom edge

#define MINPRESSURE 10
#define MAXPRESSURE 4000

TouchScreen ts(XP, YP, XM, YM, 300);

// ---- 7-segment style glyph rendering (segments a..g, MSB to LSB) ----
namespace seven_seg {
constexpr int16_t kDigitW = 18;
constexpr int16_t kDigitH = 34;
constexpr int16_t kThick = 4;
constexpr int16_t kSpacing = 6;

const uint8_t kDigitSegments[10] = {
    0x7E, 0x30, 0x6D, 0x79, 0x33, 0x5B, 0x5F, 0x70, 0x7F, 0x7B,
};
constexpr uint8_t kSegC = 0x4E; // a,f,e,d - reads as "C" (used for Clear)
constexpr uint8_t kSegE = 0x4F; // a,f,g,e,d - reads as "E" (for "Err")
constexpr uint8_t kSegLowerR = 0x05; // e,g - reads as a lowercase "r"

void drawSegments(int16_t x, int16_t y, uint8_t seg, uint16_t color) {
  int16_t halfH = kDigitH / 2;
  if (seg & 0x40) displayFillRect(x + kThick, y, kDigitW - 2 * kThick, kThick, color);                      // a
  if (seg & 0x20) displayFillRect(x + kDigitW - kThick, y, kThick, halfH, color);                           // b
  if (seg & 0x10) displayFillRect(x + kDigitW - kThick, y + halfH, kThick, halfH, color);                   // c
  if (seg & 0x08) displayFillRect(x + kThick, y + kDigitH - kThick, kDigitW - 2 * kThick, kThick, color);   // d
  if (seg & 0x04) displayFillRect(x, y + halfH, kThick, halfH, color);                                      // e
  if (seg & 0x02) displayFillRect(x, y, kThick, halfH, color);                                              // f
  if (seg & 0x01) displayFillRect(x + kThick, y + halfH - kThick / 2, kDigitW - 2 * kThick, kThick, color); // g
}

// Digit "1" only lights the right-hand vertical segments, so its visible
// ink is narrower than the other digits' - these let callers center or
// advance by the real ink width instead of the full box width.
int16_t inkWidth(uint8_t digit) {
  return (digit == 1) ? kThick : kDigitW;
}

// x is where the digit's ink should start, not its nominal box origin.
void drawDigitInk(int16_t x, int16_t y, uint8_t digit, uint16_t color) {
  int16_t boxX = (digit == 1) ? (x - (kDigitW - kThick)) : x;
  drawSegments(boxX, y, kDigitSegments[digit], color);
}
} // namespace seven_seg

// ---- Small glyphs for operators and punctuation, drawn from simple
// rectangles rather than the segment scheme above. ----
namespace glyph {
void plus(int16_t cx, int16_t cy, int16_t half, int16_t thick, uint16_t color) {
  displayFillRect(cx - half, cy - thick / 2, 2 * half, thick, color);
  displayFillRect(cx - thick / 2, cy - half, thick, 2 * half, color);
}

void minus(int16_t cx, int16_t cy, int16_t half, int16_t thick, uint16_t color) {
  displayFillRect(cx - half, cy - thick / 2, 2 * half, thick, color);
}

// Drawn as a stack of small squares along both diagonals - a thick
// enough step gives a solid-looking "X" without needing a line-drawing
// primitive.
void multiply(int16_t cx, int16_t cy, int16_t half, int16_t thick, uint16_t color) {
  for (int16_t d = -half; d <= half; d++) {
    displayFillRect(cx + d - thick / 2, cy + d - thick / 2, thick, thick, color);
    displayFillRect(cx + d - thick / 2, cy - d - thick / 2, thick, thick, color);
  }
}

void dot(int16_t cx, int16_t cy, int16_t size, uint16_t color) {
  displayFillRect(cx - size / 2, cy - size / 2, size, size, color);
}

// A small square plus a downward-left tail, to read as a thousands-comma
// rather than a decimal point at this size.
void comma(int16_t cx, int16_t cy, int16_t size, uint16_t color) {
  displayFillRect(cx - size / 2, cy - size / 2, size, size, color);
  displayFillRect(cx - size, cy + size / 2, size / 2 + 1, size, color);
}

void divide(int16_t cx, int16_t cy, int16_t half, int16_t thick, uint16_t color) {
  minus(cx, cy, half, thick, color);
  dot(cx, cy - half - thick, 2 * thick, color);
  dot(cx, cy + half + thick, 2 * thick, color);
}

void equals(int16_t cx, int16_t cy, int16_t half, int16_t thick, int16_t gap, uint16_t color) {
  displayFillRect(cx - half, cy - gap / 2 - thick, 2 * half, thick, color);
  displayFillRect(cx - half, cy + gap / 2, 2 * half, thick, color);
}
} // namespace glyph

// ---- Layout ----
namespace layout {
constexpr int16_t kDisplayH = 70;
constexpr int16_t kBorderThick = 3; // masks this panel's known edge-flicker artifact
constexpr int16_t kCols = 4;
constexpr int16_t kOpRows = 4; // digit/operator rows, above the "=" row
int16_t colW;
int16_t rowH;
int16_t gridTop;

// Row-major 4x4 grid; the "=" button spans a fifth, full-width row below
// this and is handled separately.
const char kGrid[kOpRows][kCols] = {
    {'7', '8', '9', '/'},
    {'4', '5', '6', '*'},
    {'1', '2', '3', '-'},
    {'C', '0', '.', '+'},
};
} // namespace layout

using namespace layout;

double displayValue = 0;
double accumulator = 0;
char pendingOp = 0;
bool enteringNewNumber = true;
bool hasDecimal = false;
double decimalDivisor = 0;
bool errorState = false;

// Repeated "=" presses (with no new input in between) redo the last
// operator/operand pair against the current result, like a typical
// calculator - e.g. "5+3=" gives 8, and pressing "=" again gives 11, then
// 14, and so on. justEquals is cleared by any other input, so it only
// fires right after an equals with nothing typed since.
char lastOp = 0;
double lastOperand = 0;
bool hasLastOp = false;
bool justEquals = false;

// The literal text shown in the readout, built by appending each typed
// character. Replaced wholesale by the formatted result when "=" is
// pressed. startFreshExpression marks that the NEXT digit/dot should
// discard whatever's currently shown (the initial "0", or a just-computed
// result) rather than append to it - an operator press never triggers
// this, so continuing from a result (e.g. "8" then "+") appends normally.
char exprBuf[24] = "0";
bool startFreshExpression = true;

void appendExprChar(char c) {
  uint8_t len = strlen(exprBuf);
  if (len + 1 >= sizeof(exprBuf)) return; // silently drop past the buffer's budget
  exprBuf[len] = c;
  exprBuf[len + 1] = '\0';
}

// Draws a single button's glyph centered at (cx, cy).
void drawButtonGlyph(char label, int16_t cx, int16_t cy, uint16_t color) {
  if (label >= '0' && label <= '9') {
    uint8_t d = label - '0';
    seven_seg::drawDigitInk(cx - seven_seg::inkWidth(d) / 2, cy - seven_seg::kDigitH / 2, d, color);
    return;
  }
  switch (label) {
    case 'C':
      seven_seg::drawSegments(cx - seven_seg::kDigitW / 2, cy - seven_seg::kDigitH / 2, seven_seg::kSegC, color);
      break;
    case '.':
      glyph::dot(cx, cy, 7, color);
      break;
    case '+':
      glyph::plus(cx, cy, 13, 4, color);
      break;
    case '-':
      glyph::minus(cx, cy, 13, 4, color);
      break;
    case '*':
      glyph::multiply(cx, cy, 10, 3, color);
      break;
    case '/':
      glyph::divide(cx, cy, 11, 4, color);
      break;
    case '=':
      glyph::equals(cx, cy, 18, 6, 12, color);
      break;
  }
}

void drawButtonBox(int16_t bx, int16_t by, int16_t bw, int16_t bh, char label, uint16_t borderColor) {
  displayFillRect(bx, by, bw, bh, TFT_BLACK);
  drawButtonGlyph(label, bx + bw / 2, by + bh / 2, TFT_WHITE);
  displayDrawRect(bx, by, bw, bh, borderColor);
}

// Looks up a button's box and label from its (row, col); row 4 is always
// the full-width "=" button regardless of col.
void buttonBox(int16_t row, int16_t col, int16_t *bx, int16_t *by, int16_t *bw, int16_t *bh, char *label) {
  if (row >= kOpRows) {
    *bx = 0;
    *by = gridTop + kOpRows * rowH;
    *bw = displayWidth();
    *bh = rowH;
    *label = '=';
  } else {
    *bx = col * colW;
    *by = gridTop + row * rowH;
    *bw = colW;
    *bh = rowH;
    *label = kGrid[row][col];
  }
}

void drawAllButtons() {
  for (int16_t row = 0; row < kOpRows; row++) {
    for (int16_t col = 0; col < kCols; col++) {
      int16_t bx, by, bw, bh;
      char label;
      buttonBox(row, col, &bx, &by, &bw, &bh, &label);
      drawButtonBox(bx, by, bw, bh, label, TFT_WHITE);
    }
  }
  int16_t bx, by, bw, bh;
  char label;
  buttonBox(kOpRows, 0, &bx, &by, &bw, &bh, &label);
  drawButtonBox(bx, by, bw, bh, label, TFT_WHITE);
}

// The readout area is fully cleared and redrawn on every keystroke, which
// erases its own outline and its share of the outer anti-flicker frame
// (see drawScreenBorder()) each time - this puts both back. The button
// grid area is only ever drawn once, so its share of the frame doesn't
// need refreshing here.
void refreshDisplayFrame() {
  displayDrawRect(0, 0, displayWidth(), kDisplayH, TFT_WHITE);
  displayFillRect(0, 0, displayWidth(), kBorderThick, TFT_WHITE);
  displayFillRect(0, 0, kBorderThick, kDisplayH, TFT_WHITE);
  displayFillRect(displayWidth() - kBorderThick, 0, kBorderThick, kDisplayH, TFT_WHITE);
}

// A thick white frame around the whole screen to mask this panel's known
// edge-flicker artifact (see docs/known-issues.md and the same fix in
// firmware/examples/sand_timer). Drawn once at startup; the button grid
// is only ever drawn once too, so its share never needs a repaint.
void drawScreenBorder() {
  refreshDisplayFrame();
  displayFillRect(0, displayHeight() - kBorderThick, displayWidth(), kBorderThick, TFT_WHITE);
  displayFillRect(0, kDisplayH, kBorderThick, displayHeight() - kDisplayH, TFT_WHITE);
  displayFillRect(displayWidth() - kBorderThick, kDisplayH, kBorderThick, displayHeight() - kDisplayH, TFT_WHITE);
}

// Draws "Err" using the same segment primitive as digits, since a
// full-alphabet font isn't otherwise needed here.
void drawError() {
  displayFillRect(0, 0, displayWidth(), kDisplayH, TFT_BLACK);
  constexpr int16_t kTotalW = 3 * seven_seg::kDigitW + 2 * seven_seg::kSpacing;
  int16_t x = displayWidth() - 12 - kTotalW;
  int16_t y = (kDisplayH - seven_seg::kDigitH) / 2;
  seven_seg::drawSegments(x, y, seven_seg::kSegE, TFT_WHITE);
  x += seven_seg::kDigitW + seven_seg::kSpacing;
  seven_seg::drawSegments(x, y, seven_seg::kSegLowerR, TFT_WHITE);
  x += seven_seg::kDigitW + seven_seg::kSpacing;
  seven_seg::drawSegments(x, y, seven_seg::kSegLowerR, TFT_WHITE);
  refreshDisplayFrame();
}

// Formats value into out as a compact decimal string (no more than 7
// significant digits total, chosen to comfortably fit the readout width
// at this digit size). Falls back to "Err" for anything that would
// overflow that budget or isn't finite.
void formatValue(double value, char *out, uint8_t outSize) {
  if (isnan(value) || isinf(value)) {
    strncpy(out, "Err", outSize);
    return;
  }
  double av = value < 0 ? -value : value;
  uint32_t ip = (uint32_t)av;
  uint8_t ipDigits = 1;
  for (uint32_t t = ip; t >= 10; t /= 10) ipDigits++;
  if (ipDigits > 7) {
    strncpy(out, "Err", outSize);
    return;
  }
  uint8_t decimals = 7 - ipDigits;

  char buf[16];
  dtostrf(value, 0, decimals, buf);

  // Trim trailing fractional zeros (and the decimal point itself if
  // nothing is left after it).
  if (decimals > 0) {
    char *dot = strchr(buf, '.');
    if (dot != nullptr) {
      char *end = buf + strlen(buf) - 1;
      while (end > dot && *end == '0') {
        *end = '\0';
        end--;
      }
      if (end == dot) *end = '\0';
    }
  }
  strncpy(out, buf, outSize - 1);
  out[outSize - 1] = '\0';
}

// Inserts ',' every 3 digits (from the right) into each number's integer
// part, leaving operators and fractional digits untouched - e.g.
// "1234+56" becomes "1,234+56". Purely a display transform: exprBuf
// itself is never touched, so the arithmetic and editing logic above
// don't need to know commas exist.
void buildGroupedDisplay(const char *src, char *dst, uint8_t dstSize) {
  uint8_t di = 0;
  const char *p = src;
  while (*p && di + 1 < dstSize) {
    if (*p < '0' || *p > '9') {
      dst[di++] = *p++;
      continue;
    }
    const char *start = p;
    while (*p >= '0' && *p <= '9') p++;
    uint8_t intLen = p - start;
    for (uint8_t i = 0; i < intLen && di + 1 < dstSize; i++) {
      if (i > 0 && (intLen - i) % 3 == 0) dst[di++] = ',';
      if (di + 1 < dstSize) dst[di++] = start[i];
    }
  }
  dst[di] = '\0';
}

// Renders the expression/result text (digits, '.', ',', '+', '-', '*',
// '/') right-aligned in the readout area. A '-' is used both as the
// subtract operator and as a negative result's sign - both render
// identically (a bar), so no distinction is needed here.
void drawDisplayText(const char *rawText) {
  constexpr int16_t kOpW = 22;
  constexpr int16_t kOpHalf = 9;
  constexpr int16_t kOpThick = 3;
  constexpr int16_t kDotW = 10;
  constexpr int16_t kCommaW = 8;
  constexpr int16_t kGap = seven_seg::kSpacing;
  constexpr int16_t kMarginRight = 8;
  constexpr int16_t kMarginLeft = 4;

  char text[32];
  buildGroupedDisplay(rawText, text, sizeof(text));

  displayFillRect(0, 0, displayWidth(), kDisplayH, TFT_BLACK);

  int16_t totalW = 0;
  for (const char *p = text; *p; p++) {
    if (*p == '.') totalW += kDotW;
    else if (*p == ',') totalW += kCommaW;
    else if (strchr("+-*/", *p) != nullptr) totalW += kOpW;
    else totalW += seven_seg::inkWidth(*p - '0');
    totalW += kGap;
  }
  if (totalW > 0) totalW -= kGap;

  int16_t x = displayWidth() - kMarginRight - totalW;
  // A very long expression just clips at the left margin instead of
  // drawing off-screen - fine for the short expressions this readout is
  // sized for.
  if (x < kMarginLeft) x = kMarginLeft;
  int16_t y = (kDisplayH - seven_seg::kDigitH) / 2;
  int16_t midY = y + seven_seg::kDigitH / 2;

  for (const char *p = text; *p; p++) {
    switch (*p) {
      case '.':
        glyph::dot(x + kDotW / 2, y + seven_seg::kDigitH - kDotW / 2, kDotW - 2, TFT_WHITE);
        x += kDotW + kGap;
        break;
      case ',':
        glyph::comma(x + kCommaW / 2, y + seven_seg::kDigitH - kCommaW, kCommaW - 3, TFT_WHITE);
        x += kCommaW + kGap;
        break;
      case '+':
        glyph::plus(x + kOpW / 2, midY, kOpHalf, kOpThick, TFT_WHITE);
        x += kOpW + kGap;
        break;
      case '-':
        glyph::minus(x + kOpW / 2, midY, kOpHalf, kOpThick, TFT_WHITE);
        x += kOpW + kGap;
        break;
      case '*':
        glyph::multiply(x + kOpW / 2, midY, kOpHalf - 2, kOpThick - 1, TFT_WHITE);
        x += kOpW + kGap;
        break;
      case '/':
        glyph::divide(x + kOpW / 2, midY, kOpHalf - 2, kOpThick, TFT_WHITE);
        x += kOpW + kGap;
        break;
      default: {
        uint8_t d = *p - '0';
        seven_seg::drawDigitInk(x, y, d, TFT_WHITE);
        x += seven_seg::inkWidth(d) + kGap;
        break;
      }
    }
  }

  refreshDisplayFrame();
}

void refreshDisplay() {
  if (errorState) {
    drawError();
    return;
  }
  drawDisplayText(exprBuf);
}

double applyOp(double a, double b, char op) {
  switch (op) {
    case '+': return a + b;
    case '-': return a - b;
    case '*': return a * b;
    case '/': return (b == 0) ? NAN : a / b;
  }
  return b;
}

void resetAll() {
  displayValue = 0;
  accumulator = 0;
  pendingOp = 0;
  enteringNewNumber = true;
  hasDecimal = false;
  decimalDivisor = 0;
  errorState = false;
  strcpy(exprBuf, "0");
  startFreshExpression = true;
  lastOp = 0;
  hasLastOp = false;
  justEquals = false;
}

void onDigit(uint8_t d) {
  if (errorState) return;
  justEquals = false;
  if (startFreshExpression) {
    exprBuf[0] = '\0';
    startFreshExpression = false;
  }
  if (enteringNewNumber) {
    displayValue = 0;
    hasDecimal = false;
    decimalDivisor = 0;
    enteringNewNumber = false;
  }
  if (!hasDecimal) {
    if (displayValue < 9999999) displayValue = displayValue * 10 + d;
  } else {
    decimalDivisor *= 10;
    displayValue += d / decimalDivisor;
  }
  appendExprChar('0' + d);
}

void onDot() {
  if (errorState) return;
  justEquals = false;
  if (startFreshExpression) {
    exprBuf[0] = '\0';
    startFreshExpression = false;
  }
  if (enteringNewNumber) {
    displayValue = 0;
    enteringNewNumber = false;
  }
  if (!hasDecimal) {
    hasDecimal = true;
    decimalDivisor = 1;
    appendExprChar('.');
  }
}

void onOperator(char op) {
  if (errorState) return;
  justEquals = false;
  if (pendingOp != 0 && !enteringNewNumber) {
    displayValue = applyOp(accumulator, displayValue, pendingOp);
    accumulator = displayValue;
  } else {
    accumulator = displayValue;
  }
  pendingOp = op;
  enteringNewNumber = true;
  hasDecimal = false;
  decimalDivisor = 0;

  // Replace a trailing operator instead of stacking one ("5+" then "*"
  // becomes "5*", not "5+*"); otherwise just append it.
  uint8_t len = strlen(exprBuf);
  if (len > 0 && strchr("+-*/", exprBuf[len - 1]) != nullptr) {
    exprBuf[len - 1] = op;
  } else {
    appendExprChar(op);
  }
  startFreshExpression = false;
}

// Shared tail of onEquals(): validates the computed result, formats it
// into exprBuf, and marks the expression as freshly finished.
void finishEquals(double result) {
  if (isnan(result) || isinf(result)) {
    errorState = true;
    return;
  }
  displayValue = result;
  accumulator = result;
  char buf[16];
  formatValue(displayValue, buf, sizeof(buf));
  if (strcmp(buf, "Err") == 0) {
    errorState = true;
    return;
  }
  strncpy(exprBuf, buf, sizeof(exprBuf) - 1);
  exprBuf[sizeof(exprBuf) - 1] = '\0';
  startFreshExpression = true;
  justEquals = true;
}

void onEquals() {
  if (errorState) return;
  enteringNewNumber = true;
  hasDecimal = false;
  decimalDivisor = 0;

  if (pendingOp == 0) {
    // No operator queued: repeat the last operation (if any) against the
    // current result, e.g. a second "=" after "5+3=" gives 8+3=11.
    if (!justEquals || !hasLastOp) return;
    finishEquals(applyOp(displayValue, lastOperand, lastOp));
    return;
  }

  lastOp = pendingOp;
  lastOperand = displayValue;
  hasLastOp = true;
  double result = applyOp(accumulator, displayValue, pendingOp);
  pendingOp = 0;
  finishEquals(result);
}

void handleButton(char label) {
  if (label >= '0' && label <= '9') onDigit(label - '0');
  else if (label == '.') onDot();
  else if (label == 'C') resetAll();
  else if (label == '=') onEquals();
  else onOperator(label);
  refreshDisplay();
}

void setup() {
  Serial.begin(9600);
  displayInit();

  colW = displayWidth() / kCols;
  rowH = (displayHeight() - kDisplayH) / (kOpRows + 1);
  gridTop = kDisplayH;

  displayFillRect(0, 0, displayWidth(), displayHeight(), TFT_BLACK);
  drawAllButtons();
  drawScreenBorder();
  refreshDisplay();
}

void loop() {
  TSPoint p = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);

  if (p.z < MINPRESSURE || p.z > MAXPRESSURE) return;

  int16_t x = map(p.x, TS_X_LEFT, TS_X_RIGHT, 0, displayWidth());
  int16_t y = map(p.y, TS_Y_TOP, TS_Y_BOTTOM, 0, displayHeight());
  if (y < gridTop) return;

  int16_t row = (y - gridTop) / rowH;
  if (row > kOpRows) row = kOpRows;
  int16_t col = x / colW;
  if (col < 0) col = 0;
  if (col >= kCols) col = kCols - 1;

  int16_t bx, by, bw, bh;
  char label;
  buttonBox(row, col, &bx, &by, &bw, &bh, &label);

  displayDrawRect(bx, by, bw, bh, TFT_YELLOW); // pressed feedback
  handleButton(label);
  delay(150); // crude debounce
  displayDrawRect(bx, by, bw, bh, TFT_WHITE);  // restore normal border
}
