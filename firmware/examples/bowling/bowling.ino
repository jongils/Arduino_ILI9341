// Ten-frame bowling, portrait, one player, top-down lane.
//
// Two taps per roll: the first stops the ball's sideways sweep (position),
// the second stops the swinging aim line (direction). Tap anywhere.
//
// Physics is in lane.cpp and scoring in score.cpp; neither depends on
// Arduino.

#include "display.h"
#include "lane.h"
#include "score.h"
#include <TouchScreen.h>
#include <avr/pgmspace.h>
#include <stdlib.h>
#include <string.h>

#define YP A1
#define XM A2
#define YM 7
#define XP 6

#define MINPRESSURE 10
#define MAXPRESSURE 4000

TouchScreen ts(XP, YP, XM, YM, 300);

constexpr int16_t kBorder = 3;  // masks the panel's edge flicker
constexpr uint16_t kWood = 0xDDB0;

Game game;
bool freshRack;
bool held = false;  // a press that has already been acted on
unsigned long lastPressMs = 0;

// Where each body was last drawn, so only what changed gets repainted.
struct Drawn {
  int16_t x, y;
  bool shown, down;
};
Drawn drawn[kPins + 1];

// ---- 5x7 font, only the characters this sketch prints. ----
const char kChars[] PROGMEM = "0123456789ACDEGIKMNOPRSTUVX/-";
const uint8_t kGlyphs[][7] PROGMEM = {
    {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14},        // 0 1
    {14, 17, 1, 2, 4, 8, 31},     {14, 17, 1, 6, 1, 17, 14},      // 2 3
    {2, 6, 10, 18, 31, 2, 2},     {31, 16, 30, 1, 1, 17, 14},     // 4 5
    {6, 8, 16, 30, 17, 17, 14},   {31, 1, 2, 4, 8, 8, 8},         // 6 7
    {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12},     // 8 9
    {14, 17, 17, 31, 17, 17, 17}, {15, 16, 16, 16, 16, 16, 15},   // A C
    {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31},   // D E
    {15, 16, 16, 23, 17, 17, 15}, {31, 4, 4, 4, 4, 4, 31},        // G I
    {17, 18, 20, 24, 20, 18, 17}, {17, 27, 21, 17, 17, 17, 17},   // K M
    {17, 25, 21, 19, 17, 17, 17}, {14, 17, 17, 17, 17, 17, 14},   // N O
    {30, 17, 17, 30, 16, 16, 16}, {30, 17, 17, 30, 20, 18, 17},   // P R
    {15, 16, 16, 14, 1, 1, 30},   {31, 4, 4, 4, 4, 4, 4},         // S T
    {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4},    // U V
    {17, 17, 10, 4, 10, 17, 17},  {1, 1, 2, 4, 8, 16, 16},        // X /
    {0, 0, 0, 31, 0, 0, 0},                                       // -
};

void drawChar(int16_t x, int16_t y, char c, uint8_t scale, uint16_t color) {
  const char *hit = strchr_P(kChars, c);
  if (!c || !hit) return;  // space
  uint8_t g = hit - kChars;
  for (uint8_t row = 0; row < 7; row++) {
    uint8_t bits = pgm_read_byte(&kGlyphs[g][row]);
    for (uint8_t col = 0; col < 5; col++) {
      if (bits & (0x10 >> col)) {
        displayFillRect(x + col * scale, y + row * scale, scale, scale, color);
      }
    }
  }
}

void drawText(int16_t x, int16_t y, const char *s, uint8_t scale, uint16_t color) {
  for (; *s; s++, x += 6 * scale) drawChar(x, y, *s, scale, color);
}

void showMessage(const char *s, uint16_t color) {
  displayFillRect(kBorder, 42, displayWidth() - 2 * kBorder, 15, TFT_BLACK);
  int16_t w = (int16_t)strlen(s) * 12 - 2;
  drawText((displayWidth() - w) / 2, 43, s, 2, color);
}

// ---- Scoreboard: ten boxes with the rolls above the running total. ----
char rollChar(uint8_t pins) {
  if (pins == 10) return 'X';
  return pins ? '0' + pins : '-';
}

void drawScoreboard() {
  uint8_t current = currentFrame(game);
  for (uint8_t f = 0; f < 10; f++) {
    int16_t x = 5 + 23 * f;
    displayFillRect(x, 5, 23, 34, TFT_BLACK);
    displayDrawRect(x, 5, 23, 34, f == current ? TFT_YELLOW : TFT_DARKGREY);

    int8_t start = frameStart(game, f);
    if (start < 0) continue;
    uint8_t made = game.count - start;
    if (f < 9 && made > 2) made = 2;
    if (f < 9 && game.rolls[start] == 10) {
      drawChar(x + 12, 10, 'X', 1, TFT_WHITE);
    } else {
      for (uint8_t i = 0; i < made; i++) {
        uint8_t pins = game.rolls[start + i];
        char c = rollChar(pins);
        // A spare: this roll clears what the previous one left standing.
        if (i > 0) {
          uint8_t prev = game.rolls[start + i - 1];
          // The third roll shares a rack with the second only after a
          // strike followed by a non-strike.
          bool sameRack = (i == 1) ? prev != 10
                                   : game.rolls[start] == 10 && prev != 10;
          if (sameRack && prev + pins == 10) c = '/';
        }
        drawChar(x + 3 + 6 * i, 10, c, 1, TFT_WHITE);
      }
    }

    int16_t total = frameTotal(game, f);
    if (total >= 0) {
      char buf[5];
      itoa(total, buf, 10);
      drawText(x + (23 - ((int16_t)strlen(buf) * 6 - 1)) / 2, 26, buf, 1, TFT_CYAN);
    }
  }
}

// ---- Lane ----
// Paints the background inside a rectangle: wood, gutters or black.
void fillBackground(int16_t x, int16_t y, int16_t w, int16_t h) {
  const int16_t edges[] = {kBorder, kLaneLeft - kGutterW, kLaneLeft, kLaneRight,
                           kLaneRight + kGutterW, 240 - kBorder};
  const uint16_t colors[] = {TFT_BLACK, TFT_DARKGREY, kWood, TFT_DARKGREY, TFT_BLACK};
  for (uint8_t i = 0; i < 5; i++) {
    int16_t a = max(x, edges[i]), b = min(x + w, edges[i + 1]);
    if (b > a) displayFillRect(a, y, b - a, h, colors[i]);
  }
}

int16_t radiusOf(uint8_t i) { return i == kBall ? kBallR : kPinR; }

void paintBody(uint8_t i) {
  int16_t x = drawn[i].x, y = drawn[i].y;
  if (i == kBall) {
    displayFillCircle(x, y, kBallR, TFT_BLUE);
    displayFillRect(x - 4, y - 5, 2, 2, TFT_BLACK);
    displayFillRect(x + 2, y - 5, 2, 2, TFT_BLACK);
    displayFillRect(x - 1, y - 1, 2, 2, TFT_BLACK);
  } else {
    // Knocked-over pins turn grey.
    displayFillCircle(x, y, kPinR, drawn[i].down ? TFT_DARKGREY : TFT_WHITE);
    displayFillRect(x - 1, y - 1, 3, 3, TFT_RED);
  }
}

// Brings the screen up to date with bodies[].
void render() {
  uint16_t dirty = 0;
  for (uint8_t i = 0; i <= kPins; i++) {
    const Body &b = bodies[i];
    Drawn &d = drawn[i];
    int16_t x = b.x, y = b.y;
    if (b.present == d.shown && (!b.present || (x == d.x && y == d.y && b.down == d.down))) {
      continue;
    }
    int16_t r = radiusOf(i);
    if (d.shown) fillBackground(d.x - r, d.y - r, 2 * r + 1, 2 * r + 1);
    // Anything overlapping the erased square needs repainting too.
    for (uint8_t j = 0; d.shown && j <= kPins; j++) {
      int16_t reach = r + radiusOf(j);
      if (drawn[j].shown && abs(drawn[j].x - d.x) <= reach && abs(drawn[j].y - d.y) <= reach) {
        dirty |= 1 << j;
      }
    }
    d = {x, y, b.present, b.down};
    dirty |= 1 << i;
  }
  for (uint8_t i = 0; i <= kPins; i++) {
    if ((dirty & (1 << i)) && drawn[i].shown) paintBody(i);
  }
}

void drawLane() {
  fillBackground(kBorder, kPitTop, 240 - 2 * kBorder, 320 - kBorder - kPitTop);
  for (uint8_t i = 0; i <= kPins; i++) drawn[i].shown = false;
  render();
}

// ---- Input ----
// True once per press.
bool tapped() {
  TSPoint p = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);
  if (p.z >= MINPRESSURE && p.z <= MAXPRESSURE) {
    lastPressMs = millis();
    if (held) return false;
    held = true;
    return true;
  }
  if (held && millis() - lastPressMs > 80) held = false;
  return false;
}

// ---- Aiming ----
float chooseBallPosition() {
  showMessage("SET POSITION", TFT_WHITE);
  int16_t x = 120, dir = 2;
  Body &ball = bodies[kBall];
  ball = {(float)x, (float)kBallY, 0, 0, true, false};
  while (!tapped()) {
    x += dir;
    if (x <= 56 || x >= 184) dir = -dir;
    ball.x = x;
    render();
    delay(20);
  }
  return x;
}

void paintAim(float x, float angle, bool show) {
  for (int16_t y = 265; y >= 165; y -= 20) {
    int16_t dotX = x + angle * (kBallY - y);
    if (show) displayFillRect(dotX - 2, y - 2, 4, 4, TFT_RED);
    else fillBackground(dotX - 2, y - 2, 4, 4);
  }
}

float chooseAngle(float x) {
  showMessage("SET DIRECTION", TFT_WHITE);
  int8_t step = 0, dir = 1;  // hundredths of a pixel sideways per pixel
  paintAim(x, 0, true);
  while (!tapped()) {
    paintAim(x, step / 100.0f, false);
    step += dir;
    if (step <= -18 || step >= 18) dir = -dir;
    paintAim(x, step / 100.0f, true);
    delay(35);
  }
  paintAim(x, step / 100.0f, false);
  return step / 100.0f;
}

// ---- Game flow ----
void newGame() {
  game.count = 0;
  rackPins();
  freshRack = true;
  displayFillRect(0, 0, displayWidth(), displayHeight(), TFT_BLACK);
  displayFillRect(0, 0, displayWidth(), kBorder, TFT_WHITE);
  displayFillRect(0, displayHeight() - kBorder, displayWidth(), kBorder, TFT_WHITE);
  displayFillRect(0, 0, kBorder, displayHeight(), TFT_WHITE);
  displayFillRect(displayWidth() - kBorder, 0, kBorder, displayHeight(), TFT_WHITE);
  drawScoreboard();
  drawLane();
}

void rollBall() {
  float x = chooseBallPosition();
  float angle = chooseAngle(x);
  showMessage("", TFT_WHITE);
  // Seeded from when the player tapped, so throws are not repeatable.
  srand(micros());

  uint8_t before = pinsDown();
  launchBall(x, angle);
  bool moving = true;
  while (moving) {
    unsigned long start = millis();
    moving = stepLane();
    render();
    while (millis() - start < 25) {}
  }
  uint8_t knocked = pinsDown() - before;
  game.rolls[game.count++] = knocked;

  char buf[12];
  if (knocked == 10 && freshRack) {
    showMessage("STRIKE", TFT_YELLOW);
  } else if (!freshRack && before + knocked == 10) {
    showMessage("SPARE", TFT_CYAN);
  } else if (knocked == 0) {
    bool gutter = bodies[kBall].x < kLaneLeft || bodies[kBall].x > kLaneRight;
    showMessage(gutter ? "GUTTER" : "MISS", TFT_RED);
  } else {
    itoa(knocked, buf, 10);
    strcat(buf, knocked == 1 ? " PIN" : " PINS");
    showMessage(buf, TFT_WHITE);
  }
  drawScoreboard();
  delay(1500);
  held = true;  // a press made while the ball rolled does not count

  if (currentFrame(game) > 9) return;
  freshRack = needsNewRack(game);
  if (freshRack) {
    rackPins();
    drawLane();
  } else {
    removeFallenPins();
    bodies[kBall].present = false;
    render();
  }
}

void setup() {
  displayInit();
  newGame();
}

void loop() {
  if (currentFrame(game) <= 9) {
    rollBall();
    return;
  }
  char buf[20] = "GAME OVER ";
  itoa(frameTotal(game, 9), buf + strlen(buf), 10);
  showMessage(buf, TFT_YELLOW);
  while (!tapped()) delay(10);
  newGame();
}
