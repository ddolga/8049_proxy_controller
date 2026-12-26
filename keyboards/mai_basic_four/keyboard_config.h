// GENERATED from mai_basic_four.kbd by the kbd-config skill - do not edit.
// Change the .kbd file and convert it again instead.
#pragma once
#include <Arduino.h>
#include <HID-Project.h>
#include "kbd_config_types.h"

namespace cfg {
using namespace kbd;

// Keyboard "MAI Basic Four"
constexpr char NAME[] = "MAI Basic Four";

// ---- Options ----
// Debounce 5 ms
constexpr uint8_t DEBOUNCE_MS = 5;
// (default) Settle 20 us
constexpr uint8_t SETTLE_US = 20;
// (default) I2C 400 kHz, MCP address 0x20
constexpr uint32_t I2C_CLOCK_HZ = 400000;
constexpr uint8_t MCP_ADDRESS = 0x20;
// Status LED D5
constexpr uint8_t STATUS_LED = pmPin(5);
// NumLock navigation on
constexpr bool NUMLOCK_NAVIGATION = true;
// (default) HID output on
constexpr bool HID_OUTPUT = true;
// (default) Heartbeat off
constexpr bool HEARTBEAT = false;
// (derived) no CONSUMER_ keys in the keymap
constexpr bool USES_CONSUMER = false;

// ---- Pin groups ----
// Mux COLMUX selects with MCP GPA0, GPA1, GPA2 and reads MCP GPA4 active high
constexpr uint8_t MUX_COUNT = 1;
constexpr MuxGroup MUXES[] = {
    /* 0 COLMUX */ {{mcpPin(GPA0), mcpPin(GPA1), mcpPin(GPA2)}, 3, mcpPin(GPA4), true},
};
constexpr uint8_t DECODER_COUNT = 0;
constexpr DecoderGroup DECODERS[] = {{}};

// ---- Scan ----
// Scan R0..R12 by C0..C7
constexpr uint8_t DRIVE_COUNT = 13;
constexpr Line DRIVE_LINES[DRIVE_COUNT] = {
    // Assign MCP GPB0..GPB5 to R0..R5
    /* R0  */ pinLine(mcpPin(GPB0)),
    /* R1  */ pinLine(mcpPin(GPB1)),
    /* R2  */ pinLine(mcpPin(GPB2)),
    /* R3  */ pinLine(mcpPin(GPB3)),
    /* R4  */ pinLine(mcpPin(GPB4)),
    /* R5  */ pinLine(mcpPin(GPB5)),
    // Assign MCP GPA3 to R6
    /* R6  */ pinLine(mcpPin(GPA3)),
    // Assign D21, D18, D19, D20 to R7..R10
    /* R7  */ pinLine(pmPin(21)),
    /* R8  */ pinLine(pmPin(18)),
    /* R9  */ pinLine(pmPin(19)),
    /* R10 */ pinLine(pmPin(20)),
    // Assign MCP GPB7, GPB6 to R11, R12
    /* R11 */ pinLine(mcpPin(GPB7)),
    /* R12 */ pinLine(mcpPin(GPB6)),
};
const char DRIVE_NAMES[DRIVE_COUNT][LABEL_LEN] PROGMEM = {
    "R0", "R1", "R2", "R3", "R4", "R5", "R6", "R7", "R8", "R9", "R10", "R11", "R12",
};

constexpr uint8_t READ_COUNT = 8;
constexpr Line READ_LINES[READ_COUNT] = {
    // Assign COLMUX channels 3, 2, 1, 0, 7, 6, 5, 4 to C0..C7
    /* C0 */ muxLine(0, 3),
    /* C1 */ muxLine(0, 2),
    /* C2 */ muxLine(0, 1),
    /* C3 */ muxLine(0, 0),
    /* C4 */ muxLine(0, 7),
    /* C5 */ muxLine(0, 6),
    /* C6 */ muxLine(0, 5),
    /* C7 */ muxLine(0, 4),
};
const char READ_NAMES[READ_COUNT][LABEL_LEN] PROGMEM = {
    "C0", "C1", "C2", "C3", "C4", "C5", "C6", "C7",
};

// ---- Direct keys ----
constexpr uint8_t DIRECT_KEY_COUNT = 0;
constexpr DirectKey DIRECT_KEYS[] = {{}};
const char DIRECT_KEY_NAMES[][LABEL_LEN] PROGMEM = {""};
const char DIRECT_PIN_NAMES[][LABEL_LEN] PROGMEM = {""};

// ---- Lock LEDs ----
constexpr uint8_t LOCK_LED_COUNT = 0;
constexpr LockLed LOCK_LEDS[] = {{}};

// ---- Keymap [drive][read] ----
const uint16_t KEYMAP[DRIVE_COUNT][READ_COUNT] PROGMEM = {
    // Row R0:  F1 F2 F3 F4 F5 F6 F7 F8
    /* R0  */ {KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7, KEY_F8},
    // Row R1:  TILDE 1 2 3 4 5 6 7
    /* R1  */ {KEY_TILDE, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7},
    // Row R2:  TAB Q W E R T Y U
    /* R2  */ {KEY_TAB, KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T, KEY_Y, KEY_U},
    // Row R3:  CAPS_LOCK A S D F G H J
    /* R3  */ {KEY_CAPS_LOCK, KEY_A, KEY_S, KEY_D, KEY_F, KEY_G, KEY_H, KEY_J},
    // Row R4:  LEFT_SHIFT Z X C V B N M
    /* R4  */ {KEY_LEFT_SHIFT, KEY_Z, KEY_X, KEY_C, KEY_V, KEY_B, KEY_N, KEY_M},
    // Row R5:  LEFT_CTRL LEFT_ALT "FUNCT" SPACE KEYPAD_ENTER KEYPAD_DOT KEYPAD_0 - -
    /* R5  */ {KEY_LEFT_CTRL, KEY_LEFT_ALT, KEY_SPACE, KEYPAD_ENTER, KEYPAD_DOT, KEYPAD_0, 0, 0},
    // Row R6:  - ESC F14 F13 F12 F11 F10 F9
    /* R6  */ {0, KEY_ESC, KEY_F14, KEY_F13, KEY_F12, KEY_F11, KEY_F10, KEY_F9},
    // Row R7:  - BACKSPACE BACKSLASH EQUAL MINUS 0 9 8
    /* R7  */ {0, KEY_BACKSPACE, KEY_BACKSLASH, KEY_EQUAL, KEY_MINUS, KEY_0, KEY_9, KEY_8},
    // Row R8:  - DELETE RIGHT_BRACE LEFT_BRACE P - O I
    /* R8  */ {0, KEY_DELETE, KEY_RIGHT_BRACE, KEY_LEFT_BRACE, KEY_P, 0, KEY_O, KEY_I},
    // Row R9:  - - ENTER "RETURN" QUOTE SEMICOLON - L K
    /* R9  */ {0, 0, KEY_ENTER, KEY_QUOTE, KEY_SEMICOLON, 0, KEY_L, KEY_K},
    // Row R10: - LEFT_GUI "ANY" - RIGHT_SHIFT SLASH PERIOD - COMMA
    /* R10 */ {0, KEY_LEFT_GUI, 0, KEY_RIGHT_SHIFT, KEY_SLASH, KEY_PERIOD, 0, KEY_COMMA},
    // Row R11: KEYPAD_SUBTRACT END KEYPAD_9 HOME KEYPAD_8 PRINTSCREEN KEYPAD_7 NUM_LOCK
    /* R11 */ {KEYPAD_SUBTRACT, KEY_END, KEYPAD_9, KEY_HOME, KEYPAD_8, KEY_PRINTSCREEN, KEYPAD_7, KEY_NUM_LOCK},
    // Row R12: KEYPAD_ADD "PAD," KEYPAD_3 KEYPAD_6 KEYPAD_5 KEYPAD_2 KEYPAD_1 KEYPAD_4 -
    /* R12 */ {KEYPAD_ADD, KEYPAD_3, KEYPAD_6, KEYPAD_5, KEYPAD_2, KEYPAD_1, KEYPAD_4, 0},
};

const char KEY_NAMES[DRIVE_COUNT][READ_COUNT][LABEL_LEN] PROGMEM = {
    /* R0  */ {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8"},
    /* R1  */ {"TILDE", "1", "2", "3", "4", "5", "6", "7"},
    /* R2  */ {"TAB", "Q", "W", "E", "R", "T", "Y", "U"},
    /* R3  */ {"CAPS_LOCK", "A", "S", "D", "F", "G", "H", "J"},
    /* R4  */ {"LSHIFT", "Z", "X", "C", "V", "B", "N", "M"},
    /* R5  */ {"LCTRL", "FUNCT", "SPACE", "PADENTER", "PADDOT", "PAD0", "", ""},
    /* R6  */ {"", "ESC", "F14", "F13", "F12", "F11", "F10", "F9"},
    /* R7  */ {"", "BACKSPACE", "BACKSLASH", "EQUAL", "MINUS", "0", "9", "8"},
    /* R8  */ {"", "DELETE", "RBRACE", "LBRACE", "P", "", "O", "I"},
    /* R9  */ {"", "", "RETURN", "QUOTE", "SEMICOLON", "", "L", "K"},
    /* R10 */ {"", "ANY", "", "RSHIFT", "SLASH", "PERIOD", "", "COMMA"},
    /* R11 */ {"PADSUBTRACT", "END", "PAD9", "HOME", "PAD8", "PRINTSCREEN", "PAD7", "NUM_LOCK"},
    /* R12 */ {"PAD,", "PAD3", "PAD6", "PAD5", "PAD2", "PAD1", "PAD4", ""},
};

} // namespace cfg

#include "kbd_config_checks.h"
