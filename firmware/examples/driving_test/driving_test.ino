// Driving license test course, portrait, automatic transmission.
//
// One finger is enough: the gas drives straight on, an arrow drives slowly while
// turning, and with nothing held the car stops, except on the hill, where it
// rolls back down. Drive the course through
// the hill stop, the signal, the emergency stop, the speed-up zone and the
// reverse parking bay, then park where you started. Each fault costs points;
// 70 or more passes.

#include "display.h"
#include <TouchScreen.h>
#include <avr/pgmspace.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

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

TouchScreen ts(XP, YP, XM, YM, 300);

constexpr int16_t kBorder = 3;  // masks the panel's edge flicker
constexpr uint8_t kPass = 70;
constexpr uint16_t kGrass = 0x2444, kRoad = 0x4A49, kHill = 0xA285, kFast = 0x0410,
                   kHome = 0x7BEF, kPanel = 0x2104, kBrown = 0x8A22;

enum Gear : uint8_t { PARK, REVERSE, DRIVE };
enum Button : uint8_t { NONE, LEFT, RIGHT, GAS, BRAKE, SEL_P, SEL_R, SEL_D };
enum Fault : uint8_t { F_LINE, F_HILL, F_SIGNAL, F_EMERGENCY, F_SPEED, F_PARKING, kFaults };

enum Goal : uint8_t { G_HILL, G_SIGNAL, G_SPEED, G_PARKING, G_FINISH };

// ---- The course ----
struct Rect {
  uint8_t x;
  int16_t y;
  uint8_t w, h;
  uint16_t color;
};
// Painted in order. The first kRoads of them are where the car may be.
const Rect kCourse[] = {
    {8, 188, 224, 38, kRoad},    // bottom
    {194, 40, 38, 186, kRoad},   // right
    {8, 40, 224, 38, kRoad},     // top
    {8, 40, 38, 186, kRoad},     // left
    {46, 108, 40, 36, kRoad},    // parking bay
    // markings
    {22, 188, 46, 38, kHome},    // start and finish
    {96, 188, 40, 38, kHill},    // hill: stop here
    {194, 118, 38, 3, TFT_WHITE},  // stop line
    {52, 40, 56, 38, kFast},     // speed up here
    {48, 108, 38, 2, TFT_YELLOW},  // bay outline
    {48, 142, 38, 2, TFT_YELLOW},
    {84, 108, 2, 36, TFT_YELLOW},
};
constexpr uint8_t kRoads = 5;
constexpr uint8_t kRects = sizeof(kCourse) / sizeof(kCourse[0]);

bool inRect(const Rect &r, int16_t x, int16_t y) {
  return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

bool onRoad(int16_t x, int16_t y) {
  for (uint8_t i = 0; i < kRoads; i++) {
    if (inRect(kCourse[i], x, y)) return true;
  }
  return false;
}

// Arrows painted on the road, pointing the way round.
enum Way : uint8_t { EAST, NORTH, WEST, SOUTH };
struct Arrow {
  uint8_t x;
  int16_t y;
  uint8_t way;
};
const Arrow kArrows[] = {
    {80, 207, EAST},  {166, 207, EAST}, {213, 160, NORTH}, {213, 92, NORTH},
    {166, 59, WEST},  {130, 59, WEST},  {27, 90, SOUTH},   {27, 168, SOUTH},
};
constexpr uint8_t kArrowCount = sizeof(kArrows) / sizeof(kArrows[0]);

bool onArrow(int16_t x, int16_t y) {
  for (uint8_t i = 0; i < kArrowCount; i++) {
    int16_t dx = x - kArrows[i].x, dy = y - kArrows[i].y;
    if (abs(dx) > 7 || abs(dy) > 7) continue;
    uint8_t way = kArrows[i].way;
    int16_t along = way == EAST ? dx : way == WEST ? -dx : way == SOUTH ? dy : -dy;
    int16_t across = way == EAST || way == WEST ? dy : dx;
    if (along >= 0 ? abs(across) <= 6 - along : along >= -7 && abs(across) <= 1) return true;
  }
  return false;
}

uint16_t courseColor(int16_t x, int16_t y) {
  if (onArrow(x, y)) return TFT_WHITE;
  for (int8_t i = kRects - 1; i >= 0; i--) {
    if (inRect(kCourse[i], x, y)) return kCourse[i].color;
  }
  return kGrass;
}

// ---- Car and test state ----
const uint8_t kCost[kFaults] = {10, 10, 15, 10, 10, 20};
const char *const kFaultNames[kFaults] = {"LINE", "HILL", "SIGNAL", "EMERGENCY", "SPEED", "PARKING"};

constexpr uint16_t kTickMs = 50;
constexpr float kCreep = 0.7, kTop = 2.0;        // pixels per tick
constexpr float kRollBack = 0.5;             // pixels per tick, down the hill
constexpr float kTurnPerPixel = 0.049;           // radians: a radius of about 20
constexpr int16_t kHalfLong = 10, kHalfWide = 6;  // of the car

float carX, carY, heading, speed;  // heading 0 is east, growing clockwise
Gear gear;
Button held, lastHeld;
int16_t score;
uint8_t faultCount[kFaults];
uint8_t judged;  // bit per Fault: that part of the course has been marked
uint16_t stoppedMs;
bool offRoad, emergency, leftHome, signalRed;
unsigned long signalSince, emergencySince, noticeUntil;
int16_t emergencyX;  // where the emergency strikes
int16_t drawnX, drawnY;  // where the car was last painted
const char *shownTop, *shownBottom;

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

void drawCentered(int16_t y, const char *s, uint8_t scale, uint16_t color) {
  drawText(120 - (int16_t)(strlen(s) * 6 - 1) * scale / 2, y, s, scale, color);
}

// ---- Car picture ----
// Repaints the square around (cx, cy): car pixels over the course. Every pixel
// is written once, so the car does not flicker as it moves.
void paintCar(int16_t x0, int16_t y0, int16_t x1, int16_t y1) {
  int16_t c = cos(heading) * 256, s = sin(heading) * 256;
  int16_t cx = lround(carX), cy = lround(carY);
  for (int16_t y = y0; y <= y1; y++) {
    int16_t start = x0;
    uint16_t run = 0;
    for (int16_t x = x0; x <= x1 + 1; x++) {
      uint16_t color = 0;
      if (x <= x1) {
        int16_t dx = x - cx, dy = y - cy;
        int16_t u = (dx * c + dy * s) / 256, v = (dy * c - dx * s) / 256;
        if (abs(u) > kHalfLong || abs(v) > kHalfWide) color = courseColor(x, y);
        else if (u >= 2 && u <= 5) color = TFT_BLACK;                       // windshield
        else if (u >= 8 && abs(v) >= 3) color = TFT_YELLOW;                 // headlights
        else if (u <= -8 && abs(v) >= 3) color = gear == REVERSE ? TFT_WHITE  // tail lights
                                               : held == BRAKE ? TFT_RED : TFT_MAROON;
        else color = TFT_CYAN;
      }
      if (x == x0) {
        run = color;
      } else if (x > x1 || color != run) {
        displayFillRect(start, y, x - start, 1, run);
        start = x;
        run = color;
      }
    }
  }
}

void drawCar() {
  constexpr int16_t r = 13;  // reaches the corners at any angle
  int16_t cx = lround(carX), cy = lround(carY);
  paintCar(min(cx, drawnX) - r, min(cy, drawnY) - r, max(cx, drawnX) + r, max(cy, drawnY) + r);
  drawnX = cx;
  drawnY = cy;
}

// ---- Panels ----
void drawScore() {
  char buf[4];
  itoa(score, buf, 10);
  displayFillRect(kBorder, kBorder, 100, 34, TFT_BLACK);
  drawText(8, 6, "SCORE", 1, TFT_WHITE);
  drawText(8, 17, buf, 2, score >= kPass ? TFT_GREEN : TFT_RED);
}

// Two lines in the top right; repainted only when they change.
void say(const char *top, const char *bottom, uint16_t color) {
  if (top == shownTop && bottom == shownBottom) return;
  shownTop = top;
  shownBottom = bottom;
  displayFillRect(104, kBorder, 240 - kBorder - 104, 34, TFT_BLACK);
  drawText(108, 6, top, 2, color);
  drawText(108, 25, bottom, 1, TFT_WHITE);
}

void drawSignal() {
  displayFillRect(176, 90, 14, 28, TFT_BLACK);
  displayFillCircle(183, 97, 5, signalRed ? TFT_RED : 0x4000);
  displayFillCircle(183, 110, 5, signalRed ? 0x0200 : TFT_GREEN);
}

struct Pad {
  uint8_t x;
  int16_t y;
  uint8_t w, h;
};
const Pad kPads[] = {
    {3, 232, 59, 76},  {178, 232, 59, 76},  // steering
    {64, 232, 112, 36}, {64, 272, 112, 36},  // gas, brake
    {100, 90, 62, 28}, {100, 119, 62, 28}, {100, 148, 62, 28},  // gear lever: P, R, D
};

// Button b (LEFT..SEL_D), lit while it applies.
void drawButton(uint8_t b, bool lit) {
  const Pad &p = kPads[b - 1];
  uint16_t base = b == GAS ? TFT_DARKGREEN : b == BRAKE ? TFT_MAROON : kHome;
  displayFillRect(p.x, p.y, p.w, p.h, lit ? TFT_BLUE : base);
  if (b == LEFT || b == RIGHT) {  // an arrow
    for (int8_t i = 0; i < 14; i++) {
      int16_t x = b == LEFT ? p.x + 16 + i : p.x + p.w - 17 - i;
      displayFillRect(x, p.y + p.h / 2 - i, 1, 2 * i + 1, TFT_WHITE);
    }
    displayFillRect(b == LEFT ? p.x + 30 : p.x + 16, p.y + p.h / 2 - 5, 13, 11, TFT_WHITE);
  } else {
    static const char *const labels[] = {"GAS", "BRAKE", "P", "R", "D"};
    const char *s = labels[b - GAS];
    drawText(p.x + (p.w - (strlen(s) * 12 - 2)) / 2, p.y + (p.h - 14) / 2, s, 2, TFT_WHITE);
  }
}

Button readButton() {
  TSPoint t = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);
  if (t.z < MINPRESSURE || t.z > MAXPRESSURE) return NONE;
  int16_t x = map(t.x, TS_X_LEFT, TS_X_RIGHT, 0, 240);
  int16_t y = map(t.y, TS_Y_TOP, TS_Y_BOTTOM, 0, 320);
  for (uint8_t i = 0; i < 7; i++) {
    const Pad &p = kPads[i];
    if (x >= p.x - 2 && x <= p.x + p.w + 2 && y >= p.y && y <= p.y + p.h) {
      return (Button)(i + 1);
    }
  }
  return NONE;
}

// ---- Marking ----
void fault(Fault f) {
  faultCount[f]++;
  score = max(0, score - kCost[f]);
  drawScore();
  say(kFaultNames[f], f == F_LINE ? "KEEP ON THE ROAD" : "FAULT", TFT_RED);
  noticeUntil = millis() + 1800;
}

void pass(Fault part) {
  say("GOOD", kFaultNames[part], TFT_GREEN);
  noticeUntil = millis() + 1500;
}

// Marks a part of the course once.
void mark(Fault part, bool good) {
  if (judged & (1 << part)) return;
  judged |= 1 << part;
  if (good) pass(part);
  else fault(part);
}

bool carOnRoad() {
  float c = cos(heading), s = sin(heading);
  for (int8_t a = -1; a <= 1; a += 2) {
    for (int8_t b = -1; b <= 1; b += 2) {
      int16_t x = lround(carX + a * kHalfLong * c - b * kHalfWide * s);
      int16_t y = lround(carY + a * kHalfLong * s + b * kHalfWide * c);
      if (!onRoad(x, y)) return false;
    }
  }
  return true;
}

// ---- Driving ----
// The brown stretch climbs to the east.
bool onHill() { return carY > 184 && carX >= 96 && carX < 136; }

void drive() {
  if (held == SEL_P || held == SEL_R || held == SEL_D) {
    Gear want = (Gear)(held - SEL_P);
    if (want != gear && speed == 0) {  // change gear only at a standstill
      drawButton(SEL_P + gear, false);
      gear = want;
      drawButton(SEL_P + gear, true);
    }
  }
  // The car goes only while the gas or an arrow is held.
  if (gear == PARK) {
    speed = 0;
  } else if (held == GAS) {
    speed = min(speed + 0.08f, gear == DRIVE ? kTop : 1.2f);
  } else if (held == LEFT || held == RIGHT) {  // roll slowly round the turn
    speed = speed > kCreep ? max(speed - 0.04f, kCreep) : kCreep;
  } else {  // brake, a gear button, or nothing held
    speed = speed > 0.15 ? speed - 0.15 : 0;
  }

  float move = gear == REVERSE ? -speed : speed;
  if (held == LEFT) heading -= move * kTurnPerPixel;
  if (held == RIGHT) heading += move * kTurnPerPixel;
  float nx = constrain(carX + move * cos(heading), 16, 224);
  float ny = constrain(carY + move * sin(heading), 44, 216);
  // The middle of the car stays on the road (which also keeps it off the gear
  // lever): at an edge it stops, and the arrows can still turn it away.
  if (!onRoad(nx, ny)) return;
  if (held == NONE && gear != PARK && speed == 0 && onHill()) nx = carX - kRollBack;
  carX = nx;
  carY = ny;
}

// The place to head for next: the first part not yet marked. The emergency
// has no place of its own.
const Rect kGoals[] = {
    {96, 188, 40, 38, 0}, {194, 114, 38, 11, 0}, {52, 40, 56, 38, 0},
    {46, 108, 40, 36, 0}, {22, 188, 46, 38, 0},
};
const char *const kGoalNames[] = {"NEXT HILL", "NEXT SIGNAL", "NEXT SPEED UP", "NEXT PARKING", "NEXT FINISH"};
uint8_t framed = G_FINISH + 1;  // the goal that has a frame on screen

uint8_t nextGoal() {
  if (!(judged & (1 << F_HILL))) return G_HILL;
  if (!(judged & (1 << F_SIGNAL))) return G_SIGNAL;
  if (!(judged & (1 << F_SPEED))) return G_SPEED;
  if (!(judged & (1 << F_PARKING))) return G_PARKING;
  return G_FINISH;
}

// A three pixel frame just inside goal g: yellow, or back to the course. The
// part the car is on is left alone.
void drawFrame(uint8_t g, bool lit) {
  const Rect &r = kGoals[g];
  for (int16_t y = r.y; y < r.y + r.h; y++) {
    int16_t start = r.x;
    uint16_t run = 0;
    bool drawing = false;
    for (int16_t x = r.x; x <= r.x + r.w; x++) {
      bool edge = x < r.x + 3 || x >= r.x + r.w - 3 || y < r.y + 3 || y >= r.y + r.h - 3;
      bool want = x < r.x + r.w && edge &&
                  !(abs(x - (int16_t)carX) <= 12 && abs(y - (int16_t)carY) <= 12);
      uint16_t color = !want ? 0 : lit ? TFT_YELLOW : courseColor(x, y);
      if (drawing && (!want || color != run)) {
        displayFillRect(start, y, x - start, 1, run);
        drawing = false;
      }
      if (want && !drawing) {
        start = x;
        run = color;
        drawing = true;
      }
    }
  }
}

void blinkGoal() {
  static bool lit;
  static unsigned long since;
  uint8_t goal = nextGoal();
  if (goal != framed) {
    if (framed <= G_FINISH) drawFrame(framed, false);
    framed = goal;
    lit = false;
  } else if (millis() - since < 450) {
    return;
  }
  since = millis();
  lit = !lit;
  drawFrame(goal, lit);
}

// Which way the road runs where the car is.
const char *wayHere() {
  if (carY > 184) return carX < 40 ? "GO DOWN" : "GO RIGHT";
  if (carY < 82) return carX < 40 ? "GO DOWN" : "GO LEFT";
  return carX > 120 ? "GO UP" : "GO DOWN";
}

// Step by step through the reverse parking.
void parkingAdvice(bool inside) {
  bool sideways = cos(heading) < -0.9;
  if (inside && sideways) say("PRESS P", "NEXT PARKING", TFT_YELLOW);
  else if (gear == REVERSE) say(sideways ? "HOLD GAS" : "HOLD LEFT", sideways ? "BACK INTO THE BAY" : "UNTIL CAR IS FLAT", TFT_YELLOW);
  else if (carY >= 142) say("PRESS R", "THEN HOLD LEFT", TFT_YELLOW);
  else say("GO DOWN", "PASS THE BAY", TFT_YELLOW);
}

// ---- The test ----
void examine() {
  unsigned long now = millis();
  bool stopped = speed == 0;
  int16_t x = carX, y = carY;
  bool bottom = y > 184, right = x > 190, top = y < 82;

  bool off = !carOnRoad();
  if (off && !offRoad) fault(F_LINE);
  offRoad = off;
  if (x > 80) leftHome = true;

  // Hill: come to a stop on it and hold for three seconds.
  if (bottom && x >= 96 && x < 136 && !(judged & (1 << F_HILL))) {
    // Time at a standstill adds up, so a slip of the finger does not undo it.
    bool braked = stopped && held == BRAKE;
    if (braked) stoppedMs += kTickMs;
    if (stoppedMs >= 3000) mark(F_HILL, true);
    else if (!braked && held == NONE && stopped) say("ROLLING", "BRAKE OR GAS", TFT_RED);
    else if (!braked) say("HILL", "HOLD THE BRAKE", TFT_YELLOW);
    else say(stoppedMs < 1000 ? "HOLD 3" : stoppedMs < 2000 ? "HOLD 2" : "HOLD 1", "KEEP THE BRAKE", TFT_YELLOW);
  } else if (bottom && x >= 140 && leftHome) {
    mark(F_HILL, false);
  }

  // Signal: red as the car comes up to it, green four seconds later.
  if (right && y < 180 && !signalSince) {
    signalSince = now;
    signalRed = true;
    drawSignal();
  }
  if (signalRed && now - signalSince > 4000) {
    signalRed = false;
    drawSignal();
  }
  if (right && !(judged & (1 << F_SIGNAL))) {
    if (y - kHalfLong < 118) mark(F_SIGNAL, !signalRed);  // the nose crosses the line
    else if (signalSince) say(signalRed ? "RED" : "GREEN", signalRed ? "WAIT AT THE LINE" : "GO", signalRed ? TFT_RED : TFT_GREEN);
  }

  // Emergency: stop within two seconds of the warning.
  if (top && x < emergencyX && x > 60 && !emergency && !(judged & (1 << F_EMERGENCY))) {
    emergency = true;
    emergencySince = now;
  }
  if (emergency) {
    if (stopped && held == BRAKE) {
      emergency = false;
      mark(F_EMERGENCY, true);
    } else if (now - emergencySince > 2000) {
      emergency = false;
      mark(F_EMERGENCY, false);
    } else {
      say("STOP NOW", "EMERGENCY", (now / 200) & 1 ? TFT_RED : TFT_YELLOW);
      shownTop = NULL;  // so the color keeps flashing
    }
  }

  // Speed zone: get up to speed somewhere in it.
  if (top && x >= 52 && x < 108 && !(judged & (1 << F_SPEED)) && !emergency) {
    if (speed >= 1.8) mark(F_SPEED, true);
    else if (now >= noticeUntil) say("SPEED UP", "HOLD GAS", TFT_CYAN);
  } else if (x < 46 && y < 100) {
    if (judged & (1 << F_EMERGENCY)) mark(F_SPEED, false);
  }

  // Parking: backed into the bay, nose out, in P.
  if (x < 100 && y > 104 && y < 150 && !(judged & (1 << F_PARKING))) {
    bool inside = x >= 58 && y >= 116 && y <= 136;
    bool noseOut = cos(heading) < -0.9;
    if (inside && noseOut && gear == PARK) mark(F_PARKING, true);
    else if (now >= noticeUntil) parkingAdvice(inside);
  }

  if (now >= noticeUntil && !emergency) {
    // Nothing special going on here.
    bool busy = (bottom && x >= 96 && x < 136 && !(judged & (1 << F_HILL))) ||
                (right && signalSince && !(judged & (1 << F_SIGNAL))) ||
                (top && x >= 52 && x < 108 && !(judged & (1 << F_SPEED))) ||
                (x < 100 && y > 104 && y < 150 && !(judged & (1 << F_PARKING)));
    // The parking advice carries on below the bay, where the car backs from.
    if (!busy && nextGoal() == G_PARKING && x < 46 && y >= 142 && y < 184) {
      parkingAdvice(false);
      busy = true;
    }
    if (!busy) {
      if (gear == PARK && !leftHome) say("PRESS D", "GEAR IN THE MIDDLE", TFT_WHITE);
      else if (bottom && x < 68 && leftHome) say("FINISH", "STOP AND PRESS P", TFT_WHITE);
      else say(wayHere(), kGoalNames[nextGoal()], TFT_WHITE);
    }
  }
}

bool finished() {
  return leftHome && gear == PARK && carY > 188 && carX >= 24 && carX <= 68;
}

// ---- Screens ----
void startTest() {
  displayFillRect(0, 0, 240, 320, TFT_WHITE);
  displayFillRect(kBorder, kBorder, 240 - 2 * kBorder, 320 - 2 * kBorder, TFT_BLACK);
  displayFillRect(kBorder, 38, 240 - 2 * kBorder, 190, kGrass);
  for (uint8_t i = 0; i < kRects; i++) {
    const Rect &r = kCourse[i];
    displayFillRect(r.x, r.y, r.w, r.h, r.color);
  }
  for (uint8_t i = 0; i < kArrowCount; i++) {
    for (int16_t y = kArrows[i].y - 7; y <= kArrows[i].y + 7; y++) {
      for (int16_t x = kArrows[i].x - 7; x <= kArrows[i].x + 7; x++) {
        if (onArrow(x, y)) displayFillRect(x, y, 1, 1, TFT_WHITE);
      }
    }
  }
  // What each stretch of road is for, on the grass beside it.
  drawText(54, 82, "SPEED", 1, TFT_WHITE);
  drawText(54, 96, "PARK", 1, TFT_YELLOW);
  drawText(104, 179, "HILL", 1, TFT_WHITE);
  drawText(156, 81, "SIGNAL", 1, TFT_WHITE);

  carX = 40;
  carY = 207;
  heading = 0;
  speed = 0;
  gear = PARK;
  held = lastHeld = NONE;
  score = 100;
  memset(faultCount, 0, sizeof(faultCount));
  judged = 0;
  stoppedMs = 0;
  offRoad = emergency = leftHome = signalRed = false;
  signalSince = noticeUntil = 0;
  emergencyX = random(135, 175);
  shownTop = shownBottom = NULL;
  framed = G_FINISH + 1;

  drawSignal();
  drawScore();
  for (uint8_t b = LEFT; b <= SEL_D; b++) drawButton(b, b == SEL_P);
  drawnX = carX;
  drawnY = carY;
  drawCar();
}

// The button being held. A resistive panel drops a sample now and then, so a
// release counts only after three empty ones.
Button readHeld() {
  static uint8_t missed;
  Button b = readButton();
  if (b != NONE) {
    missed = 0;
    return b;
  }
  if (held != NONE && ++missed < 3) return held;
  return NONE;
}

void waitRelease() {
  uint8_t lifted = 0;
  while (lifted < 5) {
    TSPoint t = ts.getPoint();
    pinMode(XM, OUTPUT);
    pinMode(YP, OUTPUT);
    lifted = t.z < MINPRESSURE || t.z > MAXPRESSURE ? lifted + 1 : 0;
    delay(20);
  }
}

void waitTap() {
  waitRelease();
  while (true) {
    TSPoint t = ts.getPoint();
    pinMode(XM, OUTPUT);
    pinMode(YP, OUTPUT);
    if (t.z >= MINPRESSURE && t.z <= MAXPRESSURE) return;
    delay(20);
  }
}

void titleScreen() {
  displayFillRect(0, 0, 240, 320, TFT_WHITE);
  displayFillRect(kBorder, kBorder, 240 - 2 * kBorder, 320 - 2 * kBorder, TFT_BLACK);
  drawCentered(30, "DRIVING", 4, TFT_YELLOW);
  drawCentered(70, "TEST", 4, TFT_YELLOW);
  drawCentered(125, "PASS IS 70", 2, TFT_GREEN);
  static const char *const tips[] = {"GAS OR ARROW TO MOVE", "FOLLOW THE ARROWS", "STOP TO CHANGE GEAR",
                                     "PARK IN REVERSE", "FINISH AT START IN P"};
  for (uint8_t i = 0; i < 5; i++) drawCentered(165 + 18 * i, tips[i], 1, TFT_WHITE);
  drawCentered(285, "TOUCH TO START", 2, TFT_CYAN);
  waitTap();
  randomSeed(micros());
  waitRelease();
}

void resultScreen() {
  // Parts that were driven around are faults too.
  for (uint8_t f = F_HILL; f < kFaults; f++) mark((Fault)f, false);
  delay(1200);

  displayFillRect(0, 0, 240, 320, TFT_WHITE);
  displayFillRect(kBorder, kBorder, 240 - 2 * kBorder, 320 - 2 * kBorder, TFT_BLACK);
  bool ok = score >= kPass;
  drawCentered(24, ok ? "PASS" : "FAIL", 7, ok ? TFT_GREEN : TFT_RED);
  char buf[10] = "SCORE ";
  itoa(score, buf + 6, 10);
  drawCentered(90, buf, 3, TFT_WHITE);

  int16_t y = 140;
  for (uint8_t f = 0; f < kFaults; f++) {
    if (!faultCount[f]) continue;
    char cost[4];
    itoa(faultCount[f] * kCost[f], cost, 10);
    drawText(30, y, kFaultNames[f], 2, TFT_YELLOW);
    drawText(170, y, cost, 2, TFT_RED);
    y += 22;
  }
  if (y == 140) drawCentered(y, "NO FAULTS", 2, TFT_GREEN);
  drawCentered(290, "TOUCH TO RETRY", 2, TFT_CYAN);
  waitTap();
}

void setup() {
  displayInit();
}

void loop() {
  titleScreen();
  startTest();
  unsigned long next = millis();
  while (!finished()) {
    next += kTickMs;
    held = readHeld();
    if (held != lastHeld) {  // light the pedal or arrow being held
      if (lastHeld >= LEFT && lastHeld <= BRAKE) drawButton(lastHeld, false);
      if (held >= LEFT && held <= BRAKE) drawButton(held, true);
      lastHeld = held;
    }
    drive();
    drawCar();
    examine();
    blinkGoal();
    while ((long)(millis() - next) < 0) {
    }
  }
  resultScreen();
}
