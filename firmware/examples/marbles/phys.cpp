#include "phys.h"
#include <math.h>

Marble marbles[kTargets + 1];
float shooterMass = 1.0f;

namespace {
constexpr float kBounce = 0.92f;  // between marbles
constexpr float kWall = 0.6f;     // off the edge of the field

void collide(Marble &a, float ma, Marble &b, float mb) {
  float dx = b.x - a.x, dy = b.y - a.y;
  float d2 = dx * dx + dy * dy;
  if (d2 >= 4.0f * kR * kR || d2 < 0.01f) return;
  float d = sqrt(d2);
  float nx = dx / d, ny = dy / d;
  // Push apart so they never stay stuck together.
  float overlap = (2 * kR - d) / 2;
  a.x -= nx * overlap;
  a.y -= ny * overlap;
  b.x += nx * overlap;
  b.y += ny * overlap;
  float closing = (a.vx - b.vx) * nx + (a.vy - b.vy) * ny;
  if (closing <= 0) return;
  float impulse = (1 + kBounce) * closing / (1 / ma + 1 / mb);
  a.vx -= impulse * nx / ma;
  a.vy -= impulse * ny / ma;
  b.vx += impulse * nx / mb;
  b.vy += impulse * ny / mb;
}
}  // namespace

void setupTargets() {
  // One in the middle, eight around it.
  marbles[0] = {(float)kRingX, (float)kRingY, 0, 0, true};
  for (uint8_t i = 1; i < kTargets; i++) {
    float a = (i - 1) * 0.785398f;
    marbles[i] = {kRingX + 28 * cos(a), kRingY + 28 * sin(a), 0, 0, true};
  }
  marbles[kShooter] = {(float)kRingX, (float)kStartY, 0, 0, true};
}

void shoot(float x, float tx, float ty, float power) {
  float dx = tx - x, dy = ty - kStartY;
  float d = sqrt(dx * dx + dy * dy);
  if (d < 1) {
    dx = 0;
    dy = -1;
    d = 1;
  }
  float v = kMinSpeed + power * (kMaxSpeed - kMinSpeed);
  marbles[kShooter] = {x, (float)kStartY, v * dx / d, v * dy / d, true};
}

bool insideRing(const Marble &m) {
  float dx = m.x - kRingX, dy = m.y - kRingY;
  return dx * dx + dy * dy <= (float)kRingR * kRingR;
}

bool stepMarbles(uint8_t *captured) {
  for (uint8_t i = 0; i <= kTargets; i++) {
    Marble &m = marbles[i];
    if (!m.present) continue;
    float speed = sqrt(m.vx * m.vx + m.vy * m.vy);
    if (speed <= kFriction) {
      m.vx = m.vy = 0;
      continue;
    }
    float keep = (speed - kFriction) / speed;
    m.vx *= keep;
    m.vy *= keep;
    m.x += m.vx;
    m.y += m.vy;
  }

  for (uint8_t i = 0; i <= kTargets; i++) {
    if (!marbles[i].present) continue;
    for (uint8_t j = i + 1; j <= kTargets; j++) {
      if (!marbles[j].present) continue;
      // The shooter is always the last one, so it can only be j.
      collide(marbles[i], 1.0f, marbles[j], j == kShooter ? shooterMass : 1.0f);
    }
  }

  bool moving = false;
  for (uint8_t i = 0; i <= kTargets; i++) {
    Marble &m = marbles[i];
    if (!m.present) continue;
    if (m.x < kFieldLeft + kR) { m.x = kFieldLeft + kR; m.vx = fabs(m.vx) * kWall; }
    if (m.x > kFieldRight - kR) { m.x = kFieldRight - kR; m.vx = -fabs(m.vx) * kWall; }
    if (m.y < kFieldTop + kR) { m.y = kFieldTop + kR; m.vy = fabs(m.vy) * kWall; }
    if (m.y > kFieldBottom - kR) { m.y = kFieldBottom - kR; m.vy = -fabs(m.vy) * kWall; }
    if (i != kShooter && !insideRing(m)) {
      m.present = false;
      (*captured)++;
      continue;
    }
    if (m.vx != 0 || m.vy != 0) moving = true;
  }
  return moving;
}

uint8_t targetsLeft() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < kTargets; i++) n += marbles[i].present;
  return n;
}
