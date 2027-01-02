// Pictures stored as lists of shapes in flash.
#pragma once
#include <avr/pgmspace.h>
#include <stdint.h>

// kind: bits 0-5 the palette colour, bits 6-7 the shape.
struct Prim {
  uint8_t kind;
  int8_t dx, dy;
  uint8_t w, h;  // a circle keeps its radius in w
};
#define R(x, y, w, h, c) {(uint8_t)(c), x, y, w, h}
#define C(x, y, r, c) {(uint8_t)(64 | (c)), x, y, r, 0}
#define D(x, y, w, h, c) {(uint8_t)(128 | (c)), x, y, w, h}
#define ART(x, y, table) drawArt(x, y, table, sizeof(table) / sizeof(Prim))

// Draws the shapes in order around (x, y). kPalette holds the colours.
extern const uint16_t kPalette[];
void drawArt(int16_t x, int16_t y, const Prim *shapes, uint8_t count);
