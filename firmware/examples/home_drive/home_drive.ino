// Three games in one app, portrait: Yummy Chef (cooking), the vacuum cleaner and
// the driving license test. Each round comes back to the menu.
//
// It only fits with the size flags build.sh passes; see README.md.

#include "display.h"
#include "shared.h"
#include "art.h"
#include <TouchScreen.h>
#include <avr/pgmspace.h>
#include <stdlib.h>
#include <string.h>

TouchScreen ts(XP, YP, XM, YM, 300);

constexpr int16_t kBorder = 3;  // masks the panel's edge flicker
constexpr uint8_t kPoints = 4;  // 25 actions per dish
constexpr uint16_t kBg = 0xFF9C, kBrown = 0x8A22, kOrange = 0xFC60, kGold = 0xFDC0,
                   kEgg = 0xFFDA, kPale = 0xFFF4, kBurnt = 0x3000, kPink = 0xFCD3,
                   kTan = 0xDD0C, kCurry = 0xC400, kMeat = 0xB2A4, kBoard = 0xDD0F;

// What the title screen picks. (Up here for the Arduino prototype generator.)
enum Mode : uint8_t { COOK, CLEAN, DRIVE };

// ---- Pictures as tables: 5 bytes a shape instead of a call each ----
extern const uint16_t kPalette[] PROGMEM;
const uint16_t kPalette[] PROGMEM = {kBrown, TFT_DARKGREY, TFT_WHITE, kTan, TFT_DARKGREEN, 0xCC8B, TFT_RED, TFT_BLUE, kMeat, kPink, TFT_GREEN, TFT_YELLOW, kGold, kOrange, kEgg, TFT_BLACK, TFT_CYAN, 0xFF31, kCurry, 0, 0xC6FF};
const Prim kRice[] PROGMEM = {
    R(-9,-21,18,7,0), R(-15,-15,30,34,1), R(-13,-13,26,30,2), C(0,2,7,3)};
const Prim kEggArt[] PROGMEM = {
    C(0,4,15,1), C(0,-4,11,1), C(0,4,13,2), C(0,-4,9,2)};
const Prim kLeaves[] PROGMEM = {
    R(-7,-18,4,8,4), R(-1,-20,4,10,4), R(5,-18,4,8,4)};
const Prim kOnion[] PROGMEM = {
    C(0,3,15,5), R(-2,-19,5,10,5), R(-7,-6,2,19,0), R(6,-6,2,19,0)};
const Prim kTomato[] PROGMEM = {
    C(0,2,16,6), R(-9,-16,19,5,4), R(-2,-21,5,9,4)};
const Prim kFish[] PROGMEM = {
    C(-4,0,12,7), C(-9,-3,3,2)};
const Prim kStalk[] PROGMEM = {
    R(-18,-8,4,6,0)};
const Prim kMeatArt[] PROGMEM = {
    R(8,-16,6,14,2), C(11,-17,5,2), C(-3,3,15,8), C(-7,-1,5,9)};
const Prim kPotato[] PROGMEM = {
    C(-5,0,13,3), C(6,2,12,3), R(-10,-4,3,3,0), R(4,6,3,3,0), R(8,-4,3,3,0)};
const Prim kBunBase[] PROGMEM = {
    R(-18,4,36,4,8), R(-16,8,32,7,3)};
const Prim kLettuce[] PROGMEM = {
    C(-8,2,11,10), C(8,2,11,10), C(0,-7,11,10), C(0,7,11,10), R(-1,-10,3,26,4)};
const Prim kCheese[] PROGMEM = {
    R(-18,2,36,14,11), C(-8,8,3,12), C(8,6,4,12)};
const Prim kMilk[] PROGMEM = {
    R(-13,-14,26,34,1), R(-11,-12,22,30,2), R(-5,-20,10,7,7), R(-11,0,22,8,7)};
const Prim kFlour[] PROGMEM = {
    R(-14,-12,28,31,3), R(-11,-18,22,6,0), C(0,3,9,2)};
const Prim kShrimp[] PROGMEM = {
    C(0,0,15,13), C(5,5,10,14), R(9,10,10,6,6), R(-5,-10,3,3,15)};
const Prim kMushroom[] PROGMEM = {
    D(0,2,18,18,8), R(-6,2,12,16,3), C(-7,-7,3,2), C(7,-5,3,2)};
const Prim kBerry[] PROGMEM = {
    D(0,-2,14,10,6), R(-7,-16,15,5,4), R(-3,1,2,2,11), R(4,5,2,2,11)};
const Prim kHead[] PROGMEM = {
    C(-24,-20,11,0), C(24,-20,11,0), C(0,0,32,0), C(-13,-44,13,2), C(0,-50,15,2), C(13,-44,13,2), R(-20,-44,41,18,2), C(0,10,14,14), R(-3,2,7,5,15)};
const Prim kSmile[] PROGMEM = {
    R(-18,-6,3,3,15), R(-15,-9,5,3,15), R(-10,-6,3,3,15), R(8,-6,3,3,15), R(11,-9,5,3,15), R(16,-6,3,3,15), C(-22,5,4,9), C(22,5,4,9), R(-6,13,13,6,6)};
const Prim kEyes[] PROGMEM = {
    C(-13,-7,4,15), C(13,-7,4,15)};
const Prim kSad[] PROGMEM = {
    R(-6,17,3,3,15), R(-3,14,7,3,15), R(4,17,3,3,15), R(-15,0,4,9,16)};
const Prim kCalm[] PROGMEM = {
    R(-5,14,11,3,15)};
const Prim kTipBase[] PROGMEM = {
    R(-26,-12,12,7,1), R(-32,-8,8,8,1), R(30,-14,16,4,15), R(42,-14,4,20,15), R(36,2,10,4,15)};
const Prim kUpright[] PROGMEM = {
    R(-24,-10,16,7,1), R(36,-9,14,4,15), R(46,-9,4,20,15), R(36,7,14,4,15)};

// ---- Dishes ----
enum Mini : uint8_t { BUY, WASH, KNEAD, POUR, CHOP, STIR, CRACK, FRY, PLATE };
enum Item : uint8_t { RICE, EGG, CARROT, ONION, TOMATO, FISH, BANANA, MEAT, POTATO, BUN, LETTUCE, NOODLE, CHEESE, MILK, FLOUR, SHRIMP, MUSHROOM, BERRY, kItems };
struct Step {
  uint8_t mini, count;
};
// The counts of each recipe add up to 25.
enum Kind : uint8_t { FRIED, RICEPOT, PATTY, NOODLES, DOUGH, GREEN };
constexpr uint8_t kMaxSteps = 7;
const Step kRecipes[][kMaxSteps] PROGMEM = {
    {{BUY, 4}, {WASH, 3}, {CHOP, 4}, {STIR, 3}, {CRACK, 3}, {FRY, 3}, {PLATE, 5}},
    {{BUY, 4}, {WASH, 2}, {POUR, 3}, {CHOP, 4}, {FRY, 3}, {STIR, 4}, {PLATE, 5}},
    {{BUY, 4}, {KNEAD, 3}, {FRY, 3}, {WASH, 3}, {CHOP, 4}, {POUR, 3}, {PLATE, 5}},
    {{BUY, 4}, {POUR, 3}, {WASH, 3}, {CHOP, 4}, {STIR, 3}, {CRACK, 3}, {PLATE, 5}},
    {{BUY, 4}, {CRACK, 3}, {KNEAD, 3}, {CHOP, 4}, {FRY, 3}, {POUR, 3}, {PLATE, 5}},
    {{BUY, 4}, {WASH, 3}, {CHOP, 4}, {CRACK, 3}, {POUR, 3}, {STIR, 3}, {PLATE, 5}},
};

// A piece of the finished dish: x from the middle, height above the plate,
// half width (or radius) and height.
enum Shape : uint8_t { DOME, BAR, BALL, ZIG };
struct Part {
  uint8_t shape;
  int8_t dx;
  uint8_t up, w, h;
  uint8_t color;  // in kPalette
};
constexpr uint8_t kParts = 5;
struct Dish {
  char name[14];
  uint8_t kind, bowl, meat;  // recipe, served in a bowl, fries like meat
  uint8_t shop[4];
  uint8_t chop, wash;        // items
  uint8_t pour, pot, bits[3];  // colours in kPalette
  Part parts[kParts];
};
const Dish kDishList[] PROGMEM = {
    {"OMURICE", FRIED, 0, 0, {RICE, EGG, CARROT, TOMATO}, CARROT, RICE, 7, 1, {2, 13, 2},
     {{DOME, 0, 0, 50, 28, 2}, {DOME, 0, 0, 58, 34, 11}, {ZIG, 0, 14, 30, 0, 6}, {BALL, -62, 0, 8, 0, 10}, {BALL, 56, 0, 8, 0, 13}}},
    {"FRIED RICE", FRIED, 0, 0, {RICE, EGG, ONION, SHRIMP}, ONION, RICE, 7, 1, {2, 11, 10},
     {{DOME, 0, 0, 55, 32, 17}, {BALL, -20, 16, 7, 0, 13}, {BALL, 16, 20, 7, 0, 10}, {BALL, 0, 30, 8, 0, 11}, {BAR, 34, 4, 9, 9, 6}}},
    {"BIBIMBAP", FRIED, 1, 0, {RICE, EGG, CARROT, MUSHROOM}, CARROT, RICE, 6, 1, {2, 6, 10},
     {{DOME, 0, 0, 58, 20, 2}, {DOME, -32, 8, 18, 14, 13}, {DOME, 32, 8, 18, 14, 10}, {DOME, 0, 14, 22, 14, 0}, {BALL, 0, 18, 11, 0, 11}}},
    {"CURRY RICE", RICEPOT, 0, 1, {RICE, MEAT, POTATO, CARROT}, POTATO, RICE, 7, 18, {8, 3, 13},
     {{DOME, -32, 0, 34, 28, 2}, {DOME, 28, 0, 44, 18, 18}, {BAR, 8, 10, 7, 12, 8}, {BALL, 30, 10, 8, 0, 3}, {BAR, 50, 9, 5, 11, 13}}},
    {"BEEF STEW", RICEPOT, 1, 1, {MEAT, POTATO, CARROT, ONION}, POTATO, POTATO, 18, 0, {8, 3, 13},
     {{DOME, 0, 0, 60, 14, 0}, {BALL, -30, 4, 10, 0, 8}, {BALL, -2, 6, 10, 0, 3}, {BAR, 28, 8, 8, 14, 13}, {BALL, 40, 2, 8, 0, 8}}},
    {"GYUDON", RICEPOT, 1, 1, {RICE, MEAT, ONION, EGG}, ONION, RICE, 0, 0, {8, 17, 8},
     {{DOME, 0, 0, 58, 22, 2}, {DOME, -16, 10, 34, 14, 8}, {DOME, 22, 10, 30, 14, 8}, {BALL, 0, 18, 11, 0, 11}, {BAR, -30, 22, 8, 6, 10}}},
    {"BURGER", PATTY, 0, 1, {BUN, MEAT, LETTUCE, TOMATO}, TOMATO, LETTUCE, 6, 19, {19, 19, 19},
     {{BAR, 0, 0, 42, 13, 3}, {BAR, 0, 13, 47, 9, 10}, {BAR, 0, 22, 42, 13, 8}, {BAR, 0, 35, 40, 8, 6}, {DOME, 0, 43, 42, 22, 3}}},
    {"STEAK", PATTY, 0, 1, {MEAT, POTATO, CARROT, MUSHROOM}, MUSHROOM, POTATO, 18, 19, {19, 19, 19},
     {{DOME, -5, 0, 40, 24, 8}, {ZIG, -5, 6, 20, 0, 0}, {BALL, 44, 0, 11, 0, 17}, {BAR, -56, 0, 6, 20, 13}, {BALL, 60, 0, 8, 0, 4}}},
    {"MEATBALLS", PATTY, 0, 1, {MEAT, ONION, TOMATO, FLOUR}, ONION, TOMATO, 6, 19, {19, 19, 19},
     {{DOME, 0, 0, 60, 10, 6}, {BALL, -34, 6, 13, 0, 8}, {BALL, -4, 8, 13, 0, 8}, {BALL, 26, 6, 13, 0, 8}, {BALL, 48, 6, 7, 0, 10}}},
    {"HOTDOG", PATTY, 0, 1, {BUN, MEAT, ONION, TOMATO}, ONION, LETTUCE, 6, 19, {19, 19, 19},
     {{BAR, 0, 0, 60, 14, 3}, {BAR, 0, 14, 66, 12, 8}, {BAR, 0, 26, 56, 8, 3}, {ZIG, -22, 27, 24, 0, 6}, {ZIG, 22, 27, 24, 0, 11}}},
    {"RAMEN", NOODLES, 1, 0, {NOODLE, EGG, MEAT, ONION}, ONION, LETTUCE, 18, 18, {17, 11, 10},
     {{DOME, 0, 0, 60, 16, 17}, {BALL, -32, 4, 12, 0, 8}, {BALL, 30, 4, 12, 0, 2}, {BALL, 30, 10, 6, 0, 11}, {BAR, 0, 12, 12, 18, 4}}},
    {"UDON", NOODLES, 1, 0, {NOODLE, FISH, MUSHROOM, ONION}, MUSHROOM, LETTUCE, 7, 3, {2, 2, 10},
     {{DOME, 0, 0, 60, 18, 2}, {BALL, -28, 8, 10, 0, 9}, {BAR, 6, 12, 16, 10, 17}, {BALL, 34, 6, 10, 0, 0}, {BAR, -6, 24, 14, 6, 10}}},
    {"SPAGHETTI", NOODLES, 0, 0, {NOODLE, TOMATO, MEAT, CHEESE}, TOMATO, TOMATO, 6, 6, {11, 11, 8},
     {{DOME, 0, 0, 60, 30, 11}, {DOME, 0, 14, 34, 20, 6}, {BALL, -16, 20, 8, 0, 8}, {BALL, 14, 24, 8, 0, 8}, {BAR, 0, 34, 9, 6, 4}}},
    {"PIZZA", DOUGH, 0, 0, {FLOUR, CHEESE, TOMATO, MUSHROOM}, TOMATO, RICE, 6, 19, {19, 19, 19},
     {{BAR, 0, 0, 66, 10, 3}, {BAR, 0, 10, 62, 6, 6}, {BAR, 0, 16, 60, 8, 11}, {BALL, -28, 20, 8, 0, 8}, {BALL, 24, 20, 8, 0, 4}}},
    {"PANCAKE", DOUGH, 0, 0, {FLOUR, EGG, MILK, BERRY}, BERRY, RICE, 0, 19, {19, 19, 19},
     {{BAR, 0, 0, 46, 14, 3}, {BAR, 0, 15, 44, 14, 13}, {BAR, 0, 30, 42, 14, 3}, {BAR, 0, 44, 30, 6, 0}, {BALL, 0, 50, 9, 0, 6}}},
    {"CAKE", DOUGH, 0, 0, {FLOUR, EGG, MILK, BERRY}, BERRY, RICE, 20, 19, {19, 19, 19},
     {{BAR, 0, 0, 46, 18, 17}, {BAR, 0, 18, 46, 8, 9}, {BAR, 0, 26, 46, 18, 17}, {DOME, 0, 44, 48, 14, 2}, {BALL, 0, 56, 9, 0, 6}}},
    {"DUMPLINGS", DOUGH, 0, 1, {FLOUR, MEAT, ONION, MUSHROOM}, MUSHROOM, RICE, 18, 19, {19, 19, 19},
     {{DOME, -48, 0, 22, 24, 17}, {DOME, 0, 0, 22, 24, 17}, {DOME, 48, 0, 22, 24, 17}, {DOME, -24, 24, 22, 24, 17}, {DOME, 24, 24, 22, 24, 17}}},
    {"SALAD", GREEN, 1, 0, {LETTUCE, TOMATO, EGG, CHEESE}, TOMATO, LETTUCE, 0, 4, {10, 6, 11},
     {{DOME, 0, 0, 60, 24, 10}, {BALL, -30, 8, 10, 0, 6}, {BALL, 28, 10, 10, 0, 6}, {BALL, 0, 18, 12, 0, 2}, {BAR, 12, 6, 8, 10, 11}}},
    {"MUSHROOM SOUP", GREEN, 1, 0, {MUSHROOM, MILK, ONION, POTATO}, MUSHROOM, MUSHROOM, 20, 17, {3, 0, 2},
     {{DOME, 0, 0, 58, 12, 17}, {DOME, -26, 8, 14, 12, 3}, {DOME, 16, 8, 14, 12, 3}, {BALL, 38, 6, 6, 0, 2}, {BAR, -2, 12, 6, 8, 4}}},
    {"SANDWICH", GREEN, 0, 0, {BUN, LETTUCE, CHEESE, EGG}, TOMATO, LETTUCE, 6, 17, {11, 2, 11},
     {{BAR, 0, 0, 52, 14, 3}, {BAR, 0, 14, 56, 8, 10}, {BAR, 0, 22, 50, 8, 11}, {BAR, 0, 30, 50, 8, 6}, {BAR, 0, 38, 52, 14, 3}}},
};
constexpr uint8_t kDishes = sizeof(kDishList) / sizeof(kDishList[0]);

Dish dish;  // the one being cooked
uint8_t dishIndex;
uint8_t bag[kDishes], bagLeft;  // dishes not yet served this round
uint8_t score;
uint8_t served;  // bit i: part i of the dish made it onto the plate

// What the current action asks for.
constexpr uint8_t kCells = 9;
uint8_t shelf[kCells];  // which item sits in each cell
uint8_t wanted;
int16_t cutX, markerX, level, levelTarget;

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

static void drawGlyph(int16_t x, int16_t y, char c, uint8_t scale, uint16_t color) {
  int8_t g = -1;
  if (c >= 'A' && c <= 'Z') g = c - 'A';
  else if (c >= '0' && c <= '9') g = 26 + c - '0';
  else if (c == '%') g = 36;
  if (g < 0) return;  // space
  for (uint8_t row = 0; row < 7; row++) {
    uint8_t bits = pgm_read_byte(&kGlyphs[g][row]);
    for (uint8_t col = 0; col < 5; col++) {
      if (bits & (0x10 >> col)) {
        displayFillRect(x + col * scale, y + row * scale, scale, scale, color);
      }
    }
  }
}

void drawText(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color) {
  for (; *s; s++, x += 6 * scale) drawGlyph(x, y, *s, scale, color);
}

void drawTextP(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color) {
  for (char c; (c = pgm_read_byte(s)); s++, x += 6 * scale) drawGlyph(x, y, c, scale, color);
}

static int16_t centeredX(size_t length, uint8_t scale) {
  return 120 - (int16_t)(length * 6 - 1) * scale / 2;
}

void drawCentered(int16_t y, const char *s, uint8_t scale, uint16_t color) {
  drawText(centeredX(strlen(s), scale), y, s, scale, color);
}

void drawCenteredP(int16_t y, const char *s, uint8_t scale, uint16_t color) {
  drawTextP(centeredX(strlen_P(s), scale), y, s, scale, color);
}

// ---- Touch ----
__attribute__((noinline)) bool readTouch(int16_t &x, int16_t &y) {
  TSPoint p = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);
  if (p.z < MINPRESSURE || p.z > MAXPRESSURE) return false;
  x = map(p.x, TS_X_LEFT, TS_X_RIGHT, 0, 240);
  y = map(p.y, TS_Y_TOP, TS_Y_BOTTOM, 0, 320);
  return true;
}

static uint16_t randomState = 1;

void seedRandom(uint16_t seed) { randomState = seed ? seed : 1; }

uint16_t rnd(uint16_t n) {  // xorshift
  randomState ^= randomState << 7;
  randomState ^= randomState >> 9;
  randomState ^= randomState << 8;
  return randomState % n;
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
  ART(x, y, kHead);
  if (mood == 1) {  // closed, smiling eyes and open mouth
    ART(x, y, kSmile);
  } else {
    ART(x, y, kEyes);
    if (mood == 2) ART(x, y, kSad);  // frown and tear
    else ART(x, y, kCalm);
  }
}

// A half oval standing on `base`, w to each side and h tall.
void drawDome(int16_t x, int16_t base, int16_t w, int16_t h, uint16_t color) {
  for (int16_t dy = 0; dy < h; dy += 2) {
    int16_t half = w;
    while ((int32_t)half * half * h * h > (int32_t)w * w * (h * h - dy * dy)) half--;
    displayFillRect(x - half, base - dy - 2, 2 * half + 1, 2, color);
  }
}

// An ingredient about 40 pixels across, centered on (x, y).
void drawItem(uint8_t item, int16_t x, int16_t y) {
  switch (item) {
    case RICE: ART(x, y, kRice); break;  // a sack
    case EGG: ART(x, y, kEggArt); break;
    case CARROT:
      for (int8_t i = 0; i < 9; i++) displayFillRect(x - 10 + i, y - 10 + 3 * i, 20 - 2 * i, 3, kOrange);
      ART(x, y, kLeaves);
      break;
    case ONION: ART(x, y, kOnion); break;
    case TOMATO: ART(x, y, kTomato); break;
    case FISH:
      for (int8_t i = 0; i < 10; i++) displayFillRect(x + 6 + i, y - 2 - i, 1, 5 + 2 * i, TFT_BLUE);
      ART(x, y, kFish);
      break;
    case BANANA:
      for (int8_t i = -16; i <= 16; i += 2) {
        displayFillRect(x + i, y + 8 - (int16_t)i * i / 18, 3, 10, TFT_YELLOW);
      }
      ART(x, y, kStalk);
      break;
    case MEAT: ART(x, y, kMeatArt); break;
    case POTATO: ART(x, y, kPotato); break;
    case BUN:
      for (int8_t r = 0; r < 16; r += 2) {
        int8_t half = r < 4 ? 10 + r : r < 10 ? 16 : 18;
        displayFillRect(x - half, y - 14 + r, 2 * half, 2, kTan);
      }
      ART(x, y, kBunBase);
      break;
    case LETTUCE: ART(x, y, kLettuce); break;
    case NOODLE:
      for (int8_t i = 0; i < 6; i++) {
        displayFillRect(x - 17, y - 12 + 5 * i, 34, 2, kGold);
        displayFillRect(x - 17 + 7 * i, y - 14, 2, 32, kGold);
      }
      break;
    case CHEESE:
      for (int8_t i = 0; i < 12; i++) displayFillRect(x - 18, y - 10 + i, 3 * i + 3, 1, TFT_YELLOW);
      ART(x, y, kCheese);
      break;
    case MILK: ART(x, y, kMilk); break;
    case FLOUR: ART(x, y, kFlour); break;
    case SHRIMP: ART(x, y, kShrimp); break;
    case MUSHROOM: ART(x, y, kMushroom); break;
    case BERRY:
      for (int8_t i = 0; i < 9; i++) displayFillRect(x - 13 + i * 3 / 2, y - 2 + 2 * i, 27 - 3 * i, 2, TFT_RED);
      ART(x, y, kBerry);
      break;
  }
}

// ---- The plate or bowl ----
constexpr int16_t kPlateY = 250;

// Height of the surface the food sits on.
int16_t surfaceY() { return dish.bowl ? kPlateY - 20 : kPlateY; }

void drawPlate() {
  if (dish.bowl) {
    displayFillRect(44, kPlateY - 20, 152, 5, TFT_WHITE);
    for (uint8_t i = 0; i < 7; i++) {
      displayFillRect(52 + 6 * i, kPlateY - 15 + 4 * i, 136 - 12 * i, 4, TFT_BLUE);
    }
  } else {
    displayFillRect(38, kPlateY, 164, 6, TFT_WHITE);
    displayFillRect(56, kPlateY + 6, 128, 5, TFT_DARKGREY);
  }
}

// Part i of the current dish, in its place.
void drawPart(uint8_t i) {
  const Part &p = dish.parts[i];
  int16_t x = 120 + p.dx, b = surfaceY() - p.up;
  uint16_t color = pgm_read_word(&kPalette[p.color]);
  if (p.shape == DOME) {
    drawDome(x, b, p.w, p.h, color);
  } else if (p.shape == BAR) {
    displayFillRect(x - p.w, b - p.h, 2 * p.w, p.h, color);
  } else if (p.shape == BALL) {
    displayFillCircle(x, b - p.w, p.w, color);
  } else {  // a zigzag of sauce
    int16_t step = p.w * 2 / 5;
    for (uint8_t k = 0; k < 5; k++) {
      int16_t left = x - p.w + step * k;
      displayFillRect(left, b - (k & 1 ? 10 : 0) - 4, step + 2, 4, color);
      if (k < 4) displayFillRect(left + step - 1, b - 14, 4, 14, color);
    }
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

void shuffle(uint8_t *a, uint8_t n) {
  for (uint8_t i = n - 1; i > 0; i--) {
    uint8_t j = rnd(i + 1), t = a[i];
    a[i] = a[j];
    a[j] = t;
  }
}

// ---- Buy: remember the shopping list, then pick it in order ----
constexpr int16_t kCellW = 76, kCellH = 58, kShelfX = 6, kShelfY = 120;
constexpr int16_t kHintX = 70, kHintY = 3, kHintW = 100, kHintH = 25;

void buyStep() {
  uint8_t list[4];
  memcpy(list, dish.shop, 4);
  shuffle(list, 4);

  drawCentered(70, "REMEMBER", 3, TFT_BLACK);
  for (uint8_t i = 0; i < 4; i++) {
    char n[2] = {(char)('1' + i), 0};
    drawText(28 + 56 * i, 130, n, 3, kBrown);
    drawItem(list[i], 36 + 56 * i, 185);
  }
  delay(3500);
  displayFillRect(10, 60, 220, 160, kBg);
  displayFillRect(kHintX, kHintY, kHintW, kHintH, TFT_BLUE);
  drawText(kHintX + 27, kHintY + 6, "HINT", 2, TFT_WHITE);

  for (uint8_t a = 0; a < 4; a++) displayDrawRect(16 + 54 * a, 64, 46, 50, kBrown);
  for (uint8_t a = 0; a < 4; a++) {
    wanted = list[a];
    // The four listed items plus five of the other seven, freshly arranged.
    uint8_t all[kItems], n = 4;
    memcpy(all, list, 4);
    for (uint8_t item = 0; item < kItems; item++) {
      if (!memchr(list, item, 4)) all[n++] = item;
    }
    shuffle(all + 4, kItems - 4);
    shuffle(all, kCells);
    memcpy(shelf, all, kCells);
    for (uint8_t i = 0; i < kCells; i++) {
      int16_t x = kShelfX + (i % 3) * kCellW, y = kShelfY + (i / 3) * kCellH;
      displayFillRect(x + 1, y + 1, kCellW - 2, kCellH - 2, kEgg);
      displayDrawRect(x + 1, y + 1, kCellW - 2, kCellH - 2, kBrown);
      drawItem(shelf[i], x + kCellW / 2, y + kCellH / 2);
    }
    displayDrawRect(17 + 54 * a, 65, 44, 48, TFT_RED);  // the one being picked

    // HINT shows what to buy and restarts the clock; it costs no points.
    bool good = false, hinted = false;
    unsigned long start = millis();
    while (millis() - start < 3500) {
      drawTimer(start, 3500);
      int16_t x, y;
      if (tapped(x, y)) {
        if (!hinted && y < kHintY + kHintH + 8 && x >= kHintX && x < kHintX + kHintW) {
          hinted = true;
          drawItem(wanted, 39 + 54 * a, 89);
          start = millis();
        } else if (x >= kShelfX && x < kShelfX + 3 * kCellW && y >= kShelfY &&
                   y < kShelfY + 3 * kCellH) {
          good = shelf[(y - kShelfY) / kCellH * 3 + (x - kShelfX) / kCellW] == wanted;
          break;
        }
      }
      delay(15);
    }
    displayFillRect(17 + 54 * a, 65, 44, 48, kBg);
    if (good) drawItem(wanted, 39 + 54 * a, 89);  // into the basket
    else drawText(31 + 54 * a, 78, "X", 3, TFT_RED);
    judge(good);
  }
}

// ---- Wash / knead: rub left and right ----
constexpr uint8_t kStrokes = 6;

void rubStep(bool knead, uint8_t count) {
  // Patties are kneaded from meat, other doughs from flour.
  uint16_t lump = dish.kind == PATTY ? kMeat : 0xFF31;
  uint8_t stuff = dish.wash;
  displayFillCircle(120, 175, 85, knead ? kBoard : TFT_BLUE);
  if (!knead) displayFillCircle(120, 175, 75, TFT_CYAN);
  for (uint8_t a = 0; a < count; a++) {
    if (knead) {
      displayFillCircle(120, 175, 45, lump);
    } else if (stuff == RICE) {
      for (uint8_t i = 0; i < 24; i++) {
        displayFillCircle(90 + (i % 6) * 12, 150 + (i / 6) * 16, 4, TFT_WHITE);
      }
    } else {
      drawItem(stuff, 90, 160);
      drawItem(stuff, 150, 190);
    }

    uint8_t strokes = 0;
    int8_t way = 0;  // 1 moving right, -1 moving left
    int16_t turn = -1, last = -1;
    unsigned long start = millis();
    while (millis() - start < 2800 && strokes < kStrokes) {
      drawTimer(start, 2800);
      int16_t x, y;
      if (!readTouch(x, y) || y < 80) {
        delay(10);
        continue;
      }
      if (turn < 0) turn = last = x;
      if (abs(x - last) > 100) {  // a bad reading
        delay(10);
        continue;
      }
      last = x;
      // A stroke counts once it has gone 40 pixels from where it turned.
      int16_t d = x - turn;
      if (abs(d) >= 40 && (way == 0 || (d > 0) != (way > 0))) {
        way = d > 0 ? 1 : -1;
        turn = x;
        strokes++;
        displayFillCircle(60 + rnd(120), 110 + rnd(130), 3 + rnd(4),
                          knead ? kPink : TFT_WHITE);
        displayFillRect(12 + 36 * (strokes - 1), 66, 30, 8, TFT_DARKGREEN);
      } else if ((way > 0 && x > turn) || (way < 0 && x < turn)) {
        turn = x;  // still going the same way
      }
      delay(10);
    }
    judge(strokes >= kStrokes);
    displayFillRect(10, 64, 220, 12, kBg);
  }
}

// ---- Pour: hold to fill up to the line, then press ENTER ----
constexpr int16_t kGlassX = 70, kGlassY = 100, kGlassW = 100, kGlassH = 180;
// Stopping anywhere in the green band counts. It allows for the moment between
// seeing the line reached and the finger coming off.
constexpr int16_t kTolerance = 14;

constexpr int16_t kStreamX = 118, kStreamTop = 78;

// The jug above the glass: upright, or tipped to the left while pouring.
void drawJug(bool tipped, uint16_t liquid) {
  displayFillRect(108, 62, 104, 36, kBg);
  if (tipped) {
    for (uint8_t i = 0; i < 8; i++) {
      displayFillRect(134 + 3 * i, 64 + 4 * i, 44, 4, TFT_DARKGREY);
      if (i > 0 && i < 7) displayFillRect(138 + 3 * i, 64 + 4 * i, 36, 4, liquid);
    }
    ART(150, 80, kTipBase);  // spout and handle
  } else {
    displayFillRect(142, 66, 44, 31, TFT_DARKGREY);
    displayFillRect(146, 74, 36, 19, liquid);
    ART(150, 80, kUpright);
  }
}

constexpr int16_t kEnterX = 175, kEnterY = 252, kEnterW = 62, kEnterH = 44;

bool onEnter(int16_t x, int16_t y) { return x >= kEnterX - 4 && y >= kEnterY - 6; }

void pourStep() {
  uint16_t liquid = pgm_read_word(&kPalette[dish.pour]);
  for (uint8_t a = 0; a < 3; a++) {
    level = 0;
    levelTarget = rnd((int16_t)(60), (int16_t)(150));
    displayFillRect(kGlassX - 30, kGlassY - 2, kGlassW + 60, kGlassH + 12, kBg);
    drawJug(false, liquid);
    displayFillRect(kGlassX - 4, kGlassY, 4, kGlassH + 4, TFT_DARKGREY);
    displayFillRect(kGlassX + kGlassW, kGlassY, 4, kGlassH + 4, TFT_DARKGREY);
    displayFillRect(kGlassX, kGlassY + kGlassH, kGlassW, 4, TFT_DARKGREY);
    int16_t lineY = kGlassY + kGlassH - levelTarget;
    for (int16_t x = kGlassX - 24; x <= kGlassX + kGlassW + 4; x += kGlassW + 28) {
      displayFillRect(x, lineY - kTolerance, 20, 2 * kTolerance + 1, TFT_GREEN);
      displayFillRect(x, lineY - 1, 20, 3, TFT_BLACK);
    }

    displayFillRect(kEnterX, kEnterY, kEnterW, kEnterH, TFT_DARKGREEN);
    drawText(kEnterX + 2, kEnterY + 15, "ENTER", 2, TFT_WHITE);

    // Letting go only pauses the pour; ENTER is what gets it judged.
    bool pouring = false;
    uint8_t lifted = 0;
    fingerDown = true;
    liftedSamples = 0;
    unsigned long start = millis();
    while (millis() - start < 12000 && level < kGlassH) {  // full = overflowed
      drawTimer(start, 12000);
      int16_t x, y;
      // A new touch on the button, so a finger sliding over it does not count.
      if (tapped(x, y) && onEnter(x, y) && level > 0) break;

      if (readTouch(x, y) && !onEnter(x, y)) {
        lifted = 0;
        if (!pouring) {
          pouring = true;
          drawJug(true, liquid);
          int16_t surface = kGlassY + kGlassH - level;
          displayFillRect(kStreamX, kStreamTop, 5, surface - kStreamTop, liquid);
        }
        level++;
        displayFillRect(kGlassX, kGlassY + kGlassH - level, kGlassW, 1, liquid);
      } else if (pouring && ++lifted >= 3) {  // stop the stream
        pouring = false;
        drawJug(false, liquid);
        displayFillRect(kStreamX, 98, 5, kGlassY + kGlassH - level - 98, kBg);
      }
      delay(15);
    }
    if (pouring) {
      drawJug(false, liquid);
      displayFillRect(kStreamX, 98, 5, kGlassY + kGlassH - level - 98, kBg);
    }
    judge(abs(level - levelTarget) <= kTolerance);
  }
}

// ---- Chop ----
constexpr int16_t kFoodY = 165, kCutReach = 11;
constexpr int16_t kLineHalf = 4;  // the dashed line is 9 pixels wide

// Height of the food being chopped at screen column x.
int16_t foodHeight(int16_t x) {
  if (dish.chop == CARROT) return 56 - (x - 36) / 5;
  int16_t dx = x - 126, h = 34;  // an oval
  while ((int32_t)h * h * 8100 > 1156L * (8100 - (int32_t)dx * dx)) h--;
  return 2 * h;
}

uint16_t foodColor() {
  switch (dish.chop) {
    case CARROT: return kOrange;
    case POTATO: return 0xFF31;
    case ONION: return TFT_WHITE;
    case MUSHROOM: return kMeat;
    default: return TFT_RED;  // tomato, strawberry
  }
}

void chopStep() {
  uint16_t color = foodColor();
  displayFillRect(8, 110, 224, 120, kBoard);
  displayDrawRect(8, 110, 224, 120, kBrown);
  for (int16_t x = 36; x < 216; x += 4) {
    int16_t h = foodHeight(x + 2);
    displayFillRect(x, kFoodY - h / 2, 4, h, color);
  }

  uint8_t slots[4] = {0, 1, 2, 3};
  shuffle(slots, 4);
  for (uint8_t a = 0; a < 4; a++) {
    cutX = 60 + slots[a] * 42;
    for (int16_t y = 118; y < 216; y += 12) displayFillRect(cutX - kLineHalf, y, 2 * kLineHalf + 1, 7, TFT_BLACK);

    bool good = false;
    unsigned long start = millis();
    while (millis() - start < 1800) {
      drawTimer(start, 1800);
      int16_t x, y;
      if (tapped(x, y) && y >= 110 && y < 230) {
        good = abs(x - cutX) <= kCutReach;
        break;
      }
      delay(15);
    }
    // The dashed line becomes a cut, or disappears.
    for (int16_t x = cutX - kLineHalf; x <= cutX + kLineHalf; x++) {
      displayFillRect(x, 118, 1, 104, kBoard);  // past the last dash
      if (good && abs(x - cutX) <= 2) continue;  // leave the slit open
      int16_t h = foodHeight(x);
      displayFillRect(x, kFoodY - h / 2, 1, h, color);
    }
    judge(good);
  }
}

// ---- Crack eggs ----
constexpr int16_t kGaugeX = 20, kGaugeW = 200, kGaugeY = 260, kZoneX = 101, kZoneW = 38;

// Repaints the part of the gauge in [x, x + w).
void drawGaugePart(int16_t x, int16_t w) {
  for (int16_t i = x; i < x + w; i++) {
    bool zone = i >= kZoneX && i < kZoneX + kZoneW;
    displayFillRect(i, kGaugeY, 1, 24, zone ? TFT_DARKGREEN : TFT_DARKGREY);
  }
}

void crackStep() {
  for (uint8_t i = 0; i < 12; i++) {  // bowl
    displayFillRect(50 + 4 * i, 180 + 5 * i, 140 - 8 * i, 5, TFT_BLUE);
  }
  displayFillRect(50, 176, 140, 4, TFT_WHITE);
  uint8_t yolks = 0;
  for (uint8_t a = 0; a < 3; a++) {
    displayFillRect(70, 70, 100, 70, kBg);
    drawItem(EGG, 120, 105);
    drawGaugePart(kGaugeX, kGaugeW);
    markerX = kGaugeX;
    int8_t v = 5;

    bool good = false;
    unsigned long start = millis();
    while (millis() - start < 3500) {
      drawTimer(start, 3500);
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
      displayFillCircle(90 + 30 * yolks++, 162, 13, TFT_YELLOW);
    } else {  // smashed
      for (uint8_t i = 0; i < 14; i++) {
        displayFillRect(78 + rnd(76), 78 + rnd(52), 8, 6, i % 3 ? TFT_WHITE : TFT_YELLOW);
      }
    }
    judge(good);
  }
}

// ---- Stir ----
constexpr int16_t kPanX = 120, kPanY = 175, kPanR = 92;

void drawPan(uint16_t inside) {
  displayFillRect(205, kPanY - 9, 32, 18, kBrown);  // handle
  displayFillCircle(kPanX, kPanY, kPanR, TFT_BLACK);
  displayFillCircle(kPanX, kPanY, kPanR - 10, inside);
}

// The food in the pan, turned by a quarter for each `turn`.
void drawPieces(uint8_t turn, uint16_t erase) {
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
    uint16_t c = erase;
    if (!erase) c = pgm_read_word(&kPalette[dish.bits[i % 3]]);
    displayFillCircle(kPanX + dx, kPanY + dy, 7, c);
  }
}

void stirStep(uint8_t count) {
  uint16_t inside = pgm_read_word(&kPalette[dish.pot]);
  drawPan(inside);
  uint8_t turn = 0;
  drawPieces(turn, 0);
  for (uint8_t a = 0; a < count; a++) {
    char buf[] = "TURN 1";
    buf[5] = '1' + a;
    displayFillRect(60, 64, 120, 16, kBg);
    drawCentered(64, buf, 2, TFT_BLACK);

    // One full circle is four quarter steps the same way round.
    int8_t quarters = 0, last = -1;
    unsigned long start = millis();
    while (millis() - start < 3000 && abs(quarters) < 4) {
      drawTimer(start, 3000);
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
          drawPieces(turn, inside);
          turn += d;
          drawPieces(turn, 0);
        }
      }
      last = q;
      delay(10);
    }
    judge(abs(quarters) >= 4);
  }
}

// ---- Fry ----
enum Doneness : uint8_t { RAW, READY, BURNT };
uint8_t doneness;

void fryStep() {
  bool meat = dish.meat;
  drawPan(TFT_DARKGREY);
  for (uint8_t a = 0; a < 3; a++) {
    doneness = RAW;
    displayFillCircle(kPanX, kPanY, 60, meat ? kPink : kPale);
    uint16_t turnsReady = rnd(1200, 3000), burns = turnsReady + 650;

    bool good = false;
    unsigned long start = millis();
    while (millis() - start < burns + 900u) {
      unsigned long t = millis() - start;
      drawTimer(start, burns + 900u);
      if (doneness == RAW && t >= turnsReady) {
        doneness = READY;
        displayFillCircle(kPanX, kPanY, 60, meat ? kMeat : kGold);
      } else if (doneness == READY && t >= burns) {
        doneness = BURNT;
        displayFillCircle(kPanX, kPanY, 60, kBurnt);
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

// ---- Plate: drop each part while the spoon is over the plate ----
constexpr int16_t kDropReach = 18, kSpoonY = 150;

void plateStep() {
  drawPlate();
  displayFillRect(120 - kDropReach, kPlateY + 16, 2 * kDropReach, 5, TFT_DARKGREEN);
  served = 0;
  int8_t v = 5;
  markerX = 30;
  for (uint8_t a = 0; a < kParts; a++) {
    bool good = false;
    unsigned long start = millis();
    while (millis() - start < 3500) {
      drawTimer(start, 3500);
      int16_t x, y;
      if (tapped(x, y)) {
        good = abs(markerX - 120) <= kDropReach;
        break;
      }
      displayFillRect(markerX - 12, kSpoonY, 25, 14, kBg);
      markerX += v;
      if (markerX <= 20 || markerX >= 220) v = -v;
      displayFillRect(markerX - 12, kSpoonY, 25, 8, TFT_DARKGREY);  // the spoon
      displayFillRect(markerX - 2, kSpoonY + 8, 5, 6, TFT_DARKGREY);
      delay(15);
    }
    if (good) {
      served |= 1 << a;
      drawPart(a);
    } else {  // spilled beside the plate
      for (uint8_t i = 0; i < 6; i++) {
        displayFillRect(8 + rnd(20) + (i & 1) * 196, kPlateY + rnd(24), 7, 5, kBrown);
      }
    }
    judge(good);
  }
  delay(600);
}

// ---- Screens ----
uint8_t vacuumRound;  // floors cleaned so far

Mode titleScreen() {
  clearScreen();
  drawCentered(20, "HOME", 4, kBrown);
  drawBear(120, 110, 1);
  displayFillRect(20, 145, 200, 50, TFT_RED);
  drawCentered(163, "COOKING", 2, TFT_WHITE);
  displayFillRect(20, 202, 200, 50, TFT_BLUE);
  drawCentered(220, "VACUUM", 2, TFT_WHITE);
  displayFillRect(20, 259, 200, 50, TFT_DARKGREEN);
  drawCentered(277, "DRIVING TEST", 2, TFT_WHITE);

  int16_t x, y;
  fingerDown = true;  // a finger still down from the last game is not a pick
  liftedSamples = 0;
  while (true) {
    if (tapped(x, y) && x >= 20 && x < 220) {
      // The last button has no lower edge: the bottom is hard to touch.
      if (y >= 255 || (y >= 145 && y < 195) || (y >= 202 && y < 252)) break;
    }
    delay(15);
  }
  seedRandom(micros());
  return y >= 255 ? DRIVE : y >= 202 ? CLEAN : COOK;
}

void loadDish(uint8_t i) {
  dishIndex = i;
  memcpy_P(&dish, &kDishList[i], sizeof(dish));
}

// Deals the next dish: all twenty come up once before any repeats.
void orderScreen() {
  if (!bagLeft) {
    for (uint8_t i = 0; i < kDishes; i++) bag[i] = i;
    bagLeft = kDishes;
  }
  uint8_t pick = rnd(bagLeft);
  // The last dish of one round must not open the next.
  if (bagLeft == kDishes && bag[pick] == dishIndex) pick = (pick + 1) % kDishes;
  loadDish(bag[pick]);
  bag[pick] = bag[--bagLeft];

  clearScreen();
  drawCentered(50, "TODAY", 4, kBrown);
  drawCentered(110, dish.name, 3, TFT_RED);
  drawPlate();
  for (uint8_t i = 0; i < kParts; i++) drawPart(i);
  delay(2500);
}

void resultScreen() {
  clearScreen();
  drawBear(120, 76, score >= 70 ? 1 : score >= 40 ? 0 : 2);
  drawCentered(130, dish.name, 2, kBrown);
  drawPlate();
  for (uint8_t i = 0; i < kParts; i++) {
    if (served & (1 << i)) drawPart(i);  // only what was really served
  }
  char buf[10] = "SCORE ";
  itoa(score, buf + 6, 10);
  drawCentered(270, buf, 3, TFT_RED);
  drawCentered(298, score == 100 ? "PERFECT" : score >= 70 ? "GREAT" : score >= 40 ? "NOT BAD" : "TRY AGAIN",
               2, kBrown);
  delay(1500);
  waitTap();
}

void cook() {
  static const char *const names[] = {"BUY", "WASH", "KNEAD", "POUR", "CHOP",
                                      "STIR", "CRACK", "FRY", "PLATE"};
  static const char *const hints[] = {"BUY IN ORDER",  "RUB LEFT RIGHT", "RUB LEFT RIGHT",
                                      "FILL AND ENTER",  "TAP THE LINE",   "DRAW CIRCLES",
                                      "STOP ON GREEN", "TAP WHEN GOLD",  "DROP ON PLATE"};
  score = 0;
  for (uint8_t step = 0; step < kMaxSteps; step++) {
    uint8_t mini = pgm_read_byte(&kRecipes[dish.kind][step].mini);
    uint8_t count = pgm_read_byte(&kRecipes[dish.kind][step].count);
    startStep(step, names[mini], mini == FRY && dish.meat ? "TAP WHEN BROWN" : hints[mini]);
    switch (mini) {
      case BUY: buyStep(); break;
      case WASH: rubStep(false, count); break;
      case KNEAD: rubStep(true, count); break;
      case POUR: pourStep(); break;
      case CHOP: chopStep(); break;
      case STIR: stirStep(count); break;
      case CRACK: crackStep(); break;
      case FRY: fryStep(); break;
      case PLATE: plateStep(); break;
    }
  }
}

void setup() {
  displayInit();
}

void loop() {
  Mode mode = titleScreen();
  if (mode == COOK) {
    orderScreen();
    cook();
    resultScreen();
  } else if (mode == CLEAN) {
    cleanKitchen(vacuumRound);
    if (vacuumRound < 250) vacuumRound++;
  } else {
    playCourse();
  }
}
