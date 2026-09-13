// Lane-dodge car game for the 2.4" ILI9341 UNO shield.
// Portrait orientation, same as firmware/examples/sand_timer and
// calculator. A 5-lane road fills most of the screen; the blue car sits
// near the bottom and moves one lane per button press, while red
// obstacles spawn at random lanes and fall from the top. Touching an
// obstacle (or moving into one) ends the game; the start button resets
// and restarts. Yellow blocks (about 1 in 10 spawns) are a pickup: hit
// one and the car's color changes at random instead of ending the game.
//
// Uses this project's own register-level display driver (display.h/.cpp)
// - see docs/known-issues.md for why a display library isn't used here.
// Touch calibration below is the same portrait-orientation measurement
// used by sand_timer/calculator (same board, same orientation).
//
// An earlier version used a blocking delay(150) as the button debounce,
// which froze gameTick() (falling obstacles, spawning, scoring) for the
// same 150ms on every press - reported as the car's movement stalling.
// Fixed with a non-blocking, millis()-based debounce so the game keeps
// ticking while a press is being debounced. The move buttons also no
// longer flash yellow on press (that was 2 extra full 4-edge border
// redraws per press, for a cosmetic effect); the start button, pressed
// far less often, keeps its flash. None of this touches display.h/.cpp:
// the driver's per-call pin lookup for the WR strobe (instead of a
// cached pointer) is a deliberate, hardware-necessary tradeoff, not
// something to "optimize" away - doing so previously caused garbled
// writes on this exact panel.

#include "display.h"
#include <TouchScreen.h>

#define YP A1
#define XM A2
#define YM 7
#define XP 6

#define TS_X_LEFT 200   // raw X reading at the left edge (screen x=0)
#define TS_X_RIGHT 915  // raw X reading at the right edge
#define TS_Y_TOP 953    // raw Y reading at the top edge (screen y=0)
#define TS_Y_BOTTOM 197 // raw Y reading at the bottom edge

#define MINPRESSURE 10
#define MAXPRESSURE 4000

TouchScreen ts(XP, YP, XM, YM, 300);

// ---- 7-segment style digit rendering, for the score readout ----
namespace seven_seg {
constexpr int16_t kDigitW = 14;
constexpr int16_t kDigitH = 20;
constexpr int16_t kThick = 3;
constexpr int16_t kSpacing = 4;

const uint8_t kDigitSegments[10] = {
    0x7E, 0x30, 0x6D, 0x79, 0x33, 0x5B, 0x5F, 0x70, 0x7F, 0x7B,
};

void drawSegments(int16_t x, int16_t y, uint8_t seg, uint16_t color) {
  int16_t halfH = kDigitH / 2;
  if (seg & 0x40) displayFillRect(x + kThick, y, kDigitW - 2 * kThick, kThick, color);                      // a
  if (seg & 0x20) displayFillRect(x + kDigitW - kThick, y, kThick, halfH, color);                           // b
  if (seg & 0x10) displayFillRect(x + kDigitW - kThick, y + halfH, kThick, halfH, color);                   // c
  if (seg & 0x08) displayFillRect(x + kThick, y + kDigitH - kThick, kDigitW - 2 * kThick, kThick, color);   // d
  if (seg & 0x04) displayFillRect(x, y + halfH, kThick, halfH, color);                                      // e
  if (seg & 0x02) displayFillRect(x, y, kThick, halfH, color);                                              // f
  if (seg & 0x01) displayFillRect(x + kThick, y + halfH - kThick / 2, kDigitW - 2 * kThick, kThick, color); // g
}

// Digit "1" only lights the right-hand vertical segments, so its visible
// ink is narrower than the other digits' - these let callers advance by
// the real ink width instead of the full box width.
int16_t inkWidth(uint8_t digit) {
  return (digit == 1) ? kThick : kDigitW;
}

void drawDigitInk(int16_t x, int16_t y, uint8_t digit, uint16_t color) {
  int16_t boxX = (digit == 1) ? (x - (kDigitW - kThick)) : x;
  drawSegments(boxX, y, kDigitSegments[digit], color);
}
} // namespace seven_seg

// ---- Triangle glyphs for the move/start buttons ----
namespace glyph {
// Base on the left (x = cx - size), point on the right (x = cx + size).
void triangleRight(int16_t cx, int16_t cy, int16_t size, uint16_t color) {
  for (int16_t dy = -size; dy <= size; dy++) {
    int16_t w = 2 * (size - abs(dy));
    if (w > 0) displayFillRect(cx - size, cy + dy, w, 1, color);
  }
}

// Base on the right (x = cx + size), point on the left (x = cx - size).
void triangleLeft(int16_t cx, int16_t cy, int16_t size, uint16_t color) {
  for (int16_t dy = -size; dy <= size; dy++) {
    int16_t w = 2 * (size - abs(dy));
    if (w > 0) displayFillRect(cx + size - w, cy + dy, w, 1, color);
  }
}
} // namespace glyph

// ---- Layout ----
namespace layout {
constexpr int16_t kScoreBarH = 30;
constexpr int16_t kButtonAreaH = 60;
constexpr int16_t kBorderThick = 3; // masks this panel's known edge-flicker artifact
constexpr int16_t kLanes = 5;

int16_t laneW;
int16_t spriteW; // car/obstacle width, inset from the lane edges
int16_t gameAreaTop = kScoreBarH;
int16_t gameAreaBottom;
int16_t buttonTop;
int16_t colW; // button column width (3 buttons: left, start, right)

constexpr int16_t kCarH = 28;
constexpr int16_t kObsH = 24;
int16_t carY;
} // namespace layout

using namespace layout;

enum GameState { STATE_IDLE, STATE_RUNNING, STATE_GAMEOVER };
GameState state = STATE_IDLE;

int8_t carLane;

// Random-color benefit from touching a yellow block, instead of the
// default blue - excludes red/yellow (already the obstacle colors) and
// black (the road background) so the car always stays visible.
const uint16_t kCarColors[] = {TFT_BLUE, TFT_GREEN, TFT_CYAN, TFT_MAGENTA, TFT_WHITE};
constexpr uint8_t kCarColorCount = sizeof(kCarColors) / sizeof(kCarColors[0]);
uint16_t carColor = TFT_BLUE;

enum ObstacleType { OBS_RED, OBS_YELLOW };

constexpr uint8_t kMaxObstacles = 3;
struct Obstacle {
  bool active;
  int8_t lane;
  int16_t y; // top of the obstacle rect
  ObstacleType type;
};
Obstacle obstacles[kMaxObstacles];

constexpr unsigned long kTickMs = 60;
unsigned long lastFallMs = 0;
unsigned long lastSpawnMs = 0;
unsigned long nextSpawnDelay = 800;

uint16_t score = 0;
uint16_t lastDrawnScore = 0xFFFF; // force the first draw

int16_t laneX(int8_t lane) {
  return lane * laneW + (laneW - spriteW) / 2;
}

bool overlaps(int16_t y1, int16_t h1, int16_t y2, int16_t h2) {
  return y1 < y2 + h2 && y2 < y1 + h1;
}

// Starts slow and steps up a little every 10 points, capped so it stays
// playable.
int16_t fallStep() {
  int16_t step = 3 + score / 10;
  return (step > 9) ? 9 : step;
}

// A simple pentagon "car" shape: a pointed nose on top (the direction
// obstacles approach from) over a rectangular body. One row per step of
// taper, for a smooth point (an earlier 3-band version drawn in fewer,
// larger steps was cheaper but looked visibly blocky).
constexpr int16_t kCarNoseH = 8;

void paintCarShape(int16_t x, int16_t y, uint16_t color) {
  for (int16_t dy = 0; dy < kCarNoseH; dy++) {
    int16_t w = (spriteW * (dy + 1)) / kCarNoseH;
    displayFillRect(x + (spriteW - w) / 2, y + dy, w, 1, color);
  }
  displayFillRect(x, y + kCarNoseH, spriteW, kCarH - kCarNoseH, color);
}

void drawCarAt(int8_t lane) {
  paintCarShape(laneX(lane), carY, carColor);
}

void eraseCarAt(int8_t lane) {
  paintCarShape(laneX(lane), carY, TFT_BLACK);
}

// Obstacles are clipped to gameAreaBottom so a fast-moving one can never
// draw (or erase) past the road into the button row below.
int16_t clippedObstacleH(int16_t y) {
  int16_t h = kObsH;
  if (y + h > gameAreaBottom) h = gameAreaBottom - y;
  return (h > 0) ? h : 0;
}

void drawObstacle(uint8_t i) {
  int16_t h = clippedObstacleH(obstacles[i].y);
  if (h > 0) {
    uint16_t color = (obstacles[i].type == OBS_YELLOW) ? TFT_YELLOW : TFT_RED;
    displayFillRect(laneX(obstacles[i].lane), obstacles[i].y, spriteW, h, color);
  }
}

void eraseObstacle(uint8_t i) {
  int16_t h = clippedObstacleH(obstacles[i].y);
  if (h > 0) displayFillRect(laneX(obstacles[i].lane), obstacles[i].y, spriteW, h, TFT_BLACK);
}

// Re-paints the outer anti-flicker frame's share within the score bar,
// plus the divider line separating it from the road below. Called after
// every score-bar redraw, since that clears the whole bar first.
void refreshScoreBarFrame() {
  displayFillRect(0, 0, displayWidth(), kBorderThick, TFT_WHITE);
  displayFillRect(0, 0, kBorderThick, kScoreBarH, TFT_WHITE);
  displayFillRect(displayWidth() - kBorderThick, 0, kBorderThick, kScoreBarH, TFT_WHITE);
  displayFillRect(0, kScoreBarH - 1, displayWidth(), 1, TFT_WHITE);
}

// Re-paints the frame's share alongside the road. Called after every
// full clear of the game area (starting or ending a game).
void refreshGameAreaFrame() {
  displayFillRect(0, gameAreaTop, kBorderThick, gameAreaBottom - gameAreaTop, TFT_WHITE);
  displayFillRect(displayWidth() - kBorderThick, gameAreaTop, kBorderThick, gameAreaBottom - gameAreaTop, TFT_WHITE);
}

// A thick white frame around the whole screen to mask this panel's known
// edge-flicker artifact (see docs/known-issues.md). The button row is
// only ever drawn once, so its share (plus the bottom edge) only needs
// painting here at startup.
void drawScreenBorder() {
  refreshScoreBarFrame();
  refreshGameAreaFrame();
  displayFillRect(0, displayHeight() - kBorderThick, displayWidth(), kBorderThick, TFT_WHITE);
}

void drawScore() {
  displayFillRect(0, 0, displayWidth(), kScoreBarH, TFT_BLACK);

  char buf[6];
  itoa(score, buf, 10);

  int16_t totalW = 0;
  for (const char *p = buf; *p; p++) totalW += seven_seg::inkWidth(*p - '0') + seven_seg::kSpacing;
  if (totalW > 0) totalW -= seven_seg::kSpacing;

  int16_t x = displayWidth() - 10 - totalW;
  int16_t y = (kScoreBarH - seven_seg::kDigitH) / 2;
  for (const char *p = buf; *p; p++) {
    uint8_t d = *p - '0';
    seven_seg::drawDigitInk(x, y, d, TFT_WHITE);
    x += seven_seg::inkWidth(d) + seven_seg::kSpacing;
  }

  refreshScoreBarFrame();
}

void drawButtons() {
  displayFillRect(0, buttonTop, displayWidth(), kButtonAreaH, TFT_BLACK);

  int16_t midY = buttonTop + kButtonAreaH / 2;
  glyph::triangleLeft(colW / 2, midY, 14, TFT_WHITE);
  glyph::triangleRight(colW + colW / 2, midY, 16, TFT_GREEN);
  glyph::triangleRight(2 * colW + colW / 2, midY, 14, TFT_WHITE);

  displayDrawRect(0, buttonTop, colW, kButtonAreaH, TFT_WHITE);
  displayDrawRect(colW, buttonTop, colW, kButtonAreaH, TFT_GREEN);
  displayDrawRect(2 * colW, buttonTop, colW, kButtonAreaH, TFT_WHITE);
}

void triggerGameOver() {
  state = STATE_GAMEOVER;
  displayFillRect(0, gameAreaTop, displayWidth(), gameAreaBottom - gameAreaTop, TFT_RED);
  refreshGameAreaFrame();
}

void moveCar(int8_t delta) {
  if (state != STATE_RUNNING) return;
  int8_t newLane = carLane + delta;
  if (newLane < 0) newLane = 0;
  if (newLane > kLanes - 1) newLane = kLanes - 1;
  if (newLane == carLane) return;

  eraseCarAt(carLane);
  carLane = newLane;
  drawCarAt(carLane);

  // Moving into a lane an obstacle already occupies at the car's row is
  // a crash too, not just being fallen into - unless it's a yellow
  // block, which is a pickup rather than a hazard.
  for (uint8_t i = 0; i < kMaxObstacles; i++) {
    if (obstacles[i].active && obstacles[i].lane == carLane &&
        overlaps(obstacles[i].y, kObsH, carY, kCarH)) {
      if (obstacles[i].type == OBS_YELLOW) {
        eraseObstacle(i);
        obstacles[i].active = false;
        carColor = kCarColors[random(0, kCarColorCount)];
        drawCarAt(carLane);
      } else {
        triggerGameOver();
      }
      return;
    }
  }
}

void trySpawnObstacle() {
  int8_t slot = -1;
  for (uint8_t i = 0; i < kMaxObstacles; i++) {
    if (!obstacles[i].active) {
      slot = i;
      break;
    }
  }
  if (slot < 0) return; // all slots busy this cycle

  int8_t lane = -1;
  for (uint8_t tries = 0; tries < kLanes; tries++) {
    int8_t candidate = random(0, kLanes);
    bool occupied = false;
    for (uint8_t j = 0; j < kMaxObstacles; j++) {
      if (obstacles[j].active && obstacles[j].lane == candidate) {
        occupied = true;
        break;
      }
    }
    if (!occupied) {
      lane = candidate;
      break;
    }
  }
  if (lane < 0) return; // every lane already has a falling obstacle

  // Yellow (bonus) blocks are rare - about 1 in 10 spawns.
  obstacles[slot].active = true;
  obstacles[slot].lane = lane;
  obstacles[slot].y = gameAreaTop;
  obstacles[slot].type = (random(0, 10) == 0) ? OBS_YELLOW : OBS_RED;
  drawObstacle(slot);
}

void gameTick() {
  for (uint8_t i = 0; i < kMaxObstacles; i++) {
    if (!obstacles[i].active) continue;
    eraseObstacle(i);
    obstacles[i].y += fallStep();

    if (obstacles[i].lane == carLane && overlaps(obstacles[i].y, kObsH, carY, kCarH)) {
      if (obstacles[i].type == OBS_YELLOW) {
        obstacles[i].active = false;
        carColor = kCarColors[random(0, kCarColorCount)];
        drawCarAt(carLane);
        continue;
      }
      triggerGameOver();
      return;
    }
    if (obstacles[i].y >= gameAreaBottom) {
      obstacles[i].active = false;
      score++;
      continue;
    }
    drawObstacle(i);
  }

  if (millis() - lastSpawnMs >= nextSpawnDelay) {
    trySpawnObstacle();
    lastSpawnMs = millis();
    nextSpawnDelay = random(600, 1100);
  }

  if (score != lastDrawnScore) {
    drawScore();
    lastDrawnScore = score;
  }
}

void startGame() {
  state = STATE_RUNNING;
  score = 0;
  lastDrawnScore = 0xFFFF;
  carLane = kLanes / 2;
  carColor = TFT_BLUE;
  for (uint8_t i = 0; i < kMaxObstacles; i++) obstacles[i].active = false;

  displayFillRect(0, gameAreaTop, displayWidth(), gameAreaBottom - gameAreaTop, TFT_BLACK);
  refreshGameAreaFrame();
  drawCarAt(carLane);
  drawScore();

  lastFallMs = millis();
  lastSpawnMs = millis();
  nextSpawnDelay = random(600, 1100);
}

void setup() {
  Serial.begin(9600);
  displayInit();
  randomSeed(analogRead(A5)); // A5 is unused by the LCD/touch wiring - see docs/ICD.md

  laneW = displayWidth() / kLanes;
  spriteW = laneW - 8;
  buttonTop = displayHeight() - kButtonAreaH;
  gameAreaBottom = buttonTop;
  colW = displayWidth() / 3;
  carY = gameAreaBottom - kCarH - 6;
  carLane = kLanes / 2;

  displayFillRect(0, 0, displayWidth(), displayHeight(), TFT_BLACK);
  drawButtons();
  drawScreenBorder();
  drawScore();
  drawCarAt(carLane); // shown parked in place while idle, before the first start
}

// Non-blocking debounce: unlike delay(), this never stops gameTick() from
// running while a press is being ignored. Move presses get a shorter
// window since rapid taps are the normal way to play; the start button
// gets a longer one since an accidental double-tap there is more costly
// (skips straight into a second game).
unsigned long lastMoveTouchMs = 0;
constexpr unsigned long kMoveDebounceMs = 180;
unsigned long lastStartTouchMs = 0;
constexpr unsigned long kStartDebounceMs = 350;

void loop() {
  TSPoint p = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);

  if (p.z >= MINPRESSURE && p.z <= MAXPRESSURE) {
    int16_t x = map(p.x, TS_X_LEFT, TS_X_RIGHT, 0, displayWidth());
    int16_t y = map(p.y, TS_Y_TOP, TS_Y_BOTTOM, 0, displayHeight());

    if (y >= buttonTop) {
      int16_t col = x / colW;
      if (col < 0) col = 0;
      if (col > 2) col = 2;
      unsigned long now = millis();

      if (col == 1) {
        if (now - lastStartTouchMs >= kStartDebounceMs) {
          lastStartTouchMs = now;
          if (state != STATE_RUNNING) {
            int16_t bx = colW;
            displayDrawRect(bx, buttonTop, colW, kButtonAreaH, TFT_YELLOW);
            startGame();
            displayDrawRect(bx, buttonTop, colW, kButtonAreaH, TFT_GREEN);
          }
        }
      } else if (now - lastMoveTouchMs >= kMoveDebounceMs) {
        lastMoveTouchMs = now;
        moveCar(col == 0 ? -1 : 1);
      }
    }
  }

  if (state == STATE_RUNNING) {
    unsigned long now = millis();
    if (now - lastFallMs >= kTickMs) {
      lastFallMs += kTickMs;
      gameTick();
    }
  }
}
