#include "lane.h"
#include <math.h>
#include <stdlib.h>

Body bodies[kPins + 1];

namespace {
constexpr float kBallSpeed = 4.0f;
constexpr float kBallMass = 4.0f;  // in pins
constexpr float kBounce = 0.8f;
constexpr float kPinDrag = 0.93f;  // per frame
// A moving pin tumbles and sweeps more than its own radius.
constexpr float kSweepR = 10.0f;

void collide(Body &a, float ma, float ra, Body &b) {
  float dx = b.x - a.x, dy = b.y - a.y;
  float reach = ra + kPinR;
  float d2 = dx * dx + dy * dy;
  if (d2 >= reach * reach || d2 < 0.01f) return;
  float d = sqrt(d2);
  float nx = dx / d, ny = dy / d;
  float closing = (a.vx - b.vx) * nx + (a.vy - b.vy) * ny;
  if (closing <= 0) return;  // already separating
  float impulse = (1 + kBounce) * closing / (1 / ma + 1.0f);
  // A little scatter, so the same throw does not always give the same result.
  impulse *= 1.0f + (rand() % 61 - 30) / 100.0f;
  a.vx -= impulse * nx / ma;
  a.vy -= impulse * ny / ma;
  b.vx += impulse * nx;
  b.vy += impulse * ny;
  b.down = true;
  if (&a != &bodies[kBall]) a.down = true;
}
}  // namespace

void rackPins() {
  uint8_t i = 0;
  for (uint8_t row = 0; row < 4; row++) {
    for (uint8_t col = 0; col <= row; col++, i++) {
      bodies[i] = {120.0f - 15.0f * row + 30.0f * col, 140.0f - 24.0f * row,
                   0, 0, true, false};
    }
  }
  bodies[kBall].present = false;
}

void removeFallenPins() {
  for (uint8_t i = 0; i < kPins; i++) {
    if (bodies[i].down) bodies[i].present = false;
  }
}

void launchBall(float x, float angle) {
  angle += (rand() % 21 - 10) * 0.001f;  // no two releases are identical
  bodies[kBall] = {x, (float)kBallY, angle * kBallSpeed, -kBallSpeed, true, false};
}

bool stepLane() {
  Body &ball = bodies[kBall];
  bool moving = false;
  for (uint8_t i = 0; i <= kPins; i++) {
    Body &b = bodies[i];
    if (!b.present) continue;
    b.x += b.vx;
    b.y += b.vy;
    if (i != kBall) {
      b.vx *= kPinDrag;
      b.vy *= kPinDrag;
      if (fabs(b.vx) + fabs(b.vy) < 0.15f) b.vx = b.vy = 0;
      // Off the side or the back: gone.
      if (b.x < kLaneLeft - kPinR || b.x > kLaneRight + kPinR ||
          b.y < kPitTop + kPinR) {
        b.present = false;
        b.down = true;
        continue;
      }
    } else if (b.y < kPitTop + kBallR) {
      b.present = false;
      continue;
    } else if (b.x < kLaneLeft || b.x > kLaneRight) {
      // Gutter ball: runs straight on and can no longer hit anything.
      b.x = (b.x < kLaneLeft) ? kLaneLeft - kGutterW / 2 : kLaneRight + kGutterW / 2;
      b.vx = 0;
    }
    if (b.vx != 0 || b.vy != 0) moving = true;
  }

  // The ball is heavy: pins never stop it or send it back, so it always
  // leaves the lane and the roll always ends.
  if (ball.vy > -kBallSpeed / 2) ball.vy = -kBallSpeed / 2;

  bool inGutter = ball.x < kLaneLeft || ball.x > kLaneRight;
  for (uint8_t i = 0; i < kPins; i++) {
    if (!bodies[i].present) continue;
    if (ball.present && !inGutter) collide(ball, kBallMass, kBallR, bodies[i]);
    for (uint8_t j = i + 1; j < kPins; j++) {
      if (!bodies[j].present) continue;
      // The faster one is the striker.
      float si = fabs(bodies[i].vx) + fabs(bodies[i].vy);
      float sj = fabs(bodies[j].vx) + fabs(bodies[j].vy);
      if (si == 0 && sj == 0) continue;
      collide(bodies[i], 1.0f, kSweepR, bodies[j]);
    }
  }
  if (ball.vy > -kBallSpeed / 2) ball.vy = -kBallSpeed / 2;
  return moving;
}

uint8_t pinsDown() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < kPins; i++) n += bodies[i].down;
  return n;
}
