#ifndef POLL_H
#define POLL_H

// Talks to the inverter in jobs, one query at a time, without blocking the loop:
//   JOB_LOG   every 5 minutes on the clock: QT, then QPIGS, QPIGS2, QED, QLD, each into the day file
//   JOB_TIME  every minute: QT
//   JOB_LIVE  every 5 seconds: QPIGS, QPIGS2
// A NAK is asked again once (the first query after power-up often gets one).

#include "globals.h"
#include "clock.h"
#include "inverter.h"
#include "data.h"
#include "sdcard.h"

const byte jobTime[] PROGMEM = { CMD_QT, CMD_NONE };
const byte jobLive[] PROGMEM = { CMD_QPIGS, CMD_QPIGS2, CMD_NONE };
const byte jobLog[]  PROGMEM = { CMD_QT, CMD_QPIGS, CMD_QPIGS2, CMD_QED, CMD_QLD, CMD_NONE };
const byte * const jobLists[] PROGMEM = { jobTime, jobTime, jobLive, jobLog };   // [0] is never used

// starts the query of jobStep; at the end of the list the job is done
void pollStep()
{
  const byte *list = (const byte *)pgm_read_word(&jobLists[job]);
  while (TRUE)
  {
    jobCmd = pgm_read_byte(list + jobStep);
    if (jobCmd == CMD_NONE)
    {
      if ((job == JOB_LIVE) && live.pigsOk && live.pigs2Ok)
      {
        ledBlip = TRUE;                          // blip: a good reading
        ledBlipAt = millis();
      }
      job = JOB_NONE;
      return;
    }
    char cmd[INV_CMD_SIZE];
    invName(jobCmd, cmd, logT);
    if (invStart(cmd)) return;
    jobStep++;                                   // not allowed (cannot happen): skip it
  }
}

void pollJob(byte which)
{
  job = which;
  jobStep = 0;
  jobRetried = FALSE;
  pollStep();
}

// one answer is complete (or the time is up)
void pollResult(byte result)
{
  if ((result == INV_NAK) && !jobRetried)
  {
    jobRetried = TRUE;
    pollStep();                                  // the same query once more
    return;
  }
  jobRetried = FALSE;

  if (result == INV_NOREPLY)
  {
    if (invMisses < INV_SILENT_MISSES) invMisses++;
    if (invMisses >= INV_SILENT_MISSES) invSilent = TRUE;
  }
  else
  {
    invMisses = 0;
    invSilent = FALSE;
  }

  bool ok = (result == INV_OK);
  char *p = invPayload();
  switch (jobCmd)
  {
    case CMD_QT:
      if (ok) clockSet(p);
      lastTimeSync = millis();
      if (job == JOB_LOG)                        // the stamp and the file of this log block
      {
        sdStart();                               // the card fresh for every block (sdcard.h)
        logT = clockNow();
        clockStamp(logStamp, logT);
        clockFileName(logFile, logT);
      }
      break;
    case CMD_QPIGS:
      live.pigsOk = ok && dataQpigs(p);
      break;
    case CMD_QPIGS2:
      live.pigs2Ok = ok && dataQpigs2(p);
      break;
    case CMD_QED:
      live.energyOk = ok && dataWh(p, &live.todayPvWh);
      break;
    case CMD_QLD:
      live.energyOk = live.energyOk && ok && dataWh(p, &live.todayLoadWh);
      break;
  }

  if ((job == JOB_LOG) && (jobCmd != CMD_QT))
  {
    char cmd[INV_CMD_SIZE];
    invName(jobCmd, cmd, logT);
    if (ok) sdLog(cmd, p, FALSE);
    else sdLog(cmd, invErrorP(result), TRUE);
  }

  jobStep++;
  pollStep();
}

// call every loop: collects answers and starts the next job when one is due
void poll()
{
  if (invWaiting)
  {
    byte result = invPoll();
    if (result != INV_BUSY) pollResult(result);
    return;
  }
  if (job != JOB_NONE) return;

  unsigned long now = millis();
  if (timeOk)
  {
    unsigned long slot = clockNow() / LOG_INTERVAL_S;
    if (slot != lastSlot)                        // a new 5-minute block (and once right after start)
    {
      lastSlot = slot;
      pollJob(JOB_LOG);
      return;
    }
  }
  if (now - lastTimeSync >= (timeOk ? TIME_INTERVAL_MS : TIME_RETRY_MS))
  {
    lastTimeSync = now;
    pollJob(JOB_TIME);
    return;
  }
  if (now - lastLive >= LIVE_INTERVAL_MS)
  {
    lastLive = now;
    pollJob(JOB_LIVE);
  }
}

#endif
