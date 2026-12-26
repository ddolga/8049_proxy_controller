// GENERATED from data_general.kbish by the kbish skill - do not edit.
// Change the .kbish file and convert it again instead.
#pragma once
#include <Arduino.h>
#include <HID-Project.h>
#include "kbd_config_types.h"

namespace cfg {
using namespace kbd;

// Keyboard "Data General"
constexpr char NAME[] = "Data General";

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
// Decoder COLDEC selects with MCP GPA0..GPA3
constexpr uint8_t DECODER_COUNT = 1;
constexpr DecoderGroup DECODERS[] = {
    /* 0 COLDEC */ {{mcpPin(GPA0), mcpPin(GPA1), mcpPin(GPA2), mcpPin(GPA3)}, 4},
};

// ---- Scan ----
// Scan C0..C15 by R0..R6
constexpr uint8_t DRIVE_COUNT = 16;
constexpr Line DRIVE_LINES[DRIVE_COUNT] = {
    // Assign COLDEC outputs 0..15 to C0..C15
    /* C0  */ decLine(0, 0),
    /* C1  */ decLine(0, 1),
    /* C2  */ decLine(0, 2),
    /* C3  */ decLine(0, 3),
    /* C4  */ decLine(0, 4),
    /* C5  */ decLine(0, 5),
    /* C6  */ decLine(0, 6),
    /* C7  */ decLine(0, 7),
    /* C8  */ decLine(0, 8),
    /* C9  */ decLine(0, 9),
    /* C10 */ decLine(0, 10),
    /* C11 */ decLine(0, 11),
    /* C12 */ decLine(0, 12),
    /* C13 */ decLine(0, 13),
    /* C14 */ decLine(0, 14),
    /* C15 */ decLine(0, 15),
};
const char DRIVE_NAMES[DRIVE_COUNT][LABEL_LEN] PROGMEM = {
    "C0", "C1", "C2", "C3", "C4", "C5", "C6", "C7", "C8", "C9", "C10", "C11", "C12", "C13", "C14", "C15",
};

// Read R0..R6 active high
constexpr uint8_t READ_COUNT = 7;
constexpr Line READ_LINES[READ_COUNT] = {
    // Assign MCP GPB0..GPB6 to R0..R6
    /* R0 */ pinLine(mcpPin(GPB0), true),
    /* R1 */ pinLine(mcpPin(GPB1), true),
    /* R2 */ pinLine(mcpPin(GPB2), true),
    /* R3 */ pinLine(mcpPin(GPB3), true),
    /* R4 */ pinLine(mcpPin(GPB4), true),
    /* R5 */ pinLine(mcpPin(GPB5), true),
    /* R6 */ pinLine(mcpPin(GPB6), true),
};
const char READ_NAMES[READ_COUNT][LABEL_LEN] PROGMEM = {
    "R0", "R1", "R2", "R3", "R4", "R5", "R6",
};

// ---- Direct keys ----
// Assign D8 to CTRLKEY
// Key LEFT_CTRL "CTRL" at CTRLKEY
constexpr uint8_t DIRECT_KEY_COUNT = 1;
constexpr DirectKey DIRECT_KEYS[] = {
    {pmPin(8), KEY_LEFT_CTRL},
};
const char DIRECT_KEY_NAMES[][LABEL_LEN] PROGMEM = {"CTRL"};
const char DIRECT_PIN_NAMES[][LABEL_LEN] PROGMEM = {"CTRLKEY"};

// ---- Lock LEDs ----
constexpr uint8_t LOCK_LED_COUNT = 0;
constexpr LockLed LOCK_LEDS[] = {{}};

// ---- Keymap [drive][read] ----
// The .kbish lists keys along the read lines (rows); transposed here:
// Row R0: - - - 1 8 BACKSPACE KEYPAD_SUBTRACT Y - KEYPAD_6 G - KEYPAD_2 V RIGHT_SHIFT KEYPAD_DOT
// Row R1: - - - 2 9 - TAB U - KEYPAD_COMMA H RETURN KEYPAD_3 B LEFT_GUI KEYPAD_ENTER
// Row R2: - - - 3 0 PRINT Q I - CAPS_LOCK J - - N - LEFT_CTRL
// Row R3: - - - 4 MINUS - W O UP A K LEFT LEFT_SHIFT M DOWN SPACE
// Row R4: - - - 5 EQUAL KEYPAD_7 E P - S L HOME Z COMMA - LEFT_ALT
// Row R5: - - - 6 - KEYPAD_8 R LEFT_BRACE KEYPAD_4 D SEMICOLON RIGHT X PERIOD KEYPAD_0 -
// Row R6: - - ESC 7 BACKSLASH KEYPAD_9 T RIGHT_BRACE KEYPAD_5 F QUOTE KEYPAD_1 C SLASH - -
const uint16_t KEYMAP[DRIVE_COUNT][READ_COUNT] PROGMEM = {
    /* C0  */ {0, 0, 0, 0, 0, 0, 0},
    /* C1  */ {0, 0, 0, 0, 0, 0, 0},
    /* C2  */ {0, 0, 0, 0, 0, 0, KEY_ESC},
    /* C3  */ {KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7},
    /* C4  */ {KEY_8, KEY_9, KEY_0, KEY_MINUS, KEY_EQUAL, 0, KEY_BACKSLASH},
    /* C5  */ {KEY_BACKSPACE, 0, KEY_PRINT, 0, KEYPAD_7, KEYPAD_8, KEYPAD_9},
    /* C6  */ {KEYPAD_SUBTRACT, KEY_TAB, KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T},
    /* C7  */ {KEY_Y, KEY_U, KEY_I, KEY_O, KEY_P, KEY_LEFT_BRACE, KEY_RIGHT_BRACE},
    /* C8  */ {0, 0, 0, KEY_UP, 0, KEYPAD_4, KEYPAD_5},
    /* C9  */ {KEYPAD_6, KEYPAD_COMMA, KEY_CAPS_LOCK, KEY_A, KEY_S, KEY_D, KEY_F},
    /* C10 */ {KEY_G, KEY_H, KEY_J, KEY_K, KEY_L, KEY_SEMICOLON, KEY_QUOTE},
    /* C11 */ {0, KEY_RETURN, 0, KEY_LEFT, KEY_HOME, KEY_RIGHT, KEYPAD_1},
    /* C12 */ {KEYPAD_2, KEYPAD_3, 0, KEY_LEFT_SHIFT, KEY_Z, KEY_X, KEY_C},
    /* C13 */ {KEY_V, KEY_B, KEY_N, KEY_M, KEY_COMMA, KEY_PERIOD, KEY_SLASH},
    /* C14 */ {KEY_RIGHT_SHIFT, KEY_LEFT_GUI, 0, KEY_DOWN, 0, KEYPAD_0, 0},
    /* C15 */ {KEYPAD_DOT, KEYPAD_ENTER, KEY_LEFT_CTRL, KEY_SPACE, KEY_LEFT_ALT, 0, 0},
};

const char KEY_NAMES[DRIVE_COUNT][READ_COUNT][LABEL_LEN] PROGMEM = {
    /* C0  */ {"", "", "", "", "", "", ""},
    /* C1  */ {"", "", "", "", "", "", ""},
    /* C2  */ {"", "", "", "", "", "", "ESC"},
    /* C3  */ {"1", "2", "3", "4", "5", "6", "7"},
    /* C4  */ {"8", "9", "0", "MINUS", "EQUAL", "", "BACKSLASH"},
    /* C5  */ {"BACKSPACE", "", "PRINT", "", "PAD7", "PAD8", "PAD9"},
    /* C6  */ {"PADSUBTRACT", "TAB", "Q", "W", "E", "R", "T"},
    /* C7  */ {"Y", "U", "I", "O", "P", "LBRACE", "RBRACE"},
    /* C8  */ {"", "", "", "UP", "", "PAD4", "PAD5"},
    /* C9  */ {"PAD6", "PADCOMMA", "CAPS_LOCK", "A", "S", "D", "F"},
    /* C10 */ {"G", "H", "J", "K", "L", "SEMICOLON", "QUOTE"},
    /* C11 */ {"", "RETURN", "", "LEFT", "HOME", "RIGHT", "PAD1"},
    /* C12 */ {"PAD2", "PAD3", "", "LSHIFT", "Z", "X", "C"},
    /* C13 */ {"V", "B", "N", "M", "COMMA", "PERIOD", "SLASH"},
    /* C14 */ {"RSHIFT", "LGUI", "", "DOWN", "", "PAD0", ""},
    /* C15 */ {"PADDOT", "PADENTER", "LCTRL", "SPACE", "LALT", "", ""},
};

} // namespace cfg

#include "kbd_config_checks.h"
