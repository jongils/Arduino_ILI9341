// What the menu and the two driving games share.
#pragma once
#include <TouchScreen.h>
#include <stdint.h>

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

extern TouchScreen ts;

// s points into flash (PSTR); the R versions take a string in RAM.
void drawText(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color);
void drawTextR(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color);
void drawCentered(int16_t y, const char *s, uint8_t scale, uint16_t color);
void drawCenteredR(int16_t y, const char *s, uint8_t scale, uint16_t color);

void playCourse();
void playSchool3d(bool akina);
