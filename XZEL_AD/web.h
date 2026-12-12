#ifndef WEB_H
#define WEB_H

// A small read-only web server. Only allowNas and allowTest (network.h) get an answer.
//   /               status page: logo with the 3 lamps; its script asks /live once and shows the values
//                   (no judging: that is done on the NAS). It does not refresh by itself (reload to update).
//   /live           the latest values, one  key=value  per line (for the NAS)
//   /f/YYYYMMDD.TXT one day file (the NAS asks for each day since its last fetch; 404 = no such file)
// Nothing a client sends can reach the inverter. Only called while no inverter answer is pending.

#include "globals.h"
#include "W5100.h"
#include "clock.h"
#include "data.h"

const char httpOk[]    PROGMEM = "HTTP/1.0 200 OK\r\nContent-Type: text/";
const char httpPlain[] PROGMEM = "plain";
const char httpHtml[]  PROGMEM = "html; charset=utf-8";
const char httpEnd[]   PROGMEM = "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
const char http404[]   PROGMEM = "HTTP/1.0 404 Not Found\r\nConnection: close\r\n\r\n";

const char pathLive[]  PROGMEM = "GET /live ";
const char pathFile[]  PROGMEM = "GET /f/";
const char pathRoot[]  PROGMEM = "GET / ";

// /live keys, in the order webLive() sends them
const char keyTime[]   PROGMEM = "time=";
const char keyOk[]     PROGMEM = "\nlive_ok=";
const char keyPv1W[]   PROGMEM = "\npv1_w=";
const char keyPv1V[]   PROGMEM = "\npv1_v=";
const char keyPv1A[]   PROGMEM = "\npv1_a=";
const char keyPv2W[]   PROGMEM = "\npv2_w=";
const char keyPv2V[]   PROGMEM = "\npv2_v=";
const char keyPv2A[]   PROGMEM = "\npv2_a=";
const char keyPct[]    PROGMEM = "\nbatt_pct=";
const char keyKwh[]    PROGMEM = "\nbatt_kwh=";
const char keyBattV[]  PROGMEM = "\nbatt_v=";
const char keyBattW[]  PROGMEM = "\nbatt_w=";
const char keyLoad[]   PROGMEM = "\nload_w=";
const char keyGen[]    PROGMEM = "\ngen_v=";
const char keyEnergy[] PROGMEM = "\nenergy_ok=";
const char keyTodayPv[] PROGMEM = "\ntoday_pv_kwh=";
const char keyTodayLd[] PROGMEM = "\ntoday_load_kwh=";
const char keyInv[]    PROGMEM = "\ninverter_ok=";
const char keySd[]     PROGMEM = "\nsd=";
const char keyVersion[] PROGMEM = "\nversion=" VERSION "\n";
const char wordUnknown[] PROGMEM = "unknown";
const char wordOk[]    PROGMEM = "ok";
const char wordFailed[] PROGMEM = "failed";

void webHeader(const char *type)
{
  netAddP(httpOk);
  netAddP(type);
  netAddP(httpEnd);
}

void webAddTime(unsigned long t)
{
  char stamp[STAMP_SIZE];
  clockStamp(stamp, t);
  netAddS(stamp);
}

// a signed number (batt_w)
void webAddSigned(long n)
{
  if (n < 0)
  {
    netAdd('-');
    n = -n;
  }
  netAddNum(n);
}

const char *webSdWord()
{
  return sdOk ? wordOk : wordFailed;
}

void webLive()
{
  webHeader(httpPlain);
  netAddP(keyTime);
  if (timeOk) webAddTime(clockNow()); else netAddP(wordUnknown);
  netAddP(keyOk);       netAddNum(live.pigsOk && live.pigs2Ok);
  netAddP(keyPv1W);     netAddNum(live.pv1W);
  netAddP(keyPv1V);     netAddFixed(live.pv1V, 1);
  netAddP(keyPv1A);     netAddFixed(live.pv1A, 1);
  netAddP(keyPv2W);     netAddNum(live.pv2W);
  netAddP(keyPv2V);     netAddFixed(live.pv2V, 1);
  netAddP(keyPv2A);     netAddFixed(live.pv2A, 1);
  netAddP(keyPct);      netAddNum(live.battPct);
  netAddP(keyKwh);      netAddFixed(BATTERY_WH * live.battPct / 10000UL, 1);
  netAddP(keyBattV);    netAddFixed(live.battV, 2);
  netAddP(keyBattW);    webAddSigned(dataBattW());
  netAddP(keyLoad);     netAddNum(live.loadW);
  netAddP(keyGen);      netAddFixed(live.gridV, 1);
  netAddP(keyEnergy);   netAddNum(live.energyOk);
  netAddP(keyTodayPv);  netAddFixed(live.todayPvWh, 3);
  netAddP(keyTodayLd);  netAddFixed(live.todayLoadWh, 3);
  netAddP(keyInv);      netAddNum(!invSilent);
  netAddP(keySd);       netAddP(webSdWord());
  netAddP(keyVersion);
}

// /f/YYYYMMDD.TXT: only names like that, nothing else on the card can be read
void webFile(const char *name)
{
  File f;
  if (sdOk && isDigits(name, 8) && !strncmp_P(name + 8, PSTR(".TXT "), 5))
  {
    char file[FILE_NAME_SIZE];
    memcpy(file, name, FILE_NAME_SIZE - 1);
    file[FILE_NAME_SIZE - 1] = 0;
    f = SD.open(file, FILE_READ);
  }
  if (!f)
  {
    netAddP(http404);
    return;
  }
  webHeader(httpPlain);
  netFlush();
  int n;
  while ((n = f.read(netBuf, NET_BUFFER_SIZE)) > 0) netOut->write(netBuf, n);
  f.close();
}

#if WEB_PAGE

const char pageHead[] PROGMEM =
  "<!DOCTYPE html><html><head><meta charset=utf-8>"
  "<meta name=viewport content=\"width=device-width,initial-scale=1\"><title>XZEL_AD</title><style>"
  "body{font:16px sans-serif;margin:1em}pre{font:min(13px,2.6vw)/1 monospace;margin:0}"
  ".w{display:inline-block}td{padding:.2em .9em .2em 0;border-bottom:1px solid #8885}.n{text-align:right}"
  ".g{color:#0a0}.y{color:#e90}.r{color:#e22}.o{color:#bbb}"
  "</style></head><body><div class=w><pre>\n";

// The logo, compact: spaces and block characters U+2580..U+2593 only. In UTF-8 each of those
// is E2 96 xx; only xx is stored here, webAddArtChar() puts E2 96 in front. (as in WOFB_AR)
const char pageLogo[] PROGMEM =
  "\x84\x84\x84\x84\x84\x84  \x84\x84\x84\x84\x84\x84 \x84\x84\x84\x84\x84\x84\x84\x84\x84\x84\x84 \x84\x84\x84\x84\x84\x84\x84\x84\x84\x84\x84 \x84\x84\x84\x84\x84\n"
  "\x88    \x88  \x88    \x88 \x88         \x88 \x88         \x88 \x88   \x88\n"
  "\x88    \x88  \x88    \x88 \x88         \x88 \x88\x91        \x88 \x88\x91  \x88\n"
  "\x88\x91\x91  \x88  \x88   \x91\x88 \x80\x80\x80\x80\x80\x84   \x91\x88 \x88\x91\x91\x91\x88\x80\x80\x80\x80\x80\x80 \x88\x91\x91\x91\x88\n"
  "\x88\x91\x91\x91\x91\x88  \x88 \x91\x91\x88\x80 \x84\x84\x84\x84\x84\x88\x91 \x91\x91\x88 \x88\x91\x91\x92\x80\x84\x84\x84\x84\x84  \x88\x91\x91\x92\x88\n"
  " \x80\x80\x91\x91\x91\x91\x84\x91\x91\x80\x80   \x88\x92\x92\x92\x91\x91\x91\x91\x91\x91\x88 \x88\x91\x92\x92\x92\x92\x91\x91\x91\x88  \x88\x91\x92\x92\x88\n"
  "  \x84\x84\x92\x91\x91\x91\x91\x92\x92\x84\x84  \x88\x92\x92\x92\x92\x92\x91\x91\x91\x91\x88 \x88\x92\x92\x92\x92\x92\x92\x92\x91\x88  \x88\x92\x92\x92\x88\n"
  "\x84\x80\x93\x93\x92\x92\x80\x92\x93\x93\x93\x92\x92\x84 \x88\x92\x92\x93\x93\x88\x80\x80\x80\x80\x80 \x88\x93\x93\x92\x88\x80\x80\x80\x80\x80  \x88\x93\x93\x92\x88\n"
  "\x88\x93\x93\x93\x88\x88  \x84\x88\x93\x93\x93\x88 \x88\x93\x92\x93\x93\x88      \x88\x93\x93\x93\x88       \x88\x93\x93\x93\x88\n"
  "\x88\x93\x93\x88\x88\x88  \x88\x88\x93\x93\x93\x88 \x88\x93\x93\x93\x88\x80\x84\x84\x84\x84\x84 \x88\x93\x88\x88\x80\x84\x84\x84\x84\x84\x84 \x88\x93\x88\x88\x88\x84\x84\x84\x84\x84\x84\n"
  "\x88\x88\x88\x88\x88\x88  \x88\x88\x88\x88\x88\x88 \x88\x93\x93\x88\x88\x88\x88\x88\x88\x88\x88 \x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\x88 \x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\n"
  "\x88\x88\x88\x88\x88\x88  \x88\x88\x88\x88\x88\x88 \x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\x88 \x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\x88 \x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\n";

// one LED, drawn 3 times under the logo; the first 4 rows take the LED's colour
#define LED_ART_ROWS                 6
#define LED_ART_WIDTH                7
#define LED_ART_COLOUR               4
#define LED_ART_INDENT               7
#define LED_ART_GAP                  7
const char ledArt[] PROGMEM =
  " \x84\x92\x92\x92\x84 "
  "\x90\x91\x92\x92\x92\x93\x8C"
  "\x90\x92\x92\x92\x93\x93\x8C"
  "\x90\x93\x93\x93\x93\x88\x8C"
  "\x80\x80\x80\x80\x80\x80\x80"
  " \x90   \x8C ";
const byte ledArtOrder[LED_COUNT] PROGMEM = { LED_GREEN, LED_YELLOW, LED_RED };   // left to right
const char ledArtClass[LED_COUNT] PROGMEM = { 'y', 'g', 'r' };   // in the order of LED_YELLOW, LED_GREEN, LED_RED

// the values come from /live, read once by the browser: the logger only sends this text
const char pageInfo[] PROGMEM =
  "</pre><p style=text-align:center>Xunzel inverter logger, version " VERSION "</p><hr></div><div id=s>loading...</div>"
  "<script>fetch('/live').then(r=>r.text()).then(t=>{let d={},w=' W';"
  "t.split('\\n').forEach(l=>{let i=l.indexOf('=');if(i>0)d[l.slice(0,i)]=l.slice(i+1)});"
  "let R=(n,...c)=>'<tr><td>'+n+c.map(x=>'<td class=n>'+x).join('');"
  "document.getElementById('s').innerHTML='<p>Inverter <b>'+(d.inverter_ok>0?'answering':'not answering')+"
  "'</b> - SD <b>'+d.sd+'</b><br>'+d.time+' UTC - <a href=/>reload</a> to update</p><table>'+"
  "R('PV1',d.pv1_w+w,d.pv1_v+' V',d.pv1_a+' A')+R('PV2',d.pv2_w+w,d.pv2_v+' V',d.pv2_a+' A')+"
  "R('Battery',d.batt_pct+' %',d.batt_kwh+' kWh',d.batt_v+' V')+R('Battery flow',d.batt_w+w)+"
  "R('Load',d.load_w+w)+R('AC input',d.gen_v+' V')+"
  "R('Today PV',d.today_pv_kwh+' kWh')+R('Today load',d.today_load_kwh+' kWh')+'</table>'})</script></body></html>";

// one character of compact block art: bytes 0x80 and up get E2 96 in front
void webAddArtChar(char c)
{
  if (c & 0x80)
  {
    netAdd((char)0xE2);
    netAdd((char)0x96);
  }
  netAdd(c);
}

// which LEDs are lit on the page: red = a problem, yellow = SD card, green = all is well
byte webLampsLit()
{
  if (!timeOk || invSilent) return 1 << LED_RED;
  if (!sdOk) return 1 << LED_YELLOW;
  return 1 << LED_GREEN;
}

void webAddLeds()
{
  byte lit = webLampsLit();
  for (byte row = 0; row < LED_ART_ROWS; row++)
  {
    for (byte i = 0; i < LED_ART_INDENT; i++) netAdd(' ');
    for (byte n = 0; n < LED_COUNT; n++)
    {
      byte led = pgm_read_byte(&ledArtOrder[n]);
      if (n) for (byte i = 0; i < LED_ART_GAP; i++) netAdd(' ');
      bool colour = (row < LED_ART_COLOUR);
      if (colour)
      {
        netAddP(PSTR("<b class="));
        netAdd((lit & (1 << led)) ? (char)pgm_read_byte(&ledArtClass[led]) : 'o');
        netAdd('>');
      }
      for (byte i = 0; i < LED_ART_WIDTH; i++) webAddArtChar(pgm_read_byte(ledArt + row * LED_ART_WIDTH + i));
      if (colour) netAddP(PSTR("</b>"));
    }
    netAdd('\n');
  }
}

void webPage()
{
  webHeader(httpHtml);
  netAddP(pageHead);
  const char *p = pageLogo;
  char c;
  while ((c = pgm_read_byte(p++)) != 0) webAddArtChar(c);
  netAdd('\n');
  webAddLeds();
  netAddP(pageInfo);
}

#endif

// one browser or NAS request, if there is one
void webServe()
{
  EthernetClient client = server.available();
  if (!client) return;

  // keep the start of the request line, read the rest of the headers until the empty line
  char req[REQ_SIZE];
  byte n = 0, newlines = 0;
  bool firstLine = TRUE;
  unsigned long t0 = millis();
  while (client.connected() && (millis() - t0 < HTTP_TIMEOUT_MS))
  {
    if (!client.available()) continue;
    char c = client.read();
    if (firstLine)
    {
      if ((c == '\r') || (c == '\n')) firstLine = FALSE;
      else if (n < REQ_SIZE - 1) req[n++] = c;
    }
    if (c == '\n')
    {
      if (++newlines == 2) break;
    }
    else if (c != '\r') newlines = 0;
  }
  req[n] = 0;

  netBegin(client);
  IPAddress ip = client.remoteIP();
  if (!((ip == allowNas) || (ip == allowTest))) ;          // not allowed: closed without an answer
  else if (!strncmp_P(req, pathLive, 10)) webLive();
  else if (!strncmp_P(req, pathFile, 7)) webFile(req + 7);
#if WEB_PAGE
  else if (!strncmp_P(req, pathRoot, 6)) webPage();
#endif
  else netAddP(http404);
  netFlush();
  delay(1);
  client.stop();
}

#endif
