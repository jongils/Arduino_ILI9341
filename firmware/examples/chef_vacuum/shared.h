// What the cooking and the cleaning halves share.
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
