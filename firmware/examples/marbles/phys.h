#pragma once
#include <stdint.h>

// Top-down marble physics in screen pixels. Plain C++, testable on a PC.
constexpr int16_t kFieldLeft = 3, kFieldRight = 237;
constexpr int16_t kFieldTop = 44, kFieldBottom = 266;
constexpr int16_t kRingX = 120, kRingY = 130, kRingR = 80;
constexpr int16_t kStartY = 245;
constexpr int16_t kR = 7;
constexpr uint8_t kTargets = 9;
constexpr uint8_t kShooter = kTargets;  // index of the shooter in marbles[]
constexpr float kFriction = 0.06f;      // speed lost per frame
constexpr float kMinSpeed = 5.0f, kMaxSpeed = 7.5f;

struct Marble {
  float x, y, vx, vy;
  bool present;
};
extern Marble marbles[kTargets + 1];
// Weight of the shooter in target marbles. Heavier ones roll on after a hit.
extern float shooterMass;

void setupTargets();
// Shoots from (x, kStartY) toward (tx, ty); power is 0..1.
void shoot(float x, float tx, float ty, float power);
// Advances one frame. Targets leaving the ring are removed and counted into
// *captured. Returns false once everything is at rest.
bool stepMarbles(uint8_t *captured);
bool insideRing(const Marble &m);
uint8_t targetsLeft();
