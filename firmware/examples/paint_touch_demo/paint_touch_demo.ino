// Touch paint demo for the 2.4" ILI9341 UNO shield.
// Draws a color palette; touching a swatch selects a color, touching the
// canvas below draws a dot in that color.
//
// Uses the project's own register-level display driver (display.h/.cpp,
// shared with firmware/ili9341_shield) instead of MCUFRIEND_kbv or the
// panel manufacturer's LCDWIKI_KBV library - both produced a garbled/hazy
// screen on this specific board during sustained bulk pixel writes. See
// docs/known-issues.md for the investigation.
//
// NOTE: the touch pins alias the LCD data-bus/control pins (see ICD.md),
// so pinMode() must be restored after every getPoint() call before the
// next LCD write.

#include "display.h"
#include <TouchScreen.h>
#include <math.h>

// Verified on the physical board with MCUFRIEND_kbv's diagnose_Touchpins
// example - differs from the wiring assumed in earlier docs.
#define YP A1
#define XM A2
#define YM 7
#define XP 6

// Raw ADC calibration, measured directly on this board by touching visible
// corner markers (see docs/known-issues.md). The axes are swapped versus
// what's typically assumed: raw X tracks the screen's vertical position,
// and raw Y tracks the screen's horizontal position.
#define TS_X_TOP 927    // raw X reading at the top edge (screen y=0)
#define TS_X_BOTTOM 200 // raw X reading at the bottom edge
#define TS_Y_LEFT 948   // raw Y reading at the left edge (screen x=0)
#define TS_Y_RIGHT 199  // raw Y reading at the right edge

// Verified on the physical board: untouched reads z=0, real touches ranged
// roughly 400-3600 (much higher than the commonly-cited ~1000 ceiling).
#define MINPRESSURE 10
#define MAXPRESSURE 4000

TouchScreen ts(XP, YP, XM, YM, 300);

// TFT_BLACK acts as the eraser - the canvas background is black, so
// "drawing" black just paints over whatever was there.
const uint16_t PALETTE[] = {TFT_RED,  TFT_YELLOW, TFT_GREEN, TFT_CYAN,
                             TFT_BLUE, TFT_MAGENTA, TFT_BLACK};
const uint8_t PALETTE_COUNT = sizeof(PALETTE) / sizeof(PALETTE[0]);
const uint16_t SWATCH_SIZE = 34; // 7 swatches * 34 fits the 240px height
const uint8_t PEN_RADIUS = 3;
const uint8_t ERASER_RADIUS = 8; // bigger than the pen, easier to erase with

// Dead zone between the palette and the drawing canvas: touch coordinates
// are noisy enough near the boundary that, without a gap, a stroke meant
// for the canvas could register as a palette tap (or vice versa).
const uint16_t PALETTE_GAP = 6;
const uint16_t CANVAS_START = SWATCH_SIZE + PALETTE_GAP;

uint16_t currentColor = TFT_RED;

// Like displayFillCircle, but clips the left edge to the canvas (right of
// the palette + gap) so a dot/eraser stroke near the boundary can't bleed
// into the palette swatches.
void drawCanvasDot(int16_t x0, int16_t y0, int16_t r, uint16_t color) {
  for (int16_t dy = -r; dy <= r; dy++) {
    int16_t dx = (int16_t)sqrt((float)r * r - (float)dy * dy);
    int16_t left = x0 - dx;
    int16_t width = 2 * dx + 1;
    if (left < CANVAS_START) {
      width -= (CANVAS_START - left);
      left = CANVAS_START;
    }
    if (width > 0) {
      displayFillRect(left, y0 + dy, width, 1, color);
    }
  }
}

// Palette runs down the left edge as a vertical strip (screen stays
// landscape - only the palette's layout is vertical).
void drawPalette() {
  for (uint8_t i = 0; i < PALETTE_COUNT; i++) {
    displayFillRect(0, i * SWATCH_SIZE, SWATCH_SIZE, SWATCH_SIZE, PALETTE[i]);
  }
}

void highlightSelected() {
  const uint8_t kSelectedBorderThickness = 3;
  for (uint8_t i = 0; i < PALETTE_COUNT; i++) {
    // Repaint the fill first: a swatch that was previously selected has
    // extra border rings drawn inside it, which must be erased before
    // redrawing a plain thin border, or they'd linger after deselection.
    displayFillRect(0, i * SWATCH_SIZE, SWATCH_SIZE, SWATCH_SIZE, PALETTE[i]);

    // Thin border on every swatch so it stays visible against the black
    // canvas/background even when not selected.
    displayDrawRect(0, i * SWATCH_SIZE, SWATCH_SIZE, SWATCH_SIZE, TFT_WHITE);

    if (PALETTE[i] == currentColor) {
      // Selected swatch gets a thicker border (drawn as nested outlines).
      for (uint8_t t = 1; t < kSelectedBorderThickness; t++) {
        displayDrawRect(t, i * SWATCH_SIZE + t, SWATCH_SIZE - 2 * t,
                         SWATCH_SIZE - 2 * t, TFT_WHITE);
      }
    }
  }
}

void setup() {
  Serial.begin(9600);

  displayInit();
  drawPalette();
  highlightSelected();

  // Visible divider so the gap is distinguishable from black eraser
  // strokes near the boundary (otherwise both look identical).
  displayFillRect(SWATCH_SIZE, 0, PALETTE_GAP, displayHeight(), TFT_DARKGREY);
}

void loop() {
  TSPoint p = ts.getPoint();

  // getPoint() repurposes XM/YP as outputs; restore them for the LCD bus.
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);

  if (p.z < MINPRESSURE || p.z > MAXPRESSURE) {
    return;
  }

  int16_t x = map(p.y, TS_Y_LEFT, TS_Y_RIGHT, 0, displayWidth());
  int16_t y = map(p.x, TS_X_TOP, TS_X_BOTTOM, 0, displayHeight());

  if (x < SWATCH_SIZE) {
    uint8_t index = y / SWATCH_SIZE;
    if (index < PALETTE_COUNT) {
      currentColor = PALETTE[index];
      highlightSelected();
    }
    return;
  }
  if (x < CANVAS_START) {
    return; // dead zone between the palette and the canvas
  }

  uint8_t radius = (currentColor == TFT_BLACK) ? ERASER_RADIUS : PEN_RADIUS;
  drawCanvasDot(x, y, radius, currentColor);
}
