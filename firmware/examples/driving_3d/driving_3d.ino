// 3D driving school, portrait: the road seen from the driver's seat.
//
// Pedals with a pen, steering wheel with a finger. A resistive panel reads only
// one point at a time, so a pedal is tapped once and stays down until another is
// tapped, which leaves the finger free for the wheel. Faults cost points; 70 or
// more passes.
//
// The title screen also offers a night downhill race on the Akina mountain
// road: five hairpins in a row, against the clock.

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
constexpr uint16_t kSky = 0x865F, kGrass = 0x2444, kRoad = 0x4A49, kHillRoad = 0xA285,
                   kSchool = 0xC500, kCone = 0xFC60, kRed = 0xF800, kPanel = 0x2104;

// ---- The course, measured along the road ----
struct Bend {
  int16_t from, to;
  int8_t curve;  // +1 bends right, -1 left
};
const Bend kBends[] = {{80, 180, 1}, {310, 390, -1}, {500, 550, 1}, {550, 600, -1}, {760, 850, 1}};
constexpr int16_t kHillFrom = 220, kHillTo = 290;
constexpr int16_t kStopLine = 460;
constexpr int16_t kSchoolFrom = 620, kSchoolTo = 700;
constexpr int16_t kFinishFrom = 900, kFinishTo = 940;

// Per second: speeds in road units, sideways in half road widths.
constexpr float kTopSpeed = 28, kSlowSpeed = 14, kGasRate = 16, kBrakeRate = 50;
constexpr float kSteerRate = 1.5, kCurvePull = 0.02;
constexpr float kSchoolLimit = 16, kEdge = 0.85;

// Things to steer around: where along the road, and how far off its middle.
struct Obstacle {
  int16_t at;
  int8_t off;  // hundredths of half a road width, negative is left
};
const Obstacle kObstacles[] = {{55, -45}, {150, 45}, {350, 45}, {420, -45}, {585, 40}, {800, -45}};
constexpr uint8_t kObstacleCount = sizeof(kObstacles) / sizeof(kObstacles[0]);
constexpr float kHitReach = 0.38;  // sideways distance that still touches one

// ---- The Akina downhill: 1 and 2 are bends, 3 is a hairpin ----
const Bend kRaceBends[] = {
    {80, 160, 1},    {210, 270, -1},  {330, 390, 3},   {430, 490, -3},  {530, 590, 3},
    {630, 690, -3},  {730, 790, 3},   {880, 960, -1},  {1020, 1100, 2}, {1140, 1220, -2},
};
constexpr int16_t kGoal = 1340;
constexpr float kRaceTop = 44, kRaceSlow = 22, kRaceGas = 18;
constexpr float kHairpinSpeed = 28;  // faster than this, a hairpin throws you wide
constexpr float kRail = 1.0;         // the guard rail
constexpr float kRailSpeed = 26;     // while scraping along it
bool onRail;
constexpr uint16_t kCrashMs = 3000;  // added to the time for hitting it
constexpr uint16_t kNight = 0x0009, kNightGrass = 0x0920, kMountain = 0x0104;

bool race;  // which course is being driven
uint16_t sky, ink;  // the sky, and what is written on it
uint32_t raceMs, bestMs;
uint8_t crashes;
int16_t shownTime;

// ---- The view ----
constexpr int16_t kHorizon = 84, kViewBottom = 200, kRowH = 2;
constexpr uint8_t kRows = (kViewBottom - kHorizon) / kRowH;
constexpr float kDepth = 240;  // depth of a row = kDepth / rows below the horizon
// What a painted row shows: six boundaries and which colors go between them.
struct Row {
  uint8_t end[6];
  uint8_t from, to;  // the stretch an obstacle covers, if any
  uint8_t look;      // bits 0-2 road kind, 3 curb shade, 4 center dash, 5 white band
};
Row rows[kRows];
enum Kind : uint8_t { K_ROAD, K_HILL, K_LINE, K_SCHOOL, K_FINISH };

enum Fault : uint8_t { F_EDGE, F_HIT, F_HILL, F_SIGNAL, F_EMERGENCY, F_SCHOOL, F_FINISH, kFaults };
const uint8_t kCost[kFaults] = {10, 10, 10, 15, 10, 10, 10};
const char *const kFaultNames[kFaults] = {"EDGE", "CRASH", "HILL", "SIGNAL", "EMERGENCY", "SCHOOL ZONE", "FINISH"};

struct Input {
  bool gas, brake, slow;
  float steer;  // -1 full left to 1 full right
};

float pos, side, speed;  // along the road, off its middle, and forward speed
// How far the road's stripes have run. It lags behind `pos` at speed: a frame
// takes about a tenth of a second, and stripes that jump half their spacing in
// one frame look as if they run backwards.
float roll;
constexpr float kMaxRoll = 4;  // per frame, a fifth of the closest spacing
int16_t score;
uint8_t faultCount[kFaults];
uint8_t judged;  // bit per Fault
uint16_t hillMs;
unsigned long noticeUntil, signalSince, emergencySince;
bool offRoad, emergency, signalRed, done;
int16_t emergencyAt;
const char *shownMessage;
int16_t shownSpeed;
uint8_t shownSignal;  // radius of the light on screen, high bit for red
int16_t shownTurn;  // wheel angle on screen, in degrees
enum Pedal : uint8_t { P_FAST, P_SLOW, P_BRAKE };
Pedal pedal, shownPedal;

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


// ---- Panels in the sky ----
void drawScore() {
  char buf[4];
  itoa(score, buf, 10);
  displayFillRect(6, 6, 44, 24, sky);
  drawText(8, 6, "SCORE", 1, ink);
  drawText(8, 16, buf, 2, score >= kPass ? ink : kRed);
}

void drawSpeed() {
  int16_t now = speed * 2;  // shown as if km per hour
  if (now == shownSpeed) return;
  shownSpeed = now;
  char buf[4];
  itoa(now, buf, 10);
  displayFillRect(190, 6, 44, 24, sky);
  drawText(205, 6, "KMH", 1, ink);
  drawText(200, 16, buf, 2, ink);
}

// One line of advice; repainted only when it changes.
void say(const char *s, uint16_t color) {
  if (s == shownMessage) return;
  shownMessage = s;
  displayFillRect(52, 32, 136, 18, sky);
  drawCentered(34, s, 2, color);
}

// The traffic light grows as it comes closer.
void drawSignal() {
  float ahead = kStopLine - pos;
  uint8_t r = 0;
  if (ahead > -5 && ahead < 140) r = constrain(int(110 / (ahead + 12)), 1, 7);
  uint8_t want = r | (signalRed ? 0x80 : 0);
  if (want == shownSignal) return;
  shownSignal = want;
  displayFillRect(196, 32, 36, kHorizon - 32, sky);
  if (!r) return;
  displayFillRect(213, kHorizon - 2 * r - 12, 3, 2 * r + 12, kPanel);  // pole
  int16_t top = kHorizon - 2 * r - 12 - 2 * r - 2;
  displayFillRect(214 - 2 * r - 3, top, 4 * r + 7, 2 * r + 3, kPanel);
  displayFillCircle(214 - r - 1, top + r + 1, r, signalRed ? kRed : 0x4000);
  displayFillCircle(214 + r + 1, top + r + 1, r, signalRed ? 0x0200 : TFT_GREEN);
}

// ---- The road ----
int8_t curveAt(float s) {
  const Bend *bends = race ? kRaceBends : kBends;
  uint8_t count = race ? sizeof(kRaceBends) / sizeof(Bend) : sizeof(kBends) / sizeof(Bend);
  for (uint8_t i = 0; i < count; i++) {
    if (s >= bends[i].from && s < bends[i].to) return bends[i].curve;
  }
  return 0;
}

uint8_t kindAt(float s, float depthStep) {
  // Lines are kept at least one row thick far away.
  float thick = max(4.0f, depthStep);
  if (race) return s >= kGoal && s < kGoal + thick ? K_LINE : K_ROAD;
  if (s >= kStopLine && s < kStopLine + thick) return K_LINE;
  if ((s >= kFinishFrom && s < kFinishFrom + thick) || (s >= kFinishTo && s < kFinishTo + thick)) return K_LINE;
  if (s >= kFinishFrom && s < kFinishTo) return K_FINISH;
  if (s >= kHillFrom && s < kHillTo) return K_HILL;
  if (s >= kSchoolFrom && s < kSchoolTo) return K_SCHOOL;
  return K_ROAD;
}

// The seven colors across a row, left to right.
void rowColors(uint8_t look, uint16_t *c) {
  static const uint16_t road[] = {kRoad, kHillRoad, TFT_WHITE, kSchool, TFT_BLUE};
  uint8_t kind = look & 7;
  uint16_t surface = road[kind];
  c[0] = c[6] = race ? kNightGrass : kGrass;
  c[1] = c[5] = (look & 8) ? TFT_WHITE : race ? TFT_DARKGREY : kRed;
  c[2] = c[4] = surface;
  c[3] = (look & 16) && kind != K_LINE ? TFT_WHITE : surface;
}

// The color of a painted row at column x.
uint16_t colorAt(const Row &r, const uint16_t *colors, int16_t x) {
  if (x >= r.from && x < r.to) return (r.look & 32) ? TFT_WHITE : kCone;
  uint8_t k = 0;
  while (k < 6 && r.end[k] <= x) k++;
  return colors[k];
}

// The first column past x where the row changes color.
int16_t nextEdge(const Row &r, int16_t x) {
  int16_t edge = 240;
  for (uint8_t k = 0; k < 6; k++) {
    if (r.end[k] > x && r.end[k] < edge) edge = r.end[k];
  }
  if (r.from > x && r.from < edge) edge = r.from;
  if (r.to > x && r.to < edge) edge = r.to;
  return edge;
}

// Repaints only the stretches of a row whose color changed.
void paintRow(uint8_t i, const Row &next) {
  Row &old = rows[i];
  if (!memcmp(&old, &next, sizeof(Row))) return;
  uint16_t was[7], now[7];
  bool fresh = old.look == 0xFF;  // nothing painted yet
  if (!fresh) rowColors(old.look, was);
  rowColors(next.look, now);
  int16_t y = kHorizon + i * kRowH, x = 0;
  int16_t from = 0, to = 0;  // pending stretch of one color
  uint16_t color = 0;
  while (x < 240) {
    int16_t edge = nextEdge(next, x);
    if (!fresh) edge = min(edge, nextEdge(old, x));
    uint16_t want = colorAt(next, now, x);
    if (fresh || colorAt(old, was, x) != want) {
      if (to == x && want == color) {
        to = edge;
      } else {
        if (to > from) displayFillRect(from, y, to - from, kRowH, color);
        from = x;
        to = edge;
        color = want;
      }
    }
    x = edge;
  }
  if (to > from) displayFillRect(from, y, to - from, kRowH, color);
  old = next;
}

void drawRoad() {
  // From the nearest row to the horizon, adding up how the road bends.
  float bend = 0, slope = 0, last = kDepth / (kViewBottom - kHorizon);
  // The obstacle standing on a row already passed, still reaching up this far.
  int16_t coneFrom = 0, coneTo = 0;
  float coneTop = 1000, coneBase = 0;
  for (int8_t i = kRows - 1; i >= 0; i--) {
    float below = i * kRowH + 1;
    float depth = kDepth / (below + 1);
    float step = depth - last;
    last = depth;
    if (depth < 60) {
      slope += curveAt(pos + depth) * 0.004f * step;
      bend += slope * step;
    }
    float s = pos + depth;

    float half = 4 + below * 1.05f;
    float middle = 120 + (bend - side) * half;
    float curb = 1 + half / 12, dash = 0.6f + half / 40;
    const float at[6] = {middle - half - curb, middle - half, middle - dash,
                         middle + dash,        middle + half, middle + half + curb};
    Row next;
    for (uint8_t k = 0; k < 6; k++) next.end[k] = constrain((int)at[k], 0, 240);
    // Stripes use a deeper scale than the road features: on the true one the
    // whole lower half of the screen holds less than one stripe, which leaves
    // the eye nothing to follow.
    float stripe = roll + depth * 2.5f;
    next.look = kindAt(s, step) | ((int(stripe / 10) & 1) ? 8 : 0) | ((int(stripe / 12) & 1) ? 16 : 0);

    // An obstacle stands on the first row at least as far away as it is.
    for (const Obstacle &o : kObstacles) {
      float ahead = o.at - pos;
      if (!race && ahead < 110 && ahead > depth - step && ahead <= depth) {
        float x = middle + o.off / 100.0f * half;
        coneFrom = constrain((int)(x - half * 0.2f), 0, 240);
        coneTo = constrain((int)(x + half * 0.2f) + 1, 0, 240);
        coneBase = below;
        coneTop = below - max(2.0f, half * 0.45f);
      }
    }
    bool cone = coneTop < 1000 && below >= coneTop;
    next.from = cone ? coneFrom : 0;
    next.to = cone ? coneTo : 0;
    // A white band round the middle of it.
    float up = cone ? (coneBase - below) / (coneBase - coneTop) : 0;
    if (up > 0.35f && up < 0.65f) next.look |= 32;
    paintRow(i, next);
  }
}

// ---- Controls ----
// Pedals in a column on the left, the steering wheel to their right.
constexpr int16_t kPedalY = 204, kPedalH = 36, kPedalW = 76;
constexpr int16_t kWheelX = 160, kWheelY = 260, kWheelR = 52;

void drawPedal(uint8_t i) {
  static const char *const names[] = {"FAST", "SLOW", "BRAKE"};
  const uint16_t colors[] = {TFT_DARKGREEN, TFT_DARKGREY, TFT_MAROON};
  int16_t y = kPedalY + i * (kPedalH + 2);
  displayFillRect(kBorder, y, kPedalW, kPedalH, i == pedal ? TFT_BLUE : colors[i]);
  drawText(kBorder + (kPedalW - (strlen(names[i]) * 12 - 2)) / 2, y + 11, names[i], 2, TFT_WHITE);
}

// The parts of the wheel that turn: the bar across it and a mark on the rim.
void drawSpokes(int16_t degrees, bool erase) {
  float a = degrees * PI / 180, c = cos(a), s = sin(a);
  for (int8_t k = -5; k <= 5; k++) {
    displayFillRect(kWheelX + k * 7.6f * c - 3, kWheelY + k * 7.6f * s - 3, 7, 7,
                    erase ? TFT_BLACK : TFT_DARKGREY);
  }
  displayFillCircle(kWheelX + (kWheelR - 4) * s, kWheelY - (kWheelR - 4) * c, 4,
                    erase ? TFT_DARKGREY : TFT_YELLOW);
}

void drawWheel(float steer) {
  int16_t turn = steer * 110;
  if (turn == shownTurn) return;
  drawSpokes(shownTurn, true);
  drawSpokes(turn, false);
  displayFillCircle(kWheelX, kWheelY, 10, kRed);  // the hub
  shownTurn = turn;
}

void drawControls() {
  displayFillCircle(kWheelX, kWheelY, kWheelR + 4, TFT_DARKGREY);
  displayFillCircle(kWheelX, kWheelY, kWheelR - 10, TFT_BLACK);
  for (uint8_t i = 0; i < 3; i++) drawPedal(i);
  shownPedal = pedal;
  shownTurn = 1;  // anything but straight, so the wheel is drawn
  drawWheel(0);
}

Input readInput() {
  static float steer;
  static uint8_t missed, candidate = 255;
  TSPoint t = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);
  uint8_t touched = 255;  // the pedal under the pen
  bool onWheel = false;
  if (t.z >= MINPRESSURE && t.z <= MAXPRESSURE) {
    int16_t x = map(t.x, TS_X_LEFT, TS_X_RIGHT, 0, 240);
    int16_t y = map(t.y, TS_Y_TOP, TS_Y_BOTTOM, 0, 320);
    if (y >= kPedalY - 6) {
      if (x <= kBorder + kPedalW + 4) {
        touched = constrain((y - kPedalY) / (kPedalH + 2), 0, 2);
      } else {
        // Where across the wheel the finger is sets how far it is turned.
        int16_t off = x - kWheelX;
        // Full lock about 40 pixels from the middle of the wheel.
        steer = abs(off) < 6 ? 0 : constrain((off + (off > 0 ? -6 : 6)) / 34.0f, -1.0f, 1.0f);
        onWheel = true;
        missed = 0;
      }
    }
  }
  // Two readings in a row on a pedal, as the first one can land wide.
  if (touched != 255 && touched == candidate) pedal = (Pedal)touched;
  candidate = touched;
  // Let go and the wheel springs back; a dropped sample or two does not count.
  if (!onWheel && missed < 3 && ++missed == 3) steer = 0;
  return Input{pedal != P_BRAKE, pedal == P_BRAKE, pedal == P_SLOW, steer};
}

// ---- Marking ----
void fault(Fault f) {
  faultCount[f]++;
  score = max(0, score - kCost[f]);
  drawScore();
  shownMessage = NULL;
  say(kFaultNames[f], kRed);
  noticeUntil = millis() + 1500;
}

// Marks a part of the course once.
void mark(Fault part, bool good) {
  if (judged & (1 << part)) return;
  judged |= 1 << part;
  if (!good) {
    fault(part);
    return;
  }
  shownMessage = NULL;
  say("GOOD", TFT_BLACK);
  noticeUntil = millis() + 1200;
}

// ---- Driving and the test ----
// The next obstacle within `reach`, or NULL.
const Obstacle *obstacleAhead(float reach) {
  for (const Obstacle &o : kObstacles) {
    if (o.at > pos && o.at - pos < reach) return &o;
  }
  return NULL;
}
bool onHill() { return pos >= kHillFrom && pos < kHillTo; }

void drive(const Input &in, float dt) {
  float top = in.slow ? kSlowSpeed : kTopSpeed;
  if (in.gas && speed <= top) {
    speed = min(speed + kGasRate * dt, top);
  } else if (in.gas) {  // from fast down to slow
    speed = max(speed - kBrakeRate * dt, top);
  } else {
    speed = speed > kBrakeRate * dt ? speed - kBrakeRate * dt : 0;
  }
  float before = pos;
  pos += speed * dt;
  // Driving past an obstacle too close to it is a crash, and stops the car.
  for (const Obstacle &o : kObstacles) {
    if (before < o.at && pos >= o.at && fabs(side - o.off / 100.0f) < kHitReach) {
      speed = 0;
      pedal = P_BRAKE;
      fault(F_HIT);
    }
  }
  // The wheel moves the car sideways only while it rolls. A bend pulls outward,
  // but not while the wheel is turned into it, so that the car always goes the
  // way the wheel points.
  side += in.steer * kSteerRate * min(speed / 10, 1.0f) * dt;
  int8_t curve = curveAt(pos);
  if (in.steer * curve <= 0) side -= curve * speed * kCurvePull * dt;
  side = constrain(side, -1.3f, 1.3f);
}

void examine(const Input &in, float dt) {
  unsigned long now = millis();
  bool stopped = speed == 0;

  bool off = side > kEdge || side < -kEdge;
  if (off && !offRoad) fault(F_EDGE);
  offRoad = off;

  // Hill: hold the car on the brake for three seconds in all.
  bool hillBusy = onHill() && !(judged & (1 << F_HILL));
  if (hillBusy && stopped && in.brake) hillMs += dt * 1000;
  if (hillBusy && hillMs >= 3000) mark(F_HILL, true);
  if (pos >= kHillTo) mark(F_HILL, false);

  // Signal: red when the car gets near, green five seconds later.
  if (pos > kStopLine - 100 && !signalSince) {
    signalSince = now;
    signalRed = true;
  }
  if (signalRed && now - signalSince > 7000) signalRed = false;
  if (pos >= kStopLine) mark(F_SIGNAL, !signalRed);

  // Emergency: brake to a stop within two seconds.
  if (pos >= emergencyAt && !emergency && !(judged & (1 << F_EMERGENCY))) {
    emergency = true;
    emergencySince = now;
  }
  if (emergency) {
    if (stopped && in.brake) {
      emergency = false;
      mark(F_EMERGENCY, true);
    } else if (now - emergencySince > 2000) {
      emergency = false;
      mark(F_EMERGENCY, false);
    }
  }

  // School zone: slow all the way through.
  if (pos >= kSchoolFrom + 5 && pos < kSchoolTo && speed > kSchoolLimit) mark(F_SCHOOL, false);
  if (pos >= kSchoolTo) mark(F_SCHOOL, true);

  // Finish: stop on the blue box.
  if (pos >= kFinishFrom && pos <= kFinishTo && stopped) {
    mark(F_FINISH, true);
    done = true;
  } else if (pos > kFinishTo + 15) {
    mark(F_FINISH, false);
    done = true;
  }

  // What to do now, most urgent first.
  if (emergency) {
    say("STOP NOW", (now / 250) & 1 ? kRed : TFT_BLACK);
    shownMessage = NULL;  // so it keeps flashing
    return;
  }
  if (now < noticeUntil) return;
  const Obstacle *near = obstacleAhead(45);
  if (offRoad) say("COME BACK", kRed);
  else if (near) say(near->off > 0 ? "KEEP LEFT" : "KEEP RIGHT", kRed);
  else if (hillBusy) say(!stopped || !in.brake ? "TAP BRAKE" : hillMs < 1000 ? "HOLD 3" : hillMs < 2000 ? "HOLD 2" : "HOLD 1", TFT_BLACK);
  else if (onHill() && speed == 0) say("TAP FAST", TFT_BLACK);
  else if (signalRed && pos > kStopLine - 70) say("RED LIGHT", kRed);
  else if (signalSince && pos < kStopLine) say("GREEN GO", TFT_BLACK);
  else if (pos >= kSchoolFrom - 60 && pos < kSchoolTo) say("USE SLOW", kRed);
  else if (pos >= kFinishFrom - 60) say("STOP ON BLUE", TFT_BLACK);
  else if (curveAt(pos + 20) > 0) say("RIGHT CURVE", TFT_BLACK);
  else if (curveAt(pos + 20) < 0) say("LEFT CURVE", TFT_BLACK);
  else say("GO STRAIGHT", TFT_BLACK);
}

// ---- The race ----
void waitTap();
// Seconds, with the tenth after a dot.
void drawSeconds(int16_t x, int16_t y, uint32_t ms, uint8_t scale, uint16_t color) {
  char buf[6];
  itoa(ms / 1000, buf, 10);
  drawText(x, y, buf, scale, color);
  x += strlen(buf) * 6 * scale;
  displayFillRect(x, y + 6 * scale, scale, scale, color);
  buf[0] = '0' + ms / 100 % 10;
  buf[1] = 0;
  drawText(x + 2 * scale, y, buf, scale, color);
}

void drawTime() {
  int16_t tenths = raceMs / 100;
  if (tenths == shownTime) return;
  shownTime = tenths;
  displayFillRect(6, 6, 50, 24, sky);
  drawText(8, 6, "TIME", 1, ink);
  drawSeconds(8, 16, raceMs, 2, ink);
}

void driveRace(const Input &in, float dt) {
  if (pos > 0 || in.gas) raceMs += dt * 1000;  // the clock starts with the car
  float top = in.slow ? kRaceSlow : kRaceTop;
  if (in.gas && speed <= top) {
    speed = min(speed + kRaceGas * dt, top);
  } else {  // braking, or slowing to the chosen speed
    float floor = in.gas ? top : 0;
    speed = max(speed - kBrakeRate * dt, floor);
  }
  pos += speed * dt;
  side += in.steer * kSteerRate * min(speed / 10, 1.0f) * dt;
  int8_t curve = curveAt(pos);
  if (in.steer * curve <= 0) side -= curve * speed * kCurvePull * dt;
  // Too fast into a hairpin and it slides wide whatever the wheel does.
  if (abs(curve) == 3 && speed > kHairpinSpeed) {
    side -= (curve > 0 ? 1 : -1) * (speed - kHairpinSpeed) * 0.15f * dt;
  }
  // The rail holds the car: it scrapes along, still going forward, and slower.
  // Each touch costs time once, however long it lasts.
  if (side >= kRail || side <= -kRail) {
    side = side > 0 ? kRail : -kRail;
    if (!onRail) {
      onRail = true;
      speed *= 0.7f;
      raceMs += kCrashMs;
      crashes++;
      noticeUntil = millis() + 1200;
      shownMessage = NULL;
      say("CRASH", kRed);
    }
    speed = min(speed, kRailSpeed);
  } else if (fabs(side) < kRail - 0.15f) {
    onRail = false;
  }
  if (pos >= kGoal) done = true;
}

void guideRace() {
  if (millis() < noticeUntil) return;
  int8_t next = curveAt(pos + 70), here = curveAt(pos);
  if (abs(next) == 3 && abs(here) != 3 && speed > kHairpinSpeed) say("TAP SLOW", kRed);
  else if (abs(next) == 3) say(next > 0 ? "HAIRPIN R" : "HAIRPIN L", TFT_YELLOW);
  else if (next) say(next > 0 ? "RIGHT CURVE" : "LEFT CURVE", ink);
  else if (pos > kGoal - 150) say("GOAL AHEAD", TFT_GREEN);
  else say("FULL SPEED", ink);
}

void raceResult() {
  bool record = !bestMs || raceMs < bestMs;
  if (record) bestMs = raceMs;
  delay(800);
  displayFillRect(0, 0, 240, 320, TFT_BLACK);
  drawCentered(24, "GOAL", 7, TFT_YELLOW);
  drawText(30, 100, "TIME", 3, TFT_WHITE);
  drawSeconds(120, 100, raceMs, 3, TFT_WHITE);
  drawText(30, 140, "BEST", 3, TFT_CYAN);
  drawSeconds(120, 140, bestMs, 3, TFT_CYAN);
  char buf[12] = "CRASH ";
  itoa(crashes, buf + 6, 10);
  drawCentered(185, buf, 2, crashes ? kRed : TFT_GREEN);
  const char *rank = raceMs < 40000 ? "RANK S" : raceMs < 45000 ? "RANK A"
                     : raceMs < 55000 ? "RANK B" : "RANK C";
  drawCentered(220, rank, 4, TFT_GREEN);
  if (record) drawCentered(260, "NEW RECORD", 2, TFT_YELLOW);
  drawCentered(295, "TOUCH TO GO ON", 2, TFT_CYAN);
  waitTap();
}

// ---- Screens ----
void startTest() {
  displayFillRect(0, 0, 240, 320, TFT_BLACK);
  sky = race ? kNight : kSky;
  ink = race ? TFT_WHITE : TFT_BLACK;
  displayFillRect(0, 0, 240, kHorizon, sky);
  if (race) {  // mountains against the night, and the moon
    for (int16_t i = 0; i < 26; i++) {
      int16_t left = max(0, 70 - 3 * i);
      displayFillRect(left, kHorizon - 26 + i, 70 + 3 * i - left, 1, kMountain);
      if (i < 18) displayFillRect(170 - 3 * i, kHorizon - 18 + i, 6 * i, 1, kMountain);
    }
    displayFillCircle(214, 56, 9, 0xFFF4);
  }
  raceMs = 0;
  crashes = 0;
  onRail = false;
  shownTime = -1;
  pos = side = speed = roll = 0;
  score = 100;
  memset(faultCount, 0, sizeof(faultCount));
  judged = 0;
  hillMs = 0;
  noticeUntil = signalSince = 0;
  offRoad = emergency = signalRed = done = false;
  emergencyAt = random(720, 750);
  shownMessage = NULL;
  shownSpeed = -1;
  shownSignal = 0;
  pedal = P_BRAKE;
  for (uint8_t i = 0; i < kRows; i++) rows[i].look = 0xFF;
  if (race) drawTime();
  else drawScore();
  drawSpeed();
  drawControls();
  drawRoad();
}

void waitTap() {
  uint8_t lifted = 0;
  while (true) {  // first let go, then touch
    TSPoint t = ts.getPoint();
    pinMode(XM, OUTPUT);
    pinMode(YP, OUTPUT);
    bool down = t.z >= MINPRESSURE && t.z <= MAXPRESSURE;
    if (lifted >= 5 && down) return;
    if (!down && lifted < 5) lifted++;
    else if (down) lifted = 0;
    delay(20);
  }
}

void titleScreen() {
  displayFillRect(0, 0, 240, 320, TFT_BLACK);
  drawCentered(30, "3D DRIVING", 3, TFT_YELLOW);
  drawCentered(62, "SCHOOL", 4, TFT_YELLOW);
  drawCentered(108, "PEN ON PEDALS", 1, TFT_WHITE);
  drawCentered(122, "FINGER ON THE WHEEL", 1, TFT_WHITE);
  displayFillRect(20, 150, 200, 60, TFT_DARKGREEN);
  drawCentered(164, "SCHOOL TEST", 2, TFT_WHITE);
  drawCentered(190, "PASS IS 70", 1, TFT_WHITE);
  displayFillRect(20, 230, 200, 60, TFT_MAROON);
  drawCentered(244, "AKINA RACE", 2, TFT_YELLOW);
  drawCentered(270, "NIGHT DOWNHILL", 1, TFT_WHITE);
  // Wait for a touch on one of the two.
  while (true) {
    waitTap();
    TSPoint t = ts.getPoint();
    pinMode(XM, OUTPUT);
    pinMode(YP, OUTPUT);
    if (t.z < MINPRESSURE || t.z > MAXPRESSURE) continue;
    int16_t y = map(t.y, TS_Y_TOP, TS_Y_BOTTOM, 0, 320);
    if (y >= 140 && y < 220) race = false;
    else if (y >= 220 && y < 300) race = true;
    else continue;
    break;
  }
  randomSeed(micros());
}

void resultScreen() {
  // Anything not yet marked was not done.
  for (uint8_t f = F_HILL; f < kFaults; f++) mark((Fault)f, false);
  delay(1500);
  displayFillRect(0, 0, 240, 320, TFT_BLACK);
  bool ok = score >= kPass;
  drawCentered(24, ok ? "PASS" : "FAIL", 7, ok ? TFT_GREEN : kRed);
  char buf[10] = "SCORE ";
  itoa(score, buf + 6, 10);
  drawCentered(90, buf, 3, TFT_WHITE);
  int16_t y = 140;
  for (uint8_t f = 0; f < kFaults; f++) {
    if (!faultCount[f]) continue;
    char cost[4];
    itoa(faultCount[f] * kCost[f], cost, 10);
    drawText(24, y, kFaultNames[f], 2, TFT_YELLOW);
    drawText(186, y, cost, 2, kRed);
    y += 22;
  }
  if (y == 140) drawCentered(y, "NO FAULTS", 2, TFT_GREEN);
  drawCentered(290, "TOUCH TO RETRY", 2, TFT_CYAN);
  waitTap();
}

// One frame of the test, `dt` seconds after the last.
void step(float dt) {
  Input in = readInput();
  float before = pos;
  if (race) {
    driveRace(in, dt);
    drawTime();
    guideRace();
  } else {
    drive(in, dt);
    examine(in, dt);
    drawSignal();
  }
  roll += min(pos - before, kMaxRoll);
  drawRoad();
  drawSpeed();
  drawWheel(in.steer);
  if (pedal != shownPedal) {
    uint8_t before = shownPedal;
    shownPedal = pedal;
    drawPedal(before);
    drawPedal(pedal);
  }
}

void setup() {
  displayInit();
}

void loop() {
  titleScreen();
  startTest();
  unsigned long last = millis();
  while (!done) {
    unsigned long now = millis();
    // Move by the time that really passed, however long drawing took.
    step(min(now - last, 200UL) / 1000.0f);
    last = now;
  }
  if (race) raceResult();
  else resultScreen();
}
