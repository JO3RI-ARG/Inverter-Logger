#ifndef LED_H
#define LED_H

// One LED (the board's L9 on D9). Dark when nothing happens. Most important first:
//   on (about 1 s)   a 5-minute block is being written to the SD card (xx:00, xx:05 ...):
//                    wait before taking the card out or pulling the power
//   flicker          no network chip found
//   double flash     no time yet (the inverter clock does not answer)
//   fast blinking    the inverter does not answer
//   slow blinking    SD card missing, full or failing (tried again at every 5-minute block)
//   on               start-up: waiting for the inverter clock
//   5 quick flashes  started, the inverter clock answers
//   short blip       a good reading (every 5 s)

#include "globals.h"

// a pattern is LED_PHASES steps, repeated: on or off, and how long
struct LedPattern
{
  byte on[LED_PHASES];
  unsigned int ms[LED_PHASES];
};

const LedPattern ledPatterns[] PROGMEM =
{
  { { 0, 0, 0, 0 }, { 1000, 1000, 1000, 1000 } },   // LED_PATTERN_DARK
  { { 1, 1, 1, 1 }, { 1000, 1000, 1000, 1000 } },   // LED_PATTERN_ON
  { { 1, 0, 1, 0 }, { 500,  500,  500,  500  } },   // LED_PATTERN_BLINK
  { { 1, 0, 1, 0 }, { 150,  150,  150,  150  } },   // LED_PATTERN_FAST
  { { 1, 0, 1, 0 }, { 150,  150,  150,  1550 } },   // LED_PATTERN_DOUBLE
  { { 1, 0, 1, 0 }, { 50,   100,  50,   100  } },   // LED_PATTERN_FLICKER
};

void ledBegin()
{
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);
}

byte ledWanted()
{
  if (job == JOB_LOG) return LED_PATTERN_ON;      // writing: don't pull the card or the power now
  if (!ethernetOk) return LED_PATTERN_FLICKER;
  if (!timeOk) return LED_PATTERN_DOUBLE;
  if (invSilent) return LED_PATTERN_FAST;
  if (!sdOk) return LED_PATTERN_BLINK;
  if (bootFlash && (millis() - bootFlashAt < BOOT_OK_MS)) return LED_PATTERN_FAST;
  bootFlash = FALSE;
  if (ledBlip && (millis() - ledBlipAt < BLIP_MS)) return LED_PATTERN_ON;
  ledBlip = FALSE;
  return LED_PATTERN_DARK;
}

// call often: follows the wanted pattern and steps through it
void ledUpdate()
{
  byte want = ledWanted();
  const LedPattern *p = &ledPatterns[want];
  if (want != ledPattern)
  {
    ledPattern = want;
    ledPhase = 0;
    ledSince = millis();
  }
  else if (millis() - ledSince >= pgm_read_word(&p->ms[ledPhase]))
  {
    ledPhase = (ledPhase + 1) % LED_PHASES;
    ledSince = millis();
  }
  digitalWrite(PIN_LED, pgm_read_byte(&p->on[ledPhase]) ? HIGH : LOW);
}

#endif
