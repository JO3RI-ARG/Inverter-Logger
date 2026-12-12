#ifndef LEVEL_H
#define LEVEL_H

#include "globals.h"

// Level test for the MAX3232 (no SoftwareSerial: it can't hear itself while sending).
// Pin 3 is set HIGH or LOW by hand, pin 2 is read back.
// With the RS-232 side shorted ("arrow 3232 to inverter" to "arrow inverter to 3232")
// the chip inverts twice, so pin 2 must follow pin 3.
// Nothing here talks to the inverter.

void levelBegin()
{
  pinMode(PIN_INV_TX, OUTPUT);
  digitalWrite(PIN_INV_TX, txLevel);
  pinMode(PIN_INV_RX, INPUT);          // no pull-up: the MAX3232 drives this pin
}

void levelTest()
{
  testNr++;
  txLevel = !txLevel;                  // flip every test
  digitalWrite(PIN_INV_TX, txLevel);
  delay(TEST_SETTLE_MS);
  bool rxLevel = digitalRead(PIN_INV_RX);

  Serial.print(F("#"));
  Serial.print(testNr);
  Serial.print(F("  pin 3 = "));
  Serial.print(txLevel ? F("HIGH") : F("LOW "));
  Serial.print(F("  pin 2 = "));
  Serial.print(rxLevel ? F("HIGH") : F("LOW "));

  if (rxLevel == txLevel)
  {
    testOk++;
    Serial.print(F("  OK ("));
    Serial.print(testOk);
    Serial.print(F("/"));
    Serial.print(testNr);
    Serial.println(F(")"));
    blink(1, 60);
  }
  else
  {
    Serial.println(F("  DIFFERENT -> pin 2 does not follow pin 3"));
    blink(2, 300);
  }
}

#endif
