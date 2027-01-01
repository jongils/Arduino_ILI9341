#pragma once
#include <stdint.h>

// Ten-pin scoring. Plain C++, so it can be tested on a PC.
struct Game {
  uint8_t rolls[21];
  uint8_t count;  // rolls made so far
};

// Index of the first roll of frame f (0..9), or -1 if not started.
int8_t frameStart(const Game &g, uint8_t f);
// Running total through frame f, or -1 while bonus rolls are still missing.
int16_t frameTotal(const Game &g, uint8_t f);
// Frame (0..9) the next roll belongs to; 10 when the game is over.
uint8_t currentFrame(const Game &g);
// True if all ten pins must be set up again before the next roll.
bool needsNewRack(const Game &g);
