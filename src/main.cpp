// General firmware for the 8049 proxy controller (Pro Micro + MCP23017).
//
// Everything specific to one keyboard (pins, scan, keymap, options) comes
// from keyboard_config.h, generated from the Kbish file
// keyboards/<name>/<name>.kbd by the kbd-config skill. The PlatformIO
// environment picks the keyboard.
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MCP23X17.h>
#include "keyboard_config.h"
#include "keys_out.h"
#include "matrix.h"
#include "mcp_fast.h"

Adafruit_MCP23X17 mcp;
bool mcpInitialized = false;

constexpr uint8_t INTERNAL_LED_PIN = 17;  // the Pro Micro's RX LED
constexpr unsigned long STATUS_BLINK_MS = 500;
unsigned long lastBlinkMs = 0;
bool blinkState = false;

constexpr unsigned long IDLE_STATUS_MS = 3000;
unsigned long lastIdleStatusMs = 0;
unsigned long scanCount = 0;

void setup() {
    Serial.begin(9600);
    // On Pro Micro, we don't wait for Serial as it would block the keyboard if not connected to a PC.

    if (cfg::STATUS_LED != kbd::NO_PIN && !kbd::isMcp(cfg::STATUS_LED)) pinMode(cfg::STATUS_LED, OUTPUT);
    pinMode(INTERNAL_LED_PIN, OUTPUT);

    // Give some time for power to stabilize
    delay(2000);
    Serial.print("Initializing keyboard: ");
    Serial.println(cfg::NAME);
    if (!cfg::HID_OUTPUT) Serial.println("HID output is off: key events go to the serial log only.");

    Wire.begin();

    // HID initialization should happen regardless of MCP status
    keysOutBegin();

    // Try to initialize MCP with retries
    for (int i = 0; i < 5; i++) {
        if (mcp.begin_I2C(cfg::MCP_ADDRESS)) {
            mcpInitialized = true;
            // begin_I2C() resets the bus to 100 kHz, so raise it afterwards.
            Wire.setClock(cfg::I2C_CLOCK_HZ);
            break;
        }
        Serial.print("MCP23017 not found, retry ");
        Serial.println(i + 1);
        delay(500);
    }

    if (!mcpInitialized) {
        Serial.println("Error: Could not find MCP23017. Matrix scanning disabled.");
        return;
    }
    Serial.println("MCP23017 initialized successfully.");
    mcpFastBegin(cfg::MCP_ADDRESS);
    if (kbd::isMcp(cfg::STATUS_LED)) mcp.pinMode(kbd::pinNumber(cfg::STATUS_LED), OUTPUT);
    initKeyboardPins();
    primeMatrix();
}

void loop() {
    // Fast blink if the MCP wasn't found.
    const unsigned long blinkInterval = mcpInitialized ? STATUS_BLINK_MS : 100;

    const unsigned long now = millis();
    if (now - lastBlinkMs >= blinkInterval) {
        lastBlinkMs = now;
        blinkState = !blinkState;
        digitalWrite(INTERNAL_LED_PIN, blinkState ? HIGH : LOW);

        if (cfg::STATUS_LED != kbd::NO_PIN) {
            if (!kbd::isMcp(cfg::STATUS_LED)) {
                digitalWrite(cfg::STATUS_LED, (mcpInitialized && blinkState) ? HIGH : LOW);
            } else if (mcpInitialized) {
                mcpWriteLatch(uint16_t(1) << kbd::pinNumber(cfg::STATUS_LED),
                              blinkState ? 0xFFFF : 0);
            }
        }
    }

    if (cfg::HEARTBEAT && now - lastIdleStatusMs >= IDLE_STATUS_MS) {
        lastIdleStatusMs = now;
        char buf[64];
        snprintf(buf, sizeof(buf), "Idle: uptime %lus, MCP %s, %lu scans",
                 now / 1000, mcpInitialized ? "OK" : "missing", scanCount);
        Serial.println(buf);
        scanCount = 0;
    }

    if (mcpInitialized) {
        scanMatrix();
        scanCount++;
    }
    keysOutPoll();
    delay(1);
}
