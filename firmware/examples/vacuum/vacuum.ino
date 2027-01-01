// Robot-style vacuum cleaner game, portrait.
//
// Touch the floor (tap or drag) and the vacuum drives there, sucking up the
// dust it passes over. The battery lasts 45 seconds off the dock, and
// dust fills the bin. Parked on
// the dock it recharges and the dock sucks the bin empty into its dust box.
// When that box is full a person appears: touches now steer the person, who
// has to fetch the box from the dock, tip it into the trash can and put it
// back.
//
// Clearing the floor and recharging advances a level: furniture gets in the
// way from level 2, and from level 4 a cat wanders about shedding dust. It
// also chases the vacuum, and drains the battery while biting it. A flat
// battery restarts the level. Bumping furniture costs charge: green a little,
// yellow more, red a lot.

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
// Battery charge is counted in tenths of a second away from the dock.
constexpr int16_t kBatteryFull = 450;  // 45 seconds
constexpr int16_t kStep = 3;
constexpr int16_t kDustClear = 18;  // no dust this close to furniture
constexpr int16_t kManW = 16, kManH = 26;

struct Speck {
  uint8_t x;  // 0 = already sucked up
  uint8_t y;  // (screen y - kFloorTop), halved
};
Speck dust[kDustCount];
uint8_t dustLeft, bin, box;
uint8_t boxAtStart;  // what the dock's box held when the level began

// The person who empties the dock's box.
enum ManState : uint8_t { MAN_AWAY, MAN_FETCH, MAN_TO_TRASH, MAN_RETURN };
ManState man = MAN_AWAY;
int16_t manX, manY, manTargetX, manTargetY;
int16_t battery;
int16_t vacX, vacY, targetX, targetY;
int8_t halfWidth[kR + 1];  // of the round body, per row from the center
unsigned long lastServiceMs, lastStepMs;  // charging, driving

// ---- Levels ----
struct Level {
  uint8_t dust;
  uint8_t furniture;  // how many of kFurniture are placed
  bool cat;
};
const Level kLevels[] = {
    {50, 0, false}, {60, 3, false}, {70, 5, false}, {70, 3, true}, {80, 5, true},
};
constexpr uint8_t kLevelCount = sizeof(kLevels) / sizeof(kLevels[0]);
uint8_t level = 0;  // index; the last level repeats

// Gaps between pieces and to the walls are wider than the vacuum.
struct Box {
  uint8_t x;
  int16_t y;
  uint8_t w, h;
  uint16_t color;
};
// The color tells how much a bump costs.
const Box kFurniture[] = {
    {50, 90, 40, 30, TFT_YELLOW}, {160, 80, 30, 30, TFT_GREEN}, {95, 165, 55, 26, TFT_RED},
    {36, 214, 28, 28, TFT_GREEN}, {180, 210, 26, 26, TFT_RED},
};
unsigned long bumpShownUntil;
const char *bumpText;

constexpr int16_t kCatW = 16, kCatH = 14;
constexpr uint8_t kCatDrops = 15;  // specks shed per level
int16_t catX, catY, catTargetX, catTargetY;
uint8_t catDrops;
unsigned long catCalmUntil;  // no chasing or biting before this

// ---- 5x7 font: A-Z, 0-9, then %. ----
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
    {25,26,2,4,8,11,19},  // %
};

void drawText(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color) {
  for (; *s; s++, x += 6 * scale) {
    int8_t g = -1;
    if (*s >= 'A' && *s <= 'Z') g = *s - 'A';
    else if (*s >= '0' && *s <= '9') g = 26 + *s - '0';
    else if (*s == '%') g = 36;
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

void drawFurniture(uint8_t i) {
  const Box &b = kFurniture[i];
  displayFillRect(b.x, b.y, b.w, b.h, b.color);
  displayDrawRect(b.x, b.y, b.w, b.h, TFT_BLACK);
  displayDrawRect(b.x + 4, b.y + 4, b.w - 8, b.h - 8, TFT_BLACK);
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
  displayFillRect(152, 16, 240 - kBorder - 152, kFloorTop - 16, TFT_BLACK);
  drawText(157, 23, s, 1, color);
}

// ---- Game ----
// The piece of furniture within `margin` of (x, y), or -1.
int8_t furnitureAt(int16_t x, int16_t y, int16_t margin) {
  for (uint8_t i = 0; i < kLevels[level].furniture; i++) {
    const Box &b = kFurniture[i];
    if (x >= b.x - margin && x < b.x + b.w + margin && y >= b.y - margin &&
        y < b.y + b.h + margin) {
      return i;
    }
  }
  return -1;
}

// Where the vacuum's center may not go.
bool blocked(int16_t x, int16_t y) {
  return (x > kLimitX && y > kLimitY) || furnitureAt(x, y, kR) >= 0;
}

bool dustAllowed(int16_t x, int16_t y) {
  if (x < 8 || x >= 232 || y < kFloorTop + 6 || y >= 312) return false;
  if (x < kDockLeft + kDockSize + 6 && y > kDockTop - 6) return false;
  if (x > kTrashLeft - 6 && y > kTrashTop - 6) return false;
  // Kept well clear of furniture, so cleaning never calls for brushing it.
  return furnitureAt(x, y, kDustClear) < 0 && !underVacuum(x, y);
}

void scatterDust() {
  dustLeft = kLevels[level].dust;
  for (uint8_t i = 0; i < kDustCount; i++) {
    dust[i].x = 0;
    if (i >= dustLeft) continue;
    int16_t x, y;
    do {
      x = random(8, 232);
      y = random(kFloorTop + 6, 312);
    } while (!dustAllowed(x, y));
    dust[i] = {(uint8_t)x, (uint8_t)((y - kFloorTop) / 2)};
    drawSpeck(i);
  }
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
void drawCat() {
  if (!kLevels[level].cat) return;
  displayFillRect(catX + 1, catY + 5, 11, 7, TFT_BLACK);  // body
  displayFillRect(catX + 9, catY + 2, 7, 6, TFT_BLACK);   // head
  displayFillRect(catX + 9, catY, 2, 2, TFT_BLACK);       // ears
  displayFillRect(catX + 14, catY, 2, 2, TFT_BLACK);
  displayFillRect(catX, catY + 1, 2, 5, TFT_BLACK);       // tail
  displayFillRect(catX + 2, catY + 12, 2, 2, TFT_BLACK);  // legs
  displayFillRect(catX + 9, catY + 12, 2, 2, TFT_BLACK);
  displayFillRect(catX + 11, catY + 4, 1, 1, TFT_YELLOW);  // eyes
  displayFillRect(catX + 13, catY + 4, 1, 1, TFT_YELLOW);
}

void restoreRect(int16_t x, int16_t y, int16_t w, int16_t h) {
  displayFillRect(x, y, w, h, kFloor);
  for (uint8_t i = 0; i < kDustCount; i++) {
    if (dust[i].x && overlaps(x, y, w, h, speckX(i) - 1, speckY(i) - 1, 3, 3)) drawSpeck(i);
  }
  for (uint8_t i = 0; i < kLevels[level].furniture; i++) {
    const Box &b = kFurniture[i];
    if (overlaps(x, y, w, h, b.x, b.y, b.w, b.h)) drawFurniture(i);
  }
  if (overlaps(x, y, w, h, kDockLeft, kDockTop, kDockSize, kDockSize)) drawDock();
  if (overlaps(x, y, w, h, kTrashLeft, kTrashTop, kDockSize, kDockSize)) drawTrashCan();
  if (overlaps(x, y, w, h, vacX - kR, vacY - kR, 2 * kR + 1, 2 * kR + 1)) drawVacuum();
  if (kLevels[level].cat && overlaps(x, y, w, h, catX, catY, kCatW, kCatH)) drawCat();
}

// ---- Cat ----
void moveCat() {
  static unsigned long lastMs = 0;
  if (!kLevels[level].cat || millis() - lastMs < 70) return;
  lastMs = millis();

  if (catX == catTargetX && catY == catTargetY) {
    if (millis() >= catCalmUntil && random(2) == 0 && !docked()) {  // go for the vacuum
      catTargetX = constrain(vacX - kCatW / 2, kBorder, 240 - kBorder - kCatW - 1);
      catTargetY = constrain(vacY - kCatH / 2, kFloorTop, kDockTop - kCatH - 1);
    } else {
      catTargetX = random(kBorder, 240 - kBorder - kCatW);
      catTargetY = random(kFloorTop, kDockTop - kCatH);
    }
    // Arriving somewhere, it sometimes leaves a speck behind.
    int16_t x = catX + 2, y = catY + kCatH + 2;
    if (catDrops && dustAllowed(x, y)) {
      for (uint8_t i = 0; i < kDustCount; i++) {
        if (dust[i].x) continue;
        dust[i] = {(uint8_t)x, (uint8_t)((y - kFloorTop) / 2)};
        drawSpeck(i);
        dustLeft++;
        catDrops--;
        break;
      }
    }
  }
  int16_t oldX = catX, oldY = catY;
  int16_t newX = oldX + constrain(catTargetX - oldX, -3, 3);
  int16_t newY = oldY + constrain(catTargetY - oldY, -3, 3);
  catX = -100;  // out of the way, so restoreRect does not paint it back
  restoreRect(oldX, oldY, kCatW, kCatH);
  catX = newX;
  catY = newY;
  drawCat();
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

// The vacuum ran into a piece of furniture. Pushing or sliding along it
// counts once; it has to come away for half a second to be charged again.
void bump(uint8_t i) {
  static uint8_t lastPiece = 255;
  static unsigned long lastContactMs = 0;
  bool again = i != lastPiece || millis() - lastContactMs > 500;
  lastPiece = i;
  lastContactMs = millis();
  if (!again) return;

  uint16_t color = kFurniture[i].color;
  int16_t cost;  // share of a full battery
  if (color == TFT_GREEN) {
    cost = kBatteryFull * 2L / 100;
    bumpText = "BUMP 2%";
  } else if (color == TFT_YELLOW) {
    cost = kBatteryFull * 8L / 100;
    bumpText = "BUMP 8%";
  } else {
    cost = kBatteryFull * 10L / 100;
    bumpText = "BUMP 10%";
  }
  battery = max(0, battery - cost);
  bumpShownUntil = millis() + 1200;
  drawBattery();
  drawVacuum();
}

void drive() {
  int16_t dx = targetX - vacX, dy = targetY - vacY;
  if (dx == 0 && dy == 0) return;
  int16_t step = kStep;
  int16_t oldX = vacX, oldY = vacY;
  float d = sqrt((float)dx * dx + (float)dy * dy);
  int16_t nx = targetX, ny = targetY;
  if (d > step) {
    nx = vacX + lround(dx * step / d);
    ny = vacY + lround(dy * step / d);
  }
  if (blocked(nx, ny)) {  // slide along whatever is in the way
    int8_t hit = furnitureAt(nx, ny, kR);
    if (hit >= 0) bump(hit);
    int16_t sx = vacX + constrain(dx, -step, step);
    int16_t sy = vacY + constrain(dy, -step, step);
    if (sx != vacX && !blocked(sx, vacY)) {
      nx = sx;
      ny = vacY;
    } else if (sy != vacY && !blocked(vacX, sy)) {
      nx = vacX;
      ny = sy;
    } else {
      return;  // stuck: the player has to steer around
    }
  }
  vacX = nx;
  vacY = ny;
  eraseTrail(oldX, oldY);
  // Bring back the dock's artwork as the vacuum uncovers it.
  if (oldX - kR < kDockLeft + kDockSize && oldY + kR >= kDockTop) drawDock();
  drawVacuum();
  suck();
}

// On the dock the battery fills and the bin is sucked into the dock's box.
void service() {
  if (millis() - lastServiceMs < 60) return;
  lastServiceMs = millis();
  if (battery < kBatteryFull) {
    battery = min(kBatteryFull, battery + 8);  // full in about 3.5s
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

// Level number, above the status message.
void drawLevelNumber() {
  char buf[10] = "LEVEL ";
  itoa(level + 1, buf + 6, 10);
  displayFillRect(152, kBorder, 240 - kBorder - 152, 13, TFT_BLACK);
  drawText(157, 7, buf, 1, TFT_YELLOW);
}

// Lays out the floor for the current level. The vacuum stays where it is (on
// the dock) and the dock's box keeps what it holds.
void startLevel() {
  boxAtStart = box;
  displayFillRect(kBorder, kFloorTop, 240 - 2 * kBorder, 320 - kBorder - kFloorTop, kFloor);
  for (uint8_t i = 0; i < kLevels[level].furniture; i++) drawFurniture(i);
  catX = catTargetX = 112;
  catY = catTargetY = 60;
  catDrops = kCatDrops;
  drawDock();
  drawTrashCan();
  drawVacuum();
  scatterDust();
  drawCat();
  drawLevelNumber();

  char buf[10] = "LEVEL ";
  itoa(level + 1, buf + 6, 10);
  drawText(57, 135, buf, 3, TFT_BLACK);
  delay(1500);
  restoreRect(57, 135, 126, 21);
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
  vacX = targetX = kHomeX;
  vacY = targetY = kHomeY;
  battery = kBatteryFull;
  bin = 0;
  box = 0;
  startLevel();
  drawBattery();
  drawBin();
}

// Runs the battery down with time. Paused on the dock and while the person is
// out, when the vacuum cannot be used.
void drain() {
  static unsigned long lastMs = 0;
  if (docked() || man != MAN_AWAY) {
    lastMs = millis();
    return;
  }
  while (millis() - lastMs >= 100) {
    lastMs += 100;
    if (battery == 0) continue;
    battery--;
    if (battery % 10 == 0) drawBattery();
    // The light on the vacuum changes color at these levels.
    if (battery == kBatteryFull / 2 || battery == kBatteryFull / 5 || battery == 0) drawVacuum();
  }
}

bool catBiting() {
  if (!kLevels[level].cat || docked() || millis() < catCalmUntil) return false;
  int16_t dx = catX + kCatW / 2 - vacX, dy = catY + kCatH / 2 - vacY;
  return dx * dx + dy * dy <= (kR + 7) * (kR + 7);
}

// While the cat holds on, the battery loses an extra 0.3s of charge every
// 0.1s. After two seconds it lets go and leaves the vacuum alone for a while.
void bite() {
  static unsigned long lastMs = 0;
  static uint8_t ticks = 0;
  if (!catBiting()) {
    ticks = 0;
    return;
  }
  if (millis() - lastMs < 100) return;
  lastMs = millis();
  int16_t before = battery;
  battery = max(0, battery - 3);
  if (before / 10 != battery / 10 || battery == 0) {
    drawBattery();
    drawVacuum();
    drawCat();
  }
  if (++ticks >= 20) {
    ticks = 0;
    catCalmUntil = millis() + 4000;
    catTargetX = vacX < 120 ? 200 : 20;  // runs off to the other side
    catTargetY = vacY < 150 ? 220 : 60;
  }
}

// The battery ran out away from the dock: play this level again from the
// dock, with a full battery and the bins as they were.
void restartLevel() {
  drawText(30, 150, "NO BATTERY", 3, TFT_RED);
  delay(2000);
  vacX = targetX = kHomeX;
  vacY = targetY = kHomeY;
  battery = kBatteryFull;
  bin = 0;
  box = boxAtStart;
  catCalmUntil = 0;
  bumpShownUntil = 0;
  startLevel();
  drawBattery();
  drawBin();
}

void loop() {
  if (millis() - lastStepMs < 20) return;
  lastStepMs = millis();

  readTarget();
  drain();

  if (man != MAN_AWAY) {
    walkMan();
    if (man == MAN_FETCH) showMessage("MAN TO DOCK", TFT_RED);
    else if (man == MAN_TO_TRASH) showMessage("TO TRASH CAN", TFT_YELLOW);
    else if (man == MAN_RETURN) showMessage("BACK TO DOCK", TFT_CYAN);
    return;
  }
  drive();
  moveCat();
  if (overlaps(catX, catY, kCatW, kCatH, vacX - kR - kStep, vacY - kR - kStep,
               2 * (kR + kStep) + 1, 2 * (kR + kStep) + 1)) {
    drawCat();  // the vacuum's trail may have clipped it
  }
  bite();
  if (battery == 0) {
    restartLevel();
    return;
  }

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
      delay(2000);
      if (level < kLevelCount - 1) level++;
      startLevel();
    }
  } else if (millis() < bumpShownUntil) {
    showMessage(bumpText, TFT_RED);
  } else if (catBiting()) {
    showMessage("CAT BITE", TFT_RED);
  } else if (bin == kBinSize) {
    showMessage("BIN FULL", TFT_RED);
  } else if (dustLeft == 0) {
    showMessage("GO HOME", TFT_CYAN);
  } else {
    showMessage("CLEANING", TFT_WHITE);
  }
}
