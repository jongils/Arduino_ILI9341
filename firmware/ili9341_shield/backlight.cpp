#include "backlight.h"
#include <Arduino.h>

namespace {
bool state = true;
}

void backlightInit() {
  pinMode(BACKLIGHT_PIN, OUTPUT);
  digitalWrite(BACKLIGHT_PIN, HIGH);
  state = true;
}

void backlightOn() {
  digitalWrite(BACKLIGHT_PIN, HIGH);
  state = true;
}

void backlightOff() {
  digitalWrite(BACKLIGHT_PIN, LOW);
  state = false;
}

void backlightToggle() {
  state ? backlightOff() : backlightOn();
}

bool backlightIsOn() {
  return state;
}
