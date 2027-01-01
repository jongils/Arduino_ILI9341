#pragma once
#include <stdint.h>

// Top-down ball and pin physics in screen pixels. Plain C++.
constexpr int16_t kLaneLeft = 50, kLaneRight = 190, kGutterW = 12;
constexpr int16_t kPitTop = 58;  // anything above this has left the lane
constexpr int16_t kBallY = 290;
constexpr int16_t kBallR = 11, kPinR = 6;
constexpr uint8_t kPins = 10;
constexpr uint8_t kBall = kPins;  // index of the ball in bodies[]

struct Body {
  float x, y, vx, vy;
  bool present;  // on the lane (drawn)
  bool down;     // pins only: knocked over
};
extern Body bodies[kPins + 1];

void rackPins();
void removeFallenPins();
// angle: sideways pixels per pixel of forward travel.
void launchBall(float x, float angle);
// Advances one frame. Returns false once everything has come to rest.
bool stepLane();
uint8_t pinsDown();
