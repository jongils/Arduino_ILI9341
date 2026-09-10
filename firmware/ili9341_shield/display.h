#pragma once
#include <MCUFRIEND_kbv.h>

// Shared display instance and init/demo drawing helpers.
extern MCUFRIEND_kbv tft;

// Initializes the panel (driver auto-detect via readID()) and rotation.
void displayInit();

// Draws the idle/demo screen: title, a shape, and a grid.
void displayDrawDemoScreen();
