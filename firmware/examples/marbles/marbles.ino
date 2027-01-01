// Marbles (guseul-chigi), portrait. Flick your shooter into the ring and
// knock marbles out to win them. One player (against the CPU) or two.
//
// A turn: tap the bottom strip of the field to move the start position, tap
// the field to aim, press SHOOT to start the power gauge, tap to release.
//
// Winning a marble earns another shot. The shooter goes back to the start
// line after every shot. Most marbles when the ring is empty wins. Physics
// is in phys.cpp.

#include "display.h"
#include "phys.h"
#include <TouchScreen.h>
#include <avr/pgmspace.h>
#include <math.h>
#include <stdlib.h>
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

// A person gets a heavy shooter; the CPU an ordinary one.
constexpr float kHumanMass = 2.0f, kCpuMass = 1.0f;

constexpr int16_t kBorder = 3;  // masks the panel's edge flicker
constexpr uint16_t kDirt = 0xC4A8;
constexpr int16_t kButtonTop = 270, kButtonH = 47, kShootW = 160;

bool vsCpu;
uint8_t player;    // whose turn: 0 or 1
uint8_t score[2];
float startX;
int16_t aimX, aimY;

struct Drawn {
  int16_t x, y;
  bool shown;
};
Drawn drawn[kTargets + 1];

// ---- 5x7 font: A-Z then 0-9. ----
const uint8_t kGlyphs[][7] PROGMEM = {
    {14,17,17,31,17,17,17},  // A
    {30,17,17,30,17,17,30},  // B
    {15,16,16,16,16,16,15},  // C
    {30,17,17,17,17,17,30},  // D
    {31,16,16,30,16,16,31},  // E
    {31,16,16,30,16,16,16},  // F
    {15,16,16,23,17,17,15},  // G
    {17,17,17,31,17,17,17},  // H
    {31,4,4,4,4,4,31},  // I
    {7,2,2,2,2,18,12},  // J
    {17,18,20,24,20,18,17},  // K
    {16,16,16,16,16,16,31},  // L
    {17,27,21,17,17,17,17},  // M
    {17,25,21,19,17,17,17},  // N
    {14,17,17,17,17,17,14},  // O
    {30,17,17,30,16,16,16},  // P
    {14,17,17,17,21,18,13},  // Q
    {30,17,17,30,20,18,17},  // R
    {15,16,16,14,1,1,30},  // S
    {31,4,4,4,4,4,4},  // T
    {17,17,17,17,17,17,14},  // U
    {17,17,17,17,17,10,4},  // V
    {17,17,17,21,21,27,17},  // W
    {17,17,10,4,10,17,17},  // X
    {17,17,10,4,4,4,4},  // Y
    {31,1,2,4,8,16,31},  // Z
    {14,17,19,21,25,17,14},  // 0
    {4,12,4,4,4,4,14},  // 1
    {14,17,1,2,4,8,31},  // 2
    {14,17,1,6,1,17,14},  // 3
    {2,6,10,18,31,2,2},  // 4
    {31,16,30,1,1,17,14},  // 5
    {6,8,16,30,17,17,14},  // 6
    {31,1,2,4,8,8,8},  // 7
    {14,17,17,14,17,17,14},  // 8
    {14,17,17,15,1,2,12},  // 9
};

void drawText(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color) {
  for (; *s; s++, x += 6 * scale) {
    int8_t g = -1;
    if (*s >= 'A' && *s <= 'Z') g = *s - 'A';
    else if (*s >= '0' && *s <= '9') g = 26 + *s - '0';
    if (g < 0) continue;  // space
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

void drawCentered(int16_t x, int16_t w, int16_t y, const char *s, uint8_t scale, uint16_t color) {
  drawText(x + (w - ((int16_t)strlen(s) * 6 - 1) * scale) / 2, y, s, scale, color);
}

uint16_t marbleColor(uint8_t i) {
  if (i == kShooter) return player == 0 ? TFT_RED : TFT_BLUE;
  const uint16_t colors[] = {TFT_YELLOW, TFT_DARKGREEN, TFT_CYAN, TFT_MAGENTA};
  return colors[i % 4];
}

// ---- Field ----
void plotIfInside(int16_t px, int16_t py, int16_t x, int16_t y, int16_t w, int16_t h) {
  if (px >= x && px < x + w && py >= y && py < y + h) {
    displayFillRect(px, py, 2, 2, TFT_WHITE);
  }
}

// Repaints a rectangle of the field: dirt, plus whatever part of the ring
// passes through it.
void fillBackground(int16_t x, int16_t y, int16_t w, int16_t h) {
  if (x < kFieldLeft) { w -= kFieldLeft - x; x = kFieldLeft; }
  if (y < kFieldTop) { h -= kFieldTop - y; y = kFieldTop; }
  if (x + w > kFieldRight) w = kFieldRight - x;
  if (y + h > kFieldBottom) h = kFieldBottom - y;
  if (w <= 0 || h <= 0) return;
  displayFillRect(x, y, w, h, kDirt);
  // Walk both axes so the ring has no gaps where it is steep.
  for (int16_t px = x - 1; px < x + w; px++) {
    long d = (long)kRingR * kRingR - (long)(px - kRingX) * (px - kRingX);
    if (d < 0) continue;
    int16_t off = sqrt((float)d) + 0.5f;
    plotIfInside(px, kRingY - off, x, y, w, h);
    plotIfInside(px, kRingY + off, x, y, w, h);
  }
  for (int16_t py = y - 1; py < y + h; py++) {
    long d = (long)kRingR * kRingR - (long)(py - kRingY) * (py - kRingY);
    if (d < 0) continue;
    int16_t off = sqrt((float)d) + 0.5f;
    plotIfInside(kRingX - off, py, x, y, w, h);
    plotIfInside(kRingX + off, py, x, y, w, h);
  }
}

void paintMarble(uint8_t i) {
  int16_t x = drawn[i].x, y = drawn[i].y;
  displayFillCircle(x, y, kR, marbleColor(i));
  displayFillRect(x - 3, y - 3, 2, 2, TFT_WHITE);  // glint
}

void render() {
  uint16_t dirty = 0;
  for (uint8_t i = 0; i <= kTargets; i++) {
    const Marble &m = marbles[i];
    Drawn &d = drawn[i];
    int16_t x = m.x, y = m.y;
    if (m.present == d.shown && (!m.present || (x == d.x && y == d.y))) continue;
    if (d.shown) {
      fillBackground(d.x - kR, d.y - kR, 2 * kR + 1, 2 * kR + 1);
      for (uint8_t j = 0; j <= kTargets; j++) {
        if (drawn[j].shown && abs(drawn[j].x - d.x) <= 2 * kR && abs(drawn[j].y - d.y) <= 2 * kR) {
          dirty |= 1 << j;
        }
      }
    }
    d = {x, y, m.present};
    dirty |= 1 << i;
  }
  for (uint8_t i = 0; i <= kTargets; i++) {
    if ((dirty & (1 << i)) && drawn[i].shown) paintMarble(i);
  }
}

void drawField() {
  fillBackground(kFieldLeft, kFieldTop, kFieldRight - kFieldLeft, kFieldBottom - kFieldTop);
  for (uint8_t i = 0; i <= kTargets; i++) drawn[i].shown = false;
  render();
}

void paintAim(bool show) {
  float dx = aimX - startX, dy = aimY - kStartY;
  float d = sqrt(dx * dx + dy * dy);
  if (d < 1) return;
  for (int16_t t = 14; t <= 38; t += 12) {  // a short guide only
    int16_t x = startX + dx * t / d, y = kStartY + dy * t / d;
    if (show) {
      displayFillRect(x - 1, y - 1, 3, 3, TFT_BLACK);
    } else {
      fillBackground(x - 1, y - 1, 3, 3);
    }
  }
  if (!show) {  // dots may have crossed marbles
    for (uint8_t i = 0; i <= kTargets; i++) {
      if (drawn[i].shown) paintMarble(i);
    }
  }
}

// ---- Status and buttons ----
void drawStatus(const char *msg, uint16_t color) {
  displayFillRect(kBorder, kBorder, 240 - 2 * kBorder, kFieldTop - kBorder, TFT_BLACK);
  char buf[12];
  for (uint8_t p = 0; p < 2; p++) {
    strcpy(buf, p == 0 ? (vsCpu ? "YOU " : "P1 ") : (vsCpu ? "CPU " : "P2 "));
    itoa(score[p], buf + strlen(buf), 10);
    int16_t x = p == 0 ? 10 : 240 - 10 - ((int16_t)strlen(buf) * 12 - 2);
    drawText(x, 8, buf, 2, p == 0 ? TFT_RED : TFT_CYAN);
    if (p == player) displayFillRect(x, 24, (int16_t)strlen(buf) * 12 - 2, 2, TFT_YELLOW);
  }
  drawCentered(0, 240, 31, msg, 1, color);
}

void drawButtons(const char *label, uint16_t color) {
  displayFillRect(0, kButtonTop, 240, kButtonH, TFT_BLACK);
  displayDrawRect(0, kButtonTop, kShootW, kButtonH, color);
  displayDrawRect(kShootW, kButtonTop, 240 - kShootW, kButtonH, TFT_WHITE);
  drawCentered(0, kShootW, kButtonTop + 17, label, 2, color);
  drawCentered(kShootW, 240 - kShootW, kButtonTop + 17, "MENU", 2, TFT_WHITE);
}

// ---- Input ----
bool readTouch(int16_t *x, int16_t *y) {
  TSPoint p = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);
  if (p.z < MINPRESSURE || p.z > MAXPRESSURE) return false;
  *x = map(p.x, TS_X_LEFT, TS_X_RIGHT, 0, 240);
  *y = map(p.y, TS_Y_TOP, TS_Y_BOTTOM, 0, 320);
  return true;
}

// True once per press.
bool tapped(int16_t *x, int16_t *y) {
  static bool held = false;
  static unsigned long lastPressMs = 0;
  if (readTouch(x, y)) {
    lastPressMs = millis();
    if (held) return false;
    // First contact reads are the least accurate: let it settle, re-read.
    delay(20);
    if (!readTouch(x, y)) return false;
    held = true;
    return true;
  }
  if (held && millis() - lastPressMs > 80) held = false;
  return false;
}

void waitTap(int16_t *x, int16_t *y) {
  while (!tapped(x, y)) delay(5);
}

// ---- Turn ----
void placeShooter(float x) {
  startX = x;
  marbles[kShooter] = {x, (float)kStartY, 0, 0, true};
  render();
}

// Lets a human aim and choose power. False means MENU was pressed.
bool humanShot(float *power) {
  placeShooter(120);
  drawStatus("TAP A TARGET TO AIM", TFT_WHITE);
  drawButtons("SHOOT", TFT_DARKGREY);
  bool aimed = false;
  int16_t x, y;
  while (true) {
    waitTap(&x, &y);
    if (y >= kButtonTop) {
      if (x >= kShootW) return false;
      if (aimed) break;
      continue;
    }
    if (aimed) paintAim(false);
    if (y > 222) {  // bottom strip: move along the start line
      placeShooter(constrain(x, 20, 220));
      if (aimed) paintAim(true);
    } else {
      aimX = x;
      aimY = y;
      // A tap on or near a marble aims at its center: fingers are not exact.
      int16_t best = 16 * 16;
      for (uint8_t i = 0; i < kTargets; i++) {
        if (!marbles[i].present) continue;
        int16_t dx = marbles[i].x - x, dy = marbles[i].y - y;
        if (abs(dx) < 16 && abs(dy) < 16 && dx * dx + dy * dy < best) {
          best = dx * dx + dy * dy;
          aimX = marbles[i].x;
          aimY = marbles[i].y;
        }
      }
      aimed = true;
      paintAim(true);
      drawButtons("SHOOT", TFT_GREEN);
    }
  }

  // Power gauge swings until the next tap.
  drawStatus("TAP TO RELEASE", TFT_YELLOW);
  displayFillRect(1, kButtonTop + 1, kShootW - 2, kButtonH - 2, TFT_BLACK);
  int16_t w = 0, dir = 6;
  while (!tapped(&x, &y)) {
    w += dir;
    if (w <= 0 || w >= 144) dir = -dir;
    // Grow or shrink the bar by the one step just taken.
    if (dir > 0 ? w > 0 && w < 144 : w >= 144) {
      displayFillRect(6 + w - 6, kButtonTop + 10, 6, 27, w > 110 ? TFT_RED : TFT_GREEN);
    } else {
      displayFillRect(6 + w, kButtonTop + 10, 6, 27, TFT_BLACK);
    }
    delay(25);
  }
  *power = w / 144.0f;
  paintAim(false);
  return true;
}

// The CPU aims at a random marble, slightly inaccurately.
void cpuShot(float *power) {
  drawStatus("CPU IS AIMING", TFT_CYAN);
  drawButtons("WAIT", TFT_DARKGREY);
  placeShooter(60 + rand() % 121);
  uint8_t pick = rand() % targetsLeft();
  for (uint8_t i = 0; i < kTargets; i++) {
    if (!marbles[i].present || pick--) continue;
    aimX = marbles[i].x + rand() % 33 - 16;
    aimY = marbles[i].y;
    break;
  }
  *power = (rand() % 31) / 100.0f;
  paintAim(true);
  delay(900);
  paintAim(false);
}

// Rolls the shot out and returns how many marbles were knocked from the ring.
uint8_t runShot(float power) {
  shooterMass = (vsCpu && player == 1) ? kCpuMass : kHumanMass;
  shoot(startX, aimX, aimY, power);
  uint8_t captured = 0;
  bool moving = true;
  while (moving) {
    unsigned long start = millis();
    moving = stepMarbles(&captured);
    render();
    while (millis() - start < 20) {}
  }
  return captured;
}

// Shows the menu and starts a new game.
void newGame() {
  displayFillRect(0, 0, 240, 320, TFT_BLACK);
  displayFillRect(0, 0, 240, kBorder, TFT_WHITE);
  displayFillRect(0, 320 - kBorder, 240, kBorder, TFT_WHITE);
  displayFillRect(0, 0, kBorder, 320, TFT_WHITE);
  displayFillRect(240 - kBorder, 0, kBorder, 320, TFT_WHITE);
  drawCentered(0, 240, 50, "MARBLES", 4, TFT_YELLOW);
  displayDrawRect(30, 120, 180, 56, TFT_WHITE);
  displayDrawRect(30, 200, 180, 56, TFT_WHITE);
  drawCentered(30, 180, 141, "1 PLAYER", 2, TFT_WHITE);
  drawCentered(30, 180, 221, "2 PLAYERS", 2, TFT_WHITE);

  int16_t x, y;
  while (true) {
    waitTap(&x, &y);
    if (x < 30 || x >= 210) continue;
    if (y >= 120 && y < 176) { vsCpu = true; break; }
    if (y >= 200 && y < 256) { vsCpu = false; break; }
  }
  srand(micros());
  score[0] = score[1] = 0;
  player = 0;
  displayFillRect(0, 0, 240, 320, TFT_BLACK);
  displayFillRect(0, 0, kBorder, 320, TFT_WHITE);
  displayFillRect(240 - kBorder, 0, kBorder, 320, TFT_WHITE);
  displayFillRect(0, 0, 240, kBorder, TFT_WHITE);
  setupTargets();
  drawField();
}

void setup() {
  displayInit();
  newGame();
}

void loop() {
  float power;
  if (vsCpu && player == 1) {
    cpuShot(&power);
  } else if (!humanShot(&power)) {
    newGame();
    return;
  }
  drawStatus("", TFT_WHITE);
  uint8_t won = runShot(power);
  score[player] += won;

  if (targetsLeft() == 0) {
    const char *msg = "DRAW";
    if (score[0] > score[1]) msg = vsCpu ? "YOU WIN" : "P1 WINS";
    else if (score[1] > score[0]) msg = vsCpu ? "CPU WINS" : "P2 WINS";
    drawStatus(msg, TFT_YELLOW);
    drawButtons(msg, TFT_YELLOW);
    int16_t x, y;
    waitTap(&x, &y);
    newGame();
    return;
  }

  // Another shot only after winning a marble.
  drawStatus(won ? "GOT IT  SHOOT AGAIN" : "MISSED", TFT_WHITE);
  delay(1200);
  if (!won) player ^= 1;
  marbles[kShooter].present = false;
  render();
}
