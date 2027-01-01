// Robot-style vacuum cleaner game, portrait.
//
// Touch the floor (tap or drag) and the vacuum drives there, sucking up the
// dust it passes over. Moving uses battery and dust fills the bin. Parked on
// the dock it recharges and the dock sucks the bin empty into its dust box.
// When that box is full a person appears: touches now steer the person, who
// has to fetch the box from the dock, tip it into the trash can and put it
// back.

#include "display.h"
#include <TouchScreen.h>
#include <avr/pgmspace.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define YP A1
#define XM A2
#define YM 7
#define XP 6

#define TS_X_LEFT 200
#define TS_X_RIGHT 915
#define TS_Y_TOP 953
#define TS_Y_BOTTOM 197

#define MINPRESSURE 10
#define MAXPRESSURE 4000

TouchScreen ts(XP, YP, XM, YM, 300);

constexpr int16_t kBorder = 3;  // masks the panel's edge flicker
constexpr int16_t kFloorTop = 44;
constexpr int16_t kR = 13;  // vacuum radius
constexpr int16_t kDockSize = 46;
constexpr int16_t kDockLeft = 3, kDockTop = 320 - 3 - kDockSize;
constexpr int16_t kHomeX = kDockLeft + kDockSize / 2, kHomeY = kDockTop + kDockSize / 2;
constexpr int16_t kTrashLeft = 240 - 3 - kDockSize, kTrashTop = kDockTop;
// The vacuum's center may not be both right of and below these.
constexpr int16_t kLimitX = kTrashLeft - kR - 1, kLimitY = kTrashTop - kR - 1;
constexpr uint16_t kFloor = 0xEF5B, kDirt = 0x6A45;

constexpr uint8_t kDustCount = 90;
constexpr uint8_t kBinSize = 60;
constexpr uint8_t kBoxSize = 60;  // the dock's dust box
constexpr uint8_t kPerTick = 3;   // specks the dock sucks out at a time
constexpr int16_t kBatteryFull = 4800;  // pixels of driving
constexpr int16_t kStep = 3;
constexpr int16_t kManW = 16, kManH = 26;

struct Speck {
  uint8_t x;  // 0 = already sucked up
  uint8_t y;  // (screen y - kFloorTop), halved
};
Speck dust[kDustCount];
uint8_t dustLeft, bin, box;

// The person who empties the dock's box.
enum ManState : uint8_t { MAN_AWAY, MAN_FETCH, MAN_TO_TRASH, MAN_RETURN };
ManState man = MAN_AWAY;
int16_t manX, manY, manTargetX, manTargetY;
int16_t battery;
int16_t vacX, vacY, targetX, targetY;
int8_t halfWidth[kR + 1];  // of the round body, per row from the center
unsigned long lastServiceMs, lastStepMs;  // charging, driving

// ---- 5x7 font: A-Z then 0-9. ----
const uint8_t kGlyphs[][7] PROGMEM = {
    {14,17,17,31,17,17,17},  // A
    {30,17,17,30,17,17,30},  // B
    {15,16,16,16,16,16,15},  // C
    {30,17,17,17,17,17,30},  // D
    {31,16,16,30,16,16,31},  // E
    {31,16,16,30,16,16,16},  // F
    {15,16,16,23,17,17,15},  // G
    {17,17,17,31,17,17,17},  // H
    {31,4,4,4,4,4,31},  // I
    {7,2,2,2,2,18,12},  // J
    {17,18,20,24,20,18,17},  // K
    {16,16,16,16,16,16,31},  // L
    {17,27,21,17,17,17,17},  // M
    {17,25,21,19,17,17,17},  // N
    {14,17,17,17,17,17,14},  // O
    {30,17,17,30,16,16,16},  // P
    {14,17,17,17,21,18,13},  // Q
    {30,17,17,30,20,18,17},  // R
    {15,16,16,14,1,1,30},  // S
    {31,4,4,4,4,4,4},  // T
    {17,17,17,17,17,17,14},  // U
    {17,17,17,17,17,10,4},  // V
    {17,17,17,21,21,27,17},  // W
    {17,17,10,4,10,17,17},  // X
    {17,17,10,4,4,4,4},  // Y
    {31,1,2,4,8,16,31},  // Z
    {14,17,19,21,25,17,14},  // 0
    {4,12,4,4,4,4,14},  // 1
    {14,17,1,2,4,8,31},  // 2
    {14,17,1,6,1,17,14},  // 3
    {2,6,10,18,31,2,2},  // 4
    {31,16,30,1,1,17,14},  // 5
    {6,8,16,30,17,17,14},  // 6
    {31,1,2,4,8,8,8},  // 7
    {14,17,17,14,17,17,14},  // 8
    {14,17,17,15,1,2,12},  // 9
};

void drawText(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color) {
  for (; *s; s++, x += 6 * scale) {
    int8_t g = -1;
    if (*s >= 'A' && *s <= 'Z') g = *s - 'A';
    else if (*s >= '0' && *s <= '9') g = 26 + *s - '0';
    if (g < 0) continue;  // space
    for (uint8_t row = 0; row < 7; row++) {
      uint8_t bits = pgm_read_byte(&kGlyphs[g][row]);
      for (uint8_t col = 0; col < 5; col++) {
        if (bits & (0x10 >> col)) {
          displayFillRect(x + col * scale, y + row * scale, scale, scale, color);
        }
      }
    }
  }
}

// ---- Floor ----
int16_t speckX(uint8_t i) { return dust[i].x; }
int16_t speckY(uint8_t i) { return kFloorTop + 2 * dust[i].y; }

void drawSpeck(uint8_t i) { displayFillRect(speckX(i) - 1, speckY(i) - 1, 3, 3, kDirt); }

bool underVacuum(int16_t x, int16_t y) {
  int32_t dx = x - vacX, dy = y - vacY;
  return dx * dx + dy * dy <= (int32_t)kR * kR;
}

void drawTrashCan() {
  displayFillRect(kTrashLeft + 6, kTrashTop + 12, 34, 33, TFT_DARKGREEN);
  displayFillRect(kTrashLeft + 2, kTrashTop + 5, 42, 6, TFT_DARKGREY);  // lid
  displayFillRect(kTrashLeft + 17, kTrashTop + 1, 12, 4, TFT_DARKGREY);
  for (uint8_t i = 0; i < 3; i++) {
    displayFillRect(kTrashLeft + 13 + 9 * i, kTrashTop + 17, 3, 23, TFT_BLACK);
  }
}

// How full the dock's dust box is, as a bar on the dock's left side. The bar
// is hollow while the box has been taken out.
void drawBoxLevel() {
  if (man == MAN_TO_TRASH || man == MAN_RETURN) {
    displayFillRect(kDockLeft + 3, kDockTop + 4, 5, 38, TFT_BLACK);
    return;
  }
  int16_t h = (int32_t)box * 38 / kBoxSize;
  displayFillRect(kDockLeft + 3, kDockTop + 4, 5, 38 - h, TFT_WHITE);
  displayFillRect(kDockLeft + 3, kDockTop + 42 - h, 5, h, box < kBoxSize ? kDirt : TFT_RED);
}

// Dock base with a lightning bolt.
void drawDock() {
  displayFillRect(kDockLeft, kDockTop, kDockSize, kDockSize, TFT_DARKGREY);
  displayDrawRect(kDockLeft, kDockTop, kDockSize, kDockSize, TFT_BLACK);
  displayFillRect(kHomeX, kHomeY - 12, 6, 12, TFT_YELLOW);
  displayFillRect(kHomeX - 6, kHomeY - 2, 12, 4, TFT_YELLOW);
  displayFillRect(kHomeX - 6, kHomeY, 6, 12, TFT_YELLOW);
  drawBoxLevel();
}

void drawVacuum() {
  displayFillCircle(vacX, vacY, kR, TFT_BLUE);
  displayFillCircle(vacX, vacY, 8, TFT_WHITE);
  uint16_t light = battery > kBatteryFull / 2   ? TFT_GREEN
                   : battery > kBatteryFull / 5 ? TFT_YELLOW
                                                : TFT_RED;
  displayFillCircle(vacX, vacY, 4, light);
}

// Restores the floor where the vacuum was but no longer is. Only those
// slivers are repainted, which keeps the moving body from flickering.
void eraseTrail(int16_t oldX, int16_t oldY) {
  for (int16_t y = oldY - kR; y <= oldY + kR; y++) {
    int16_t a = oldX - halfWidth[abs(y - oldY)];
    int16_t b = oldX + halfWidth[abs(y - oldY)] + 1;
    int16_t na = b, nb = b;  // new span on this row, if any
    if (abs(y - vacY) <= kR) {
      na = vacX - halfWidth[abs(y - vacY)];
      nb = vacX + halfWidth[abs(y - vacY)] + 1;
    }
    bool docky = y >= kDockTop && y < kDockTop + kDockSize;
    for (int16_t x = a; x < b;) {
      if (x >= na && x < nb) {
        x = nb;
        continue;
      }
      // One run of the same background color.
      bool onDock = docky && x < kDockLeft + kDockSize;
      int16_t end = (x < na && na < b) ? na : b;
      if (onDock && end > kDockLeft + kDockSize) end = kDockLeft + kDockSize;
      displayFillRect(x, y, end - x, 1, onDock ? TFT_DARKGREY : kFloor);
      x = end;
    }
  }
  for (uint8_t i = 0; i < kDustCount; i++) {
    if (dust[i].x && abs(speckX(i) - oldX) <= kR + 1 && abs(speckY(i) - oldY) <= kR + 1 &&
        !underVacuum(speckX(i), speckY(i))) {
      drawSpeck(i);
    }
  }
}

// ---- Status bar ----
void drawGauge(int16_t y, const char *label, int16_t value, int16_t full, uint16_t color) {
  drawText(8, y, label, 2, TFT_WHITE);
  int16_t w = (int32_t)value * 100 / full;
  displayFillRect(48, y, w, 13, color);
  displayFillRect(48 + w, y, 100 - w, 13, TFT_DARKGREY);
}

void drawBattery() {
  drawGauge(7, "BAT", battery, kBatteryFull,
            battery > kBatteryFull / 5 ? TFT_GREEN : TFT_RED);
}

void drawBin() {
  drawGauge(25, "BIN", bin, kBinSize, bin < kBinSize ? TFT_YELLOW : TFT_RED);
}

void showMessage(const char *s, uint16_t color) {
  static const char *shown = nullptr;
  if (s == shown) return;  // avoid repainting every frame
  shown = s;
  displayFillRect(152, kBorder, 240 - kBorder - 152, kFloorTop - kBorder, TFT_BLACK);
  drawText(157, 19, s, 1, color);
}

// ---- Game ----
void scatterDust() {
  for (uint8_t i = 0; i < kDustCount; i++) {
    int16_t x, y;
    do {
      x = random(8, 232);
      y = random(kFloorTop + 6, 312);
    } while ((x < kDockLeft + kDockSize + 6 && y > kDockTop - 6) ||
             (x > kTrashLeft - 6 && y > kTrashTop - 6) || underVacuum(x, y));
    dust[i] = {(uint8_t)x, (uint8_t)((y - kFloorTop) / 2)};
    drawSpeck(i);
  }
  dustLeft = kDustCount;
}

bool docked() { return abs(vacX - kHomeX) <= 2 && abs(vacY - kHomeY) <= 2; }

void suck() {
  bool got = false;
  for (uint8_t i = 0; i < kDustCount && bin < kBinSize; i++) {
    if (!dust[i].x || !underVacuum(speckX(i), speckY(i))) continue;
    dust[i].x = 0;
    dustLeft--;
    bin++;
    got = true;
  }
  if (got) {
    drawVacuum();  // covers the specks just taken
    drawBin();
  }
}

bool overlaps(int16_t x, int16_t y, int16_t w, int16_t h, int16_t left, int16_t top,
              int16_t width, int16_t height) {
  return x < left + width && left < x + w && y < top + height && top < y + h;
}

// Redraws whatever belongs in a rectangle that the person walked across.
void restoreRect(int16_t x, int16_t y, int16_t w, int16_t h) {
  displayFillRect(x, y, w, h, kFloor);
  for (uint8_t i = 0; i < kDustCount; i++) {
    if (dust[i].x && overlaps(x, y, w, h, speckX(i) - 1, speckY(i) - 1, 3, 3)) drawSpeck(i);
  }
  if (overlaps(x, y, w, h, kDockLeft, kDockTop, kDockSize, kDockSize)) drawDock();
  if (overlaps(x, y, w, h, kTrashLeft, kTrashTop, kDockSize, kDockSize)) drawTrashCan();
  if (overlaps(x, y, w, h, vacX - kR, vacY - kR, 2 * kR + 1, 2 * kR + 1)) drawVacuum();
}

// ---- The person who empties the bin ----
void drawMan(int16_t x, int16_t y, bool stride, bool carrying) {
  displayFillCircle(x + 5, y + 4, 4, 0xFDB8);                    // head
  displayFillRect(x + 2, y + 9, 7, 10, TFT_RED);                 // shirt
  displayFillRect(x + (stride ? 0 : 2), y + 19, 3, 7, TFT_BLUE);  // legs
  displayFillRect(x + (stride ? 8 : 6), y + 19, 3, 7, TFT_BLUE);
  if (carrying) {  // the dust bin
    displayFillRect(x + 8, y + 10, 8, 9, TFT_DARKGREY);
    displayFillRect(x + 10, y + 13, 4, 4, kDirt);
  }
}

void callMan() {
  man = MAN_FETCH;
  manX = manTargetX = 240 - kBorder - kManW - 10;
  manY = manTargetY = 150;
  drawMan(manX, manY, false, false);
}

void tipIntoCan() {
  int16_t bx = kTrashLeft + 14, by = kTrashTop - 14;
  displayFillRect(bx, by, 18, 9, TFT_DARKGREY);
  for (int16_t t = 0; t < 12; t += 2) {
    displayFillRect(bx + 3, by + 9 + t, 3, 3, kDirt);
    displayFillRect(bx + 11, by + 10 + t, 3, 3, kDirt);
    delay(80);
  }
  restoreRect(bx, by, 18, 26);
}

// One step of the person toward the touched point, and whatever they reach.
void walkMan() {
  static uint8_t frame = 0;
  if (manX != manTargetX || manY != manTargetY) {
    restoreRect(manX, manY, kManW, kManH);
    manX += constrain(manTargetX - manX, -4, 4);
    manY += constrain(manTargetY - manY, -4, 4);
    frame++;
    drawMan(manX, manY, frame & 4, man == MAN_TO_TRASH || man == MAN_RETURN);
  }
  bool atDock = overlaps(manX, manY, kManW, kManH, kDockLeft, kDockTop - 4, kDockSize + 4, kDockSize);
  bool atCan = overlaps(manX, manY, kManW, kManH, kTrashLeft - 4, kTrashTop - 4, kDockSize, kDockSize);

  if (man == MAN_FETCH && atDock) {
    man = MAN_TO_TRASH;
    drawBoxLevel();
    drawMan(manX, manY, false, true);
  } else if (man == MAN_TO_TRASH && atCan) {
    man = MAN_RETURN;
    restoreRect(manX, manY, kManW, kManH);
    drawMan(manX, manY, false, false);
    tipIntoCan();
    box = 0;
    drawMan(manX, manY, false, true);  // now holding the empty box
  } else if (man == MAN_RETURN && atDock) {
    man = MAN_AWAY;
    drawDock();
    restoreRect(manX, manY, kManW, kManH);
    targetX = vacX;
    targetY = vacY;
  }
}

void readTarget() {
  TSPoint p = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);
  if (p.z < MINPRESSURE || p.z > MAXPRESSURE) return;
  int16_t x = map(p.x, TS_X_LEFT, TS_X_RIGHT, 0, 240);
  int16_t y = map(p.y, TS_Y_TOP, TS_Y_BOTTOM, 0, 320);
  if (y < kFloorTop) return;
  if (man != MAN_AWAY) {
    manTargetX = constrain(x - kManW / 2, kBorder, 240 - kBorder - kManW);
    manTargetY = constrain(y - kManH / 2, kFloorTop, 320 - kBorder - kManH);
    return;
  }
  if (x < kDockLeft + kDockSize + 10 && y > kDockTop - 10) {  // near the dock: park
    x = kHomeX;
    y = kHomeY;
  }
  targetX = constrain(x, kBorder + kR, 240 - kBorder - kR - 1);
  targetY = constrain(y, kFloorTop + kR, 320 - kBorder - kR - 1);
  if (targetX > kLimitX && targetY > kLimitY) targetY = kLimitY;
}

void drive() {
  int16_t dx = targetX - vacX, dy = targetY - vacY;
  if (dx == 0 && dy == 0) return;
  // A flat battery still crawls, so the vacuum can always get home.
  int16_t step = battery > 0 ? kStep : 1;
  int16_t oldX = vacX, oldY = vacY;
  float d = sqrt((float)dx * dx + (float)dy * dy);
  if (d <= step) {
    vacX = targetX;
    vacY = targetY;
  } else {
    vacX += lround(dx * step / d);
    vacY += lround(dy * step / d);
  }
  // Slide along the trash can instead of driving into it.
  if (vacX > kLimitX && vacY > kLimitY) {
    if (vacY - kLimitY <= vacX - kLimitX) {
      vacY = kLimitY;
      vacX = max((int16_t)(oldX - step), targetX);
    } else {
      vacX = kLimitX;
      vacY = max((int16_t)(oldY - step), targetY);
    }
  }
  if (battery > 0) {
    battery = max(0, battery - step);
    if (battery % 48 < kStep) drawBattery();
  }
  eraseTrail(oldX, oldY);
  // Bring back the dock's artwork as the vacuum uncovers it.
  if (oldX - kR < kDockLeft + kDockSize && oldY + kR >= kDockTop) drawDock();
  drawVacuum();
  if (battery > 0) suck();  // no power, no suction
}

// On the dock the battery fills and the bin is sucked into the dock's box.
void service() {
  if (millis() - lastServiceMs < 60) return;
  lastServiceMs = millis();
  if (battery < kBatteryFull) {
    battery = min(kBatteryFull, battery + 80);
    drawBattery();
    drawVacuum();
  }
  uint8_t n = min(min(bin, kPerTick), (uint8_t)(kBoxSize - box));
  if (!n) return;
  bin -= n;
  box += n;
  drawBin();
  drawBoxLevel();
  // A speck flies out of the vacuum into the dock's corner.
  for (int8_t t = 0; t <= 4; t += 2) {
    int16_t x = kHomeX - t * 4, y = kHomeY + t * 4;
    displayFillRect(x - 1, y - 1, 3, 3, kDirt);
    delay(6);
    displayFillRect(x - 1, y - 1, 3, 3, TFT_DARKGREY);
    drawVacuum();
  }
}

void setup() {
  displayInit();
  randomSeed(analogRead(A5));
  for (int8_t dy = 0; dy <= kR; dy++) halfWidth[dy] = sqrt((float)kR * kR - (float)dy * dy);

  displayFillRect(0, 0, 240, 320, TFT_BLACK);
  displayFillRect(0, 0, 240, kBorder, TFT_WHITE);
  displayFillRect(0, 320 - kBorder, 240, kBorder, TFT_WHITE);
  displayFillRect(0, 0, kBorder, 320, TFT_WHITE);
  displayFillRect(240 - kBorder, 0, kBorder, 320, TFT_WHITE);
  displayFillRect(kBorder, kFloorTop, 240 - 2 * kBorder, 320 - kBorder - kFloorTop, kFloor);

  vacX = targetX = kHomeX;
  vacY = targetY = kHomeY;
  battery = kBatteryFull;
  bin = 0;
  box = 0;
  drawDock();
  drawTrashCan();
  drawVacuum();
  scatterDust();
  drawBattery();
  drawBin();
}

void loop() {
  if (millis() - lastStepMs < 20) return;
  lastStepMs = millis();

  readTarget();

  if (man != MAN_AWAY) {
    walkMan();
    if (man == MAN_FETCH) showMessage("MAN TO DOCK", TFT_RED);
    else if (man == MAN_TO_TRASH) showMessage("TO TRASH CAN", TFT_YELLOW);
    else if (man == MAN_RETURN) showMessage("BACK TO DOCK", TFT_CYAN);
    return;
  }
  drive();

  if (docked()) {
    service();
    if (box == kBoxSize) {
      callMan();
      return;
    }
    if (bin > 0) showMessage("EMPTYING", TFT_YELLOW);
    else if (battery < kBatteryFull) showMessage("CHARGING", TFT_GREEN);
    else showMessage("READY", TFT_WHITE);
    if (dustLeft == 0 && bin == 0 && battery == kBatteryFull) {
      showMessage("ALL CLEAN", TFT_CYAN);
      delay(3000);
      scatterDust();
    }
  } else if (battery == 0) {
    showMessage("NO BATTERY", TFT_RED);
  } else if (bin == kBinSize) {
    showMessage("BIN FULL", TFT_RED);
  } else if (dustLeft == 0) {
    showMessage("GO HOME", TFT_CYAN);
  } else {
    showMessage("CLEANING", TFT_WHITE);
  }
}
