// GENERATED from adds.kbish by the kbish skill - do not edit.
// Change the .kbish file and convert it again instead.
#pragma once
#include <Arduino.h>
#include <HID-Project.h>
#include "kbd_config_types.h"

namespace cfg {
using namespace kbd;

// Keyboard "ADDS"
constexpr char NAME[] = "ADDS";

// ---- Options ----
// (default) Debounce 5 ms
constexpr uint8_t DEBOUNCE_MS = 5;
// (default) Settle 20 us
constexpr uint8_t SETTLE_US = 20;
// (default) I2C 400 kHz, MCP address 0x20
constexpr uint32_t I2C_CLOCK_HZ = 400000;
constexpr uint8_t MCP_ADDRESS = 0x20;
// Status LED D5
constexpr uint8_t STATUS_LED = pmPin(5);
// (default) NumLock navigation on
constexpr bool NUMLOCK_NAVIGATION = true;
// (default) HID output on
constexpr bool HID_OUTPUT = true;
// (default) Heartbeat off
constexpr bool HEARTBEAT = false;
// (derived) the keymap has CONSUMER_ keys
constexpr bool USES_CONSUMER = true;

// ---- Pin groups ----
constexpr uint8_t MUX_COUNT = 0;
constexpr MuxGroup MUXES[] = {{}};
constexpr uint8_t DECODER_COUNT = 0;
constexpr DecoderGroup DECODERS[] = {{}};

// ---- Scan ----
// Scan C0..C13 by R0..R7
constexpr uint8_t DRIVE_COUNT = 14;
constexpr Line DRIVE_LINES[DRIVE_COUNT] = {
    // Assign MCP GPA0..GPA7 to C0..C7
    /* C0  */ pinLine(mcpPin(GPA0)),
    /* C1  */ pinLine(mcpPin(GPA1)),
    /* C2  */ pinLine(mcpPin(GPA2)),
    /* C3  */ pinLine(mcpPin(GPA3)),
    /* C4  */ pinLine(mcpPin(GPA4)),
    /* C5  */ pinLine(mcpPin(GPA5)),
    /* C6  */ pinLine(mcpPin(GPA6)),
    /* C7  */ pinLine(mcpPin(GPA7)),
    // Assign D10, D16, D14, D15, D18, D19 to C8..C13
    /* C8  */ pinLine(pmPin(10)),
    /* C9  */ pinLine(pmPin(16)),
    /* C10 */ pinLine(pmPin(14)),
    /* C11 */ pinLine(pmPin(15)),
    /* C12 */ pinLine(pmPin(18)),
    /* C13 */ pinLine(pmPin(19)),
};
const char DRIVE_NAMES[DRIVE_COUNT][LABEL_LEN] PROGMEM = {
    "C0", "C1", "C2", "C3", "C4", "C5", "C6", "C7", "C8", "C9", "C10", "C11", "C12", "C13",
};

constexpr uint8_t READ_COUNT = 8;
constexpr Line READ_LINES[READ_COUNT] = {
    // Assign MCP GPB0..GPB7 to R0..R7
    /* R0 */ pinLine(mcpPin(GPB0)),
    /* R1 */ pinLine(mcpPin(GPB1)),
    /* R2 */ pinLine(mcpPin(GPB2)),
    /* R3 */ pinLine(mcpPin(GPB3)),
    /* R4 */ pinLine(mcpPin(GPB4)),
    /* R5 */ pinLine(mcpPin(GPB5)),
    /* R6 */ pinLine(mcpPin(GPB6)),
    /* R7 */ pinLine(mcpPin(GPB7)),
};
const char READ_NAMES[READ_COUNT][LABEL_LEN] PROGMEM = {
    "R0", "R1", "R2", "R3", "R4", "R5", "R6", "R7",
};

// ---- Direct keys ----
// Assign D4 to CTRLKEY
// Key LEFT_CTRL "CTRL" at CTRLKEY
constexpr uint8_t DIRECT_KEY_COUNT = 1;
constexpr DirectKey DIRECT_KEYS[] = {
    {pmPin(4), KEY_LEFT_CTRL},
};
const char DIRECT_KEY_NAMES[][LABEL_LEN] PROGMEM = {"CTRL"};
const char DIRECT_PIN_NAMES[][LABEL_LEN] PROGMEM = {"CTRLKEY"};

// ---- Lock LEDs ----
constexpr uint8_t LOCK_LED_COUNT = 0;
constexpr LockLed LOCK_LEDS[] = {{}};

// ---- Keymap [drive][read] ----
// The .kbish lists keys along the read lines (rows); transposed here:
// Row R0: F14 "SF1" F1 F2 F3 F4 F5 F6 F7 F8 F9 F10 F11 F12 -
// Row R1: F15 "SF2" ESC 1 2 3 4 5 6 7 8 9 0 MINUS -
// Row R2: F16 "SF3" TAB Q W E R T Y U I O P LEFT_BRACE -
// Row R3: NONE "FN" LEFT_ALT CAPS_LOCK A S D F G H J K L SEMICOLON -
// Row R4: INSERT RIGHT_BRACE - - KEYPAD_7 KEYPAD_8 KEYPAD_9 KEYPAD_SUBTRACT ENTER KEYPAD_4 KEYPAD_5 KEYPAD_6 KEYPAD_COMMA -
// Row R5: EQUAL "+" TILDE BACKSPACE - DOWN LEFT RIGHT UP BACKSLASH KEYPAD_1 KEYPAD_2 KEYPAD_3 KEYPAD_ENTER -
// Row R6: F13 PRINTSCREEN SCROLL_LOCK PAUSE CONSUMER_VOLUME_MUTE "MUTE" CONSUMER_VOLUME_UP "VOL+" CONSUMER_VOLUME_DOWN "VOL-" CONSUMER_CALCULATOR "CALC" SPACE - KEYPAD_0 KEYPAD_DOT QUOTE -
// Row R7: INSERT LEFT_SHIFT Z X C V B N M COMMA PERIOD SLASH RIGHT_SHIFT -
const uint16_t KEYMAP[DRIVE_COUNT][READ_COUNT] PROGMEM = {
    /* C0  */ {KEY_F14, KEY_F15, KEY_F16, 0, KEY_INSERT, KEY_EQUAL, KEY_F13, KEY_INSERT},
    /* C1  */ {KEY_F1, KEY_ESC, KEY_TAB, KEY_LEFT_ALT, KEY_RIGHT_BRACE, KEY_TILDE, KEY_PRINTSCREEN, KEY_LEFT_SHIFT},
    /* C2  */ {KEY_F2, KEY_1, KEY_Q, KEY_CAPS_LOCK, 0, KEY_BACKSPACE, KEY_SCROLL_LOCK, KEY_Z},
    /* C3  */ {KEY_F3, KEY_2, KEY_W, KEY_A, 0, 0, KEY_PAUSE, KEY_X},
    /* C4  */ {KEY_F4, KEY_3, KEY_E, KEY_S, KEYPAD_7, KEY_DOWN, CONSUMER | MEDIA_VOLUME_MUTE, KEY_C},
    /* C5  */ {KEY_F5, KEY_4, KEY_R, KEY_D, KEYPAD_8, KEY_LEFT, CONSUMER | MEDIA_VOLUME_UP, KEY_V},
    /* C6  */ {KEY_F6, KEY_5, KEY_T, KEY_F, KEYPAD_9, KEY_RIGHT, CONSUMER | MEDIA_VOLUME_DOWN, KEY_B},
    /* C7  */ {KEY_F7, KEY_6, KEY_Y, KEY_G, KEYPAD_SUBTRACT, KEY_UP, CONSUMER | CONSUMER_CALCULATOR, KEY_N},
    /* C8  */ {KEY_F8, KEY_7, KEY_U, KEY_H, KEY_ENTER, KEY_BACKSLASH, KEY_SPACE, KEY_M},
    /* C9  */ {KEY_F9, KEY_8, KEY_I, KEY_J, KEYPAD_4, KEYPAD_1, 0, KEY_COMMA},
    /* C10 */ {KEY_F10, KEY_9, KEY_O, KEY_K, KEYPAD_5, KEYPAD_2, KEYPAD_0, KEY_PERIOD},
    /* C11 */ {KEY_F11, KEY_0, KEY_P, KEY_L, KEYPAD_6, KEYPAD_3, KEYPAD_DOT, KEY_SLASH},
    /* C12 */ {KEY_F12, KEY_MINUS, KEY_LEFT_BRACE, KEY_SEMICOLON, KEYPAD_COMMA, KEYPAD_ENTER, KEY_QUOTE, KEY_RIGHT_SHIFT},
    /* C13 */ {0, 0, 0, 0, 0, 0, 0, 0},
};

const char KEY_NAMES[DRIVE_COUNT][READ_COUNT][LABEL_LEN] PROGMEM = {
    /* C0  */ {"SF1", "SF2", "SF3", "FN", "INSERT", "+", "F13", "INSERT"},
    /* C1  */ {"F1", "ESC", "TAB", "LALT", "RBRACE", "TILDE", "PRINTSCREEN", "LSHIFT"},
    /* C2  */ {"F2", "1", "Q", "CAPS_LOCK", "", "BACKSPACE", "SCROLL_LOCK", "Z"},
    /* C3  */ {"F3", "2", "W", "A", "", "", "PAUSE", "X"},
    /* C4  */ {"F4", "3", "E", "S", "PAD7", "DOWN", "MUTE", "C"},
    /* C5  */ {"F5", "4", "R", "D", "PAD8", "LEFT", "VOL+", "V"},
    /* C6  */ {"F6", "5", "T", "F", "PAD9", "RIGHT", "VOL-", "B"},
    /* C7  */ {"F7", "6", "Y", "G", "PADSUBTRACT", "UP", "CALC", "N"},
    /* C8  */ {"F8", "7", "U", "H", "ENTER", "BACKSLASH", "SPACE", "M"},
    /* C9  */ {"F9", "8", "I", "J", "PAD4", "PAD1", "", "COMMA"},
    /* C10 */ {"F10", "9", "O", "K", "PAD5", "PAD2", "PAD0", "PERIOD"},
    /* C11 */ {"F11", "0", "P", "L", "PAD6", "PAD3", "PADDOT", "SLASH"},
    /* C12 */ {"F12", "MINUS", "LBRACE", "SEMICOLON", "PADCOMMA", "PADENTER", "QUOTE", "RSHIFT"},
    /* C13 */ {"", "", "", "", "", "", "", ""},
};

} // namespace cfg

#include "kbd_config_checks.h"
