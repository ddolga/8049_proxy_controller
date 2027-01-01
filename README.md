<p align="center"><img src="docs/kbish_logo.svg" alt="Kbish" width="360"></p>

# 8049 proxy controller

Turns a vintage terminal keyboard built around an Intel 8049 microcontroller
into a USB keyboard. The controller board plugs into the keyboard's 8049
socket in place of the original chip, scans the key matrix the way the 8049
did, and sends the key presses to the PC over USB.

## How it works

The [proxy board](#hardware) reaches the 8049's port, data bus and T1 pins on
the socket. The firmware activates the matrix lines one at a time, reads the
others, debounces the result and sends USB HID key codes.

The firmware in `src/` is the same for every keyboard. What differs (pins,
matrix scan, keymap, options) is described in one file per keyboard, written
in a small configuration language called **Kbish**:

```
keyboards/<name>/<name>.kbish             you write this, in Kbish
        |
        |  Claude Code, kbish skill
        v
keyboards/<name>/keyboard_config.h        generated, do not edit
        |
        |  pio run -e <name>
        v
firmware for that keyboard
```

The generated headers are committed, so you only need Claude to add a
keyboard or change a `.kbish` file. Building and flashing need only PlatformIO.

## Hardware

The proxy board has two main parts:

- **Processor:** a SparkFun Pro Micro module, with an ATmega32U4 at 5 V and
  16 MHz. It has native USB, so it appears to the PC as a keyboard.
- **Port expander:** a Microchip MCP23017, which adds 16 I/O pins over I2C
  (address 0x20).

Between them they cover all 24 data pins of the 8049 (the data bus, port 1 and
port 2), plus the T1 test input:

| 8049 signal | Socket pins | Connected to |
|---|---|---|
| DB.0-DB.7 | 12-19 | MCP23017 GPB0-GPB7 |
| P1.0-P1.3 | 27-30 | MCP23017 GPA4-GPA7 |
| P1.4-P1.7 | 31-34 | Pro Micro D10, D16, D14, D15 |
| P2.0-P2.3 | 21-24 | MCP23017 GPA0-GPA3 |
| P2.4-P2.7 | 35-38 | Pro Micro D18, D19, D20, D21 |
| T1 | 39 | Pro Micro D4 |

The board also connects +5 V (pins 26 and 40) and ground (pin 20). The other
8049 pins are not wired: T0, INT, RESET, the crystal pins and the bus control
signals. A keyboard that uses one of them, usually T0, needs a jumper wire to a
free pin. The board has a status LED on D5.

### Getting a board

The KiCad project is in [`pcb/`](pcb/). Open
`pcb/8049_proxy_controller.kicad_pro` to view or change the board, or to export
the files a PCB manufacturer needs. The exports already in `pcb/production/`
and `pcb/pcbway_production/` are from an earlier revision and don't match the
current layout, so don't order from them.

### General controller board

[`pcb_general/`](pcb_general/) is a second board with the same Pro Micro and
MCP23017 circuit, for keyboards that don't have an 8049 socket. A 34-pin (2x17)
box header brings out every free controller pin, and a keyboard leaves the ones
it doesn't need unwired. The firmware is the same for both boards.

The board is 101 x 36 mm, with four M3 mounting holes on a 93.5 x 29 mm
rectangle. **The layout is an autorouted draft that hasn't been built or tested
yet.**

J1 takes either a vertical or a right-angle 2x17 box header without latches.
Both use the same holes and pin numbers. With the right-angle one, the cable
leaves through the bottom edge of the board.

| J1 pins | Signal | Connected to |
|---|---|---|
| 1 | +5 V | Pro Micro VCC |
| 2, 27 | GND | |
| 3-10 | IO0-IO7 | MCP23017 GPB0-GPB7 |
| 11-14 | IO8-IO11 | MCP23017 GPA4-GPA7 |
| 15-18 | IO12-IO15 | Pro Micro (Arduino) 10, 16, 14, 15 |
| 19-22 | IO16-IO19 | MCP23017 GPA0-GPA3 |
| 23-26 | IO20-IO23 | Pro Micro (Arduino) 18, 19, 20, 21 |
| 28-34 | IO24-IO30 | Pro Micro (Arduino) 4, 0, 1, 6, 7, 8, 9 |

IO0-IO30 are only the net names on the board. A `.kbish` file names the
controller pin instead, as listed in the
[pin reference](.claude/skills/kbish/pins.md).

RN1 is an optional pull-down network on IO0-IO7. Leave it out unless a keyboard
drives those lines high and lets them float when idle.

## Keyboards

| Keyboard | Environment | Status |
|---|---|---|
| MAI Basic Four | `mai_basic_four` | Tested on the keyboard |
| TeleVideo | `televideo` | Tested on the keyboard; some special keys not mapped yet |
| ADDS | `adds` | Tested on the keyboard |
| Data General | `data_general` | Builds, not tested on the keyboard |

## Build and flash

Install [PlatformIO](https://platformio.org/), then name the keyboard's
environment with `-e`:

```
pio run -e televideo              # build
pio run -e televideo -t upload    # build and flash
pio device monitor -b 9600        # watch the serial log
```

The environment selects the header. Each one in `platformio.ini` adds its
keyboard's folder to the include path, so `#include "keyboard_config.h"` finds
the right file:

```ini
[env:televideo]
build_flags = ${env.build_flags} -I keyboards/televideo
```

Without `-e`, PlatformIO builds the default, `mai_basic_four`.

## Kbish

A `.kbish` file reads much like a description of the wiring. This is a
shortened example:

```
Keyboard "Example"

Assign MCP GPA0..GPA3 to C0..C3      # columns, driven low one at a time
Assign MCP GPB0..GPB1 to R0..R1      # rows, read
Scan C0..C3 by R0..R1

Row R0: ESC 1 2 3
Row R1: TAB Q W -                    # "-" means no key here

HID output off                       # log keys to serial only, for bring-up
```

The full language reference is in the skill Claude uses to convert the files:

- [`.claude/skills/kbish/SKILL.md`](.claude/skills/kbish/SKILL.md):
  the statements, key names, checks and header layout
- [`.claude/skills/kbish/pins.md`](.claude/skills/kbish/pins.md):
  every way to name a pin, and where each 8049 signal goes

The files in `keyboards/` are complete examples.

## Generating the header with Claude

Open [Claude Code](https://claude.com/claude-code) in the root of this
repository, where it finds the skill by itself. Ask in plain words:

> Convert keyboards/televideo/televideo.kbish

or call the skill directly:

```
/kbish keyboards/televideo/televideo.kbish
```

Claude checks the file and reports any problems by line number. If it is
correct, Claude writes `keyboard_config.h`, adds the environment to
`platformio.ini` if it is missing, and runs the build. The build repeats the
main pin and scan checks at compile time (`include/kbd_config_checks.h`).

## Adding a keyboard

1. Create `keyboards/<name>/<name>.kbish`, with `<name>` in lower case and `_`
   between words. Start from the most similar existing keyboard.
2. Put `HID output off` in it for the first run, so that a wrong keymap
   doesn't type into your PC.
3. Ask Claude to convert it, as above.
4. Flash it, open the serial monitor and press every key. Fix the `.kbish` file
   and convert it again until the log is right.
5. Remove `HID output off`, convert and flash once more.

## Repository layout

| Path | Contents |
|---|---|
| `src/` | The general firmware |
| `include/` | The configuration types and compile-time checks |
| `keyboards/` | One folder per keyboard: the `.kbish` file and its generated header |
| `.claude/skills/kbish/` | The Kbish reference and conversion skill |
| `pcb/` | The KiCad project for the 8049 proxy board |
| `pcb_general/` | The KiCad project for the general 34-pin board |
| `docs/` | The Kbish logo and the Pro Micro pinout |
