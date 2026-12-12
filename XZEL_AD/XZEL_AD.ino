/*
  XZEL_AD
  Xunzel inverter logger, read only
  Arduino Ethernet R3 (W5100 + SD card) + MAX3232 on D2/D3

  - the time comes from the inverter's own clock (QT, kept on UTC)
  - every 5 s: QPIGS + QPIGS2 -> live values (PV1, PV2, battery, load)
  - every 5 min (xx:00, xx:05 ...): the raw QPIGS, QPIGS2, QED and QLD replies
    go into the day file YYYYMMDD.TXT on the SD card:  YYYY-MM-DD HH:MM:SS,COMMAND,payload
  - the inverter is talked to without blocking, so the LED and the web pages keep going
  - the LED on the board (L9) is dark unless something happens (see led.h);
    on for about a second at xx:00, xx:05 ...: the SD card is being written, wait a moment
  - the SD card can be taken out between two 5-minute blocks; it is started again before every block
  - web pages, only for the NAS and the test Mac (network.h):
      http://<logger>/                status page (does not refresh by itself)
      http://<logger>/live            latest values, key=value
      http://<logger>/f/YYYYMMDD.TXT  one day file (the NAS asks for each day since its last fetch)
  Only the queries allowed in inverter.h are ever sent.

  Wiring:
    D2  from the MAX3232 TTL output ("arrow 3232 to arduino")
    D3  to the MAX3232 TTL input ("arrow arduino to 3232")
    D9  the board's own L9 LED (an extra LED + 220 ohm resistor to GND may be added)
    RJ45 to the network

  Your own addresses go in network.h (not in git), see network.example.h.

  CREATED by
  2026 - JO3RI

  License: MIT : https://opensource.org/licenses/MIT

*/

#define VERSION "0.5.2"

#include "globals.h"
#include "led.h"
#include "W5100.h"
#include "clock.h"
#include "inverter.h"
#include "data.h"
#include "sdcard.h"
#include "poll.h"
#include "boot.h"
#include "web.h"


void setup()
{
  ledBegin();
#if SERIAL_DEBUG
  Serial.begin(9600);
  Serial.println(F("XZEL_AD v" VERSION));
#endif
  ethernetBegin();
  if (!ethernetOk) DEBUG("no W5100");
  sdStart();
  inverter.begin(INVERTER_BAUD);     // 2400 baud, 8N1; begin() also starts listening
  bootWait();                        // LED on until the inverter clock answers
}

void loop()
{
  poll();
  if (!invWaiting && ethernetOk) webServe();   // nothing slow while an inverter answer is coming in
  ledUpdate();
}
