// GENERATED from televideo.kbish by the kbish skill - do not edit.
// Change the .kbish file and convert it again instead.
#pragma once
#include <Arduino.h>
#include <HID-Project.h>
#include "kbd_config_types.h"

namespace cfg {
using namespace kbd;

// Keyboard "TeleVideo"
constexpr char NAME[] = "TeleVideo";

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
// (derived) no CONSUMER_ keys in the keymap
constexpr bool USES_CONSUMER = false;

// ---- Pin groups ----
constexpr uint8_t MUX_COUNT = 0;
constexpr MuxGroup MUXES[] = {{}};
constexpr uint8_t DECODER_COUNT = 0;
constexpr DecoderGroup DECODERS[] = {{}};

// ---- Scan ----
// Scan C0..C14 by R0..R8
constexpr uint8_t DRIVE_COUNT = 15;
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
    // Assign D10, D16, D14, D15, D18, D19, D20 to C8..C14
    /* C8  */ pinLine(pmPin(10)),
    /* C9  */ pinLine(pmPin(16)),
    /* C10 */ pinLine(pmPin(14)),
    /* C11 */ pinLine(pmPin(15)),
    /* C12 */ pinLine(pmPin(18)),
    /* C13 */ pinLine(pmPin(19)),
    /* C14 */ pinLine(pmPin(20)),
};
const char DRIVE_NAMES[DRIVE_COUNT][LABEL_LEN] PROGMEM = {
    "C0", "C1", "C2", "C3", "C4", "C5", "C6", "C7", "C8", "C9", "C10", "C11", "C12", "C13", "C14",
};

constexpr uint8_t READ_COUNT = 9;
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
    // Assign D4 to R8
    /* R8 */ pinLine(pmPin(4)),
};
const char READ_NAMES[READ_COUNT][LABEL_LEN] PROGMEM = {
    "R0", "R1", "R2", "R3", "R4", "R5", "R6", "R7", "R8",
};

// ---- Direct keys ----
constexpr uint8_t DIRECT_KEY_COUNT = 0;
constexpr DirectKey DIRECT_KEYS[] = {{}};
const char DIRECT_KEY_NAMES[][LABEL_LEN] PROGMEM = {""};
const char DIRECT_PIN_NAMES[][LABEL_LEN] PROGMEM = {""};

// ---- Lock LEDs ----
// Caps Lock LED on MCP GPB1 active low latched by D21
constexpr uint8_t LOCK_LED_COUNT = 1;
constexpr LockLed LOCK_LEDS[] = {
    {LED_CAPS_LOCK, mcpPin(GPB1), false, pmPin(21)},
};

// ---- Keymap [drive][read] ----
// The .kbish lists keys along the read lines (rows); transposed here:
// Row R0: - - - - - SPACE - - - - LEFT_ARROW DOWN_ARROW RIGHT_ARROW PAD_00 KEYPAD_0
// Row R1: - - KEYPAD_3 KEYPAD_5 KEYPAD_6 KEYPAD_2 KEYPAD_8 KEYPAD_9 KEYPAD_7 KEYPAD_TAB - - - - BACKSPACE
// Row R2: - - KEYPAD_ENTER KEYPAD_SUBTRACT KEYPAD_COMMA KEYPAD_DOT - - - - - - - - F16
// Row R3: F1 F2 F3 F4 F5 F6 F7 F8 F9 F10 F11 F12 F13 F14 F15
// Row R4: ESC 1 2 3 4 5 6 7 8 9 0 MINUS EQUAL TILDE BACKSLASH
// Row R5: TAB Q W E R T Y U I O P LEFT_BRACE RIGHT_BRACE ENTER -
// Row R6: CAPS_LOCK A S D F G H J K L SEMICOLON QUOTE - - KEYPAD_4
// Row R7: - Z X C V B N M COMMA PERIOD SLASH UP_ARROW - KEYPAD_CLEAR_ENTRY "PADCLR" KEYPAD_1
// Row R8: - - - - NONE "FN" LEFT_CTRL RIGHT_SHIFT LEFT_SHIFT - - - - - - -
const uint16_t KEYMAP[DRIVE_COUNT][READ_COUNT] PROGMEM = {
    /* C0  */ {0, 0, 0, KEY_F1, KEY_ESC, KEY_TAB, KEY_CAPS_LOCK, 0, 0},
    /* C1  */ {0, 0, 0, KEY_F2, KEY_1, KEY_Q, KEY_A, KEY_Z, 0},
    /* C2  */ {0, KEYPAD_3, KEYPAD_ENTER, KEY_F3, KEY_2, KEY_W, KEY_S, KEY_X, 0},
    /* C3  */ {0, KEYPAD_5, KEYPAD_SUBTRACT, KEY_F4, KEY_3, KEY_E, KEY_D, KEY_C, 0},
    /* C4  */ {0, KEYPAD_6, KEYPAD_COMMA, KEY_F5, KEY_4, KEY_R, KEY_F, KEY_V, 0},
    /* C5  */ {KEY_SPACE, KEYPAD_2, KEYPAD_DOT, KEY_F6, KEY_5, KEY_T, KEY_G, KEY_B, KEY_LEFT_CTRL},
    /* C6  */ {0, KEYPAD_8, 0, KEY_F7, KEY_6, KEY_Y, KEY_H, KEY_N, KEY_RIGHT_SHIFT},
    /* C7  */ {0, KEYPAD_9, 0, KEY_F8, KEY_7, KEY_U, KEY_J, KEY_M, KEY_LEFT_SHIFT},
    /* C8  */ {0, KEYPAD_7, 0, KEY_F9, KEY_8, KEY_I, KEY_K, KEY_COMMA, 0},
    /* C9  */ {0, KEYPAD_TAB, 0, KEY_F10, KEY_9, KEY_O, KEY_L, KEY_PERIOD, 0},
    /* C10 */ {KEY_LEFT_ARROW, 0, 0, KEY_F11, KEY_0, KEY_P, KEY_SEMICOLON, KEY_SLASH, 0},
    /* C11 */ {KEY_DOWN_ARROW, 0, 0, KEY_F12, KEY_MINUS, KEY_LEFT_BRACE, KEY_QUOTE, KEY_UP_ARROW, 0},
    /* C12 */ {KEY_RIGHT_ARROW, 0, 0, KEY_F13, KEY_EQUAL, KEY_RIGHT_BRACE, 0, 0, 0},
    /* C13 */ {KEY_PAD_00, 0, 0, KEY_F14, KEY_TILDE, KEY_ENTER, 0, KEYPAD_CLEAR_ENTRY, 0},
    /* C14 */ {KEYPAD_0, KEY_BACKSPACE, KEY_F16, KEY_F15, KEY_BACKSLASH, 0, KEYPAD_4, KEYPAD_1, 0},
};

const char KEY_NAMES[DRIVE_COUNT][READ_COUNT][LABEL_LEN] PROGMEM = {
    /* C0  */ {"", "", "", "F1", "ESC", "TAB", "CAPS_LOCK", "", ""},
    /* C1  */ {"", "", "", "F2", "1", "Q", "A", "Z", ""},
    /* C2  */ {"", "PAD3", "PADENTER", "F3", "2", "W", "S", "X", ""},
    /* C3  */ {"", "PAD5", "PADSUBTRACT", "F4", "3", "E", "D", "C", ""},
    /* C4  */ {"", "PAD6", "PADCOMMA", "F5", "4", "R", "F", "V", "FN"},
    /* C5  */ {"SPACE", "PAD2", "PADDOT", "F6", "5", "T", "G", "B", "LCTRL"},
    /* C6  */ {"", "PAD8", "", "F7", "6", "Y", "H", "N", "RSHIFT"},
    /* C7  */ {"", "PAD9", "", "F8", "7", "U", "J", "M", "LSHIFT"},
    /* C8  */ {"", "PAD7", "", "F9", "8", "I", "K", "COMMA", ""},
    /* C9  */ {"", "PADTAB", "", "F10", "9", "O", "L", "PERIOD", ""},
    /* C10 */ {"LARROW", "", "", "F11", "0", "P", "SEMICOLON", "SLASH", ""},
    /* C11 */ {"DOWN_ARROW", "", "", "F12", "MINUS", "LBRACE", "QUOTE", "UP_ARROW", ""},
    /* C12 */ {"RARROW", "", "", "F13", "EQUAL", "RBRACE", "", "", ""},
    /* C13 */ {"PAD_00", "", "", "F14", "TILDE", "ENTER", "", "PADCLR", ""},
    /* C14 */ {"PAD0", "BACKSPACE", "F16", "F15", "BACKSLASH", "", "PAD4", "PAD1", ""},
};

} // namespace cfg

#include "kbd_config_checks.h"
