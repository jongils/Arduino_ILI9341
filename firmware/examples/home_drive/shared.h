// What the menu and the three games share.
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
void drawText(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color);

// Plays the vacuum game until the floor is clean. round counts from 0.
void cleanKitchen(uint8_t round);

// Crumbs on the floor in that round.
uint16_t crumbsFor(uint8_t round);

// s points into flash (PSTR).
void drawTextP(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color);
void drawCentered(int16_t y, const char *s, uint8_t scale, uint16_t color);
void drawCenteredP(int16_t y, const char *s, uint8_t scale, uint16_t color);

void playCourse();

// The one place the panel is read. False when nothing is touching.
bool readTouch(int16_t &x, int16_t &y);

// 16-bit random numbers: rnd(n) is 0..n-1, rnd(a, b) is a..b-1.
void seedRandom(uint16_t seed);
uint16_t rnd(uint16_t n);
inline int16_t rnd(int16_t from, int16_t to) { return from + rnd((uint16_t)(to - from)); }
