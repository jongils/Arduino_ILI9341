// Sand-timer (hourglass) countdown for the 2.4" ILI9341 UNO shield.
// Portrait orientation. Bottom row: preset duration buttons (1/5/10/30/60
// min). Top area: an animated hourglass plus a numeric MM:SS countdown.
// On completion, the whole screen flashes red.
//
// Uses this project's own register-level display driver (display.h/.cpp)
// - see docs/known-issues.md for why a display library isn't used here.
// Touch calibration below was measured on this board in portrait
// orientation using the corner-marker method (see docs/known-issues.md).

#include "display.h"
#include <TouchScreen.h>
#include <math.h>

#define YP A1
#define XM A2
#define YM 7
#define XP 6

// Measured directly on this board (portrait orientation) by touching
// visible corner markers. Unlike the landscape examples, the axes are
// NOT swapped here: raw X tracks the screen's horizontal position and
// raw Y tracks the vertical position.
#define TS_X_LEFT 200   // raw X reading at the left edge (screen x=0)
#define TS_X_RIGHT 915  // raw X reading at the right edge
#define TS_Y_TOP 953    // raw Y reading at the top edge (screen y=0)
#define TS_Y_BOTTOM 197 // raw Y reading at the bottom edge

#define MINPRESSURE 10
#define MAXPRESSURE 4000

TouchScreen ts(XP, YP, XM, YM, 300);

// ---- 7-segment style digit rendering (segments a..g, MSB to LSB) ----
namespace seven_seg {
constexpr int16_t kDigitW = 16;
constexpr int16_t kDigitH = 26;
constexpr int16_t kThick = 3;
constexpr int16_t kSpacing = 6;

const uint8_t kSegments[10] = {
    0x7E, 0x30, 0x6D, 0x79, 0x33, 0x5B, 0x5F, 0x70, 0x7F, 0x7B,
};

void drawDigit(int16_t x, int16_t y, uint8_t digit, uint16_t color) {
  uint8_t seg = kSegments[digit];
  int16_t halfH = kDigitH / 2;
  if (seg & 0x40) displayFillRect(x + kThick, y, kDigitW - 2 * kThick, kThick, color);              // a
  if (seg & 0x20) displayFillRect(x + kDigitW - kThick, y, kThick, halfH, color);                    // b
  if (seg & 0x10) displayFillRect(x + kDigitW - kThick, y + halfH, kThick, halfH, color);             // c
  if (seg & 0x08) displayFillRect(x + kThick, y + kDigitH - kThick, kDigitW - 2 * kThick, kThick, color); // d
  if (seg & 0x04) displayFillRect(x, y + halfH, kThick, halfH, color);                                // e
  if (seg & 0x02) displayFillRect(x, y, kThick, halfH, color);                                        // f
  if (seg & 0x01) displayFillRect(x + kThick, y + halfH - kThick / 2, kDigitW - 2 * kThick, kThick, color); // g
}

// Draws a non-negative integer (up to 2 digits), background-cleared first
// so a changing value doesn't leave stale segments behind. Pass
// forceTwoDigits=true (e.g. for a clock) to always reserve 2-digit width,
// so the rendered width is constant and callers can center it reliably.
int16_t drawNumber(int16_t x, int16_t y, uint16_t value, uint16_t color, uint16_t bg,
                    bool forceTwoDigits = false) {
  uint8_t tens = (value / 10) % 10;
  uint8_t ones = value % 10;
  bool twoDigits = forceTwoDigits || value >= 10;
  int16_t width = twoDigits ? (2 * kDigitW + kSpacing) : kDigitW;

  displayFillRect(x, y, width, kDigitH, bg);
  if (twoDigits) {
    drawDigit(x, y, tens, color);
    drawDigit(x + kDigitW + kSpacing, y, ones, color);
  } else {
    drawDigit(x, y, ones, color);
  }
  return width;
}

void drawColon(int16_t x, int16_t y, uint16_t color) {
  displayFillRect(x, y + kDigitH / 3, kThick, kThick, color);
  displayFillRect(x, y + 2 * kDigitH / 3, kThick, kThick, color);
}

// Digit "1" only lights the right-hand vertical segments, so its visible
// ink is much narrower than the other digits' and sits at the right edge
// of its nominal box - centering by box width alone leaves it looking
// off-center. These helpers center by actual ink width instead.
int16_t digitInkWidth(uint8_t d) {
  return (d == 1) ? kThick : kDigitW;
}

// x is where the digit's ink should start, not its nominal box origin.
void drawDigitInk(int16_t x, int16_t y, uint8_t digit, uint16_t color) {
  int16_t boxX = (digit == 1) ? (x - (kDigitW - kThick)) : x;
  drawDigit(boxX, y, digit, color);
}

// Draws a 1- or 2-digit value with its actual ink centered within
// [x, x + targetW). Used for button labels where a lone "1" or a "1x"
// value needs to look properly centered in its box.
void drawNumberInkCentered(int16_t x, int16_t y, int16_t targetW, uint16_t value,
                            uint16_t color, uint16_t bg) {
  displayFillRect(x, y, targetW, kDigitH, bg);
  if (value >= 10) {
    uint8_t tens = (value / 10) % 10;
    uint8_t ones = value % 10;
    int16_t totalInk = digitInkWidth(tens) + kSpacing + digitInkWidth(ones);
    int16_t start = x + (targetW - totalInk) / 2;
    drawDigitInk(start, y, tens, color);
    drawDigitInk(start + digitInkWidth(tens) + kSpacing, y, ones, color);
  } else {
    int16_t inkW = digitInkWidth((uint8_t)value);
    int16_t start = x + (targetW - inkW) / 2;
    drawDigitInk(start, y, (uint8_t)value, color);
  }
}
} // namespace seven_seg

// ---- Layout ----
namespace layout {
constexpr int16_t kButtonAreaH = 60;
constexpr int16_t kButtonCount = 5;
const uint16_t kDurationsSec[kButtonCount] = {60, 300, 600, 1800, 3600};
const uint8_t kDurationLabel[kButtonCount] = {1, 5, 10, 30, 60}; // minutes

int16_t buttonY;
int16_t buttonW;

int16_t hourglassTop = 40;
int16_t hourglassBottom;
int16_t hourglassCenterX;
int16_t neckY; // set in setup() once hourglassTop/hourglassBottom are known
constexpr int16_t kHourglassHalfWidth = 80; // wider, for a more balanced look
constexpr int16_t kNeckHalfWidth = 3;
constexpr int16_t kOutlineThick = 4;

// The MM:SS readout sits in a box centered on the neck (where the two
// triangles meet), acting as the neck marker itself.
constexpr int16_t kClockBoxW = 104;
constexpr int16_t kClockBoxH = 34;
constexpr int16_t kClockGap = 4;
constexpr int16_t kClockNumW = 2 * seven_seg::kDigitW + seven_seg::kSpacing;
constexpr int16_t kClockContentW =
    kClockNumW + kClockGap + seven_seg::kThick + kClockGap + kClockNumW;

// Top/first-after-bottom row of the clock box, set in setup() once neckY
// is known. The sand fill must never paint over this box, so these mark
// the hard boundary of each chamber's fillable area.
int16_t clockBoxTop;
int16_t clockBoxBottom;
} // namespace layout

using namespace layout;

int8_t selectedButton = -1;
uint32_t totalSeconds = 0;
uint32_t remainingSeconds = 0;
unsigned long lastTickMs = 0;
bool running = false;
bool finished = false;
bool paused = false;
unsigned long lastPauseTouchMs = 0;
int8_t lastDrawnMinutes = -1;
int8_t lastDrawnSeconds = -1;

// Half-width of the hourglass at row y. Uses sqrt() easing instead of a
// straight linear taper: the width opens up quickly near the neck and
// flattens out near the top/bottom, giving the classic bulging hourglass
// silhouette instead of a sharp-sided triangle.
int16_t halfWidthAtRow(int16_t y, int16_t neckY, int16_t farY, int16_t halfW) {
  int16_t span = farY - neckY;
  if (span == 0) return 0;
  float t = (float)(y - neckY) / (float)span;
  if (t < 0) t = -t;
  if (t > 1) t = 1;
  return (int16_t)(sqrtf(t) * halfW);
}

void drawHourglassOutline() {
  for (int16_t y = hourglassTop; y <= hourglassBottom; y++) {
    int16_t hw;
    if (y <= neckY) {
      hw = halfWidthAtRow(y, neckY, hourglassTop, kHourglassHalfWidth);
    } else {
      hw = halfWidthAtRow(y, neckY, hourglassBottom, kHourglassHalfWidth);
    }
    if (hw < kNeckHalfWidth) hw = kNeckHalfWidth;
    displayFillRect(hourglassCenterX - hw, y, kOutlineThick, 1, TFT_WHITE);
    displayFillRect(hourglassCenterX + hw - kOutlineThick, y, kOutlineThick, 1, TFT_WHITE);
  }
  // top and bottom caps
  displayFillRect(hourglassCenterX - kHourglassHalfWidth, hourglassTop, 2 * kHourglassHalfWidth, kOutlineThick, TFT_WHITE);
  displayFillRect(hourglassCenterX - kHourglassHalfWidth, hourglassBottom - kOutlineThick, 2 * kHourglassHalfWidth, kOutlineThick, TFT_WHITE);
}

// The outermost row/column of this panel flickers/shows noise near the
// physical edge of the LCD. A thick white frame around the top/side edges
// of the hourglass area hides it (the bottom edge is already framed by
// the button row's own borders, so it's left alone). Redrawn after every
// full clear of the top area, since those clears paint right over it.
constexpr int16_t kEdgeBorderThick = 3;

void drawTopEdgeBorder() {
  int16_t w = displayWidth();
  displayFillRect(0, 0, w, kEdgeBorderThick, TFT_WHITE);                          // top
  displayFillRect(0, 0, kEdgeBorderThick, buttonY, TFT_WHITE);                    // left
  displayFillRect(w - kEdgeBorderThick, 0, kEdgeBorderThick, buttonY, TFT_WHITE); // right
}

// Tracks the last fraction drawn, so the sand-particle animation can
// compute what color (sand or empty) belongs at a given row without
// redoing a full redraw.
float currentRemainingFraction = 1.0f;

// Each chamber's fillable pixel range stops at the clock box, not at the
// neck point itself - the box sits centered on the neck and is wider
// than the pinched-in chamber there, so anything drawn past its edges
// would paint straight over the box. Rescaling the fraction against this
// shorter range (instead of the full neck-to-cap distance, then clamping)
// also matters for timing: with a plain clamp, the visible pile hit the
// clamp boundary well before the countdown actually finished, making the
// top chamber look empty - and the sand particles kept "falling" there -
// while real time was still left.
int16_t topSandRowAt(float remainingFraction) {
  int16_t top = hourglassTop + kOutlineThick;
  int16_t bottom = clockBoxTop;
  int16_t sandTop = bottom - (int16_t)(remainingFraction * (bottom - top));
  if (sandTop < top) return top;
  if (sandTop > bottom) return bottom;
  return sandTop;
}

int16_t bottomSandRowAt(float remainingFraction) {
  float elapsedFraction = 1.0f - remainingFraction;
  int16_t top = clockBoxBottom;
  int16_t bottom = hourglassBottom - kOutlineThick;
  int16_t sandLevel = bottom - (int16_t)(elapsedFraction * (bottom - top));
  if (sandLevel < top) return top;
  if (sandLevel > bottom) return bottom;
  return sandLevel;
}

uint16_t expectedChamberColor(int16_t y) {
  if (y < clockBoxTop) {
    return (y >= topSandRowAt(currentRemainingFraction)) ? TFT_YELLOW : TFT_BLACK;
  }
  return (y >= bottomSandRowAt(currentRemainingFraction)) ? TFT_YELLOW : TFT_BLACK;
}

int16_t lastSandTop = 0;   // top chamber's last-drawn sand-surface row
int16_t lastSandLevel = 0; // bottom chamber's last-drawn sand-surface row

void fillTopChamberRow(int16_t y, uint16_t color) {
  int16_t hw = halfWidthAtRow(y, neckY, hourglassTop, kHourglassHalfWidth - kOutlineThick - 1);
  if (hw > 0) displayFillRect(hourglassCenterX - hw, y, 2 * hw, 1, color);
}

void fillBottomChamberRow(int16_t y, uint16_t color) {
  int16_t hw = halfWidthAtRow(y, neckY, hourglassBottom, kHourglassHalfWidth - kOutlineThick - 1);
  if (hw > 0) displayFillRect(hourglassCenterX - hw, y, 2 * hw, 1, color);
}

// Full redraw of both chambers - only needed when (re)starting a timer.
void drawSandFull(float remainingFraction) {
  currentRemainingFraction = remainingFraction;

  int16_t sandTop = topSandRowAt(remainingFraction);
  for (int16_t y = hourglassTop + kOutlineThick; y < clockBoxTop; y++) {
    fillTopChamberRow(y, (y >= sandTop) ? TFT_YELLOW : TFT_BLACK);
  }

  int16_t sandLevel = bottomSandRowAt(remainingFraction);
  for (int16_t y = clockBoxBottom; y < hourglassBottom - kOutlineThick; y++) {
    fillBottomChamberRow(y, (y >= sandLevel) ? TFT_YELLOW : TFT_BLACK);
  }

  lastSandTop = sandTop;
  lastSandLevel = sandLevel;
}

// Incremental update, called every tick: only repaints the rows whose
// fill state actually changed since the last call (the sand surface
// usually moves less than a full pixel row per second at longer
// durations), instead of redrawing the whole chamber every tick. This is
// what keeps the tick redraw from flickering the way a full clear+refill
// did.
void drawSand(float remainingFraction) {
  currentRemainingFraction = remainingFraction;

  int16_t sandTop = topSandRowAt(remainingFraction);
  if (sandTop > lastSandTop) {
    for (int16_t y = lastSandTop; y < sandTop; y++) fillTopChamberRow(y, TFT_BLACK);
  } else if (sandTop < lastSandTop) {
    for (int16_t y = sandTop; y < lastSandTop; y++) fillTopChamberRow(y, TFT_YELLOW);
  }
  lastSandTop = sandTop;

  int16_t sandLevel = bottomSandRowAt(remainingFraction);
  if (sandLevel < lastSandLevel) {
    for (int16_t y = sandLevel; y < lastSandLevel; y++) fillBottomChamberRow(y, TFT_YELLOW);
  } else if (sandLevel > lastSandLevel) {
    for (int16_t y = lastSandLevel; y < sandLevel; y++) fillBottomChamberRow(y, TFT_BLACK);
  }
  lastSandLevel = sandLevel;
}

// ---- Falling sand particles ----
// A handful of small dots drift through the narrow gaps just above and
// below the clock box, giving a continuous "sand flowing" impression
// without simulating the whole sand mass. Purely decorative - doesn't
// affect the actual countdown.
namespace sand_particles {
constexpr uint8_t kCount = 4;
constexpr int16_t kZoneLen = 12; // pixels each side of the clock box
constexpr unsigned long kIntervalMs = 150;
constexpr int16_t kParticleW = 4;
constexpr int16_t kParticleH = 3;

int16_t pos[kCount]; // each cycles through [0, 2*kZoneLen)
unsigned long lastMs = 0;

int16_t yAt(int16_t p) {
  if (p < kZoneLen) {
    // Shifted up by (kParticleH - 1) so the particle's bottom edge - not
    // just its top-left origin - stops right at the clock box's border,
    // regardless of particle size.
    return (clockBoxTop - kZoneLen - (kParticleH - 1)) + p; // above the box, falling toward it
  }
  return clockBoxBottom + (p - kZoneLen); // below the box, falling away from it
}

void init() {
  for (uint8_t i = 0; i < kCount; i++) {
    pos[i] = (int16_t)((uint32_t)i * (2 * kZoneLen) / kCount); // stagger starting points
  }
}

void update() {
  if (!running || finished || paused) return;
  unsigned long now = millis();
  if (now - lastMs < kIntervalMs) return;
  lastMs = now;

  for (uint8_t i = 0; i < kCount; i++) {
    int16_t oldY = yAt(pos[i]);
    displayFillRect(hourglassCenterX - kParticleW / 2, oldY, kParticleW, kParticleH, expectedChamberColor(oldY));
    pos[i] = (pos[i] + 1) % (2 * kZoneLen);
    int16_t newY = yAt(pos[i]);
    // Above the box (top zone), only show a grain where the top chamber
    // genuinely still has sand at that row - the zone right next to the
    // box is the last part of the pile to drain, so late in the
    // countdown much of it is already empty, and forcing yellow there
    // looked like sand falling out of nothing. Below the box, always
    // show it: those grains represent sand still in transit before it
    // settles, which reads correctly even before the bulk fill has
    // caught up to that exact row.
    uint16_t color = (pos[i] < kZoneLen) ? expectedChamberColor(newY) : TFT_YELLOW;
    displayFillRect(hourglassCenterX - kParticleW / 2, newY, kParticleW, kParticleH, color);
  }
}
} // namespace sand_particles

// Draws the clock box border and the colon once - these never change
// after a timer starts, so redrawing them every tick was pure flicker
// (a full-box black fill, every second, right in the middle of the
// screen). Called once from startTimer().
void drawClockFrame() {
  int16_t boxX = hourglassCenterX - kClockBoxW / 2;
  displayFillRect(boxX, clockBoxTop, kClockBoxW, kClockBoxH, TFT_BLACK);
  displayDrawRect(boxX, clockBoxTop, kClockBoxW, kClockBoxH, TFT_WHITE);

  int16_t digitY = clockBoxTop + (kClockBoxH - seven_seg::kDigitH) / 2;
  int16_t colonX = hourglassCenterX - kClockContentW / 2 + kClockNumW + kClockGap;
  seven_seg::drawColon(colonX, digitY, TFT_WHITE);
}

// Redraws only the minute/second digits that actually changed since the
// last call - minutes only ticks over once a minute, seconds every tick.
// drawNumber() already clears just its own digit-width area first, so
// this never touches the box border or the colon.
void drawClockDigits() {
  uint16_t mins = remainingSeconds / 60;
  uint16_t secs = remainingSeconds % 60;

  int16_t digitY = clockBoxTop + (kClockBoxH - seven_seg::kDigitH) / 2;
  int16_t minsX = hourglassCenterX - kClockContentW / 2;
  int16_t secsX = minsX + kClockNumW + kClockGap + seven_seg::kThick + kClockGap;

  if (mins != lastDrawnMinutes) {
    seven_seg::drawNumber(minsX, digitY, mins, TFT_WHITE, TFT_BLACK, true);
    lastDrawnMinutes = mins;
  }
  if (secs != lastDrawnSeconds) {
    seven_seg::drawNumber(secsX, digitY, secs, TFT_WHITE, TFT_BLACK, true);
    lastDrawnSeconds = secs;
  }
}

void drawButtons() {
  for (int8_t i = 0; i < kButtonCount; i++) {
    int16_t bx = i * buttonW;
    uint16_t borderColor = (i == selectedButton) ? TFT_YELLOW : TFT_WHITE;
    displayFillRect(bx, buttonY, buttonW, kButtonAreaH, TFT_BLACK);
    // Draw the label first: its background-clear spans the full button
    // width, which would otherwise erase part of the border if drawn
    // after it. Drawing the border last keeps the outline unbroken.
    int16_t ly = buttonY + (kButtonAreaH - seven_seg::kDigitH) / 2;
    seven_seg::drawNumberInkCentered(bx, ly, buttonW, kDurationLabel[i], TFT_WHITE, TFT_BLACK);
    displayDrawRect(bx, buttonY, buttonW, kButtonAreaH, borderColor);
    if (i == selectedButton) {
      displayDrawRect(bx + 2, buttonY + 2, buttonW - 4, kButtonAreaH - 4, borderColor);
    }
  }
}

void startTimer(int8_t index) {
  selectedButton = index;
  totalSeconds = kDurationsSec[index];
  remainingSeconds = totalSeconds;
  running = true;
  finished = false;
  paused = false;
  lastTickMs = millis();
  lastDrawnMinutes = -1;
  lastDrawnSeconds = -1;
  displayFillRect(0, 0, displayWidth(), buttonY, TFT_BLACK);
  drawTopEdgeBorder();
  drawHourglassOutline();
  drawSandFull(1.0f);
  drawClockFrame();
  drawClockDigits();
  drawButtons();
  sand_particles::init();
}

void showFinished() {
  finished = true;
  running = false;
  displayFillRect(0, 0, displayWidth(), buttonY, TFT_RED);
  drawTopEdgeBorder();
}

void setup() {
  Serial.begin(9600);
  displayInit();

  buttonW = displayWidth() / kButtonCount;
  buttonY = displayHeight() - kButtonAreaH;
  hourglassBottom = buttonY - 20;
  hourglassCenterX = displayWidth() / 2;
  neckY = (hourglassTop + hourglassBottom) / 2;
  clockBoxTop = neckY - kClockBoxH / 2;
  clockBoxBottom = clockBoxTop + kClockBoxH;

  displayFillRect(0, 0, displayWidth(), displayHeight(), TFT_BLACK);
  drawTopEdgeBorder();
  drawButtons();
}

void loop() {
  TSPoint p = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);

  if (p.z >= MINPRESSURE && p.z <= MAXPRESSURE) {
    int16_t x = map(p.x, TS_X_LEFT, TS_X_RIGHT, 0, displayWidth());
    int16_t y = map(p.y, TS_Y_TOP, TS_Y_BOTTOM, 0, displayHeight());
    if (y >= buttonY) {
      int8_t index = x / buttonW;
      if (index >= 0 && index < kButtonCount) {
        startTimer(index);
        delay(200); // crude debounce
      }
    } else if (running && !finished) {
      unsigned long now = millis();
      if (now - lastPauseTouchMs > 400) { // debounce
        paused = !paused;
        lastPauseTouchMs = now;
        if (!paused) {
          lastTickMs = now; // avoid a burst of ticks after resuming
        }
      }
    }
  }

  if (running && !finished && !paused) {
    unsigned long now = millis();
    if (now - lastTickMs >= 1000) {
      lastTickMs += 1000;
      if (remainingSeconds > 0) {
        remainingSeconds--;
      }
      float remainingFraction = (float)remainingSeconds / (float)totalSeconds;
      drawSand(remainingFraction);
      drawClockDigits();
      if (remainingSeconds == 0) {
        showFinished();
      }
    }
  }

  sand_particles::update();
}
