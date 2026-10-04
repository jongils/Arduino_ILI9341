// Lane-dodge car game for the 2.4" ILI9341 UNO shield.
// Portrait orientation, same as firmware/examples/sand_timer and
// calculator. A 5-lane road fills most of the screen; the blue car sits
// near the bottom and moves one lane per button press, while red
// obstacles spawn at random lanes and fall from the top. Touching an
// obstacle (or moving into one) ends the game; the start button resets
// and restarts. Every 100 points, the game pauses for a fireworks
// celebration; pressing start during it resumes play (score carries
// over, road/car reset) up to a final celebration at 1000 points, after
// which the start button fully restarts from zero. Yellow blocks (about
// 1 in 5 spawns) are a pickup: hit one and the car's color changes at
// random instead of ending the game.
// If that random color happens to be magenta, the car is shielded and
// survives exactly one red obstacle - passing through it consumes the
// shield and reverts the car to its default color instead of ending the
// game. (Magenta was chosen deliberately over adding a separate purple:
// the two looked close enough to be confused for each other on this
// panel, especially at an angle - see docs/known-issues.md - so it's
// simpler and less error-prone to have exactly one recognizable shield
// color than two that can be mistaken for one another.)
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
//
// EXPERIMENTAL VARIANT - not the version used by default. This is a
// separate copy of firmware/examples/car_game (which is left untouched
// and known-working) to test a fix for flicker reported during
// continuous motion (falling obstacles), as opposed to the earlier,
// already-fixed "stalls on every button press" issue above.
//
// Suspected mechanism: the panel scans its own GRAM out to the glass
// continuously, with no sync to our writes. gameTick() used to erase an
// obstacle's whole old rect (a full black fill) and then draw its whole
// new rect (a full color fill) as two separate bus writes; if the
// panel's scan-out happens to land in the gap between them, that row
// shows briefly blank. Because this driver deliberately uses a slower,
// per-call pin lookup for the WR strobe (see docs/known-issues.md - a
// faster cached-pointer version corrupts this panel's bulk writes), that
// gap is wider than it would be with a typical library driver, making
// the blank flash more likely to be caught mid-scan and seen as flicker.
// This change does NOT touch that WR-strobe timing at all - only how
// much gets erased/redrawn per tick.
//
// Fix tried here: since an obstacle's fall step is always much smaller
// than its own height, its new rect overlaps most of the old one. Only
// the sliver of the old rect that the new rect won't cover is erased;
// the overlapping area goes straight from old color to new color in one
// write, with no blank step in between for that region. This shrinks
// both the total bus time per tick and the "vulnerable" blank window,
// without changing the WR-strobe timing CLAUDE.md says never to touch.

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
// How far above the road's bottom edge the car sits. Obstacles are
// clipped to the road's bottom edge, so with too small a margin the
// car's hitbox and a fast-falling obstacle's barely-visible clipped
// remnant near that edge could still technically overlap right as the
// obstacle looks like it has already passed - moved up from the
// original 6px to give a clearer gap.
constexpr int16_t kCarBottomMargin = 30;
int16_t carY;
} // namespace layout

using namespace layout;

enum GameState { STATE_IDLE, STATE_RUNNING, STATE_GAMEOVER, STATE_WIN };
GameState state = STATE_IDLE;

constexpr uint16_t kMilestoneStep = 100; // fireworks pause every multiple of this
constexpr uint16_t kFinalScore = 1000;   // last milestone - start fully restarts after this

int8_t carLane;

// Random-color benefit from touching a yellow block, instead of the
// default blue - excludes red/yellow (already the obstacle colors) and
// black (the road background) so the car always stays visible. Magenta
// is special: it marks the car as shielded (see carInvincible below).
const uint16_t kCarColors[] = {TFT_BLUE, TFT_GREEN, TFT_CYAN, TFT_MAGENTA, TFT_WHITE};
constexpr uint8_t kCarColorCount = sizeof(kCarColors) / sizeof(kCarColors[0]);
constexpr uint16_t kDefaultCarColor = TFT_BLUE;
uint16_t carColor = kDefaultCarColor;

// True only while the car is magenta. Lets the car survive exactly one
// red obstacle - the hit consumes the shield and reverts the color
// instead of ending the game. Re-rolling a different color on a later
// yellow pickup clears it the same way a red hit does.
bool carInvincible = false;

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

// ---- Win celebration: expanding 8-point firework bursts in random
// colors, drawn as small dots radiating outward from a random center
// point (no trig needed - just 8 fixed directions). ----
const int8_t kFireworkDirX[8] = {1, 1, 0, -1, -1, -1, 0, 1};
const int8_t kFireworkDirY[8] = {0, 1, 1, 1, 0, -1, -1, -1};
const uint16_t kFireworkColors[] = {TFT_RED, TFT_YELLOW,  TFT_GREEN, TFT_CYAN,
                                     TFT_BLUE, TFT_MAGENTA, TFT_WHITE};
constexpr uint8_t kFireworkColorCount = sizeof(kFireworkColors) / sizeof(kFireworkColors[0]);
constexpr int16_t kFireworkMaxRadius = 32;
constexpr int16_t kFireworkStep = 4;
constexpr uint8_t kMaxFireworks = 3;

struct Firework {
  bool active;
  int16_t cx, cy;
  int16_t radius;
  uint16_t color;
};
Firework fireworks[kMaxFireworks];
unsigned long lastFireworkSpawnMs = 0;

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

// Whether the car currently has the shield is otherwise only shown by
// its body being the specific magenta in kCarColors - this outline ring
// makes "shielded" unambiguous at a glance regardless of body color,
// which matters more on this panel since its colors shift a bit with
// viewing angle (see docs/known-issues.md). Always repainted (in black
// when not shielded) so a lost shield can never leave a stale ring
// behind.
constexpr int16_t kShieldRingMargin = 3;

void paintShieldRing(int8_t lane, uint16_t color) {
  displayDrawRect(laneX(lane) - kShieldRingMargin, carY - kShieldRingMargin,
                   spriteW + 2 * kShieldRingMargin, kCarH + 2 * kShieldRingMargin, color);
}

void drawCarAt(int8_t lane) {
  paintCarShape(laneX(lane), carY, carColor);
  paintShieldRing(lane, carInvincible ? TFT_WHITE : TFT_BLACK);
}

void eraseCarAt(int8_t lane) {
  paintCarShape(laneX(lane), carY, TFT_BLACK);
  paintShieldRing(lane, TFT_BLACK);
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

void paintFireworkRing(uint8_t i, uint16_t color) {
  int16_t r = fireworks[i].radius;
  for (uint8_t d = 0; d < 8; d++) {
    int16_t px = fireworks[i].cx + (int16_t)kFireworkDirX[d] * r;
    int16_t py = fireworks[i].cy + (int16_t)kFireworkDirY[d] * r;
    displayFillRect(px - 1, py - 1, 3, 3, color);
  }
}

// Spawn centers stay at least kFireworkMaxRadius (+ a couple px for the
// spark dots) from every edge of the game area, so a burst can never
// draw outside the road or into the score bar/button row.
void trySpawnFirework() {
  int8_t slot = -1;
  for (uint8_t i = 0; i < kMaxFireworks; i++) {
    if (!fireworks[i].active) {
      slot = i;
      break;
    }
  }
  if (slot < 0) return; // all bursts busy this cycle

  constexpr int16_t kMargin = kFireworkMaxRadius + 2;
  fireworks[slot].active = true;
  fireworks[slot].cx = random(kMargin, displayWidth() - kMargin);
  fireworks[slot].cy = random(gameAreaTop + kMargin, gameAreaBottom - kMargin);
  fireworks[slot].radius = 2;
  fireworks[slot].color = kFireworkColors[random(0, kFireworkColorCount)];
  paintFireworkRing(slot, fireworks[slot].color);
}

void winTick() {
  for (uint8_t i = 0; i < kMaxFireworks; i++) {
    if (!fireworks[i].active) continue;
    paintFireworkRing(i, TFT_BLACK);
    fireworks[i].radius += kFireworkStep;
    if (fireworks[i].radius > kFireworkMaxRadius) {
      fireworks[i].active = false;
      continue;
    }
    paintFireworkRing(i, fireworks[i].color);
  }

  if (millis() - lastFireworkSpawnMs >= 350) {
    trySpawnFirework();
    lastFireworkSpawnMs = millis();
  }
}

// Pauses for a fireworks celebration at every 100-point milestone
// (including the final one at kFinalScore). The start button resumes
// play from here unless this was the final milestone - see loop().
void triggerMilestone() {
  state = STATE_WIN;
  displayFillRect(0, gameAreaTop, displayWidth(), gameAreaBottom - gameAreaTop, TFT_BLACK);
  refreshGameAreaFrame();
  for (uint8_t i = 0; i < kMaxFireworks; i++) fireworks[i].active = false;
  lastFireworkSpawnMs = millis();
  drawScore();
}

// Rolls a new car color from a yellow pickup and updates the shield state
// to match (only the magenta roll grants it; any other roll clears it).
void applyYellowPickup() {
  carColor = kCarColors[random(0, kCarColorCount)];
  carInvincible = (carColor == TFT_MAGENTA);
  drawCarAt(carLane);
}

// Spends the shield on a red hit: back to the default color, no game over.
void consumeShield() {
  carInvincible = false;
  carColor = kDefaultCarColor;
  drawCarAt(carLane);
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
  // a crash too, not just being fallen into - unless it's a yellow block
  // (a pickup) or the car is currently shielded (see carInvincible).
  for (uint8_t i = 0; i < kMaxObstacles; i++) {
    if (obstacles[i].active && obstacles[i].lane == carLane &&
        overlaps(obstacles[i].y, kObsH, carY, kCarH)) {
      if (obstacles[i].type == OBS_YELLOW) {
        eraseObstacle(i);
        obstacles[i].active = false;
        applyYellowPickup();
      } else if (carInvincible) {
        eraseObstacle(i);
        obstacles[i].active = false;
        consumeShield();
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

  // Yellow (bonus) blocks - about 1 in 5 spawns.
  obstacles[slot].active = true;
  obstacles[slot].lane = lane;
  obstacles[slot].y = gameAreaTop;
  obstacles[slot].type = (random(0, 5) == 0) ? OBS_YELLOW : OBS_RED;
  drawObstacle(slot);
}

void gameTick() {
  for (uint8_t i = 0; i < kMaxObstacles; i++) {
    if (!obstacles[i].active) continue;

    int16_t oldY = obstacles[i].y;
    int16_t step = fallStep();
    int16_t newY = oldY + step;

    // Collision/removal checks look ahead at newY without having erased
    // anything yet - whichever branch fires below is responsible for
    // cleaning up the rect still drawn at oldY, since nothing new gets
    // drawn there in those cases.
    if (obstacles[i].lane == carLane && overlaps(newY, kObsH, carY, kCarH)) {
      eraseObstacle(i); // still at oldY
      if (obstacles[i].type == OBS_YELLOW) {
        obstacles[i].active = false;
        applyYellowPickup();
        continue;
      }
      if (carInvincible) {
        obstacles[i].active = false;
        consumeShield();
        continue;
      }
      triggerGameOver();
      return;
    }
    if (newY >= gameAreaBottom) {
      eraseObstacle(i); // still at oldY
      obstacles[i].active = false;
      score++;
      if (score % kMilestoneStep == 0) {
        triggerMilestone();
        return;
      }
      continue;
    }

    // Normal fall: fallStep() is always well under kObsH, so the new
    // rect overlaps most of the old one. Instead of blanking the whole
    // old rect and then refilling the whole new one (two full-size bus
    // writes, with a visible all-black gap between them on this panel's
    // slower-but-safe write path - see docs/known-issues.md), only the
    // sliver of the old rect the new one won't cover gets erased. The
    // overlapping region goes straight from old color to new color in
    // the single write below, instead of flashing black first.
    if (step < kObsH) {
      displayFillRect(laneX(obstacles[i].lane), oldY, spriteW, step, TFT_BLACK);
    } else {
      eraseObstacle(i); // defensive fallback if fallStep() is ever retuned to kObsH+
    }
    obstacles[i].y = newY;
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

// Resets everything about a round except the score - shared by starting
// fresh (score already zeroed by the caller) and resuming after a
// mid-game milestone celebration (score carries over).
void resetRoundState() {
  state = STATE_RUNNING;
  lastDrawnScore = 0xFFFF;
  carLane = kLanes / 2;
  carColor = kDefaultCarColor;
  carInvincible = false;
  for (uint8_t i = 0; i < kMaxObstacles; i++) obstacles[i].active = false;

  displayFillRect(0, gameAreaTop, displayWidth(), gameAreaBottom - gameAreaTop, TFT_BLACK);
  refreshGameAreaFrame();
  drawCarAt(carLane);
  drawScore();

  lastFallMs = millis();
  lastSpawnMs = millis();
  nextSpawnDelay = random(600, 1100);
}

void startGame() {
  score = 0;
  resetRoundState();
}

// Continues from a milestone celebration (not the final one) with the
// score kept - only the road, car, and obstacles reset, same as a fresh
// start.
void resumeGame() {
  resetRoundState();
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
  carY = gameAreaBottom - kCarH - kCarBottomMargin;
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
            // A mid-game milestone (not the final one) resumes with the
            // score kept; idle, game-over, or the final milestone all
            // start fully over from zero.
            if (state == STATE_WIN && score < kFinalScore) resumeGame();
            else startGame();
            displayDrawRect(bx, buttonTop, colW, kButtonAreaH, TFT_GREEN);
          }
        }
      } else if (now - lastMoveTouchMs >= kMoveDebounceMs) {
        lastMoveTouchMs = now;
        moveCar(col == 0 ? -1 : 1);
      }
    }
  }

  if (state == STATE_RUNNING || state == STATE_WIN) {
    unsigned long now = millis();
    if (now - lastFallMs >= kTickMs) {
      lastFallMs += kTickMs;
      if (state == STATE_RUNNING) gameTick();
      else winTick();
    }
  }
}
