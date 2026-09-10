#pragma once

// Backlight is hard-wired to 5V on this shield by default - ON/OFF control
// only works after the hardware modification described in docs/ICD.md
// (cut the LED jumper, wire LED+ to this pin instead).
#define BACKLIGHT_PIN A5

void backlightInit();
void backlightOn();
void backlightOff();
void backlightToggle();
bool backlightIsOn();
