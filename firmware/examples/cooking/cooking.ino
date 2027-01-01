// Yummy Chef: a touch cooking game, portrait.
//
// Make omelet rice in five steps of four actions each: pick ingredients, chop
// the carrot, crack eggs, stir the rice and fry the omelet. A right action is
// worth 5 points and a wrong or late one nothing, so a flawless dish is 100.

#include "display.h"
#include <TouchScreen.h>
#include <avr/pgmspace.h>
#include <stdlib.h>
#include <string.h>

#define XP 6
#define YP A1
#define XM A2
#define YM 7
#define TS_X_LEFT 200
#define TS_X_RIGHT 915
#define TS_Y_TOP 953
#define TS_Y_BOTTOM 197
#define MINPRESSURE 10
#define MAXPRESSURE 4000

TouchScreen ts(XP, YP, XM, YM, 300);

constexpr int16_t kBorder = 3;  // masks the panel's edge flicker
constexpr uint8_t kSteps = 5, kActions = 4;
constexpr uint8_t kPoints = 100 / (kSteps * kActions);
constexpr uint16_t kBg = 0xFF9C, kBrown = 0x8A22, kOrange = 0xFC60, kGold = 0xFDC0,
                   kEgg = 0xFFDA, kPale = 0xFFF4, kBurnt = 0x5180, kPink = 0xFCD3;

uint8_t score;

// What the current action asks for.
enum Item : uint8_t { EGG, CARROT, ONION, TOMATO, FISH, BANANA, kItems };
uint8_t shelf[kItems];  // which item sits in each cell
uint8_t wanted;
int16_t cutX;
int16_t markerX;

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

void drawCentered(int16_t y, const char *s, uint8_t scale, uint16_t color) {
  drawText(120 - (int16_t)(strlen(s) * 6 - 1) * scale / 2, y, s, scale, color);
}

// ---- Touch ----
bool readTouch(int16_t &x, int16_t &y) {
  TSPoint p = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);
  if (p.z < MINPRESSURE || p.z > MAXPRESSURE) return false;
  x = map(p.x, TS_X_LEFT, TS_X_RIGHT, 0, 240);
  y = map(p.y, TS_Y_TOP, TS_Y_BOTTOM, 0, 320);
  return true;
}

bool fingerDown = true;  // so a finger already on the glass is not a tap
uint8_t liftedSamples;

// True once for each new touch.
bool tapped(int16_t &x, int16_t &y) {
  if (!readTouch(x, y)) {
    // Resistive panels drop single samples; two in a row mean lifted.
    if (liftedSamples < 2 && ++liftedSamples == 2) fingerDown = false;
    return false;
  }
  liftedSamples = 0;
  if (fingerDown) return false;
  fingerDown = true;
  delay(20);  // the first contact reading is the least accurate
  int16_t x2, y2;
  if (readTouch(x2, y2)) {
    x = x2;
    y = y2;
  }
  return true;
}

void waitTap() {
  int16_t x, y;
  fingerDown = true;
  liftedSamples = 0;
  while (!tapped(x, y)) delay(15);
}

// ---- Pictures ----
void clearScreen() {
  displayFillRect(0, 0, 240, 320, TFT_WHITE);
  displayFillRect(kBorder, kBorder, 240 - 2 * kBorder, 320 - 2 * kBorder, kBg);
}

// The chef: a bear in a tall hat. mood: 0 calm, 1 happy, 2 sad.
void drawBear(int16_t x, int16_t y, uint8_t mood) {
  displayFillCircle(x - 24, y - 20, 11, kBrown);  // ears
  displayFillCircle(x + 24, y - 20, 11, kBrown);
  displayFillCircle(x, y, 32, kBrown);
  displayFillCircle(x - 13, y - 44, 13, TFT_WHITE);  // hat
  displayFillCircle(x, y - 50, 15, TFT_WHITE);
  displayFillCircle(x + 13, y - 44, 13, TFT_WHITE);
  displayFillRect(x - 20, y - 44, 41, 18, TFT_WHITE);
  displayFillCircle(x, y + 10, 14, kEgg);  // muzzle
  displayFillRect(x - 3, y + 2, 7, 5, TFT_BLACK);
  if (mood == 1) {  // closed, smiling eyes and open mouth
    for (int8_t side = -13; side <= 13; side += 26) {
      displayFillRect(x + side - 5, y - 6, 3, 3, TFT_BLACK);
      displayFillRect(x + side - 2, y - 9, 5, 3, TFT_BLACK);
      displayFillRect(x + side + 3, y - 6, 3, 3, TFT_BLACK);
    }
    displayFillCircle(x - 22, y + 5, 4, kPink);
    displayFillCircle(x + 22, y + 5, 4, kPink);
    displayFillRect(x - 6, y + 13, 13, 6, TFT_RED);
  } else {
    displayFillCircle(x - 13, y - 7, 4, TFT_BLACK);
    displayFillCircle(x + 13, y - 7, 4, TFT_BLACK);
    if (mood == 2) {
      displayFillRect(x - 6, y + 17, 3, 3, TFT_BLACK);  // frown
      displayFillRect(x - 3, y + 14, 7, 3, TFT_BLACK);
      displayFillRect(x + 4, y + 17, 3, 3, TFT_BLACK);
      displayFillRect(x - 15, y, 4, 9, TFT_CYAN);  // tear
    } else {
      displayFillRect(x - 5, y + 14, 11, 3, TFT_BLACK);
    }
  }
}

// An ingredient about 40 pixels across, centered on (x, y).
void drawItem(uint8_t item, int16_t x, int16_t y) {
  switch (item) {
    case EGG:
      displayFillCircle(x, y + 4, 15, TFT_DARKGREY);
      displayFillCircle(x, y - 4, 11, TFT_DARKGREY);
      displayFillCircle(x, y + 4, 13, TFT_WHITE);
      displayFillCircle(x, y - 4, 9, TFT_WHITE);
      break;
    case CARROT:
      for (int8_t i = 0; i < 9; i++) displayFillRect(x - 10 + i, y - 10 + 3 * i, 20 - 2 * i, 3, kOrange);
      displayFillRect(x - 7, y - 18, 4, 8, TFT_DARKGREEN);
      displayFillRect(x - 1, y - 20, 4, 10, TFT_DARKGREEN);
      displayFillRect(x + 5, y - 18, 4, 8, TFT_DARKGREEN);
      break;
    case ONION:
      displayFillCircle(x, y + 3, 15, 0xCC8B);
      displayFillRect(x - 2, y - 19, 5, 10, 0xCC8B);
      displayFillRect(x - 7, y - 6, 2, 19, kBrown);
      displayFillRect(x + 6, y - 6, 2, 19, kBrown);
      break;
    case TOMATO:
      displayFillCircle(x, y + 2, 16, TFT_RED);
      displayFillRect(x - 9, y - 16, 19, 5, TFT_DARKGREEN);
      displayFillRect(x - 2, y - 21, 5, 9, TFT_DARKGREEN);
      break;
    case FISH:
      displayFillCircle(x - 4, y, 12, TFT_BLUE);
      for (int8_t i = 0; i < 10; i++) displayFillRect(x + 6 + i, y - 2 - i, 1, 5 + 2 * i, TFT_BLUE);
      displayFillCircle(x - 9, y - 3, 3, TFT_WHITE);
      break;
    case BANANA:
      for (int8_t i = -16; i <= 16; i += 2) {
        displayFillRect(x + i, y + 8 - (int16_t)i * i / 18, 3, 10, TFT_YELLOW);
      }
      displayFillRect(x - 18, y - 8, 4, 6, kBrown);
      break;
  }
}

// ---- Common parts of a step ----
void drawScore() {
  char buf[4];
  itoa(score, buf, 10);
  displayFillRect(180, 8, 52, 14, kBg);
  drawText(190, 8, buf, 2, TFT_RED);
}

int16_t timerShown;  // width of the timer bar now on screen

void startStep(uint8_t step, const char *name, const char *hint) {
  char buf[8] = "STEP ";
  buf[5] = '1' + step;
  buf[6] = 0;
  clearScreen();
  drawCentered(60, buf, 3, kBrown);
  drawCentered(100, name, 4, TFT_RED);
  drawBear(120, 205, 0);
  drawCentered(270, hint, 2, TFT_BLACK);
  delay(1800);
  clearScreen();
  timerShown = 0;
  drawText(10, 8, name, 2, kBrown);
  drawScore();
}

// A bar at the bottom that runs out with the time left for the action.
void drawTimer(unsigned long start, uint16_t limit) {
  unsigned long used = millis() - start;
  int16_t w = used >= limit ? 0 : 220L * (limit - used) / limit;
  if (w == timerShown) return;
  if (w > timerShown) displayFillRect(10 + timerShown, 306, w - timerShown, 7, TFT_DARKGREEN);
  else displayFillRect(10 + w, 306, timerShown - w, 7, kBg);
  timerShown = w;
}

// Shows whether the action was right and adds its points.
void judge(bool good) {
  if (good) {
    score += kPoints;
    drawScore();
  }
  displayFillRect(60, 30, 120, 30, good ? TFT_DARKGREEN : TFT_RED);
  drawCentered(38, good ? "GOOD" : "MISS", 2, TFT_WHITE);
  delay(700);
  displayFillRect(60, 30, 120, 30, kBg);
  fingerDown = true;  // wait for a fresh touch next time
  liftedSamples = 0;
}

// ---- Step 1: pick the ingredient ----
constexpr int16_t kCellW = 76, kCellH = 80, kShelfX = 6, kShelfY = 130;

void shopStep() {
  startStep(0, "SHOP", "TAP THE SAME");
  uint8_t order[kActions] = {EGG, CARROT, ONION, TOMATO};
  for (uint8_t i = kActions - 1; i > 0; i--) {
    uint8_t j = random(i + 1), t = order[i];
    order[i] = order[j];
    order[j] = t;
  }
  for (uint8_t a = 0; a < kActions; a++) {
    wanted = order[a];
    for (uint8_t i = 0; i < kItems; i++) shelf[i] = i;
    for (uint8_t i = kItems - 1; i > 0; i--) {
      uint8_t j = random(i + 1), t = shelf[i];
      shelf[i] = shelf[j];
      shelf[j] = t;
    }
    displayFillRect(85, 64, 70, 56, TFT_WHITE);
    displayDrawRect(85, 64, 70, 56, kBrown);
    drawItem(wanted, 120, 92);
    for (uint8_t i = 0; i < kItems; i++) {
      int16_t x = kShelfX + (i % 3) * kCellW, y = kShelfY + (i / 3) * kCellH;
      displayFillRect(x + 2, y + 2, kCellW - 4, kCellH - 4, kEgg);
      displayDrawRect(x + 2, y + 2, kCellW - 4, kCellH - 4, kBrown);
      drawItem(shelf[i], x + kCellW / 2, y + kCellH / 2);
    }

    bool good = false;
    unsigned long start = millis();
    while (millis() - start < 3000) {
      drawTimer(start, 3000);
      int16_t x, y;
      if (tapped(x, y) && x >= kShelfX && x < kShelfX + 3 * kCellW && y >= kShelfY &&
          y < kShelfY + 2 * kCellH) {
        good = shelf[(y - kShelfY) / kCellH * 3 + (x - kShelfX) / kCellW] == wanted;
        break;
      }
      delay(15);
    }
    judge(good);
  }
}

// ---- Step 2: chop the carrot ----
constexpr int16_t kCarrotY = 160, kCutReach = 14;

void chopStep() {
  startStep(1, "CHOP", "TAP THE LINE");
  displayFillRect(8, 110, 224, 120, 0xDD0F);  // board
  displayDrawRect(8, 110, 224, 120, kBrown);
  for (int16_t i = 0; i < 180; i += 4) {  // carrot, thinner to the right
    int16_t h = 56 - i / 5;
    displayFillRect(36 + i, kCarrotY - h / 2, 4, h, kOrange);
  }
  displayFillRect(14, kCarrotY - 14, 22, 7, TFT_DARKGREEN);
  displayFillRect(18, kCarrotY - 3, 18, 7, TFT_DARKGREEN);
  displayFillRect(14, kCarrotY + 8, 22, 7, TFT_DARKGREEN);

  uint8_t slots[kActions] = {0, 1, 2, 3};
  for (uint8_t a = 0; a < kActions; a++) {
    uint8_t j = a + random(kActions - a), slot = slots[j];
    slots[j] = slots[a];
    cutX = 60 + slot * 42;
    for (int16_t y = 120; y < 210; y += 12) displayFillRect(cutX - 1, y, 3, 7, TFT_BLACK);

    bool good = false;
    unsigned long start = millis();
    while (millis() - start < 2500) {
      drawTimer(start, 2500);
      int16_t x, y;
      if (tapped(x, y) && y >= 110 && y < 230) {
        good = abs(x - cutX) <= kCutReach;
        break;
      }
      delay(15);
    }
    // The dashed line becomes a cut, or disappears.
    for (int16_t y = 120; y < 210; y += 12) displayFillRect(cutX - 1, y, 3, 7, 0xDD0F);
    int16_t h = 56 - (cutX - 36) / 5;
    displayFillRect(cutX - 2, kCarrotY - h / 2, 5, h, good ? 0xDD0F : kOrange);
    judge(good);
  }
}

// ---- Step 3: crack the eggs ----
constexpr int16_t kGaugeX = 20, kGaugeW = 200, kGaugeY = 260, kZoneX = 97, kZoneW = 46;

// Repaints the part of the gauge in [x, x + w).
void drawGaugePart(int16_t x, int16_t w) {
  for (int16_t i = x; i < x + w; i++) {
    bool zone = i >= kZoneX && i < kZoneX + kZoneW;
    displayFillRect(i, kGaugeY, 1, 24, zone ? TFT_DARKGREEN : TFT_DARKGREY);
  }
}

void crackStep() {
  startStep(2, "CRACK", "STOP ON GREEN");
  for (uint8_t i = 0; i < 12; i++) {  // bowl
    displayFillRect(50 + 4 * i, 180 + 5 * i, 140 - 8 * i, 5, TFT_BLUE);
  }
  displayFillRect(50, 176, 140, 4, TFT_WHITE);
  uint8_t yolks = 0;
  for (uint8_t a = 0; a < kActions; a++) {
    displayFillRect(70, 70, 100, 70, kBg);
    drawItem(EGG, 120, 105);
    drawGaugePart(kGaugeX, kGaugeW);
    markerX = kGaugeX;
    int8_t v = 4;

    bool good = false;
    unsigned long start = millis();
    while (millis() - start < 4000) {
      drawTimer(start, 4000);
      int16_t x, y;
      if (tapped(x, y)) {
        int16_t mid = markerX + 3;
        good = mid >= kZoneX && mid < kZoneX + kZoneW;
        break;
      }
      drawGaugePart(markerX, 6);
      markerX += v;
      if (markerX <= kGaugeX || markerX >= kGaugeX + kGaugeW - 6) v = -v;
      displayFillRect(markerX, kGaugeY, 6, 24, TFT_RED);
      delay(15);
    }
    displayFillRect(70, 70, 100, 70, kBg);
    if (good) {  // two half shells, and the yolk drops into the bowl
      for (int16_t x = 98; x <= 142; x += 44) {
        displayFillCircle(x, 96, 15, TFT_DARKGREY);
        displayFillCircle(x, 96, 13, TFT_WHITE);
      }
      displayFillRect(83, 70, 31, 26, kBg);
      displayFillRect(127, 70, 31, 26, kBg);
      displayFillCircle(75 + 30 * yolks++, 162, 13, TFT_YELLOW);
    } else {  // smashed
      for (uint8_t i = 0; i < 14; i++) {
        displayFillRect(78 + random(76), 78 + random(52), 8, 6, i % 3 ? TFT_WHITE : TFT_YELLOW);
      }
    }
    judge(good);
  }
}

// ---- Step 4: stir the rice ----
constexpr int16_t kPanX = 120, kPanY = 175, kPanR = 92;

void drawPan() {
  displayFillRect(205, kPanY - 9, 32, 18, kBrown);  // handle
  displayFillCircle(kPanX, kPanY, kPanR, TFT_BLACK);
  displayFillCircle(kPanX, kPanY, kPanR - 10, TFT_DARKGREY);
}

// Rice and vegetables, turned by a quarter for each `turn`.
void drawRice(uint8_t turn, bool erase) {
  static const int8_t at[][2] PROGMEM = {
      {0, -48}, {26, -36}, {46, -12}, {18, -14}, {38, 22},  {8, 30},   {-22, 42},
      {-46, 14}, {-30, -8}, {-40, -30}, {-14, -34}, {2, 2}, {24, 46}, {-18, 14},
  };
  for (uint8_t i = 0; i < sizeof(at) / 2; i++) {
    int8_t dx = pgm_read_byte(&at[i][0]), dy = pgm_read_byte(&at[i][1]);
    for (uint8_t t = 0; t < (turn & 3); t++) {
      int8_t old = dx;
      dx = -dy;
      dy = old;
    }
    uint16_t c = erase ? TFT_DARKGREY : i % 5 == 1 ? kOrange : i % 5 == 3 ? TFT_GREEN : TFT_WHITE;
    displayFillCircle(kPanX + dx, kPanY + dy, 7, c);
  }
}

void stirStep() {
  startStep(3, "STIR", "DRAW CIRCLES");
  drawPan();
  uint8_t turn = 0;
  drawRice(turn, false);
  for (uint8_t a = 0; a < kActions; a++) {
    char buf[] = "TURN 1";
    buf[5] = '1' + a;
    displayFillRect(60, 64, 120, 16, kBg);
    drawCentered(64, buf, 2, TFT_BLACK);

    // One full circle is four quarter steps the same way round.
    int8_t quarters = 0, last = -1;
    unsigned long start = millis();
    while (millis() - start < 4000 && abs(quarters) < 4) {
      drawTimer(start, 4000);
      int16_t x, y;
      if (!readTouch(x, y)) {
        delay(10);
        continue;
      }
      int16_t dx = x - kPanX, dy = y - kPanY;
      if (abs(dx) < 15 && abs(dy) < 15) continue;  // too near the middle to tell
      int8_t q = dy >= 0 ? (dx >= 0 ? 0 : 1) : (dx < 0 ? 2 : 3);  // clockwise
      if (last >= 0 && q != last) {
        int8_t d = (q - last) & 3;
        if (d != 2) {  // a jump to the opposite quarter is a bad reading
          quarters += d == 1 ? 1 : -1;
          drawRice(turn, true);
          turn += d;
          drawRice(turn, false);
        }
      }
      last = q;
      delay(10);
    }
    judge(abs(quarters) >= 4);
  }
}

// ---- Step 5: fry the omelet ----
enum Doneness : uint8_t { RAW, READY, BURNT };
uint8_t doneness;

void drawOmelet(uint16_t color) {
  displayFillCircle(kPanX, kPanY, 60, color);
}

void fryStep() {
  startStep(4, "FRY", "TAP WHEN GOLD");
  drawPan();
  for (uint8_t a = 0; a < kActions; a++) {
    doneness = RAW;
    drawOmelet(kPale);
    uint16_t turnsGold = random(1200, 2800), burns = turnsGold + 800;

    bool good = false;
    unsigned long start = millis();
    while (millis() - start < burns + 900u) {
      unsigned long t = millis() - start;
      drawTimer(start, burns + 900u);
      if (doneness == RAW && t >= turnsGold) {
        doneness = READY;
        drawOmelet(kGold);
      } else if (doneness == READY && t >= burns) {
        doneness = BURNT;
        drawOmelet(kBurnt);
      }
      int16_t x, y;
      if (tapped(x, y)) {
        good = doneness == READY;
        break;
      }
      delay(15);
    }
    judge(good);
  }
}

// ---- Screens ----
void titleScreen() {
  clearScreen();
  drawCentered(34, "YUMMY", 5, TFT_RED);
  drawCentered(78, "CHEF", 5, kOrange);
  drawBear(120, 185, 1);
  drawCentered(240, "OMELET RICE", 2, kBrown);
  drawCentered(280, "TOUCH TO START", 2, TFT_BLACK);
  waitTap();
  randomSeed(micros());
}

void resultScreen() {
  clearScreen();
  drawBear(120, 76, score >= 70 ? 1 : score >= 40 ? 0 : 2);
  displayFillCircle(120, 180, 60, TFT_DARKGREY);  // plate
  displayFillCircle(120, 180, 57, TFT_WHITE);
  for (int8_t dy = -24; dy <= 24; dy += 2) {  // the omelet, an oval
    int16_t half = 44;
    while ((int32_t)half * half * 576 > 1936L * (576 - dy * dy)) half--;
    displayFillRect(120 - half, 180 + dy, 2 * half + 1, 2, TFT_YELLOW);
  }
  for (uint8_t i = 0; i < 6; i++) {  // ketchup
    displayFillRect(92 + 10 * i, i & 1 ? 172 : 184, 12, 5, TFT_RED);
    if (i < 5) displayFillRect(101 + 10 * i, 172, 4, 17, TFT_RED);
  }

  char buf[10] = "SCORE ";
  itoa(score, buf + 6, 10);
  drawCentered(250, buf, 3, TFT_RED);
  drawCentered(282, score == 100 ? "PERFECT" : score >= 70 ? "GREAT" : score >= 40 ? "NOT BAD" : "TRY AGAIN",
               2, kBrown);
  delay(1500);
  waitTap();
}

void setup() {
  displayInit();
}

void loop() {
  titleScreen();
  score = 0;
  shopStep();
  chopStep();
  crackStep();
  stirStep();
  fryStep();
  resultScreen();
}
