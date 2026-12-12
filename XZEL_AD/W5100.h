#ifndef W5100_H
#define W5100_H

#include "globals.h"

// The W5100 and the SD card share the SPI bus; each library selects its own chip.
// Fixed address (no DHCP): the NAS always finds the logger at the same IP.

void ethernetBegin()
{
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);                 // both SPI chips deselected before either library starts
  pinMode(PIN_W5100_CS, OUTPUT);
  digitalWrite(PIN_W5100_CS, HIGH);

  Ethernet.init(PIN_W5100_CS);
  Ethernet.begin(myMac, myIp, myDns, myGateway, mySubnet);
  ethernetOk = (Ethernet.hardwareStatus() == EthernetW5100);
  if (ethernetOk) server.begin();
}

// Everything that goes out over TCP is collected in netBuf
// and sent in pieces of NET_BUFFER_SIZE bytes (one TCP packet each, instead of one per byte). (as in WOFB_AR)

void netBegin(EthernetClient &c)
{
  netOut = &c;
  netLen = 0;
}

void netFlush()
{
  if (netLen) netOut->write(netBuf, netLen);
  netLen = 0;
}

void netAdd(char c)
{
  netBuf[netLen++] = c;
  if (netLen == NET_BUFFER_SIZE) netFlush();
}

// text from PROGMEM
void netAddP(const char *text)
{
  char c;
  while ((c = pgm_read_byte(text++)) != 0) netAdd(c);
}

// text from RAM
void netAddS(const char *text)
{
  while (*text) netAdd(*text++);
}

void netAddNum(unsigned long n)
{
  char digits[10];
  byte i = 0;
  do
  {
    digits[i++] = '0' + (n % 10);
    n /= 10;
  } while (n);
  while (i) netAdd(digits[--i]);
}

// a number with decimals: 2260 with 1 -> "226.0"
void netAddFixed(unsigned long n, byte decimals)
{
  unsigned long d = 1;
  for (byte i = 0; i < decimals; i++) d *= 10;
  netAddNum(n / d);
  if (!decimals) return;
  netAdd('.');
  n %= d;
  for (d /= 10; d > 1 && n < d; d /= 10) netAdd('0');
  netAddNum(n);
}

#endif
