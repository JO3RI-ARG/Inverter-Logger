# Inverter Logger: an Arduino that reads a Xunzel inverter, read only

A small, always-on logger for the **Xunzel IXS-ON 7200** solar inverter (Voltronic / PI30 family). An **Arduino Ethernet R3** reads the inverter over its RS-232 port every few seconds, writes a log to its SD card every 5 minutes, and serves the latest values on the home network. Nothing leaves the house and nothing is ever changed in the inverter.

This repo is the hardware part of **[Xunzel-RS232-Protocol](https://github.com/Terramadas/Xunzel-RS232-Protocol)**. That repo explains the protocol, the RJ45 cable, why everything is read only, and why we do not use the cloud app. It also has the Python tool that was used to find out what this inverter answers. Read it first; this repo builds on it.

**Not affiliated with Xunzel.** An independent hobby project, provided as is under the MIT licence, with no warranty. You are responsible for your own equipment and warranty.

---

## How it fits together

```
 Xunzel inverter ──RS-232 (RJ45)──> MAX3232 ──TTL──> Arduino Ethernet R3 ──Ethernet──> NAS
  (read only)                       module           XZEL_AD sketch           (web pages,
                                                     SD card: day files        history, graphs)
                                                     /live, /f/YYYYMMDD.TXT
```

- The **Arduino** only asks and remembers: live values every 5 s, a log block every 5 minutes, the time from the inverter's own clock. It judges nothing.
- A **NAS** (here a Synology DS218+ with a small Docker container) fetches the day files every morning and `/live` while someone is looking, and does the judging: room for extra load, PV1 against PV2, generator running, warnings, graphs. The NAS part is not in this repo.
- The Arduino answers only the NAS (and one test computer). Phones and computers look at the NAS's pages.

## Read only, in code

The sketch can only send the queries on its whitelist (`inverter.h`):

| Query | What | In the 2014 protocol PDF? |
|---|---|---|
| `QT` | the inverter's clock, `yyyymmddhhmmss` | no |
| `QPIGS` | live values: battery, load, PV1, AC input ... (21 fields) | yes (17 of the 21 fields) |
| `QPIGS2` | PV2: current, voltage, power | no |
| `QEDyyyymmdd` | PV energy of that day so far, Wh | no |
| `QLDyyyymmdd` | load energy of that day so far, Wh | no |

Anything else is refused before a byte is sent; `QED`/`QLD` must be followed by exactly 8 digits. There is no path from the network to the inverter: the web server only answers `GET` for a few fixed pages. Setting commands (including `DAT`, which would set the clock) are never sent. If a setting must change, do it on the inverter itself.

The commands marked "no" are not in the generic 2014 document but this inverter answers them. How they were found and verified is in [Xunzel-RS232-Protocol](https://github.com/Terramadas/Xunzel-RS232-Protocol) (energy commands) and in the notes below (`QT`, `QPIGS2`).

## What you need

- **Arduino Ethernet R3** (ATmega328P with a W5100 network chip and a micro-SD slot). In the Arduino IDE the board is **"Arduino Ethernet"** (not "Leonardo Ethernet"). Uploading needs a 5 V FTDI cable or adapter.
- A **MAX3232 RS-232 to TTL module** (the small kind with 4 capacitors).
- A **micro-SD card**, FAT16 or FAT32 (a 2 GB card holds many years).
- A network **cable with an RJ45 plug** for the inverter's RS-232 port (cut one side off).
- **Power**: a 7–12 V adapter on the barrel jack (a 12 V switching adapter works, but the board's regulator gets warm in a closed box; 7.5–9 V is cooler), or a clean 5 V supply on the **5V** and **GND** header pins (never on 3V3 or Vin, never together with the jack or the FTDI cable).

## Wiring

| From | To |
|---|---|
| Inverter RJ45 **pin 1** (TXD, the inverter sends) | MAX3232 RS-232 input (RIN) |
| Inverter RJ45 **pin 2** (RXD, the inverter listens) | MAX3232 RS-232 output (DOUT) |
| Inverter RJ45 **pin 8** (GND) | MAX3232 GND |
| MAX3232 TTL output (ROUT) | Arduino **D2** |
| MAX3232 TTL input (DIN) | Arduino **D3** |
| MAX3232 VCC / GND | Arduino **5V** / **GND** |
| Arduino **D9** | the board's own L9 LED is the status LED (an extra LED + 220 Ω to GND may be added) |

Do not trust the wire colours of a cut network cable: check pins 1, 2 and 8 with a continuity tester. RJ45 pin 1 is on the left when you look at the plug's contacts with the clip pointing down.

**Watch out with the MAX3232 module:** on our modules the data pads are **not plated through**. Only + and − go through the board. The data pads on the side **with the chip** are connected; the ones on the back are not connected to anything. Solder the data wires on the chip side (or on both sides) and check continuity from each pad to the chip leg: DIN = pin 11, ROUT = pin 12, RIN = pin 13, DOUT = pin 14. This cost us a day.

## The sketches

| Folder | What |
|---|---|
| [`XZEL_AD`](XZEL_AD) | **the logger** (current version 0.5.2) |
| [`3232TEST_AB`](3232TEST_AB) | level test for the MAX3232 module: short its two RS-232 pads; every 2 s pin 3 goes HIGH or LOW and pin 2 must follow (serial monitor at 9600) |
| [`3232SEND_AB`](3232SEND_AB) | send test: sends `HELLO,n` and the `QMOD` frame every second on pin 3, to check with a USB-RS232 adapter and a listening program on a computer |
| [`CLOCK_AD`](CLOCK_AD) | early test with a DS1307 clock module; no longer used (the logger now takes the inverter's clock) |

Each sketch follows the same layout: the `.ino` holds only the version, the includes, `setup()` and `loop()`; every part has its own `.h` file; all text is in PROGMEM.

## XZEL_AD: the logger

### Set up and upload

1. Copy `XZEL_AD/network.example.h` to `XZEL_AD/network.h` and fill in:
   - `myMac`: the MAC address on the sticker under the board,
   - `myIp`, `myGateway`, `myDns`, `mySubnet`: a free fixed address for the logger and your router,
   - `allowNas`: the NAS, `allowTest`: one computer for testing.

   `network.h` is in `.gitignore`, so your addresses stay out of git.
2. Put a FAT16/FAT32 card in the slot.
3. Board "Arduino Ethernet", compile, upload with the FTDI cable. Version 0.5.2 uses about 94 % of the flash and 74 % of the RAM.
4. Connect the inverter and the network. The LED stays on until the inverter's clock answers, then flashes 5 times.

Settings that you may want to change are at the top of `globals.h`: the intervals, `BATTERY_WH` (20 kWh here), `SERIAL_DEBUG` (1 = messages on the serial monitor, costs flash and RAM) and `WEB_PAGE` (0 = no status page, saves about 2 KB).

### What it does

| When | What |
|---|---|
| every 5 s | `QPIGS` + `QPIGS2`: the live values (not stored) |
| every minute | `QT`: the time from the inverter's clock |
| every 5 minutes on the clock (xx:00, xx:05 ...) | a log block: `QT`, then `QPIGS`, `QPIGS2`, `QED<today>`, `QLD<today>`, each as one line in the day file |

The inverter is talked to **without blocking**: a query is sent, and the answer is collected while the loop keeps the LED and the web server going.

### The day files

One file per day on the SD card, named `YYYYMMDD.TXT` (UTC), 4 lines per 5-minute block, about 70 KB a day:

```
2026-12-09 14:30:02,QPIGS,000.0 00.0 229.8 49.9 3601 3601 050 422 53.60 006 099 0053 08.8 227.6 00.00 00000 00010110 00 00 02013 010
2026-12-09 14:30:02,QPIGS2,08.0 244.7 01959
2026-12-09 14:30:02,QED20261209,012345
2026-12-09 14:30:02,QLD20261209,00010870
```

`time (UTC),COMMAND,raw reply`: the reply exactly as the inverter sent it, without the `(`, the CRC and the CR, so nothing is lost and the NAS can parse it later. A failed query is logged as `ERR:noreply`, `ERR:NAK` or `ERR:bad`.

`QPIGS` fields, 1-based: 1 AC input V, 2 AC input Hz, 3 output V, 4 output Hz, 5 output VA, 6 output W (the load), 7 load %, 8 bus V, 9 battery V, 10 battery charge A, 11 battery %, 12 heat sink temperature, 13 PV1 A, 14 PV1 V, 15 battery V from the solar charger, 16 battery discharge A, 17 status bits, 18 fan offset, 19 EEPROM version, 20 PV1 W, 21 status bits 2.

The card is started fresh before every block (`SD.end()` + `SD.begin()`), so it can be **taken out between two blocks** and is picked up again at the next one. Wait until the LED is off: it is on for about a second while a block is written.

### Web pages

Only the two addresses in `network.h` get an answer; anything else is closed without a reply.

| URL | What |
|---|---|
| `/` | a small status page: logo, three lamps (green all well, yellow SD card problem, red inverter or clock problem) and the values. It does not refresh by itself; its script reads `/live` once. |
| `/live` | the latest values as plain `key=value` lines, for the NAS |
| `/f/YYYYMMDD.TXT` | one day file (404 if there is none) |

`/live` example:

```
time=2026-12-11 08:55:20
live_ok=1
pv1_w=1119
pv1_v=228.2
pv1_a=4.9
pv2_w=698
pv2_v=252.8
pv2_a=2.7
batt_pct=70
batt_kwh=14.0
batt_v=53.00
batt_w=583
load_w=1228
gen_v=0.0
energy_ok=1
today_pv_kwh=0.230
today_load_kwh=0.588
inverter_ok=1
sd=ok
version=0.5.2
```

`batt_w` is positive while charging and negative while discharging. `batt_kwh` is `batt_pct` times `BATTERY_WH`. `gen_v` is the AC input (a generator, off-grid): 0 means nothing connected. `today_*` come from the inverter's own counters and are refreshed every 5 minutes.

### The LED

One LED, dark when nothing happens. The most important pattern wins:

| LED | Meaning |
|---|---|
| on for about 1 s at xx:00, xx:05 ... | writing a block to the SD card: wait before pulling the card or the power |
| on at start-up | waiting for the inverter's clock |
| 5 quick flashes | started |
| a short blip every 5 s | a good reading |
| slow blinking | SD card missing, full or failing (tried again every block) |
| fast blinking | the inverter does not answer |
| double flash | no time (the inverter's clock does not answer) |
| flicker | no network chip found |

## Things we learned

- **The clock comes from the inverter.** `QT` returns the inverter's own date and time, so no clock module is needed. We keep the inverter's clock on **UTC all year** (set on its panel), so the log stamps and the inverter's day counters (`QED`/`QLD`) both roll over at midnight UTC. Ours was 1 h 14 min ahead when we started reading it, so check yours.
- **Two PV inputs.** `QPIGS` only has PV1 (current, voltage, and power in field 20). `QPIGS2` gives PV2.
- **The first query after power-up** usually gets a `NAK`. The logger simply asks once more.
- **SoftwareSerial cannot listen while it sends,** so a loopback echo test of the MAX3232 always fails. Use the level test (`3232TEST_AB`) instead.
- **SoftwareSerial switches interrupts off** for every byte at 2400 baud, so `millis()` runs several percent slow. The logger reads `QT` every minute and before every block, so the stamps stay right.
- **Its receive buffer is 64 bytes** and a `QPIGS` reply is about 112, so nothing slow (SD, web) may run while an answer is coming in.
- **The 328P is full.** The Ethernet library alone pulls in about 2.6 KB of DNS and UDP code that is never used (through a virtual function of `EthernetClient`). We dropped `snprintf`, made `Serial` optional and moved all judging to the NAS to make it fit. New features need something else removed.
- **The inverter keeps day values only for the current month** (`QED`/`QLD` for earlier days answer `NAK`), so these 5-minute files are the only lasting day-level record.

## Licence

MIT, see [LICENSE](LICENSE).
