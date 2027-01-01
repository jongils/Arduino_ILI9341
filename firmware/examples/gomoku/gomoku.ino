// Gomoku (five in a row) on a 15x15 board, one player against the board
// (ai.h) or two players.
// Portrait orientation, same touch calibration as the other portrait apps.
//
// Tapping an empty point only moves the red cursor; the stone is placed by
// OK or by tapping the same point again. Points are 15px apart, too close
// for a resistive panel to place stones on a single tap.
//
// Rules: black moves first, five or more in a row wins. No renju
// forbidden-move restrictions.

#include "ai.h"
#include "display.h"
#include <TouchScreen.h>
#include <avr/pgmspace.h>
#include <string.h>

#define YP A1
#define XM A2
#define YM 7
#define XP 6

#define TS_X_LEFT 200
#define TS_X_RIGHT 915
#define TS_Y_TOP 953
#define TS_Y_BOTTOM 197

#define MINPRESSURE 10
#define MAXPRESSURE 4000

TouchScreen ts(XP, YP, XM, YM, 300);

constexpr int8_t kN = 15;
constexpr int16_t kCell = 15;
constexpr int16_t kX0 = 15;  // screen position of the top-left intersection
constexpr int16_t kY0 = 48;
constexpr int16_t kButtonTop = 272;
constexpr int16_t kButtonH = 48;
constexpr int16_t kButtonW = 80;
constexpr int16_t kBorder = 3;  // masks the panel's edge flicker
constexpr uint16_t kWood = 0xDDB0;

enum : uint8_t { EMPTY = 0, BLACK = 1, WHITE = 2 };

uint8_t board[kN * kN];
uint8_t history[kN * kN];  // cell indices in play order
uint8_t moveCount = 0;
int16_t cursor = -1;       // selected but not yet placed
uint8_t winner = EMPTY;
bool confirmNew = false;   // NEW needs a second tap
bool vsCpu = false;
uint8_t human = BLACK;     // the player's color when vsCpu

enum Screen : uint8_t { SCREEN_MODE, SCREEN_COLOR, SCREEN_GAME };
Screen screen = SCREEN_MODE;

// Menu buttons, stacked vertically.
constexpr int16_t kMenuX = 30, kMenuW = 180, kMenuH = 56;
constexpr int16_t kMenuY0 = 100, kMenuStep = 72;

// ---- 5x7 font, only the letters this sketch prints. ----
const char kLetters[] PROGMEM = "ABCDEHIKLNORSTUW?GMPY12";
const uint8_t kGlyphs[][7] PROGMEM = {
    {0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001},  // A
    {0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110},  // B
    {0b01111, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b01111},  // C
    {0b11110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b11110},  // D
    {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111},  // E
    {0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001},  // H
    {0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b11111},  // I
    {0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001},  // K
    {0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111},  // L
    {0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001, 0b10001},  // N
    {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110},  // O
    {0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001},  // R
    {0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110},  // S
    {0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100},  // T
    {0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110},  // U
    {0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b11011, 0b10001},  // W
    {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b00000, 0b00100},  // ?
    {0b01111, 0b10000, 0b10000, 0b10111, 0b10001, 0b10001, 0b01111},  // G
    {0b10001, 0b11011, 0b10101, 0b10001, 0b10001, 0b10001, 0b10001},  // M
    {0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000},  // P
    {0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100},  // Y
    {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110},  // 1
    {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111},  // 2
};

void drawText(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color) {
  for (; *s; s++, x += 6 * scale) {
    const char *hit = strchr_P(kLetters, *s);
    if (!hit) continue;  // space
    uint8_t g = hit - kLetters;
    for (uint8_t row = 0; row < 7; row++) {
      uint8_t bits = pgm_read_byte(&kGlyphs[g][row]);
      for (uint8_t col = 0; col < 5; col++) {
        if (bits & (0x10 >> col)) {
          displayFillRect(x + col * scale, y + row * scale, scale, scale, color);
        }
      }
    }
  }
}

int16_t textWidth(const char *s, uint8_t scale) {
  return (int16_t)strlen(s) * 6 * scale - scale;
}

int16_t pointX(int16_t idx) { return kX0 + (idx % kN) * kCell; }
int16_t pointY(int16_t idx) { return kY0 + (idx / kN) * kCell; }

void drawStone(int16_t x, int16_t y, uint8_t color) {
  displayFillCircle(x, y, 6, TFT_BLACK);
  if (color == WHITE) displayFillCircle(x, y, 5, TFT_WHITE);
}

// Repaints one intersection completely: wood, grid lines, star point,
// stone, last-move dot and cursor.
void drawPoint(int16_t idx) {
  int8_t col = idx % kN, row = idx / kN;
  int16_t x = pointX(idx), y = pointY(idx);
  displayFillRect(x - 7, y - 7, kCell, kCell, kWood);

  int16_t left = (col == 0) ? x : x - 7;
  int16_t right = (col == kN - 1) ? x : x + 7;
  int16_t top = (row == 0) ? y : y - 7;
  int16_t bottom = (row == kN - 1) ? y : y + 7;
  displayFillRect(left, y, right - left + 1, 1, TFT_BLACK);
  displayFillRect(x, top, 1, bottom - top + 1, TFT_BLACK);

  bool star = (col == 7 && row == 7) ||
              ((col == 3 || col == 11) && (row == 3 || row == 11));
  if (star) displayFillRect(x - 2, y - 2, 5, 5, TFT_BLACK);

  if (board[idx] != EMPTY) {
    drawStone(x, y, board[idx]);
    if (moveCount && history[moveCount - 1] == idx) {
      displayFillRect(x - 1, y - 1, 3, 3, TFT_RED);
    }
  }
  if (idx == cursor) {
    displayDrawRect(x - 7, y - 7, kCell, kCell, TFT_RED);
    displayDrawRect(x - 6, y - 6, kCell - 2, kCell - 2, TFT_RED);
  }
}

uint8_t turn() { return (moveCount % 2 == 0) ? BLACK : WHITE; }

void drawStatus() {
  displayFillRect(kBorder, kBorder, displayWidth() - 2 * kBorder, 34, TFT_BLACK);
  uint8_t who = winner ? winner : turn();
  const char *msg;
  if (winner && vsCpu) msg = (winner == human) ? "YOU WIN" : "CPU WINS";
  else if (winner) msg = (winner == BLACK) ? "BLACK WINS" : "WHITE WINS";
  else if (moveCount == kN * kN) msg = "DRAW";
  else if (vsCpu) msg = (who == human) ? "YOUR TURN" : "THINKING";
  else msg = (who == BLACK) ? "BLACK TURN" : "WHITE TURN";

  if (winner || moveCount < kN * kN) {
    // White ring so the black stone shows on the black status bar.
    displayFillCircle(22, 20, 10, TFT_WHITE);
    if (who == BLACK) displayFillCircle(22, 20, 9, TFT_BLACK);
  }
  drawText(42, 13, msg, 2, winner ? TFT_YELLOW : TFT_WHITE);
}

void drawButton(uint8_t i, const char *label, uint16_t color) {
  int16_t x = i * kButtonW;
  displayFillRect(x, kButtonTop, kButtonW, kButtonH, TFT_BLACK);
  displayDrawRect(x, kButtonTop, kButtonW, kButtonH, TFT_WHITE);
  drawText(x + (kButtonW - textWidth(label, 2)) / 2, kButtonTop + 17, label, 2, color);
}

void drawNewButton() {
  drawButton(2, confirmNew ? "SURE?" : "NEW", confirmNew ? TFT_RED : TFT_WHITE);
}

void drawMenuButton(uint8_t i, const char *label) {
  int16_t y = kMenuY0 + i * kMenuStep;
  displayDrawRect(kMenuX, y, kMenuW, kMenuH, TFT_WHITE);
  displayDrawRect(kMenuX + 1, y + 1, kMenuW - 2, kMenuH - 2, TFT_WHITE);
  drawText((displayWidth() - textWidth(label, 2)) / 2, y + 21, label, 2, TFT_WHITE);
}

void showMenu(Screen next) {
  screen = next;
  confirmNew = false;
  displayFillRect(0, 0, displayWidth(), displayHeight(), TFT_BLACK);
  displayFillRect(0, 0, displayWidth(), kBorder, TFT_WHITE);
  displayFillRect(0, displayHeight() - kBorder, displayWidth(), kBorder, TFT_WHITE);
  displayFillRect(0, 0, kBorder, displayHeight(), TFT_WHITE);
  displayFillRect(displayWidth() - kBorder, 0, kBorder, displayHeight(), TFT_WHITE);

  drawText((displayWidth() - textWidth("GOMOKU", 4)) / 2, 40, "GOMOKU", 4, TFT_YELLOW);
  if (next == SCREEN_MODE) {
    drawMenuButton(0, "1 PLAYER");
    drawMenuButton(1, "2 PLAYERS");
  } else {
    drawMenuButton(0, "BLACK");  // moves first
    drawMenuButton(1, "WHITE");
    drawMenuButton(2, "BACK");
  }
}

void newGame() {
  screen = SCREEN_GAME;
  memset(board, EMPTY, sizeof(board));
  moveCount = 0;
  cursor = -1;
  winner = EMPTY;
  confirmNew = false;

  displayFillRect(0, 0, displayWidth(), kButtonTop, TFT_BLACK);
  displayFillRect(kX0 - 10, kY0 - 10, (kN - 1) * kCell + 21, (kN - 1) * kCell + 21, kWood);
  for (int16_t i = 0; i < kN * kN; i++) drawPoint(i);

  displayFillRect(0, 0, displayWidth(), kBorder, TFT_WHITE);
  displayFillRect(0, 0, kBorder, kButtonTop, TFT_WHITE);
  displayFillRect(displayWidth() - kBorder, 0, kBorder, kButtonTop, TFT_WHITE);

  drawButton(0, "OK", TFT_GREEN);
  drawButton(1, "UNDO", TFT_YELLOW);
  drawNewButton();
  drawStatus();
}

bool isWin(int16_t idx) {
  const int8_t dirs[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
  uint8_t color = board[idx];
  for (uint8_t d = 0; d < 4; d++) {
    uint8_t count = 1;
    for (int8_t sign = -1; sign <= 1; sign += 2) {
      int8_t col = idx % kN, row = idx / kN;
      while (true) {
        col += sign * dirs[d][0];
        row += sign * dirs[d][1];
        if (col < 0 || col >= kN || row < 0 || row >= kN) break;
        if (board[row * kN + col] != color) break;
        count++;
      }
    }
    if (count >= 5) return true;
  }
  return false;
}

// Puts the next stone in play order at idx.
void putStone(int16_t idx) {
  int16_t prev = moveCount ? history[moveCount - 1] : -1;
  cursor = -1;
  board[idx] = turn();
  history[moveCount++] = idx;
  if (prev >= 0) drawPoint(prev);  // remove the old last-move dot
  drawPoint(idx);
  if (isWin(idx)) winner = board[idx];
  drawStatus();
}

void cpuTurn() {
  if (!vsCpu || winner || moveCount == kN * kN || turn() == human) return;
  unsigned long start = millis();
  int16_t idx = aiChooseMove(board, turn());
  // The search is quick; pause so the reply is visible as a separate move.
  while (millis() - start < 500) {}
  putStone(idx);
}

void placeStone() {
  if (cursor < 0 || winner) return;
  putStone(cursor);
  cpuTurn();
}

void startGame() {
  newGame();
  cpuTurn();  // black is the board's when the player picked white
}

void moveCursor(int16_t idx) {
  int16_t old = cursor;
  cursor = idx;
  if (old >= 0) drawPoint(old);
  if (idx >= 0) drawPoint(idx);
}

void takeBack() {
  int16_t idx = history[--moveCount];
  board[idx] = EMPTY;
  winner = EMPTY;
  drawPoint(idx);
  if (moveCount) drawPoint(history[moveCount - 1]);
}

void undo() {
  moveCursor(-1);
  // Against the board, take back the player's last move and any reply to
  // it; the board's opening stone alone cannot be undone.
  uint8_t needed = (vsCpu && human == WHITE) ? 2 : 1;
  if (moveCount < needed) return;
  takeBack();
  while (vsCpu && turn() != human) takeBack();
  drawStatus();
}

// Returns the menu button under the touch, or -1.
int8_t menuButtonAt(int16_t x, int16_t y) {
  if (x < kMenuX || x >= kMenuX + kMenuW || y < kMenuY0) return -1;
  int16_t i = (y - kMenuY0) / kMenuStep;
  if (i > 2 || (y - kMenuY0) % kMenuStep >= kMenuH) return -1;
  return i;
}

void handleTap(int16_t x, int16_t y) {
  if (screen == SCREEN_MODE) {
    int8_t i = menuButtonAt(x, y);
    if (i == 0) {
      vsCpu = true;
      showMenu(SCREEN_COLOR);
    } else if (i == 1) {
      vsCpu = false;
      startGame();
    }
    return;
  }
  if (screen == SCREEN_COLOR) {
    int8_t i = menuButtonAt(x, y);
    if (i == 0 || i == 1) {
      human = (i == 0) ? BLACK : WHITE;
      // The moment of this tap seeds the board's tie-breaking.
      srand(micros());
      startGame();
    } else if (i == 2) {
      showMenu(SCREEN_MODE);
    }
    return;
  }

  if (y >= kButtonTop) {
    uint8_t button = constrain(x / kButtonW, 0, 2);
    if (button == 2) {
      if (confirmNew || winner || !moveCount) {
        showMenu(SCREEN_MODE);
      } else {
        confirmNew = true;
        drawNewButton();
      }
      return;
    }
  }

  if (confirmNew) {  // any other tap cancels NEW
    confirmNew = false;
    drawNewButton();
  }

  if (y >= kButtonTop) {
    if (x < kButtonW) placeStone();
    else undo();
    return;
  }

  if (winner) return;
  // Snap to the nearest intersection.
  int16_t col = (x - kX0 + kCell / 2) / kCell;
  int16_t row = (y - kY0 + kCell / 2) / kCell;
  if (x < kX0 - kCell || y < kY0 - kCell / 2 || col >= kN || row >= kN) return;
  col = constrain(col, 0, kN - 1);
  row = constrain(row, 0, kN - 1);
  int16_t idx = row * kN + col;
  if (board[idx] != EMPTY) return;
  if (idx == cursor) placeStone();
  else moveCursor(idx);
}

bool readTouch(int16_t *x, int16_t *y) {
  TSPoint p = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);
  if (p.z < MINPRESSURE || p.z > MAXPRESSURE) return false;
  *x = map(p.x, TS_X_LEFT, TS_X_RIGHT, 0, displayWidth());
  *y = map(p.y, TS_Y_TOP, TS_Y_BOTTOM, 0, displayHeight());
  return true;
}

void setup() {
  displayInit();
  showMenu(SCREEN_MODE);
}

void loop() {
  static bool held = false;
  static unsigned long lastPressMs = 0;

  int16_t x, y;
  if (readTouch(&x, &y)) {
    lastPressMs = millis();
    if (held) return;
    // First contact reads are the least accurate: let it settle, re-read.
    delay(20);
    if (!readTouch(&x, &y)) return;
    held = true;
    handleTap(x, y);
    lastPressMs = millis();
  } else if (held && millis() - lastPressMs > 80) {
    held = false;  // one action per press
  }
}
