#pragma once
#include <stdint.h>

// Pattern-scoring Gomoku opponent: no search, no extra board copy. Plain
// C++ with no Arduino dependency, so it can be tested on a PC.
//
// Returns the cell index (row * 15 + col) to play for color `me` (1 or 2,
// 0 = empty), or -1 if the board is full. Uses rand() to vary its play and to make occasional
// mistakes.
int16_t aiChooseMove(const uint8_t *board, uint8_t me);
