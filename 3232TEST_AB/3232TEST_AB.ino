/*
  3232TEST_AB
  MAX3232 level test, version 0.2.0
  Arduino Ethernet R3 + MAX3232 on pins 2/3

  Short the two RS-232 pads on the inverter side of the module
  ("arrow 3232 to inverter" to "arrow inverter to 3232"), do NOT connect the inverter.
  Every 2 seconds pin 3 flips HIGH/LOW and pin 2 is read back: it must follow.
  Result in the serial monitor (9600 baud), LED on pin 9:
  1 short blink = pin 2 follows pin 3, 2 slow blinks = it does not.

  (v0.1.0 tried a SoftwareSerial echo: that can't work, SoftwareSerial is deaf while sending)

  CREATED by
  2026 - JO3RI

  License: MIT : https://opensource.org/licenses/MIT

*/

#define VERSION "0.2.0"

#include "globals.h"
#include "W5100.h"
#include "LEVEL.h"


void setup()
{
  pinMode(PIN_LED, OUTPUT);
  w5100Disable();
  Serial.begin(SERIAL_BAUD);
  Serial.print(F("3232TEST_AB v"));
  Serial.println(F(VERSION));
  Serial.println(F("Short RS-232 TX and RX on the inverter side of the module."));

  levelBegin();
}

void loop()
{
  if (millis() - lastTest >= TEST_INTERVAL_MS)
  {
    lastTest = millis();
    levelTest();
  }
}
