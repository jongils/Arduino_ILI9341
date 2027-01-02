#include "art.h"

#include "display.h"

void drawDome(int16_t x, int16_t base, int16_t w, int16_t h, uint16_t color);

void drawArt(int16_t x, int16_t y, const Prim *shapes, uint8_t count) {
  for (; count; count--, shapes++) {
    Prim p;
    memcpy_P(&p, shapes, sizeof(p));
    uint16_t color = pgm_read_word(&kPalette[p.kind & 63]);
    int16_t px = x + p.dx, py = y + p.dy;
    if (p.kind < 64) displayFillRect(px, py, p.w, p.h, color);
    else if (p.kind < 128) displayFillCircle(px, py, p.w, color);
    else drawDome(px, py, p.w, p.h, color);
  }
}
