// Touch bring-up test for the 2.4" ILI9341 UNO shield.
// Draws a color palette; touching a swatch selects a color, touching the
// canvas below draws a dot in that color. Validates the resistive touch
// pin map against docs/ICD.md.
//
// NOTE: the touch pins alias the LCD data-bus/control pins (see ICD.md),
// so pinMode() must be restored after every getPoint() call before the
// next LCD write.

#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>
#include <TouchScreen.h>

// Verified on the physical board with MCUFRIEND_kbv's diagnose_Touchpins
// example - differs from the wiring assumed in earlier docs.
#define YP A1
#define XM A2
#define YM 7
#define XP 6

// Raw ADC calibration range for this touch panel - adjust per physical unit.
#define TS_MINX 150
#define TS_MAXX 920
#define TS_MINY 120
#define TS_MAXY 940

// Verified on the physical board: untouched reads z=0, real touches ranged
// roughly 400-3600 (much higher than the commonly-cited ~1000 ceiling).
#define MINPRESSURE 10
#define MAXPRESSURE 4000

MCUFRIEND_kbv tft;
TouchScreen ts(XP, YP, XM, YM, 300);

const uint16_t PALETTE[] = {TFT_RED, TFT_YELLOW, TFT_GREEN,
                             TFT_CYAN, TFT_BLUE, TFT_MAGENTA};
const uint8_t PALETTE_COUNT = sizeof(PALETTE) / sizeof(PALETTE[0]);
const uint16_t SWATCH_SIZE = 40;
const uint8_t PEN_RADIUS = 3;

uint16_t currentColor = TFT_RED;

void drawPalette() {
  for (uint8_t i = 0; i < PALETTE_COUNT; i++) {
    tft.fillRect(i * SWATCH_SIZE, 0, SWATCH_SIZE, SWATCH_SIZE, PALETTE[i]);
  }
}

void highlightSelected() {
  for (uint8_t i = 0; i < PALETTE_COUNT; i++) {
    uint16_t border = (PALETTE[i] == currentColor) ? TFT_WHITE : PALETTE[i];
    tft.drawRect(i * SWATCH_SIZE, 0, SWATCH_SIZE, SWATCH_SIZE, border);
  }
}

void setup() {
  Serial.begin(9600);

  tft.reset(); // hardware-reset the panel; avrdude only resets the ATmega

  // readID()'s register read-back proved unreliable on this board (caused
  // intermittent garbled/white-screen init); the confirmed ID is
  // hardcoded instead. See docs/known-issues.md.
  uint16_t id = 0x9341;
  tft.begin(id);
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  drawPalette();
  highlightSelected();
}

void loop() {
  TSPoint p = ts.getPoint();

  // getPoint() repurposes XM/YP as outputs; restore them for the LCD bus.
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);

  if (p.z < MINPRESSURE || p.z > MAXPRESSURE) {
    return;
  }

  int16_t x = map(p.x, TS_MINX, TS_MAXX, tft.width(), 0);
  int16_t y = map(p.y, TS_MINY, TS_MAXY, tft.height(), 0);

  if (y < SWATCH_SIZE) {
    uint8_t index = x / SWATCH_SIZE;
    if (index < PALETTE_COUNT) {
      currentColor = PALETTE[index];
      highlightSelected();
    }
    return;
  }

  tft.fillCircle(x, y, PEN_RADIUS, currentColor);
}
