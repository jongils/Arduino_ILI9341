#include "score.h"

int8_t frameStart(const Game &g, uint8_t f) {
  uint8_t i = 0;
  for (uint8_t n = 0; n < f; n++) {
    if (i >= g.count) return -1;
    if (g.rolls[i] == 10) i += 1;
    else if (i + 1 < g.count) i += 2;
    else return -1;
  }
  return (i < g.count) ? i : -1;
}

int16_t frameTotal(const Game &g, uint8_t f) {
  int16_t total = 0;
  uint8_t i = 0;
  for (uint8_t n = 0; n <= f; n++) {
    if (i + 1 >= g.count) return -1;
    uint8_t two = g.rolls[i] + g.rolls[i + 1];
    if (g.rolls[i] == 10 || two == 10) {  // strike or spare: one more roll
      if (i + 2 >= g.count) return -1;
      total += two + g.rolls[i + 2];
      i += (g.rolls[i] == 10) ? 1 : 2;
    } else {
      total += two;
      i += 2;
    }
  }
  return total;
}

uint8_t currentFrame(const Game &g) {
  uint8_t i = 0, f = 0;
  while (f < 9) {
    if (i < g.count && g.rolls[i] == 10) i += 1;
    else if (i + 1 < g.count) i += 2;
    else return f;
    f++;
  }
  // Tenth frame: a third roll only after a strike or spare.
  uint8_t made = g.count - i;
  if (made < 2) return 9;
  if (made == 2 && g.rolls[i] + g.rolls[i + 1] >= 10) return 9;
  return 10;
}

bool needsNewRack(const Game &g) {
  uint8_t f = currentFrame(g);
  if (f > 9) return false;
  int8_t start = frameStart(g, f);
  if (start < 0) return true;  // first roll of a frame
  if (f < 9) return false;
  uint8_t made = g.count - start;
  if (made == 1) return g.rolls[start] == 10;
  // Third roll: new rack after a second strike or a spare.
  uint8_t first = g.rolls[start], second = g.rolls[start + 1];
  if (first == 10) return second == 10;
  return first + second == 10;
}
