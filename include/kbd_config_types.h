// The schema a generated keyboards/<name>/keyboard_config.h fills in.
//
// The generated header is written by the kbd-config skill from a .kbd file
// (written in Kbish, the keyboard configuration language).
// The header defines everything in namespace cfg using the types below, then
// includes kbd_config_checks.h, which rejects a bad configuration at
// compile time.
#pragma once
#include <stdint.h>
#include "mcp23x17_pins.h"

namespace kbd {

// ---- Pins ----------------------------------------------------------------
// A pin is one byte. Bit 7 set: an MCP23017 pin (GPA0..GPB7 = 0..15).
// Bit 7 clear: a Pro Micro Arduino pin number (D4 = 4).
constexpr uint8_t MCP_PIN_FLAG = 0x80;
constexpr uint8_t NO_PIN = 0xFF;

constexpr uint8_t mcpPin(uint8_t gp) { return MCP_PIN_FLAG | gp; }
constexpr uint8_t pmPin(uint8_t d) { return d; }
constexpr bool isMcp(uint8_t pin) { return pin != NO_PIN && (pin & MCP_PIN_FLAG); }
constexpr uint8_t pinNumber(uint8_t pin) { return pin & 0x7F; }

// ---- Pin groups ----------------------------------------------------------
// Select lines carry a binary channel number, bit 0 first.
constexpr uint8_t MAX_GROUP_BITS = 4;

// A data selector such as the 74HC151: the select lines pick one input,
// which is read on the data pin. activeHigh: a pressed key reads HIGH
// there (true for the '151's inverted W output).
struct MuxGroup {
    uint8_t select[MAX_GROUP_BITS];
    uint8_t bits;
    uint8_t data;
    bool activeHigh;
};

// A decoder such as the 74HC154 or a BCD-to-decimal chip: the select lines
// pick one output, which the chip drives to its active level.
struct DecoderGroup {
    uint8_t select[MAX_GROUP_BITS];
    uint8_t bits;
};

// ---- Matrix lines --------------------------------------------------------
enum LineKind : uint8_t {
    LINE_PIN,     // a single pin. Driven: pulled low. Read: see activeHigh.
    LINE_MUX_CH,  // read only: channel `index` of mux `group`
    LINE_DEC_OUT, // drive only: output `index` of decoder `group`
};

struct Line {
    LineKind kind;
    uint8_t pinOrGroup;  // the pin for LINE_PIN, else the group's index
    uint8_t index;       // channel or output number; 0 for LINE_PIN
    bool activeHigh;     // read LINE_PIN only: pressed reads HIGH
};

constexpr Line pinLine(uint8_t pin, bool activeHigh = false) { return {LINE_PIN, pin, 0, activeHigh}; }
constexpr Line muxLine(uint8_t group, uint8_t channel) { return {LINE_MUX_CH, group, channel, false}; }
constexpr Line decLine(uint8_t group, uint8_t output) { return {LINE_DEC_OUT, group, output, false}; }

// ---- Keys ----------------------------------------------------------------
// A key code is a HID-Project KeyboardKeycode, or CONSUMER | ConsumerKeycode.
// 0 means no key (a "-" in the .kbd file, or a key with a label only).
constexpr uint16_t CONSUMER = 0x8000;

// A switch wired straight from a pin to ground, outside the matrix.
struct DirectKey {
    uint8_t pin;
    uint16_t code;
};

// Labels in the serial log: up to 11 characters.
constexpr uint8_t LABEL_LEN = 12;

// ---- Lock LEDs -----------------------------------------------------------
// Shows a lock state the PC reports (LED_NUM_LOCK, LED_CAPS_LOCK,
// LED_SCROLL_LOCK from HID-Project). With a latch clock, the level is put on
// the data pin, the clock is pulsed HIGH to latch it, and the data pin goes
// back to being an input, so the pin may also be a matrix line.
struct LockLed {
    uint8_t ledBit;
    uint8_t pin;
    bool activeHigh;     // LED lit when the pin (or latch output) is HIGH
    uint8_t latchClock;  // NO_PIN when the pin drives the LED directly
};

} // namespace kbd
