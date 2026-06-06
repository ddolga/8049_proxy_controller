#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MCP23X17.h>
#include <HID-Project.h>
#include <avr/power.h>
#include <avr/io.h>

Adafruit_MCP23X17 mcp;
bool mcpInitialized = false;
constexpr uint8_t MCP_I2C_ADDR = 0x20;

constexpr uint8_t INIT_STATUS_LED_PIN = 5;
constexpr uint8_t INTERNAL_LED_PIN = 17;
constexpr uint8_t MCP_STATUS_LED_PIN = 4;
constexpr unsigned long STATUS_BLINK_MS = 500;

constexpr uint8_t MCP_ROW_PINS[] = {8, 9, 10, 11, 12, 13, 14, 15};

constexpr uint8_t PRO_MICRO_COL_PINS[] = {10, 16, 14, 15, 18, 19};
constexpr uint8_t MCP_COL_PINS[] = {0, 1, 2, 3, 4, 5, 6, 7};

constexpr uint8_t MCP_ROW_COUNT = 8;
constexpr uint8_t MCP_COL_COUNT = 8;
constexpr uint8_t PRO_MICRO_COL_COUNT = 6;
constexpr uint8_t ROW_COUNT = MCP_ROW_COUNT;
constexpr uint8_t COL_COUNT = MCP_COL_COUNT + PRO_MICRO_COL_COUNT;

bool keyState[ROW_COUNT][COL_COUNT] = {};
unsigned long lastBlinkMs = 0;
bool blinkState = false;

constexpr uint8_t CTRL_KEY_PIN = 8;
bool CTRL_KEY_PRESSED = false;

// Custom markers for consumer keys and FN
#define IS_CONSUMER 0x8000
#define IS_FN       0x4000

const uint16_t keyMap[ROW_COUNT][COL_COUNT] = {
    // Row 1: SF1, F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12, F13?
    {KEY_F14, KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_F11, KEY_F12, 0},
    // Row 2: SF2, ESC, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, -, =
    {KEY_F15, KEY_ESC, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9, KEY_0, KEY_MINUS, 0},
    // Row 3: SF3, TAB, Q, W, E, R, T, Y, U, I, O, P, [, ]
    {KEY_F16, KEY_TAB, KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T, KEY_Y, KEY_U, KEY_I, KEY_O, KEY_P, KEY_LEFT_BRACE, 0},
    // Row 4: FN, ALT, CAPS LOCK, A, S, D, F, G, H, J, K, L, ;, '
    {IS_FN, KEY_LEFT_ALT, KEY_CAPS_LOCK, KEY_A, KEY_S, KEY_D, KEY_F, KEY_G, KEY_H, KEY_J, KEY_K, KEY_L, KEY_SEMICOLON, 0},
    // Row 5: INSERT, ], (blank), (blank), NUM_7, NUM_8, NUM_9, NUM_-, RETURN, NUM_4, NUM_5, NUM_6, NUM,, .
    {
        KEY_INSERT, KEY_RIGHT_BRACE, 0, 0, KEYPAD_7, KEYPAD_8, KEYPAD_9, KEYPAD_SUBTRACT, KEY_ENTER, KEYPAD_4, KEYPAD_5,
        KEYPAD_6, KEYPAD_COMMA, 0
    },
    // Row 6: +, `, BACKSPACE, (blank), DOWN, LEFT, RIGHT, UP, \, NUM_1, NUM_2, NUM_3, NUM_ENTER, ?
    {
        KEY_EQUAL, KEY_TILDE, KEY_BACKSPACE, 0, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_BACKSLASH, KEYPAD_1,
        KEYPAD_2, KEYPAD_3, KEYPAD_ENTER, 0
    },
    // Row 7: F13, PRINT SCREEN, SCROLL LOCK, PAUSE, MUTE, VOL UP, VOL DOWN, CALC, SPACE, (blank), NUM_0, NUM_., ', ?
    {
        KEY_F13, KEY_PRINTSCREEN, KEY_SCROLL_LOCK, KEY_PAUSE, IS_CONSUMER | HID_CONSUMER_MUTE,
        IS_CONSUMER | HID_CONSUMER_VOLUME_INCREMENT, IS_CONSUMER | HID_CONSUMER_VOLUME_DECREMENT,
        IS_CONSUMER | HID_CONSUMER_AL_CALCULATOR, KEY_SPACE, 0, KEYPAD_0, KEYPAD_DOT, KEY_QUOTE, 0
    },
    // Row 8: INSERT, LEFT SHIFT, Z, X, C, V, B, N, M, ,, ., /, RIGHT SHIFT, ?
    {
        KEY_INSERT, KEY_LEFT_SHIFT, KEY_Z, KEY_X, KEY_C, KEY_V, KEY_B, KEY_N, KEY_M, KEY_COMMA, KEY_PERIOD, KEY_SLASH,
        KEY_RIGHT_SHIFT, 0
    }
};

void releaseColumn(uint8_t colIndex) {
    if (colIndex < MCP_COL_COUNT) {
        mcp.pinMode(MCP_COL_PINS[colIndex], INPUT_PULLUP);
        return;
    }

    const uint8_t mcpIndex = colIndex - MCP_COL_COUNT;
    pinMode(PRO_MICRO_COL_PINS[mcpIndex], INPUT_PULLUP);
}

void driveColumnLow(uint8_t colIndex) {
    if (colIndex < MCP_COL_COUNT) {
        mcp.pinMode(MCP_COL_PINS[colIndex], OUTPUT);
        mcp.digitalWrite(MCP_COL_PINS[colIndex], LOW);
        return;
    }

    const uint8_t mcpIndex = colIndex - MCP_COL_COUNT;
    pinMode(PRO_MICRO_COL_PINS[mcpIndex], OUTPUT);
    digitalWrite(PRO_MICRO_COL_PINS[mcpIndex], LOW);
}

bool readRowPressed(uint8_t rowIndex) {
    const uint8_t mcpRow = MCP_ROW_PINS[rowIndex];
    return mcp.digitalRead(mcpRow) == LOW;
}

void initMatrixPins() {
    for (uint8_t i = 0; i < MCP_ROW_COUNT; i++) {
        mcp.pinMode(MCP_ROW_PINS[i], INPUT_PULLUP);
    }

    for (uint8_t col = 0; col < COL_COUNT; col++) {
        releaseColumn(col);
    }
}

void handleKeyPress(uint16_t key, bool pressed) {
    if (key == 0) return;

    if (key & IS_CONSUMER) {
        if (pressed) Consumer.press(ConsumerKeycode(key & 0x3FFF));
        else Consumer.release(ConsumerKeycode(key & 0x3FFF));
    } else if (key & IS_FN) {
        // Handle FN key if needed (layer management)
    } else {
        if (pressed) BootKeyboard.press(KeyboardKeycode(key));
        else BootKeyboard.release(KeyboardKeycode(key));
    }
}

void scanMatrix() {
    for (uint8_t col = 0; col < COL_COUNT; col++) {
        driveColumnLow(col);
        delayMicroseconds(20);

        for (uint8_t row = 0; row < ROW_COUNT; row++) {
            const bool pressed = readRowPressed(row);
            if (pressed != keyState[row][col]) {
                keyState[row][col] = pressed;
                handleKeyPress(keyMap[row][col], pressed);
            }
        }

        releaseColumn(col);
    }
    const bool ctrl_pressed = digitalRead(CTRL_KEY_PIN) == LOW;
    if (ctrl_pressed != CTRL_KEY_PRESSED) {
        CTRL_KEY_PRESSED = ctrl_pressed;
        handleKeyPress(KEY_LEFT_CTRL, ctrl_pressed);
    };
}

void setup() {
    // Disable JTAG to free up pins 18, 19, 20, 21 (Port F)
    // This is often needed on Elite-C where JTAG is enabled by default.
    // The sequence must be performed twice within 4 clock cycles with interrupts disabled.
    noInterrupts();
    MCUCR = (1 << JTD);
    MCUCR = (1 << JTD);
    interrupts();

    // Disable ADC to ensure Port F pins (18, 19, 20, 21) are available for GPIO
    ADCSRA &= ~(1 << ADEN);

    // Disable SPI to ensure pins 14, 15, 16 (Port B) are available for GPIO
    SPCR &= ~(1 << SPE);

    clock_prescale_set(clock_div_1);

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
    BootKeyboard.begin();
    Consumer.begin();

    // Try to initialize MCP with retries
    for (int i = 0; i < 5; i++) {
        if (mcp.begin_I2C(MCP_I2C_ADDR)) {
            mcpInitialized = true;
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
        mcp.pinMode(MCP_STATUS_LED_PIN, OUTPUT);
        initMatrixPins();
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
            mcp.digitalWrite(MCP_STATUS_LED_PIN, blinkState ? HIGH : LOW);
        }
    }

    if (mcpInitialized) {
        scanMatrix();
    }
    delay(1);
}
