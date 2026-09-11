#pragma once
#include <stdint.h>

// RGB565 color constants.
#define TFT_BLACK 0x0000
#define TFT_WHITE 0xFFFF
#define TFT_RED 0xF800
#define TFT_GREEN 0x07E0
#define TFT_BLUE 0x001F
#define TFT_CYAN 0x07FF
#define TFT_MAGENTA 0xF81F
#define TFT_YELLOW 0xFFE0
#define TFT_DARKGREY 0x7BEF
#define TFT_DARKGREEN 0x03E0
#define TFT_MAROON 0x7800

// Direct register-level display driver for this exact panel.
//
// KNOWN ISSUE (see docs/known-issues.md): both MCUFRIEND_kbv and the
// panel manufacturer's own LCDWIKI_KBV library produced a garbled/hazy
// screen on this specific board - even after matching the manufacturer's
// pin map and hardcoding the driver ID. What actually worked was the
// manufacturer's bare-metal bring-up example, which uses its own
// hand-tuned ILI9341 register init sequence (not either library's
// generic one) and per-call digitalPinToPort()-style pin lookups instead
// of a cached-pointer fast path for the WR strobe. This module
// reimplements that exact approach directly, rather than depending on
// either display library.
void displayInit();
void displayDrawDemoScreen();

int16_t displayWidth();
int16_t displayHeight();

void displayFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);

// Outline only, drawn as four thin filled edges (so it goes through the
// same proven-safe write path as everything else).
void displayDrawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);

// Filled circle via horizontal scanline spans.
void displayFillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
