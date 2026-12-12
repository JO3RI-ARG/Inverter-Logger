#ifndef BOOT_H
#define BOOT_H

// Start-up: the LED stays on until the inverter clock (QT) answers, then flashes 5 times.
// No answer within BOOT_MAX_MS: the LED double-flashes until it does (led.h),
// and poll.h keeps asking every TIME_RETRY_MS.

#include "globals.h"
#include "poll.h"

void bootWait()
{
  unsigned long start = millis();
  digitalWrite(PIN_LED, HIGH);
  while (!timeOk && (millis() - start < BOOT_MAX_MS))
  {
    if (!invWaiting && (job == JOB_NONE)) pollJob(JOB_TIME);
    if (invWaiting)
    {
      byte result = invPoll();
      if (result != INV_BUSY) pollResult(result);
    }
  }
  digitalWrite(PIN_LED, LOW);
  lastTimeSync = millis();
  if (timeOk)
  {
    bootFlash = TRUE;
    bootFlashAt = millis();
  }
}

#endif
