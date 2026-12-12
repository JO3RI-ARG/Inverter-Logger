#ifndef SEND_H
#define SEND_H

#include "globals.h"

// Send only. Odd seconds: "HELLO,<n>" + CR LF (easy to read on the Mac).
// Even seconds: the exact QMOD frame the logger sends to the inverter.

void sendBegin()
{
  rs232.begin(SEND_BAUD);
}

void sendNext()
{
  sendNr++;
  digitalWrite(PIN_LED, HIGH);
  if (sendNr & 1)
  {
    rs232.print(F("HELLO,"));
    rs232.print(sendNr);
    rs232.print(F("\r\n"));
  }
  else
  {
    rs232.write(QMOD_FRAME, sizeof(QMOD_FRAME));
  }
  digitalWrite(PIN_LED, LOW);
}

#endif
