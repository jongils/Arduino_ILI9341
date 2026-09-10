#pragma once
#include <stdint.h>

// Resistive touch pins alias the LCD data/control bus - see docs/ICD.md.
// The LCD and touch panel cannot be driven at the same instant; touchRead()
// restores the pins the LCD driver expects before returning.
//
// KNOWN ISSUE: touchRead() does not currently detect touches once the LCD
// has been initialized - see docs/known-issues.md for what was tried.

struct TouchPoint {
  bool valid;
  int16_t x; // mapped to display width
  int16_t y; // mapped to display height
};

void touchInit();

// Reads the touch panel once. valid=false if no press was detected.
TouchPoint touchRead();
