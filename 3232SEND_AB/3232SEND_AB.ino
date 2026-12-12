/*
  3232SEND_AB
  MAX3232 send test, version 0.1.0
  Arduino Ethernet R3 + MAX3232 on pin 3, stand-alone (no serial monitor)

  Every second the Arduino sends on pin 3 at 2400 baud 8N1:
  "HELLO,<n>" + CR LF, and the next second the QMOD frame (51 4D 4F 44 49 C1 0D).
  The Mac listens with xunzel_sniff.py through the USB-RS232 cable.
  LED on pin 9 flashes on every send.

  CREATED by
  2026 - JO3RI

  License: MIT : https://opensource.org/licenses/MIT

*/

#define VERSION "0.1.0"

#include "globals.h"
#include "W5100.h"
#include "SEND.h"


void setup()
{
  pinMode(PIN_LED, OUTPUT);
  w5100Disable();
  sendBegin();
}

void loop()
{
  if (millis() - lastSend >= SEND_INTERVAL_MS)
  {
    lastSend = millis();
    sendNext();
  }
}
