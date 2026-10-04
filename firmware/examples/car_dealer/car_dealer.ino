// Used-car lot game for the 2.4" ILI9341 UNO shield.
// Portrait orientation, same as sand_timer/calculator/car_game. A 5x15
// grid represents lot spaces; each starts stocked with a randomly
// generated car. Tapping an occupied space opens a detail screen (make,
// model, year, mileage, MPG, accident history) with SELL/CANCEL buttons;
// SELL empties the space (drawn black), CANCEL just closes the detail
// screen unchanged. Tapping an empty space generates a new random car
// for it (drawn from a small fixed pool of make/model combos) and opens
// the same detail screen.
//
// Uses this project's own register-level display driver (display.h/.cpp)
// - see docs/known-issues.md for why a display library isn't used here.
// Touch calibration below is the same portrait-orientation measurement
// used by sand_timer/calculator/car_game (same board, same orientation).
//
// This is the first example needing real text (car makes/models, field
// labels), so it adds a small hand-authored 5x7 pixel font instead of
// pulling in a display/text library - consistent with the rest of this
// project's "no display library" approach (see CLAUDE.md). Uppercase
// letters, digits, space and colon only; all text is shown upper-case.
//
// Known display pitfalls from earlier examples, deliberately avoided
// here:
// - Screen-edge flicker (docs/known-issues.md): both screens (grid and
//   detail) redraw a 3px white border after every full clear, same as
//   sand_timer/calculator/car_game.
// - A full-panel clear must never be followed by forgetting to redraw
//   that border (bit car_game/sand_timer bugs) - drawGrid() and
//   detail::drawInfo() both call their border helper as the last step.
// - Blocking delay() as a touch debounce previously froze car_game's
//   gameplay for the debounce window - this sketch uses a millis()-based
//   non-blocking debounce from the start.
// - Nothing here is drawn with a size that can exceed its own panel
//   (grid cells tile exactly into cellW*kCols == displayWidth(); the
//   detail screen's info area and button row are fixed, non-overlapping
//   regions) - no clipping logic needed because nothing moves or grows.

#include "display.h"
#include <TouchScreen.h>
#include <stdlib.h>
#include <string.h>
#include <avr/pgmspace.h>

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

// ---- Hand-authored 5x7 pixel font: A-Z, 0-9, space, colon. ----
// Each glyph is 7 rows; each row's lower 5 bits are pixels, MSB-first
// (bit 4 = leftmost column). Binary literals are used instead of hex so
// the bit pattern reads the same as the letter's shape.
//
// Glyph tables are PROGMEM (flash, not RAM) - at 38 glyphs x 7 bytes
// this was the single biggest RAM consumer in the sketch. Every read
// through one of these arrays must go through pgm_read_byte() (see
// drawChar() below), never a plain [] index - on AVR's Harvard
// architecture, flash and RAM are different address spaces, and a plain
// read at a flash address silently returns the wrong data instead of
// erroring.
namespace font {
constexpr int16_t kGlyphW = 5;
constexpr int16_t kGlyphH = 7;

const uint8_t kA[7] PROGMEM = {0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001};
const uint8_t kB[7] PROGMEM = {0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110};
const uint8_t kC[7] PROGMEM = {0b01111, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b01111};
const uint8_t kD[7] PROGMEM = {0b11110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b11110};
const uint8_t kE[7] PROGMEM = {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111};
const uint8_t kF[7] PROGMEM = {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000};
const uint8_t kG[7] PROGMEM = {0b01111, 0b10000, 0b10000, 0b10111, 0b10001, 0b10001, 0b01111};
const uint8_t kH[7] PROGMEM = {0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001};
const uint8_t kI[7] PROGMEM = {0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b11111};
const uint8_t kJ[7] PROGMEM = {0b00111, 0b00010, 0b00010, 0b00010, 0b00010, 0b10010, 0b01100};
const uint8_t kK[7] PROGMEM = {0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001};
const uint8_t kL[7] PROGMEM = {0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111};
const uint8_t kM[7] PROGMEM = {0b10001, 0b11011, 0b10101, 0b10001, 0b10001, 0b10001, 0b10001};
const uint8_t kN[7] PROGMEM = {0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001, 0b10001};
const uint8_t kO[7] PROGMEM = {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110};
const uint8_t kP[7] PROGMEM = {0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000};
const uint8_t kQ[7] PROGMEM = {0b01110, 0b10001, 0b10001, 0b10001, 0b10101, 0b10010, 0b01101};
const uint8_t kR[7] PROGMEM = {0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001};
const uint8_t kS[7] PROGMEM = {0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110};
const uint8_t kT[7] PROGMEM = {0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100};
const uint8_t kU[7] PROGMEM = {0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110};
const uint8_t kV[7] PROGMEM = {0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100};
const uint8_t kW[7] PROGMEM = {0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b11011, 0b10001};
const uint8_t kX[7] PROGMEM = {0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001};
const uint8_t kY[7] PROGMEM = {0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100};
const uint8_t kZ[7] PROGMEM = {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111};

const uint8_t k0[7] PROGMEM = {0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110};
const uint8_t k1[7] PROGMEM = {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110};
const uint8_t k2[7] PROGMEM = {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111};
const uint8_t k3[7] PROGMEM = {0b01110, 0b10001, 0b00001, 0b00110, 0b00001, 0b10001, 0b01110};
const uint8_t k4[7] PROGMEM = {0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010};
const uint8_t k5[7] PROGMEM = {0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110};
const uint8_t k6[7] PROGMEM = {0b00110, 0b01000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110};
const uint8_t k7[7] PROGMEM = {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000};
const uint8_t k8[7] PROGMEM = {0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110};
const uint8_t k9[7] PROGMEM = {0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00010, 0b01100};

const uint8_t kSpace[7] PROGMEM = {0, 0, 0, 0, 0, 0, 0};
const uint8_t kColon[7] PROGMEM = {0, 0b00100, 0, 0, 0, 0b00100, 0};
const uint8_t kComma[7] PROGMEM = {0, 0, 0, 0, 0, 0b00110, 0b00100};
const uint8_t kPeriod[7] PROGMEM = {0, 0, 0, 0, 0, 0, 0b00100};

const uint8_t *const kLetters[26] = {
    kA, kB, kC, kD, kE, kF, kG, kH, kI, kJ, kK, kL, kM,
    kN, kO, kP, kQ, kR, kS, kT, kU, kV, kW, kX, kY, kZ,
};
const uint8_t *const kDigits[10] = {k0, k1, k2, k3, k4, k5, k6, k7, k8, k9};

const uint8_t *glyphFor(char c) {
  if (c >= 'A' && c <= 'Z') return kLetters[c - 'A'];
  if (c >= '0' && c <= '9') return kDigits[c - '0'];
  if (c == ':') return kColon;
  if (c == ',') return kComma;
  if (c == '.') return kPeriod;
  return kSpace; // space and anything unsupported
}

// Merges consecutive lit pixels within a row into one displayFillRect
// call instead of one call per pixel - matters here since this sketch
// draws far more text than any other example.
void drawChar(int16_t x, int16_t y, char c, uint8_t scale, uint16_t color) {
  const uint8_t *g = glyphFor(c);
  for (int16_t row = 0; row < kGlyphH; row++) {
    uint8_t bits = pgm_read_byte(&g[row]);
    int16_t col = 0;
    while (col < kGlyphW) {
      if (bits & (0x10 >> col)) {
        int16_t start = col;
        while (col < kGlyphW && (bits & (0x10 >> col))) col++;
        int16_t len = col - start;
        displayFillRect(x + start * scale, y + row * scale, len * scale, scale, color);
      } else {
        col++;
      }
    }
  }
}

int16_t textWidth(const char *s, uint8_t scale) {
  return (int16_t)strlen(s) * (kGlyphW + 1) * scale;
}

void drawText(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color) {
  int16_t cx = x;
  for (const char *p = s; *p; p++) {
    drawChar(cx, y, *p, scale, color);
    cx += (kGlyphW + 1) * scale;
  }
}
} // namespace font

// ---- A small fixed pool of makes, each with its own small pool of
// models, to draw from - this is the "database" of possible listings.
// Models are only randomized within their own make's list, so every
// generated car is still a realistic combination (never e.g. a "FORD
// SOUL"), while each make now has more than one possible model.
namespace cardb {
// Every make/model name string lives in PROGMEM (flash) - these were
// the other big RAM consumer, especially once each make got 3 models
// instead of 1. The pointer arrays below (kToyotaModels[] etc. and
// kMakes[] itself) stay in ordinary RAM for simplicity - only the
// actual characters are in flash. Read a single character with
// pgm_read_byte() (e.g. the grid-cell hint letter), or a whole name
// with strcpy_P() into a local buffer (e.g. the detail screen) - never
// dereference these pointers directly.
const char kToyota[] PROGMEM = "TOYOTA";
const char kCorolla[] PROGMEM = "COROLLA";
const char kCamry[] PROGMEM = "CAMRY";
const char kRav4[] PROGMEM = "RAV4";
const char *const kToyotaModels[] = {kCorolla, kCamry, kRav4};

const char kHonda[] PROGMEM = "HONDA";
const char kCivic[] PROGMEM = "CIVIC";
const char kAccord[] PROGMEM = "ACCORD";
const char kCrv[] PROGMEM = "CRV";
const char *const kHondaModels[] = {kCivic, kAccord, kCrv};

const char kFord[] PROGMEM = "FORD";
const char kFocus[] PROGMEM = "FOCUS";
const char kFusion[] PROGMEM = "FUSION";
const char kEscape[] PROGMEM = "ESCAPE";
const char *const kFordModels[] = {kFocus, kFusion, kEscape};

const char kHyundai[] PROGMEM = "HYUNDAI";
const char kElantra[] PROGMEM = "ELANTRA";
const char kSonata[] PROGMEM = "SONATA";
const char kTucson[] PROGMEM = "TUCSON";
const char *const kHyundaiModels[] = {kElantra, kSonata, kTucson};

const char kKia[] PROGMEM = "KIA";
const char kSoul[] PROGMEM = "SOUL";
const char kForte[] PROGMEM = "FORTE";
const char kSportage[] PROGMEM = "SPORTAGE";
const char *const kKiaModels[] = {kSoul, kForte, kSportage};

const char kChevy[] PROGMEM = "CHEVY";
const char kMalibu[] PROGMEM = "MALIBU";
const char kCruze[] PROGMEM = "CRUZE";
const char kEquinox[] PROGMEM = "EQUINOX";
const char *const kChevyModels[] = {kMalibu, kCruze, kEquinox};

const char kNissan[] PROGMEM = "NISSAN";
const char kSentra[] PROGMEM = "SENTRA";
const char kAltima[] PROGMEM = "ALTIMA";
const char kRogue[] PROGMEM = "ROGUE";
const char *const kNissanModels[] = {kSentra, kAltima, kRogue};

const char kMazda[] PROGMEM = "MAZDA";
const char kMazda3[] PROGMEM = "MAZDA3";
const char kMazda6[] PROGMEM = "MAZDA6";
const char kCx5[] PROGMEM = "CX5";
const char *const kMazdaModels[] = {kMazda3, kMazda6, kCx5};

const char kSubaru[] PROGMEM = "SUBARU";
const char kImpreza[] PROGMEM = "IMPREZA";
const char kLegacy[] PROGMEM = "LEGACY";
const char kOutback[] PROGMEM = "OUTBACK";
const char *const kSubaruModels[] = {kImpreza, kLegacy, kOutback};

const char kVw[] PROGMEM = "VW";
const char kJetta[] PROGMEM = "JETTA";
const char kGolf[] PROGMEM = "GOLF";
const char kTiguan[] PROGMEM = "TIGUAN";
const char *const kVwModels[] = {kJetta, kGolf, kTiguan};

struct Make {
  const char *name; // PROGMEM string
  const char *const *models; // RAM array of PROGMEM string pointers
  uint8_t modelCount;
};
const Make kMakes[] = {
    {kToyota, kToyotaModels, 3},  {kHonda, kHondaModels, 3},
    {kFord, kFordModels, 3},      {kHyundai, kHyundaiModels, 3},
    {kKia, kKiaModels, 3},        {kChevy, kChevyModels, 3},
    {kNissan, kNissanModels, 3},  {kMazda, kMazdaModels, 3},
    {kSubaru, kSubaruModels, 3},  {kVw, kVwModels, 3},
};
constexpr uint8_t kMakeCount = sizeof(kMakes) / sizeof(kMakes[0]);

constexpr uint16_t kYearBase = 2008;
constexpr uint8_t kYearSpan = 16;      // 2008-2023
constexpr uint8_t kMpgMin = 15, kMpgMax = 45;
constexpr uint8_t kMileageKMin = 5, kMileageKMax = 150; // thousands of miles
constexpr uint8_t kAccidentPercent = 25;

// Rough estimated-price model, not a real valuation: newer and
// lower-mileage cars are worth more, an accident knocks a flat amount
// off, and everything is floored so nothing prices out negative.
// Amounts are in Korean won.
constexpr long kPriceNew = 20000000;
constexpr long kPricePerYearOld = 800000;
constexpr long kPricePerThousandMiles = 50000;
constexpr long kAccidentDeduction = 1500000;
constexpr long kPriceFloor = 500000;
} // namespace cardb

// ---- Layout ----
namespace layout {
constexpr int16_t kCols = 5;
constexpr int16_t kRows = 15;
constexpr int16_t kCellCount = kCols * kRows; // 75
int16_t cellW; // = displayWidth() / kCols, exact (48)
int16_t cellH; // = displayHeight() / kRows, ~21 with a few px unused at
               // the bottom - harmless, matches the "approximately 5x15"
               // grid asked for exactly.

constexpr int16_t kButtonAreaH = 60;
constexpr int16_t kBorderThick = 3; // masks this panel's known edge-flicker artifact
int16_t buttonTop;
int16_t colW; // SELL | CANCEL, half the screen each
} // namespace layout

using namespace layout;

struct CarListing {
  bool occupied;
  uint8_t make;
  uint8_t model;
  uint8_t yearOffset;
  uint8_t mpg;
  uint8_t mileageK;
  bool accident;
};
CarListing lot[kCellCount];

enum ScreenState { SCREEN_GRID, SCREEN_DETAIL };
ScreenState screen = SCREEN_GRID;
int8_t selectedIndex = -1;

unsigned long lastTouchMs = 0;
constexpr unsigned long kDebounceMs = 250;

void generateCar(uint8_t idx) {
  CarListing &c = lot[idx];
  c.occupied = true;
  c.make = random(0, cardb::kMakeCount);
  c.model = random(0, cardb::kMakes[c.make].modelCount);
  c.yearOffset = random(0, cardb::kYearSpan);
  c.mpg = random(cardb::kMpgMin, cardb::kMpgMax + 1);
  c.mileageK = random(cardb::kMileageKMin, cardb::kMileageKMax + 1);
  c.accident = random(0, 100) < cardb::kAccidentPercent;
}

// Derived from the stored fields rather than stored itself - keeps the
// per-cell RAM footprint the same even though this adds a new field to
// the detail screen.
long computePrice(const CarListing &c) {
  uint8_t ageYears = cardb::kYearSpan - 1 - c.yearOffset; // 0 = newest possible year
  long price = cardb::kPriceNew - (long)ageYears * cardb::kPricePerYearOld -
               (long)c.mileageK * cardb::kPricePerThousandMiles;
  if (c.accident) price -= cardb::kAccidentDeduction;
  return (price < cardb::kPriceFloor) ? cardb::kPriceFloor : price;
}

// Formats a non-negative value with thousands separators (e.g.
// 19750000 -> "19,750,000") - won amounts are large enough that the raw
// digit string is hard to read at a glance otherwise.
void formatWithCommas(long value, char *out, size_t outSize) {
  char raw[12];
  ltoa(value, raw, 10);
  int16_t rawLen = (int16_t)strlen(raw);
  size_t outIdx = 0;
  for (int16_t i = 0; i < rawLen && outIdx + 1 < outSize; i++) {
    if (i > 0 && (rawLen - i) % 3 == 0 && outIdx + 1 < outSize) out[outIdx++] = ',';
    out[outIdx++] = raw[i];
  }
  out[outIdx] = '\0';
}

int16_t cellX(int16_t col) { return col * cellW; }
int16_t cellY(int16_t row) { return row * cellH; }

// Full-perimeter border: the grid screen has no buttons anywhere to
// naturally cover an edge, unlike the other examples' button rows.
void drawGridBorder() {
  displayFillRect(0, 0, displayWidth(), kBorderThick, TFT_WHITE);
  displayFillRect(0, displayHeight() - kBorderThick, displayWidth(), kBorderThick, TFT_WHITE);
  displayFillRect(0, 0, kBorderThick, displayHeight(), TFT_WHITE);
  displayFillRect(displayWidth() - kBorderThick, 0, kBorderThick, displayHeight(), TFT_WHITE);
}

// Top/left/right only - the SELL/CANCEL row below covers the bottom
// edge and the outer left/right edges of its own strip.
void drawDetailBorder() {
  displayFillRect(0, 0, displayWidth(), kBorderThick, TFT_WHITE);
  displayFillRect(0, 0, kBorderThick, buttonTop, TFT_WHITE);
  displayFillRect(displayWidth() - kBorderThick, 0, kBorderThick, buttonTop, TFT_WHITE);
}

void drawCell(int16_t idx) {
  int16_t row = idx / kCols, col = idx % kCols;
  int16_t x = cellX(col), y = cellY(row);
  uint16_t fill = lot[idx].occupied ? TFT_BLUE : TFT_BLACK;
  displayFillRect(x, y, cellW, cellH, fill);
  displayDrawRect(x, y, cellW, cellH, TFT_DARKGREY);
  if (lot[idx].occupied) {
    // A single-letter hint (the make's first letter) so an occupied lot
    // is recognizable at a glance - full details are one tap away.
    char letter = pgm_read_byte(cardb::kMakes[lot[idx].make].name);
    int16_t gx = x + (cellW - font::kGlyphW * 2) / 2;
    int16_t gy = y + (cellH - font::kGlyphH * 2) / 2;
    font::drawChar(gx, gy, letter, 2, TFT_WHITE);
  }
}

void drawGrid() {
  displayFillRect(0, 0, displayWidth(), displayHeight(), TFT_BLACK);
  for (int16_t i = 0; i < kCellCount; i++) drawCell(i);
  drawGridBorder();
}

void drawDetailButtons() {
  displayFillRect(0, buttonTop, displayWidth(), kButtonAreaH, TFT_BLACK);
  displayDrawRect(0, buttonTop, colW, kButtonAreaH, TFT_GREEN);
  displayDrawRect(colW, buttonTop, colW, kButtonAreaH, TFT_WHITE);

  constexpr uint8_t kScale = 2;
  int16_t sellW = font::textWidth("SELL", kScale);
  int16_t labelY = buttonTop + (kButtonAreaH - font::kGlyphH * kScale) / 2;
  font::drawText((colW - sellW) / 2, labelY, "SELL", kScale, TFT_GREEN);

  int16_t cancelW = font::textWidth("CANCEL", kScale);
  font::drawText(colW + (colW - cancelW) / 2, labelY, "CANCEL", kScale, TFT_WHITE);
}

// Draws one label/value row and returns the y for the next one.
constexpr int16_t kInfoScale = 2;
constexpr int16_t kInfoLabelX = 10;
constexpr int16_t kInfoValueX = 130; // clears the widest label ("ACCIDENT") with room to spare
constexpr int16_t kInfoLineGap = 35;

int16_t drawInfoLine(int16_t y, const char *label, const char *value) {
  font::drawText(kInfoLabelX, y, label, kInfoScale, TFT_WHITE);
  font::drawText(kInfoValueX, y, value, kInfoScale, TFT_YELLOW);
  return y + kInfoLineGap;
}

// The won amount + " WON" can run to 15 characters, too wide for the
// value column at the normal scale - drawn smaller instead of wrapping
// to a second line (which would need more vertical room than the panel
// has left below the other 6 fields).
int16_t drawPriceLine(int16_t y, long price) {
  char buf[16];
  // Shown in thousands of won (all price constants are exact multiples
  // of 1000, so this divides evenly): "20,000 K" instead of
  // "20,000,000 WON"/"K.KRW" - short enough to fit the value column at
  // the same scale as every other field ("K.KRW" was too wide there).
  formatWithCommas(price / 1000, buf, sizeof(buf));
  strcat(buf, " K");
  return drawInfoLine(y, "PRICE", buf);
}

void drawDetail(uint8_t idx) {
  displayFillRect(0, 0, displayWidth(), buttonTop, TFT_BLACK);

  const CarListing &c = lot[idx];
  const cardb::Make &mk = cardb::kMakes[c.make];
  char buf[12];
  int16_t y = 20;

  // mk.name and the model name are PROGMEM pointers - copy each into a
  // small RAM buffer so drawInfoLine()/font::drawText() (which read a
  // plain RAM C-string) can use them as-is. 10 bytes comfortably covers
  // the longest make ("HYUNDAI") and model ("SPORTAGE") plus the
  // terminator.
  char makeBuf[10], modelBuf[10];
  strcpy_P(makeBuf, mk.name);
  strcpy_P(modelBuf, mk.models[c.model]); // mk.models[] is a plain RAM
                                           // pointer array; only the
                                           // string it points to is PROGMEM
  y = drawInfoLine(y, "MAKE", makeBuf);
  y = drawInfoLine(y, "MODEL", modelBuf);

  itoa(cardb::kYearBase + c.yearOffset, buf, 10);
  y = drawInfoLine(y, "YEAR", buf);

  ultoa((unsigned long)c.mileageK * 1000UL, buf, 10);
  y = drawInfoLine(y, "MILES", buf);

  itoa(c.mpg, buf, 10);
  y = drawInfoLine(y, "MPG", buf);

  y = drawInfoLine(y, "ACCIDENT", c.accident ? "YES" : "NO");

  y = drawPriceLine(y, computePrice(c));

  drawDetailButtons();
  drawDetailBorder();
}

void openDetail(int16_t idx) {
  selectedIndex = idx;
  if (!lot[idx].occupied) generateCar(idx);
  screen = SCREEN_DETAIL;
  drawDetail(idx);
}

void closeDetail(bool sell) {
  if (sell) lot[selectedIndex].occupied = false;
  selectedIndex = -1;
  screen = SCREEN_GRID;
  drawGrid();
}

void setup() {
  Serial.begin(9600);
  displayInit();
  randomSeed(analogRead(A5)); // A5 is unused by the LCD/touch wiring - see docs/ICD.md

  cellW = displayWidth() / kCols;
  cellH = displayHeight() / kRows;
  buttonTop = displayHeight() - kButtonAreaH;
  colW = displayWidth() / 2;

  for (int16_t i = 0; i < kCellCount; i++) generateCar(i); // lot starts fully stocked
  drawGrid();
}

void loop() {
  TSPoint p = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);

  if (p.z < MINPRESSURE || p.z > MAXPRESSURE) return;

  unsigned long now = millis();
  if (now - lastTouchMs < kDebounceMs) return;

  int16_t x = map(p.x, TS_X_LEFT, TS_X_RIGHT, 0, displayWidth());
  int16_t y = map(p.y, TS_Y_TOP, TS_Y_BOTTOM, 0, displayHeight());

  if (screen == SCREEN_GRID) {
    int16_t col = x / cellW;
    int16_t row = y / cellH;
    if (col < 0 || col >= kCols || row < 0 || row >= kRows) return;
    lastTouchMs = now;
    openDetail(row * kCols + col);
  } else {
    if (y < buttonTop) return;
    lastTouchMs = now;
    closeDetail(x < colW); // left half = SELL, right half = CANCEL
  }
}
