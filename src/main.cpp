#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MCP23X17.h>
#include <HID-Project.h>

Adafruit_MCP23X17 mcp;
bool mcpInitialized = false;
uint8_t lastLedsState = 0;
constexpr uint8_t MCP_I2C_ADDR = 0x20;

constexpr uint8_t INIT_STATUS_LED_PIN = 5;
constexpr uint8_t INTERNAL_LED_PIN = 17;
constexpr uint8_t MCP_STATUS_LED_PIN = 4;
constexpr unsigned long STATUS_BLINK_MS = 500;

constexpr uint8_t LATCH_CLOCK_PIN = 21;
constexpr uint8_t CAPS_LOCK_MCP_PIN = 9;

constexpr uint8_t PRO_MICRO_ROW_PINS[] = {4};
constexpr uint8_t MCP_ROW_PINS[] = {8, 9, 10, 11, 12, 13, 14, 15};
constexpr uint8_t MCP_COL_PINS[] = {0, 1, 2, 3, 4, 5, 6, 7};
constexpr uint8_t PRO_MICRO_COL_PINS[] = {10, 16, 14, 15, 18, 19, 20};
constexpr uint8_t MCP_ROW_COUNT = 8;
constexpr uint8_t MCP_COL_COUNT = 8;
constexpr uint8_t PRO_MICRO_ROW_COUNT = 1;
constexpr uint8_t PRO_MICRO_COL_COUNT = 7;
constexpr uint8_t ROW_COUNT = MCP_ROW_COUNT + PRO_MICRO_ROW_COUNT;
constexpr uint8_t COL_COUNT = MCP_COL_COUNT + PRO_MICRO_COL_COUNT;

bool keyState[ROW_COUNT][COL_COUNT] = {};
unsigned long lastBlinkMs = 0;
bool blinkState = false;

constexpr uint8_t CTRL_KEY_PIN = 4;
bool CTRL_KEY_PRESSED = false;

// Custom markers for consumer keys and FN
#define IS_CONSUMER 0x8000
#define IS_FN       0x4000

bool typeKeyPressed = false;


void sendKeyCoords(int col, int row) {
    char buf[32];
    snprintf(buf, sizeof(buf), "Col: %d, Row: %d", col, row);
    Serial.println(buf);

    if (typeKeyPressed) {
        Keyboard.println(buf);
    }
}

const uint16_t keyMap[ROW_COUNT][COL_COUNT] = {
    {0, 0, 0, 0, 0, KEY_SPACE, 0, 0, 0, 0, KEY_LEFT_ARROW, KEY_DOWN_ARROW, KEY_RIGHT_ARROW, KEY_PAD_00, KEYPAD_0,},
    {
        0, 0, KEYPAD_3, KEYPAD_5, KEYPAD_6, KEYPAD_2, KEYPAD_8, KEYPAD_9, KEYPAD_7, KEYPAD_TAB, 0, 0, 0, 0,
        KEY_BACKSPACE,
    },
    {0, 0, KEYPAD_ENTER, KEYPAD_SUBTRACT, KEYPAD_COMMA, KEYPAD_DOT, 0, 0, 0, 0, 0, 0, 0, 0, KEY_F16,},
    {
        KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_F11, KEY_F12, KEY_F13,
        KEY_F14, KEY_F15,
    },
    {
        KEY_ESC, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9, KEY_0, KEY_MINUS, KEY_EQUAL, KEY_TILDE,
        KEY_BACKSLASH,
    },
    {
        KEY_TAB, KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T, KEY_Y, KEY_U, KEY_I, KEY_O, KEY_P, KEY_LEFT_BRACE, KEY_RIGHT_BRACE,
        KEY_ENTER, 0,
    },
    {
        KEY_CAPS_LOCK, KEY_A, KEY_S, KEY_D, KEY_F, KEY_G, KEY_H, KEY_J, KEY_K, KEY_L, KEY_SEMICOLON, KEY_QUOTE, 0, 0,
        KEYPAD_4,
    },
    {
        0, KEY_Z, KEY_X, KEY_C, KEY_V, KEY_B, KEY_N, KEY_M, KEY_COMMA, KEY_PERIOD, KEY_SLASH, KEY_UP_ARROW, 0,
        KEYPAD_CLEAR_ENTRY, KEYPAD_1,
    },
    {
        0, 0, 0, 0, IS_FN, KEY_LEFT_CTRL, KEY_RIGHT_SHIFT, KEY_LEFT_SHIFT, 0, 0, 0, 0, 0, 0, 0,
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
    if (rowIndex < MCP_ROW_COUNT) {
        const uint8_t mcpRow = MCP_ROW_PINS[rowIndex];
        return mcp.digitalRead(mcpRow) == LOW;
    }

    const uint8_t mcpIndex = rowIndex - MCP_ROW_COUNT;
    const uint8_t mcpRow = PRO_MICRO_ROW_PINS[mcpIndex];
    return digitalRead(mcpRow) == LOW;
}

void initMatrixPins() {
    for (uint8_t i = 0; i < PRO_MICRO_ROW_COUNT; i++) {
        pinMode(PRO_MICRO_ROW_PINS[i], INPUT_PULLUP);
    }
    for (uint8_t i = 0; i < MCP_ROW_COUNT; i++) {
        mcp.pinMode(MCP_ROW_PINS[i], INPUT_PULLUP);
    }

    for (uint8_t col = 0; col < COL_COUNT; col++) {
        releaseColumn(col);
    }
}

void handleKeyPress(uint16_t key, bool pressed) {
    if (key == 0) return;
    //
    // if (key & IS_CONSUMER) {
    //     // if (pressed) Consumer.press(ConsumerKeycode(key & 0x3FFF));
    //     // else Consumer.release(ConsumerKeycode(key & 0x3FFF));
    // } else if (key & IS_FN) {
    //     // Handle FN key if needed (layer management)
    // } else {
    if (pressed) BootKeyboard.press(KeyboardKeycode(key));
    else BootKeyboard.release(KeyboardKeycode(key));
    // }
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
                if (pressed) {
                    sendKeyCoords(col, row);
                }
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

void handleCapsLockLatch() {
    if (!mcpInitialized) return;

    uint8_t currentLeds = BootKeyboard.getLeds();
    if (currentLeds != lastLedsState) {
        lastLedsState = currentLeds;
        bool capsOn = (currentLeds & LED_CAPS_LOCK);
        Serial.println("CAPS ON:" + String(capsOn));

        // Set MCP pin 6 to high if Caps Lock is on, low otherwise
        mcp.pinMode(CAPS_LOCK_MCP_PIN, OUTPUT);
        mcp.digitalWrite(CAPS_LOCK_MCP_PIN, capsOn ? LOW : HIGH);

        // Pulse Pin 21 (Clock) to capture the setting in HD74L373
        digitalWrite(LATCH_CLOCK_PIN, HIGH);
        delayMicroseconds(1); // Short pulse
        digitalWrite(LATCH_CLOCK_PIN, LOW);

        mcp.pinMode(CAPS_LOCK_MCP_PIN, INPUT_PULLUP);
    }
}

void setup() {
    Serial.begin(9600);
    // On Pro Micro, we don't wait for Serial as it would block the keyboard if not connected to a PC.

    pinMode(INIT_STATUS_LED_PIN, OUTPUT);
    pinMode(INTERNAL_LED_PIN, OUTPUT);
    pinMode(LATCH_CLOCK_PIN, OUTPUT);
    digitalWrite(LATCH_CLOCK_PIN, LOW);
    pinMode(CTRL_KEY_PIN, INPUT_PULLUP);

    // Give some time for power to stabilize
    delay(2000);
    Serial.println("Initializing Keyboard...");

    Wire.begin();

    // HID initialization should happen regardless of MCP status
    BootKeyboard.begin();
    // Consumer.begin();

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
        mcp.pinMode(CAPS_LOCK_MCP_PIN, OUTPUT);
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
        handleCapsLockLatch();
        scanMatrix();
    }
    delay(1);
}
