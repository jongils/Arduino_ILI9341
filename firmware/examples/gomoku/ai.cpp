#include "ai.h"
#include <stdlib.h>

namespace {
constexpr int8_t kN = 15;

// Difficulty: lower numbers make a weaker opponent.
constexpr uint8_t kAlertOneIn = 4;  // only 1 turn in N looks at your threats

constexpr long kFive = 1000000L;

enum Shape : uint8_t { NONE, OPEN2, THREE, OPEN3, FOUR, OPEN4, FIVE };

// Shape formed along (dc, dr) if `color` played at (col, row). Looks at
// every 5-cell window through that point that holds no opponent stone, so
// gapped shapes (XX_X) count too. Two or more windows with the same stone
// count means the shape can be completed in two ways, i.e. it is "open".
Shape lineShape(const uint8_t *board, int8_t col, int8_t row, int8_t dc,
                int8_t dr, uint8_t color) {
  uint8_t windows[6] = {0, 0, 0, 0, 0, 0};  // indexed by stone count
  for (int8_t start = -4; start <= 0; start++) {
    uint8_t stones = 0;
    int8_t i = 0;
    for (; i < 5; i++) {
      int8_t c = col + (start + i) * dc, r = row + (start + i) * dr;
      if (c < 0 || c >= kN || r < 0 || r >= kN) break;
      if (start + i == 0) {
        stones++;
        continue;
      }
      uint8_t v = board[r * kN + c];
      if (v == color) stones++;
      else if (v != 0) break;
    }
    if (i == 5) windows[stones]++;
  }
  if (windows[5]) return FIVE;
  if (windows[4] >= 2) return OPEN4;
  if (windows[4]) return FOUR;
  if (windows[3] >= 2) return OPEN3;
  if (windows[3]) return THREE;
  if (windows[2] >= 2) return OPEN2;
  return NONE;
}

// Value of playing `color` at (col, row), combining all four directions.
long pointScore(const uint8_t *board, int8_t col, int8_t row, uint8_t color) {
  const int8_t dirs[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
  uint8_t count[7] = {0, 0, 0, 0, 0, 0, 0};
  for (uint8_t d = 0; d < 4; d++) {
    count[lineShape(board, col, row, dirs[d][0], dirs[d][1], color)]++;
  }
  if (count[FIVE]) return kFive;
  if (count[OPEN4]) return 100000L;
  // Combined threats (four plus open three, double three) are deliberately
  // not recognized: this keeps the opponent beatable.
  return count[FOUR] * 1200L + count[OPEN3] * 1000L + count[THREE] * 100L +
         count[OPEN2] * 80L;
}
}  // namespace

int16_t aiChooseMove(const uint8_t *board, uint8_t me) {
  uint8_t opponent = 3 - me;
  bool careless = rand() % kAlertOneIn != 0;
  long best = -1;
  int16_t bestIdx = -1;
  int16_t blockIdx = -1;
  for (int16_t idx = 0; idx < kN * kN; idx++) {
    if (board[idx] != 0) continue;
    int8_t col = idx % kN, row = idx / kN;
    long attack = pointScore(board, col, row, me);
    if (attack == kFive) return idx;  // always take a win
    long defense = pointScore(board, col, row, opponent);
    if (defense == kFive) blockIdx = idx;
    // Defense counts for a quarter, and not at all on a careless turn.
    long score = attack + (careless ? 0 : defense / 4);
    // Slight preference for the center.
    score += 14 - abs(col - 7) - abs(row - 7);
    // Up to +200% noise, so the best point is often not the one played.
    score += rand() % (2 * score + 1);

    if (score > best) {
      best = score;
      bestIdx = idx;
    }
  }
  // An opponent's four is always blocked, even on a careless turn.
  return blockIdx >= 0 ? blockIdx : bestIdx;
}
