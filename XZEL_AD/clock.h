#ifndef CLOCK_H
#define CLOCK_H

// The time comes from the inverter's own clock (QT, reply yyyymmddhhmmss), kept on UTC.
// In between, millis() counts on. SoftwareSerial blocks interrupts while it sends and
// receives, so millis() runs a little slow: QT is asked every minute and before every log block.
// Times are seconds since 2000-01-01 00:00:00. Valid for 2000..2099 (every 4th year a leap year).
// No printf: the digits are written by hand (saves about 1.2 KB of flash).

#include "globals.h"

const byte monthDays[12] PROGMEM = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

byte clockMonthDays(unsigned int y, byte m)
{
  byte d = pgm_read_byte(&monthDays[m - 1]);
  if ((m == 2) && !(y & 3)) d++;
  return d;
}

unsigned int clockYearDays(unsigned int y)
{
  return (y & 3) ? 365 : 366;
}

// splits a time into tYear .. tSecond
void clockSplit(unsigned long t)
{
  unsigned long s = t % 86400UL;
  unsigned int days = t / 86400UL;
  tHour = s / 3600;
  tMinute = (s / 60) % 60;
  tSecond = s % 60;
  tYear = 2000;
  while (days >= clockYearDays(tYear)) days -= clockYearDays(tYear++);
  tMonth = 1;
  while (days >= clockMonthDays(tYear, tMonth)) days -= clockMonthDays(tYear, tMonth++);
  tDay = days + 1;
}

bool isDigits(const char *s, byte n)
{
  for (byte i = 0; i < n; i++)
    if ((s[i] < '0') || (s[i] > '9')) return FALSE;
  return TRUE;
}

unsigned int clockNum(const char *s, byte n)
{
  unsigned int v = 0;
  for (byte i = 0; i < n; i++) v = v * 10 + (s[i] - '0');
  return v;
}

// a QT payload "yyyymmddhhmmss" -> the clock. FALSE when it is not a sane date and time.
bool clockSet(const char *p)
{
  if (!isDigits(p, 14) || p[14]) return FALSE;
  unsigned int y = clockNum(p, 4);
  byte mo = clockNum(p + 4, 2), d = clockNum(p + 6, 2);
  byte h = clockNum(p + 8, 2), mi = clockNum(p + 10, 2), s = clockNum(p + 12, 2);
  if ((y < 2024) || (y > 2099) || (mo < 1) || (mo > 12) || (d < 1) || (d > clockMonthDays(y, mo)) ||
      (h > 23) || (mi > 59) || (s > 59)) return FALSE;
  unsigned long days = d - 1;
  for (unsigned int yy = 2000; yy < y; yy++) days += clockYearDays(yy);
  for (byte mm = 1; mm < mo; mm++) days += clockMonthDays(y, mm);
  timeBase = days * 86400UL + h * 3600UL + mi * 60UL + s;
  timeBaseMs = millis();
  timeOk = TRUE;
  return TRUE;
}

unsigned long clockNow()
{
  return timeBase + (millis() - timeBaseMs) / 1000UL;
}

// n digits of v at p, with leading zeros; returns the position after them
char *clockPut(char *p, unsigned int v, byte n)
{
  for (byte i = n; i > 0; i--)
  {
    p[i - 1] = '0' + v % 10;
    v /= 10;
  }
  return p + n;
}

// "YYYY-MM-DD HH:MM:SS"
void clockStamp(char *buf, unsigned long t)
{
  clockSplit(t);
  char *p = clockPut(buf, tYear, 4);
  *p++ = '-';
  p = clockPut(p, tMonth, 2);
  *p++ = '-';
  p = clockPut(p, tDay, 2);
  *p++ = ' ';
  p = clockPut(p, tHour, 2);
  *p++ = ':';
  p = clockPut(p, tMinute, 2);
  *p++ = ':';
  p = clockPut(p, tSecond, 2);
  *p = 0;
}

// "YYYYMMDD" (8 digits + 0)
void clockDigits(char *buf, unsigned long t)
{
  clockSplit(t);
  char *p = clockPut(buf, tYear, 4);
  p = clockPut(p, tMonth, 2);
  p = clockPut(p, tDay, 2);
  *p = 0;
}

// the day file: "YYYYMMDD.TXT"
void clockFileName(char *buf, unsigned long t)
{
  clockDigits(buf, t);
  strcpy_P(buf + 8, PSTR(".TXT"));
}

#endif
