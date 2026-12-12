#ifndef W5100_H
#define W5100_H

#include "globals.h"

// Keep the W5100 and the SD card quiet (they are not used in this test).
void w5100Disable()
{
  pinMode(PIN_W5100_CS, OUTPUT);
  digitalWrite(PIN_W5100_CS, HIGH);
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);
}

#endif
