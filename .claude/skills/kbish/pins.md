# Pin names on the 8049 proxy controller

Every way Kbish (a `.kbish` file) may name a pin, and what it becomes in the
generated header. The table is taken from the board itself
(`pcb/8049_proxy_controller.kicad_pcb`: U2 is the Pro Micro, U3 the
MCP23017, and J1/J2 the 8049 socket). Each row is one pin, and every
spelling in a row means the same pin.

Words are case-insensitive. The optional chip word in front (`PRO MICRO`,
`PROMICRO`, `PM`, `MCP`, `8049`) may be left out whenever the rest can't be
mistaken for anything else. A bare number always needs its chip word.

## Pro Micro (header uses `pmPin(<Arduino number>)`)

The picture `docs/promicro_pinout.png` shows the same pins with every label.
Its `T0` is the ATmega's timer input on PD7 (Arduino 6), which is not the
8049's T0. In a `.kbish` file, `T0` and `T1` always mean the 8049 signals.

| Arduino | `D` name | AVR port | Chip pin | Silkscreen | Analog | Header pin | On the board | Usable |
|---|---|---|---|---|---|---|---|---|
| 0  | `D0`  | `PD2` | 20 | `RXI`, `RX`  |       | 2  | not wired | yes, with a jumper wire |
| 1  | `D1`  | `PD3` | 21 | `TXO`, `TX`  |       | 1  | not wired | yes, with a jumper wire |
| 2  | `D2`  | `PD1` | 19 | `SDA`        |       | 5  | I2C to the MCP23017 | **no** |
| 3  | `D3`  | `PD0` | 18 | `SCL`        |       | 6  | I2C to the MCP23017 | **no** |
| 4  | `D4`  | `PD4` | 25 | `4`          | `A6`  | 7  | 8049 T1 | yes |
| 5  | `D5`  | `PC6` | 31 | `5`          |       | 8  | LED1 | yes (status LED) |
| 6  | `D6`  | `PD7` | 27 | `6`          | `A7`  | 9  | not wired | yes, with a jumper wire |
| 7  | `D7`  | `PE6` | 1  | `7`          |       | 10 | not wired | yes, with a jumper wire |
| 8  | `D8`  | `PB4` | 28 | `8`          | `A8`  | 11 | not wired | yes, with a jumper wire |
| 9  | `D9`  | `PB5` | 29 | `9`          | `A9`  | 12 | not wired | yes, with a jumper wire |
| 10 | `D10` | `PB6` | 30 | `10`         | `A10` | 13 | 8049 P1.4 | yes |
| 16 | `D16` | `PB2` | 10 | `16`, `MOSI` |       | 14 | 8049 P1.5 | yes |
| 14 | `D14` | `PB3` | 11 | `14`, `MISO` |       | 15 | 8049 P1.6 | yes |
| 15 | `D15` | `PB1` | 9  | `15`, `SCLK`, `SCK` |  | 16 | 8049 P1.7 | yes |
| 18 | `D18` | `PF7` | 36 | `A0`         | `A0`  | 17 | 8049 P2.4 | yes |
| 19 | `D19` | `PF6` | 37 | `A1`         | `A1`  | 18 | 8049 P2.5 | yes |
| 20 | `D20` | `PF5` | 38 | `A2`         | `A2`  | 19 | 8049 P2.6 | yes |
| 21 | `D21` | `PF4` | 39 | `A3`         | `A3`  | 20 | 8049 P2.7 | yes |
| 17 | `D17` | `PB0` | 8  | (RX LED)     |       | —  | the Pro Micro's RX LED | **no** |

Header pins 3, 4 and 23 are GND, 21 is VCC, 22 is RST and 24 is RAW. None
of these is a usable pin.

Accepted forms:
- `D4`, or `PRO MICRO 4` / `PM 4`, by Arduino number;
- `A6`, by analog name;
- `PD4`, by AVR port;
- `ATMEGA PIN 25`, by the ATmega32U4's own chip pin (TQFP-44, the dark grey
  boxes on the pinout picture);
- `TXO`, `RXI`, `MOSI`, `MISO`, `SCLK`, by silkscreen label;
- `PRO MICRO PIN 7` / `PM PIN 7`, by header position 1–24.

**Watch out:** the KiCad footprint and some pinout cards label the pads by
port without the `P` (`D4`, `D7`, `B4`, `C6`). In a `.kbish` file, `D<n>`
always means the **Arduino** pin. A port name must be written with its `P`:
`PD7` is Arduino D6, not D7. If a file uses bare port-style names such as
`B4`, `C6`, `E6` or `F7`, ask what was meant and don't guess.

A pin marked "not wired" is valid, but nothing on the board connects it to
the socket. Accept it, and mention in the report that it needs a jumper
wire (like the MAI's mux jumper).

## MCP23017 (header uses `mcpPin(GPxn)`)

| Name | Driver number (Adafruit library) | Chip pin (SSOP/SOIC/DIP-28) | 8049 socket |
|---|---|---|---|
| `GPA0` | 0  | 21 | P2.0 |
| `GPA1` | 1  | 22 | P2.1 |
| `GPA2` | 2  | 23 | P2.2 |
| `GPA3` | 3  | 24 | P2.3 |
| `GPA4` | 4  | 25 | P1.0 |
| `GPA5` | 5  | 26 | P1.1 |
| `GPA6` | 6  | 27 | P1.2 |
| `GPA7` | 7  | 28 | P1.3 |
| `GPB0` | 8  | 1  | DB.0 |
| `GPB1` | 9  | 2  | DB.1 |
| `GPB2` | 10 | 3  | DB.2 |
| `GPB3` | 11 | 4  | DB.3 |
| `GPB4` | 12 | 5  | DB.4 |
| `GPB5` | 13 | 6  | DB.5 |
| `GPB6` | 14 | 7  | DB.6 |
| `GPB7` | 15 | 8  | DB.7 |

Accepted forms:
- `GPA4` or `MCP GPA4`, by name;
- `MCP 4`, by driver number 0–15;
- `MCP PIN 25`, by chip pin.

Chip pins 9–20 are power, I2C, address, reset and interrupt pins, and
none of them is usable. Write `mcpPin(GPxn)` in the header whatever form
the `.kbish` used.

## 8049 socket (resolves to the pin on the controller that reaches it)

| Signal | Socket pin | Controller pin |
|---|---|---|
| `DB0`–`DB7` (also `DB.0`–`DB.7`) | 12–19 | MCP GPB0–GPB7 |
| `P1.0`–`P1.3` | 27–30 | MCP GPA4–GPA7 |
| `P1.4`–`P1.7` | 31–34 | D10, D16, D14, D15 |
| `P2.0`–`P2.3` | 21–24 | MCP GPA0–GPA3 |
| `P2.4`–`P2.7` | 35–38 | D18, D19, D20, D21 |
| `T1` | 39 | D4 |

Accepted forms:
- `P1.4` or `8049 P1.4`, by signal;
- `8049 PIN 31`, by socket pin.

Ranges work along a port, e.g. `P1.0..P1.7` and `DB0..DB7`. A range that
crosses from the MCP to the Pro Micro still expands pin by pin, so
`P1.0..P1.7` is GPA4–GPA7 and then D10, D16, D14, D15.

These socket pins aren't wired on the board and are an error to use:
- T0 (pin 1);
- XTAL1/2, RESET, SS, INT, EA, RD, PSEN, WR and ALE (pins 2–11);
- PROG (pin 25);
- the power pins (20, 26 and 40).

T0 in particular needs a jumper, which is why the MAI's mux output was
moved to GPA4.

## General controller board (`pcb_general/`)

This board has the same controller wiring, with a 34-pin header (J1) instead
of the 8049 socket. IO0-IO30 are net names on the schematic, not names a
`.kbish` file can use. Write the controller pin from this table.

| J1 pin | J1 signal | Write in the `.kbish` file |
|---|---|---|
| 3-10 | IO0-IO7 | `GPB0`-`GPB7` |
| 11-14 | IO8-IO11 | `GPA4`-`GPA7` |
| 15, 16, 17, 18 | IO12, IO13, IO14, IO15 | `PM 10`, `PM 16`, `PM 14`, `PM 15` |
| 19-22 | IO16-IO19 | `GPA0`-`GPA3` |
| 23-26 | IO20-IO23 | `PM 18`-`PM 21` |
| 28 | IO24 | `PM 4` |
| 29, 30 | IO25, IO26 | `PM 0`, `PM 1` |
| 31-34 | IO27-IO30 | `PM 6`-`PM 9` |

J1 pin 1 is +5V, and pins 2 and 27 are GND. Arduino pins 0, 1 and 6-9 are
wired to J1 here, so they need no jumper wire.

## Names a file can't use for its own lines

All the pin spellings above are reserved: `D4`, `A0`, `PD4`, `TX`, `RX`,
`SDA`, `SCL`, `MOSI`, `MISO`, `SCK`, `SCLK`, `GPA0`–`GPB7`, `DB0`–`DB7`,
`P1.0`–`P2.7` and `T1`. `Assign` can't give any of them to a line. Lines
named after 8049 signals should use `_` instead of `.`, e.g. `P1_0`.
