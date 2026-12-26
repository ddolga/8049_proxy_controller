#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MCP23X17.h>
#include <HID-Project.h>
#include "mcp23x17_pins.h"

Adafruit_MCP23X17 mcp;
bool mcpInitialized = false;
bool heartbeat = false;
uint8_t lastLedsState = 0;
constexpr uint8_t MCP_I2C_ADDR = 0x20;
// 400 kHz is the fastest the ATmega32U4 supports. Set 100000 to go back to the default.
constexpr uint32_t I2C_CLOCK_HZ = 400000;

constexpr uint8_t INIT_STATUS_LED_PIN = 5;
constexpr uint8_t INTERNAL_LED_PIN = 17;
constexpr unsigned long STATUS_BLINK_MS = 500;

// constexpr uint8_t CAPS_LOCK_MCP_PIN = 9;

// Rows are driven low one at a time; columns are read through the mux.
// A row is either an MCP23017 pin or a Pro Micro pin.
struct RowPin {
    bool onMcp;
    uint8_t pin;
};
constexpr RowPin MCP(uint8_t pin) { return {true, pin}; }
constexpr RowPin PRO_MICRO(uint8_t pin) { return {false, pin}; }

// Ordered so that row numbers go top to bottom, and left to right across
// the keyboard: left half 0-5, right half 6-10, keypad 11-12.
constexpr RowPin ROW_PINS[] = {
    MCP(GPB0), MCP(GPB1), MCP(GPB2), MCP(GPB3), MCP(GPB4), MCP(GPB5), // left half
    MCP(GPA3), PRO_MICRO(21), PRO_MICRO(18), PRO_MICRO(19), PRO_MICRO(20), // right half
    MCP(GPB7), MCP(GPB6), // keypad
};

// HD74HC151 1-of-8 data selector: GPA0..GPA2 pick input D0..D7 (the columns),
// and the selected column comes out on Y, read on the expander's GPA4.
// On the keyboard Y goes to the 8049 T0 pin, which this board doesn't wire up,
// so it is jumpered to GPA4 (the 8049 P1.0 line).
constexpr uint8_t MUX_SELECT_PINS[] = {GPA0, GPA1, GPA2}; // A, B, C
constexpr uint8_t MUX_OUTPUT_PIN = GPA4;
constexpr uint8_t COL_COUNT = 8;

// Column n reads mux input MUX_COL_CHANNELS[n]. Ordered so the left half
// counts 0-7 left to right; the matrix is folded, so the right half and
// the keypad count the other way.
constexpr uint8_t MUX_COL_CHANNELS[COL_COUNT] = {3, 2, 1, 0, 7, 6, 5, 4};

constexpr uint8_t ROW_COUNT = sizeof(ROW_PINS) / sizeof(ROW_PINS[0]);

uint8_t currentMuxChannel = 0;
uint8_t muxChannelToCol[COL_COUNT];

// Debounce: a key's new state is only accepted once its raw reading has
// stayed the same for DEBOUNCE_MS. Times are stored as the low 8 bits of
// millis(), which is enough for windows under 255 ms.
constexpr uint8_t DEBOUNCE_MS = 5;

bool keyState[ROW_COUNT][COL_COUNT] = {};     // debounced state
bool rawKeyState[ROW_COUNT][COL_COUNT] = {};  // last raw reading
uint8_t rawChangeMs[ROW_COUNT][COL_COUNT] = {};
unsigned long lastBlinkMs = 0;
bool blinkState = false;

constexpr unsigned long IDLE_STATUS_MS = 3000;
unsigned long lastIdleStatusMs = 0;
unsigned long scanCount = 0;

constexpr uint8_t CTRL_KEY_PIN = 4;

// Custom markers for consumer keys and FN
#define IS_CONSUMER 0x8000
#define IS_FN       0x4000

// Set to true to send keystrokes to the PC. While false, key events are only
// logged to the serial port, so a wrong matrix can't flood the PC with keys.
constexpr bool HID_OUTPUT_ENABLED = true;


// Fast MCP23017 access for the scan loop. The Adafruit library reads a
// register before every write, so each pin change costs two or more I2C
// transfers. Here the direction (IODIR) and output latch (OLAT) registers
// are cached, so each change is a single register write.
//
// Never use mcp.digitalWrite() to set up the cache: it reads the GPIO
// register (the pins' input levels) and writes that back as the latch, so
// inputs with pull-ups end up latched HIGH. The latch is written directly.
//
// Register addresses are for IOCON.BANK = 0, the power-on default.
// Index 0 is port A (GPA0..7), index 1 is port B (GPB0..7).
constexpr uint8_t MCP_REG_IODIR = 0x00;
constexpr uint8_t MCP_REG_GPIO = 0x12;
constexpr uint8_t MCP_REG_OLAT = 0x14;

uint8_t mcpIodir[2];
uint8_t mcpOlat[2];

void mcpWriteReg(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(MCP_I2C_ADDR);
    Wire.write(reg);
    Wire.write(value);
    Wire.endTransmission();
}

uint8_t mcpReadReg(uint8_t reg) {
    Wire.beginTransmission(MCP_I2C_ADDR);
    Wire.write(reg);
    Wire.endTransmission(false);
    Wire.requestFrom(MCP_I2C_ADDR, (uint8_t)1);
    return Wire.read();
}

constexpr uint8_t mcpPort(uint8_t pin) { return pin >> 3; }
constexpr uint8_t mcpMask(uint8_t pin) { return 1 << (pin & 7); }

// Direction bit: 1 = input (with the pull-up set up by the library), 0 = output.
void mcpSetDirection(uint8_t pin, bool input) {
    const uint8_t port = mcpPort(pin);
    const uint8_t value = input ? (mcpIodir[port] | mcpMask(pin)) : (mcpIodir[port] & ~mcpMask(pin));
    if (value != mcpIodir[port]) {
        mcpIodir[port] = value;
        mcpWriteReg(MCP_REG_IODIR + port, value);
    }
}

// An MCP row's latch is always LOW, so driving or releasing it only flips
// its direction bit.
void releaseRow(uint8_t rowIndex) {
    const RowPin &row = ROW_PINS[rowIndex];
    if (row.onMcp) {
        mcpSetDirection(row.pin, true);
    } else {
        pinMode(row.pin, INPUT_PULLUP);
    }
}

void driveRowLow(uint8_t rowIndex) {
    const RowPin &row = ROW_PINS[rowIndex];
    if (row.onMcp) {
        mcpSetDirection(row.pin, false);
    } else {
        pinMode(row.pin, OUTPUT);
        digitalWrite(row.pin, LOW);
    }
}

// Sets all select pins with one latch write per port that changes.
void selectMuxChannel(uint8_t channel) {
    uint8_t olat[2] = {mcpOlat[0], mcpOlat[1]};
    for (uint8_t bit = 0; bit < sizeof(MUX_SELECT_PINS); bit++) {
        const uint8_t pin = MUX_SELECT_PINS[bit];
        if ((channel >> bit) & 1) olat[mcpPort(pin)] |= mcpMask(pin);
        else olat[mcpPort(pin)] &= ~mcpMask(pin);
    }
    for (uint8_t port = 0; port < 2; port++) {
        if (olat[port] != mcpOlat[port]) {
            mcpOlat[port] = olat[port];
            mcpWriteReg(MCP_REG_OLAT + port, olat[port]);
        }
    }
    currentMuxChannel = channel;
}

// True if the selected column shows a pressed key. The line read here
// behaves like the '151's inverted W output: HIGH when the column is pulled
// low by a pressed key. Set MUX_OUTPUT_INVERTED to false if it's moved to Y.
constexpr bool MUX_OUTPUT_INVERTED = true;

bool readMuxColumnPressed() {
    const bool high = mcpReadReg(MCP_REG_GPIO + mcpPort(MUX_OUTPUT_PIN)) & mcpMask(MUX_OUTPUT_PIN);
    return MUX_OUTPUT_INVERTED ? high : !high;
}

// KEYMAP[row][col], in the scan numbering above. 0 = no key at that spot.
// Keypad keys send keypad codes; with Num Lock off the host turns
// PAD_8/4/6/2 into arrows.
const uint16_t KEYMAP[ROW_COUNT][COL_COUNT] PROGMEM = {
    // Left half
    /*  0 */ {KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7, KEY_F8},
    /*  1 */ {KEY_TILDE, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7},
    /*  2 */ {KEY_TAB, KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T, KEY_Y, KEY_U},
    /*  3 */ {KEY_CAPS_LOCK, KEY_A, KEY_S, KEY_D, KEY_F, KEY_G, KEY_H, KEY_J},
    /*  4 */ {KEY_LEFT_SHIFT, KEY_Z, KEY_X, KEY_C, KEY_V, KEY_B, KEY_N, KEY_M},
    /*  5 */ {KEY_LEFT_CTRL, KEY_LEFT_ALT /* FUNCT */, KEY_SPACE, KEYPAD_ENTER, KEYPAD_DOT, KEYPAD_0, 0, 0},
    // Right half (runs right to left)
    /*  6 */ {0, KEY_ESC, KEY_F14, KEY_F13, KEY_F12, KEY_F11, KEY_F10, KEY_F9},
    /*  7 */ {0, KEY_BACKSPACE, KEY_BACKSLASH, KEY_EQUAL, KEY_MINUS, KEY_0, KEY_9, KEY_8},
    /*  8 */ {0, KEY_DELETE, KEY_RIGHT_BRACE, KEY_LEFT_BRACE, KEY_P, 0, KEY_O, KEY_I},
    /*  9 */ {0, 0, KEY_ENTER, KEY_QUOTE, KEY_SEMICOLON, 0, KEY_L, KEY_K},
    /* 10 */ {0, KEY_LEFT_GUI /* ANY */, 0, KEY_RIGHT_SHIFT, KEY_SLASH, KEY_PERIOD, 0, KEY_COMMA},
    // Keypad (runs right to left)
    /* 11 */ {KEYPAD_SUBTRACT, KEY_END, KEYPAD_9, KEY_HOME, KEYPAD_8, KEY_PRINTSCREEN, KEYPAD_7, KEY_NUM_LOCK},
    /* 12 */ {KEYPAD_ADD /* PAD_COMMA */, KEYPAD_3, KEYPAD_6, KEYPAD_5, KEYPAD_2, KEYPAD_1, KEYPAD_4, 0},
};

// Key labels for the serial log, laid out like KEYMAP. "" = no key there.
const char KEY_NAMES[ROW_COUNT][COL_COUNT][8] PROGMEM = {
    /*  0 */ {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8"},
    /*  1 */ {"`", "1", "2", "3", "4", "5", "6", "7"},
    /*  2 */ {"TAB", "Q", "W", "E", "R", "T", "Y", "U"},
    /*  3 */ {"CAPS", "A", "S", "D", "F", "G", "H", "J"},
    /*  4 */ {"LSHIFT", "Z", "X", "C", "V", "B", "N", "M"},
    /*  5 */ {"CTRL", "FUNCT", "SPACE", "PADENT", "PAD.", "PAD0", "", ""},
    /*  6 */ {"", "ESC", "F14", "F13", "F12", "F11", "F10", "F9"},
    /*  7 */ {"", "BKSP", "\\", "=", "-", "0", "9", "8"},
    /*  8 */ {"", "DEL", "]", "[", "P", "", "O", "I"},
    /*  9 */ {"", "", "RETURN", "'", ";", "", "L", "K"},
    /* 10 */ {"", "ANY", "", "RSHIFT", "/", ".", "", ","},
    /* 11 */ {"PAD-", "END", "PAD9", "HOME", "PAD8", "PRTSC", "PAD7", "NUM"},
    /* 12 */ {"PAD,", "PAD3", "PAD6", "PAD5", "PAD2", "PAD1", "PAD4", ""},
};

// Logs e.g. "MAKE  PAD7    Col 6, Row 11". Unmapped spots show as "?".
void logKeyEvent(uint8_t row, uint8_t col, bool pressed) {
    char name[8];
    strcpy_P(name, KEY_NAMES[row][col]);
    char buf[48];
    snprintf(buf, sizeof(buf), "%-5s %-7s Col %u, Row %u",
             pressed ? "MAKE" : "BREAK", name[0] ? name : "?", col, row);
    Serial.println(buf);
}

// The report holds the state of every key, so a report that USB didn't take
// is kept and re-sent from loop() until it goes through. Otherwise a lost
// release (e.g. while the PC is still setting up the keyboard after power-up)
// leaves the key held down on the PC.
bool hidReportPending = false;

void sendPendingHidReport() {
    if (!HID_OUTPUT_ENABLED || !hidReportPending || !USBDevice.configured()) return;
    const int sent = BootKeyboard.send();
    if (sent > 0) {
        hidReportPending = false;
    } else {
        char buf[48];
        snprintf(buf, sizeof(buf), "  HID report not sent (%d), will retry", sent);
        Serial.println(buf);
    }
}

// With Num Lock off, keypad 0-9 and '.' are sent as their navigation keys
// (arrows, Home/End, PgUp/PgDn, Ins/Del) instead of relying on the PC to
// translate them. The PC owns the Num Lock state; it reports it to us via the
// keyboard LED report. KP5 has no navigation meaning and is sent unchanged.
constexpr uint8_t KEYPAD_NAV_FIRST = KEYPAD_1;  // 0x59 .. 0x63 (KEYPAD_DOT)
constexpr uint8_t KEYPAD_NAV_MAP[] = {
    KEY_END, KEY_DOWN_ARROW, KEY_PAGE_DOWN,   // 1 2 3
    KEY_LEFT_ARROW, KEYPAD_5, KEY_RIGHT_ARROW, // 4 5 6
    KEY_HOME, KEY_UP_ARROW, KEY_PAGE_UP,      // 7 8 9
    KEY_INSERT, KEY_DELETE,                   // 0 .
};
constexpr uint8_t KEYPAD_NAV_COUNT = sizeof(KEYPAD_NAV_MAP);
// The code actually sent for each keypad key while held, so the release
// matches the press even if Num Lock changes in between.
uint8_t keypadSentCode[KEYPAD_NAV_COUNT] = {};

uint16_t translateKeypad(uint16_t key, bool pressed) {
    if (key < KEYPAD_NAV_FIRST || key >= KEYPAD_NAV_FIRST + KEYPAD_NAV_COUNT) return key;
    const uint8_t i = key - KEYPAD_NAV_FIRST;
    if (pressed) {
        const bool numLock = BootKeyboard.getLeds() & LED_NUM_LOCK;
        keypadSentCode[i] = numLock ? key : KEYPAD_NAV_MAP[i];
    }
    return keypadSentCode[i] ? keypadSentCode[i] : key;
}

void handleKeyPress(uint16_t key, bool pressed) {
    if (!HID_OUTPUT_ENABLED || key == 0) return;
    key = translateKeypad(key, pressed);
    // add() returns 0 when the report already holds 6 normal keys.
    const size_t added = pressed ? BootKeyboard.add(KeyboardKeycode(key))
                                 : BootKeyboard.remove(KeyboardKeycode(key));
    if (pressed && !added) {
        Serial.println("  HID: more than 6 keys held, key not sent");
    }
    hidReportPending = true;
    sendPendingHidReport();
}

// True during the first scan after start-up: keys that already read as
// pressed are recorded and logged, but not sent to the PC.
bool primingScan = false;

void updateKey(uint8_t row, uint8_t col, bool pressed) {
    const uint8_t now = (uint8_t)millis();

    if (primingScan) {
        rawKeyState[row][col] = pressed;
        rawChangeMs[row][col] = now;
        if (pressed != keyState[row][col]) {
            keyState[row][col] = pressed;
            Serial.print("At start-up, reads as pressed: ");
            logKeyEvent(row, col, pressed);
        }
        return;
    }

    // Any change in the raw reading restarts the debounce window.
    if (pressed != rawKeyState[row][col]) {
        rawKeyState[row][col] = pressed;
        rawChangeMs[row][col] = now;
        return;
    }

    if (pressed != keyState[row][col] && (uint8_t)(now - rawChangeMs[row][col]) >= DEBOUNCE_MS) {
        keyState[row][col] = pressed;
        logKeyEvent(row, col, pressed);
        handleKeyPress(pgm_read_word(&KEYMAP[row][col]), pressed);
    }
}

void initMatrixPins() {
    mcp.pinMode(MUX_OUTPUT_PIN, INPUT_PULLUP);
    for (uint8_t i = 0; i < sizeof(MUX_SELECT_PINS); i++) {
        mcp.pinMode(MUX_SELECT_PINS[i], OUTPUT);
        mcp.digitalWrite(MUX_SELECT_PINS[i], LOW);
    }
    currentMuxChannel = 0;

    for (uint8_t col = 0; col < COL_COUNT; col++) {
        muxChannelToCol[MUX_COL_CHANNELS[col]] = col;
    }

    // Let the library make MCP rows inputs with pull-ups (IODIR and GPPU).
    for (uint8_t row = 0; row < ROW_COUNT; row++) {
        if (ROW_PINS[row].onMcp) {
            mcp.pinMode(ROW_PINS[row].pin, INPUT_PULLUP);
        }
    }

    // Load the cache, then write the latch directly: MCP rows LOW, so
    // switching one to output drives it low, and the mux on channel 0.
    for (uint8_t port = 0; port < 2; port++) {
        mcpIodir[port] = mcpReadReg(MCP_REG_IODIR + port);
        mcpOlat[port] = mcpReadReg(MCP_REG_OLAT + port);
    }
    for (uint8_t row = 0; row < ROW_COUNT; row++) {
        if (ROW_PINS[row].onMcp) {
            mcpOlat[mcpPort(ROW_PINS[row].pin)] &= ~mcpMask(ROW_PINS[row].pin);
        }
    }
    for (uint8_t bit = 0; bit < sizeof(MUX_SELECT_PINS); bit++) {
        mcpOlat[mcpPort(MUX_SELECT_PINS[bit])] &= ~mcpMask(MUX_SELECT_PINS[bit]);
    }
    for (uint8_t port = 0; port < 2; port++) {
        mcpWriteReg(MCP_REG_OLAT + port, mcpOlat[port]);
    }
    currentMuxChannel = 0;

    for (uint8_t row = 0; row < ROW_COUNT; row++) {
        releaseRow(row);
    }
}

void scanMatrix() {
    for (uint8_t row = 0; row < ROW_COUNT; row++) {
        driveRowLow(row);
        delayMicroseconds(20);

        // Walk the mux in Gray-code order so each step changes one select pin.
        for (uint8_t i = 0; i < COL_COUNT; i++) {
            const uint8_t channel = i ^ (i >> 1);
            selectMuxChannel(channel);
            updateKey(row, muxChannelToCol[channel], readMuxColumnPressed());
        }

        releaseRow(row);
    }
}


void setup() {
    Serial.begin(9600);
    // On Pro Micro, we don't wait for Serial as it would block the keyboard if not connected to a PC.

    pinMode(INIT_STATUS_LED_PIN, OUTPUT);
    pinMode(INTERNAL_LED_PIN, OUTPUT);
    pinMode(CTRL_KEY_PIN, INPUT_PULLUP);

    // Give some time for power to stabilize
    delay(2000);
    Serial.println("Initializing Keyboard...");

    Wire.begin();

    // HID initialization should happen regardless of MCP status
    if (HID_OUTPUT_ENABLED) {
        BootKeyboard.begin();
    }
    // Consumer.begin();

    // Try to initialize MCP with retries
    for (int i = 0; i < 5; i++) {
        if (mcp.begin_I2C(MCP_I2C_ADDR)) {
            mcpInitialized = true;
            // begin_I2C() resets the bus to 100 kHz, so raise it afterwards.
            Wire.setClock(I2C_CLOCK_HZ);
            break;
        }
        Serial.print("MCP23017 not found, retry ");
        Serial.println(i + 1);
        delay(500);
    }

    if (!mcpInitialized) {
        Serial.println("Error: Could not find MCP23017. Matrix scanning disabled.");
        // Fast blink on internal LED to indicate error
    } else {
        Serial.println("MCP23017 initialized successfully.");

        // mcp.pinMode(CAPS_LOCK_MCP_PIN, OUTPUT);
        initMatrixPins();
        primingScan = true;
        scanMatrix();
        primingScan = false;
    }
}

void loop() {
    // Update LEDs with different frequency if MCP failed
    unsigned long blinkInterval = mcpInitialized ? STATUS_BLINK_MS : 100;

    const unsigned long now = millis();
    if (now - lastBlinkMs >= blinkInterval) {
        lastBlinkMs = now;
        blinkState = !blinkState;
        digitalWrite(INTERNAL_LED_PIN, blinkState ? HIGH : LOW);

        if (mcpInitialized) {
            digitalWrite(INIT_STATUS_LED_PIN, blinkState ? HIGH : LOW);
        }
    }
    if (heartbeat && now - lastIdleStatusMs >= IDLE_STATUS_MS) {
        lastIdleStatusMs = now;
        char buf[64];
        snprintf(buf, sizeof(buf), "Idle: uptime %lus, MCP %s, %lu scans",
                 now / 1000, mcpInitialized ? "OK" : "missing", scanCount);
        Serial.println(buf);
        scanCount = 0;
    }

    if (mcpInitialized) {
        scanMatrix();
        if (heartbeat) {
            scanCount++;
        }
    }
    sendPendingHidReport();
    delay(1);
}
