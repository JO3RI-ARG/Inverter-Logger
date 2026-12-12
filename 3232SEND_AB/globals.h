#ifndef GLOBALS_H
#define GLOBALS_H

#include <Arduino.h>
#include <SoftwareSerial.h>

// ---- pins (Arduino Ethernet R3) ----
#define PIN_W5100_CS                10   // kept HIGH (W5100 not selected)
#define PIN_SD_CS                    4   // kept HIGH (SD not selected)
#define PIN_LED                      9
#define PIN_INV_RX                   2    // from the MAX3232 TTL output  ("arrow 3232 to arduino"), not used here
#define PIN_INV_TX                   3    // to the MAX3232 TTL input    ("arrow arduino to 3232")

// ---- test ----
#define SEND_BAUD                 2400    // same as the inverter
#define SEND_INTERVAL_MS         1000UL   // one message every second

// ---- globals ----
SoftwareSerial rs232(PIN_INV_RX, PIN_INV_TX);
unsigned long sendNr = 0;
unsigned long lastSend = 0;

// the real QMOD frame, so the Mac can check the exact bytes the logger sends
const byte QMOD_FRAME[] = { 0x51, 0x4D, 0x4F, 0x44, 0x49, 0xC1, 0x0D };

#endif
