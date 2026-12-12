#ifndef INVERTER_H
#define INVERTER_H

// READ-ONLY: only the queries allowed by invAllowed() can ever be sent.
// There is no path from the network to the inverter.
// Not blocking: invStart() sends, invPoll() collects the answer while the loop goes on.
// (The answer must be read within about 0.25 s: the SoftwareSerial buffer holds 64 bytes,
// so nothing slow runs while invWaiting is TRUE.)

#include "globals.h"
#include "clock.h"

const char nameQT[]     PROGMEM = "QT";
const char nameQPIGS[]  PROGMEM = "QPIGS";
const char nameQPIGS2[] PROGMEM = "QPIGS2";
const char nameQED[]    PROGMEM = "QED";
const char nameQLD[]    PROGMEM = "QLD";
const char * const invNames[] PROGMEM = { nameQT, nameQPIGS, nameQPIGS2, nameQED, nameQLD };

const char errNak[]     PROGMEM = "ERR:NAK";
const char errBad[]     PROGMEM = "ERR:bad";
const char errNoReply[] PROGMEM = "ERR:noreply";

// CRC16-XMODEM; a CRC byte equal to '(' CR or LF is incremented by 1 (as in the manual)
void invCrc(const byte *d, byte n, byte *hi, byte *lo)
{
  unsigned int crc = 0;
  for (byte i = 0; i < n; i++)
  {
    crc ^= (unsigned int)d[i] << 8;
    for (byte b = 0; b < 8; b++)
      crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : (crc << 1);
  }
  *hi = crc >> 8;
  *lo = crc & 0xFF;
  if ((*hi == 0x28) || (*hi == 0x0D) || (*hi == 0x0A)) (*hi)++;
  if ((*lo == 0x28) || (*lo == 0x0D) || (*lo == 0x0A)) (*lo)++;
}

// the whitelist: QT, QPIGS, QPIGS2, or QED/QLD followed by exactly 8 digits (yyyymmdd)
bool invAllowed(const char *cmd)
{
  if (!strcmp_P(cmd, nameQT) || !strcmp_P(cmd, nameQPIGS) || !strcmp_P(cmd, nameQPIGS2)) return TRUE;
  if (!strncmp_P(cmd, nameQED, 3) || !strncmp_P(cmd, nameQLD, 3)) return isDigits(cmd + 3, 8) && !cmd[11];
  return FALSE;
}

// the text of a command; QED and QLD get the date of t
void invName(byte cmd, char *buf, unsigned long t)
{
  strcpy_P(buf, (const char *)pgm_read_word(&invNames[cmd]));
  if ((cmd == CMD_QED) || (cmd == CMD_QLD)) clockDigits(buf + 3, t);
}

// sends one query. FALSE when it is not allowed (nothing is sent).
bool invStart(const char *cmd)
{
  if ((cmd[0] != 'Q') || !invAllowed(cmd)) return FALSE;
  byte n = strlen(cmd);
  byte hi, lo;
  invCrc((const byte *)cmd, n, &hi, &lo);
  while (inverter.available()) inverter.read();  // drop anything old
  inverter.write((const byte *)cmd, n);
  inverter.write(hi);
  inverter.write(lo);
  inverter.write((byte)0x0D);
  invLen = 0;
  invWaiting = TRUE;
  invSentAt = millis();
  return TRUE;
}

char *invPayload()
{
  return (char *)invBuf + 1;
}

// a whole reply is in invBuf: '(' payload CRC-hi CRC-lo CR. A good one gets its payload ended with 0.
byte invCheck()
{
  if ((invLen < 4) || (invBuf[0] != '(') || (invBuf[invLen - 1] != 0x0D)) return INV_BAD;
  byte hi, lo;
  invCrc(invBuf, invLen - 3, &hi, &lo);
  if ((invBuf[invLen - 3] != hi) || (invBuf[invLen - 2] != lo)) return INV_BAD;
  invBuf[invLen - 3] = 0;
  return strcmp_P(invPayload(), PSTR("NAK")) ? INV_OK : INV_NAK;
}

// call often while invWaiting: INV_BUSY until the answer is complete or the time is up
byte invPoll()
{
  while (inverter.available())
  {
    byte b = inverter.read();
    if (invLen < INV_REPLY_SIZE) invBuf[invLen++] = b;
    if (b == 0x0D)
    {
      invWaiting = FALSE;
      return invCheck();
    }
  }
  if (millis() - invSentAt < INV_TIMEOUT_MS) return INV_BUSY;
  invWaiting = FALSE;
  return invLen ? INV_BAD : INV_NOREPLY;
}

// what went wrong, for the log
const char *invErrorP(byte result)
{
  if (result == INV_NAK) return errNak;
  if (result == INV_BAD) return errBad;
  return errNoReply;
}

#endif
