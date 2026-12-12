#ifndef SDCARD_H
#define SDCARD_H

// The day files YYYYMMDD.TXT. Every line is opened, written and closed: nothing is lost when the power drops,
// and the card can be taken out between two 5-minute blocks (best: in the first minutes after xx:00, xx:05 ...).
// SD.end() before every new SD.begin(): the library wants that when a card was taken out (SD.h).
// (named sdcard.h, not sd.h: on a Mac "#include <SD.h>" would pick up a local sd.h)

#include "globals.h"

// (re)starts the card: at start-up and before every 5-minute block (poll.h).
// So a card taken out and put back between two blocks is picked up again, and the library never
// writes with what it remembered of a card that was changed in the meantime.
void sdStart()
{
  if (sdBegun) SD.end();
  digitalWrite(PIN_W5100_CS, HIGH);              // the W5100 shares the SPI bus
  sdOk = SD.begin(PIN_SD_CS);
  sdBegun = TRUE;
}

// one line in the day file of the log block:  stamp,COMMAND,payload
// payload from RAM, or from PROGMEM when payloadP is TRUE (the ERR: words)
void sdLog(const char *cmd, const char *payload, bool payloadP)
{
  if (!sdOk) return;
  File f = SD.open(logFile, FILE_WRITE);         // FILE_WRITE adds at the end
  if (!f)
  {
    sdOk = FALSE;                                // started again at the next block
    return;
  }
  f.print(logStamp);
  f.print(',');
  f.print(cmd);
  f.print(',');
  if (payloadP) f.print((const __FlashStringHelper *)payload);
  else f.print(payload);
  f.print('\n');
  f.close();
}

#endif
