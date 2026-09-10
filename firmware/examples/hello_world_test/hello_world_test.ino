// Minimal display bring-up test for the 2.4" ILI9341 UNO shield.
// Confirms the panel initializes and MCUFRIEND_kbv can read a driver ID.
// See docs/ICD.md for the pin map (handled internally by MCUFRIEND_kbv).

#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>

MCUFRIEND_kbv tft;

void setup() {
  Serial.begin(9600);

  tft.reset(); // hardware-reset the panel; avrdude only resets the ATmega
  uint16_t id = tft.readID();
  Serial.print(F("Driver ID: 0x"));
  Serial.println(id, HEX);

  tft.begin(id);
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.println(F("Hello, ILI9341!"));

  tft.setTextSize(1);
  tft.setCursor(10, 40);
  tft.print(F("Driver ID: 0x"));
  tft.println(id, HEX);
}

void loop() {
  // Nothing to do - this is a one-shot bring-up test.
}
