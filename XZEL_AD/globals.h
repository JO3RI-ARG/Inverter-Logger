#ifndef GLOBALS_H
#define GLOBALS_H

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <Ethernet.h>
#include <SoftwareSerial.h>

// constants /////////////////////////////////////////////////////////////////

#define FALSE                        0
#define TRUE                         1

//define debugging: 1 = messages on the serial monitor over the FTDI cable (9600 baud).
//0 for the box: Serial costs about 1 KB of flash and 160 bytes of RAM.
#define SERIAL_DEBUG                 0
#if SERIAL_DEBUG
#define DEBUG(text)                  Serial.println(F(text))
#else
#define DEBUG(text)
#endif

//define the status page at / (about 2.5 KB of flash; 0 = only /live, /files and the downloads)
#define WEB_PAGE                     1

//define pins (Arduino Ethernet R3)
#define PIN_INV_RX                   2    // from the MAX3232 TTL output (inverter -> Arduino)
#define PIN_INV_TX                   3    // to the MAX3232 TTL input (Arduino -> inverter)
#define PIN_SD_CS                    4    // SD card chip select
#define PIN_LED                      9    // the board's own L9 LED (an extra LED + 220 ohm to GND may be added)
#define PIN_W5100_CS                 10   // Ethernet chip select

//define the inverter (MAX3232 on a software serial port, pins 0/1 stay free for the FTDI)
#define INVERTER_BAUD                2400
#define INV_TIMEOUT_MS               1500UL     // the slowest reply (QPIGS) takes about 0.5 s
#define INV_REPLY_SIZE               128        // a QPIGS reply is about 112 bytes
#define INV_CMD_SIZE                 12         // longest command: QEDyyyymmdd + 0
#define INV_SILENT_MISSES            3          // this many queries in a row without any answer = silent

//define the commands, in the same order as invNames[] in inverter.h
#define CMD_QT                       0
#define CMD_QPIGS                    1
#define CMD_QPIGS2                   2
#define CMD_QED                      3
#define CMD_QLD                      4
#define CMD_NONE                     255        // end of a job

//define the result of one query
#define INV_BUSY                     0          // still waiting
#define INV_OK                       1
#define INV_NAK                      2
#define INV_BAD                      3          // wrong frame or CRC
#define INV_NOREPLY                  4

//define the jobs, in the same order as jobLists[] in poll.h
#define JOB_NONE                     0
#define JOB_TIME                     1          // QT
#define JOB_LIVE                     2          // QPIGS, QPIGS2
#define JOB_LOG                      3          // QT, QPIGS, QPIGS2, QED, QLD into the day file

//define the timing
#define LIVE_INTERVAL_MS             5000UL     // live values every 5 s
#define LOG_INTERVAL_S               300UL      // a log block every 5 minutes, on the clock (xx:00, xx:05 ...)
#define TIME_INTERVAL_MS             60000UL    // QT every minute (SoftwareSerial makes millis() run slow)
#define TIME_RETRY_MS                10000UL    // QT retry while the time is not known
#define HTTP_TIMEOUT_MS              1000UL     // give up on a slow web client

//define the battery bank
#define BATTERY_WH                   20000UL    // 2 x SolarX-Lithium 10 kWh

//define the LED (led.h)
#define LED_PHASES                   4          // steps in one pattern
#define LED_PATTERN_DARK             0          // in the same order as ledPatterns[] in led.h
#define LED_PATTERN_ON               1
#define LED_PATTERN_BLINK            2
#define LED_PATTERN_FAST             3
#define LED_PATTERN_DOUBLE           4
#define LED_PATTERN_FLICKER          5
#define BLIP_MS                      60UL       // a short blip: a good reading
#define BOOT_MAX_MS                  30000UL    // start-up: wait this long for the inverter clock
#define BOOT_OK_MS                   1500UL     // fast blinking after a good start (5 flashes)

//define the three lamps drawn on the status page (web.h)
#define LED_YELLOW                   0
#define LED_GREEN                    1
#define LED_RED                      2
#define LED_COUNT                    3

//define the web server
#define WEB_PORT                     80
#define NET_BUFFER_SIZE              32         // everything is sent in pieces this big
#define REQ_SIZE                     28         // "GET /f/20261209.TXT " fits

//define text buffers
#define STAMP_SIZE                   20         // "YYYY-MM-DD HH:MM:SS" + 0
#define FILE_NAME_SIZE               13         // "YYYYMMDD.TXT" + 0

// globals ///////////////////////////////////////////////////////////////////

#include "network.h"                 // your MAC and IP addresses (not in git, see network.example.h)

SoftwareSerial inverter(PIN_INV_RX, PIN_INV_TX);
EthernetServer server(WEB_PORT);
bool ethernetOk = FALSE;             // W5100 found

byte invBuf[INV_REPLY_SIZE];         // the reply; after a good one the payload is a C string at invBuf + 1
byte invLen = 0;
bool invWaiting = FALSE;             // a query was sent, the answer is not complete yet
unsigned long invSentAt = 0;         // millis() of the query
byte invMisses = 0;                  // queries in a row without any answer
bool invSilent = FALSE;              // the inverter does not answer (red LED)

byte job = JOB_NONE;                 // the job running now
byte jobStep = 0;                    // which query of the job
byte jobCmd = CMD_NONE;              // the query being asked
bool jobRetried = FALSE;             // a NAK was asked again once

unsigned long lastLive = 0;          // millis() of the last live job
unsigned long lastTimeSync = 0;      // millis() of the last QT
unsigned long lastSlot = 0;          // the last 5-minute block that was logged

bool timeOk = FALSE;                 // the inverter clock (QT) has been read
unsigned long timeBase = 0;          // seconds since 2000-01-01 00:00:00 UTC at timeBaseMs
unsigned long timeBaseMs = 0;
unsigned int tYear;                  // a time split up by clockSplit()
byte tMonth, tDay, tHour, tMinute, tSecond;

unsigned long logT = 0;              // the time of the log block being written
char logStamp[STAMP_SIZE];           // "YYYY-MM-DD HH:MM:SS" of that block
char logFile[FILE_NAME_SIZE];        // "YYYYMMDD.TXT" of that block

bool sdBegun = FALSE;                // SD.begin() was called (SD.end() needed before the next one)
bool sdOk = FALSE;                   // the card works

// the latest values (integers: no floats on the 328P)
struct LiveData
{
  unsigned int pv1W, pv2W;           // W
  unsigned int pv1V, pv2V;           // 0.1 V
  unsigned int pv1A, pv2A;           // 0.1 A
  unsigned int gridV;                // 0.1 V (generator input)
  unsigned int battV;                // 0.01 V
  unsigned int chgA, disA;           // A
  byte battPct;                      // %
  unsigned int loadW;                // W
  unsigned long todayPvWh;           // Wh, QED (today, inverter date)
  unsigned long todayLoadWh;         // Wh, QLD
  bool pigsOk, pigs2Ok, energyOk;
};
LiveData live;

EthernetClient *netOut;              // where netAdd() sends to
byte netBuf[NET_BUFFER_SIZE];
byte netLen = 0;

byte ledPattern = LED_PATTERN_DARK;  // current pattern
byte ledPhase = 0;                   // which step of the pattern
unsigned long ledSince = 0;          // millis() of the current step
bool ledBlip = FALSE;                // blip running (good reading)
unsigned long ledBlipAt = 0;
bool bootFlash = FALSE;              // fast blinking after a good start
unsigned long bootFlashAt = 0;

#endif
