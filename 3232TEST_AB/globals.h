#ifndef GLOBALS_H
#define GLOBALS_H

#include <Arduino.h>

// ---- pins (Arduino Ethernet R3) ----
#define PIN_W5100_CS                10   // kept HIGH (W5100 not selected)
#define PIN_SD_CS                    4   // kept HIGH (SD not selected)
#define PIN_LED                      9
#define PIN_INV_RX                   2    // from the MAX3232 TTL output  ("arrow 3232 to arduino")
#define PIN_INV_TX                   3    // to the MAX3232 TTL input    ("arrow arduino to 3232")

// ---- test ----
#define SERIAL_BAUD               9600    // serial monitor (FTDI)
#define TEST_INTERVAL_MS         2000UL   // pin 3 flips every 2 seconds
#define TEST_SETTLE_MS             50     // wait before reading pin 2

// ---- globals ----
unsigned long testNr = 0;                 // counts the tests
unsigned long testOk = 0;                 // counts the good results
unsigned long lastTest = 0;
bool txLevel = LOW;                       // level we put on pin 3

void blink(byte times, unsigned int ms)
{
  for (byte i = 0; i < times; i++)
  {
    digitalWrite(PIN_LED, HIGH);
    delay(ms);
    digitalWrite(PIN_LED, LOW);
    delay(ms);
  }
}

#endif
