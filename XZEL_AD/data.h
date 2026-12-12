#ifndef DATA_H
#define DATA_H

// turns the raw replies into the live values (integers, no floats). Judging them is done on the NAS.

#include "globals.h"

// "226.0" with decimals 1 -> 2260;  "53.20" with decimals 2 -> 5320;  "02013" with 0 -> 2013
unsigned long dataFixed(const char *s, byte decimals)
{
  unsigned long v = 0;
  byte after = 0;
  bool dot = FALSE;
  for (; *s && (*s != ' '); s++)
  {
    if (*s == '.') { dot = TRUE; continue; }
    if ((*s < '0') || (*s > '9')) break;
    if (dot && (after >= decimals)) continue;
    v = v * 10 + (*s - '0');
    if (dot) after++;
  }
  for (; after < decimals; after++) v *= 10;
  return v;
}

// pointer to field nr (0 = first) of a space separated payload, or 0
const char *dataField(const char *p, byte nr)
{
  while (nr--)
  {
    p = strchr(p, ' ');
    if (!p) return 0;
    p++;
  }
  return p;
}

unsigned long dataGet(const char *p, byte nr, byte decimals)
{
  const char *f = dataField(p, nr);
  return f ? dataFixed(f, decimals) : 0;
}

// QPIGS: 21 fields (see the protocol notes). FALSE when the reply is too short.
bool dataQpigs(const char *p)
{
  if (!dataField(p, 19)) return FALSE;
  live.gridV   = dataGet(p, 0, 1);
  live.loadW   = dataGet(p, 5, 0);
  live.battV   = dataGet(p, 8, 2);
  live.chgA    = dataGet(p, 9, 0);
  live.battPct = dataGet(p, 10, 0);
  live.pv1A    = dataGet(p, 12, 1);
  live.pv1V    = dataGet(p, 13, 1);
  live.disA    = dataGet(p, 15, 0);
  live.pv1W    = dataGet(p, 19, 0);
  return TRUE;
}

// QPIGS2: PV2 current, voltage, power
bool dataQpigs2(const char *p)
{
  if (!dataField(p, 2)) return FALSE;
  live.pv2A = dataGet(p, 0, 1);
  live.pv2V = dataGet(p, 1, 1);
  live.pv2W = dataGet(p, 2, 0);
  return TRUE;
}

// QED / QLD: one number, Wh
bool dataWh(const char *p, unsigned long *wh)
{
  if ((*p < '0') || (*p > '9')) return FALSE;
  *wh = dataFixed(p, 0);
  return TRUE;
}

// W into the battery (+ charging) or out of it (- discharging)
long dataBattW()
{
  return (long)live.battV * ((int)live.chgA - (int)live.disA) / 100L;
}

#endif
