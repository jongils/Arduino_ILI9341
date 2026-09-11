// Minimal display bring-up test for the 2.4" ILI9341 UNO shield.
// Confirms the panel initializes and MCUFRIEND_kbv can read a driver ID.
// See docs/ICD.md for the pin map (handled internally by MCUFRIEND_kbv).

#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>

MCUFRIEND_kbv tft;

void setup() {
  Serial.begin(9600);

  // confirmed as 0x9341 in earlier successful runs.
  // uint16_t id = 0x9341;
  uint16_t id = tft.readID();
  tft.reset(); // hardware-reset the panel; avrdude only resets the ATmega
  delay(1000); // small delay after reset
  // Bypassing readID() as a test: read-back over the 8-bit bus seems to be
  // unreliable on this board, while writes (used here) seem fine. ID

  Serial.print(F("Driver ID (read before reset): 0x"));
  Serial.println(id, HEX);

  tft.begin(id);
  tft.setRotation(0);
}

void loop() {
  // Nothing to do - this is a one-shot bring-up test.
  tft.fillScreen(TFT_BLACK);
  //tft.setTextColor(TFT_WHITE);
  //tft.setTextSize(2);
  //tft.setCursor(10, 10);
  //tft.println(F("Hello, ILI9341!"));
  delay(1000); // small delay after reset

  //tft.setTextSize(1);
  //tft.setCursor(10, 40);
  //tft.print(F("Driver ID: 0x"));
  //tft.println(id, HEX);
}
