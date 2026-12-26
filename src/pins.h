// Pin access that works the same for Pro Micro and MCP23017 pins (see
// kbd_config_types.h for how a pin is encoded). The MCP functions go through
// the register cache in mcp_fast.h, so they are only valid after
// initKeyboardPins() has loaded it.
#pragma once
#include <Arduino.h>
#include <Adafruit_MCP23X17.h>
#include "kbd_config_types.h"
#include "mcp_fast.h"

extern Adafruit_MCP23X17 mcp;

// Set-up only, before mcpLoadCache(): uses the library, which also sets the
// MCP pull-up register.
inline void pinSetupMode(uint8_t pin, uint8_t mode) {
    if (kbd::isMcp(pin)) mcp.pinMode(kbd::pinNumber(pin), mode);
    else pinMode(pin, mode);
}

inline uint16_t mcpBit(uint8_t pin) { return uint16_t(1) << kbd::pinNumber(pin); }

// A driven matrix line: an output at LOW. An MCP pin's latch is kept LOW,
// so only its direction changes.
inline void pinDriveLow(uint8_t pin) {
    if (kbd::isMcp(pin)) {
        mcpSetDirection(kbd::pinNumber(pin), false);
    } else {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
    }
}

// Back to an input with its pull-up.
inline void pinRelease(uint8_t pin) {
    if (kbd::isMcp(pin)) mcpSetDirection(kbd::pinNumber(pin), true);
    else pinMode(pin, INPUT_PULLUP);
}

// Sets the level of a pin that is already an output (or sets the MCP latch
// ready for when it becomes one).
inline void pinWrite(uint8_t pin, bool high) {
    if (kbd::isMcp(pin)) mcpWriteLatch(mcpBit(pin), high ? mcpBit(pin) : 0);
    else digitalWrite(pin, high ? HIGH : LOW);
}

inline bool pinRead(uint8_t pin) {
    if (kbd::isMcp(pin)) return mcpReadPin(kbd::pinNumber(pin));
    return digitalRead(pin) == HIGH;
}

// "D21" or "GPB1", for the serial log.
inline void pinName(uint8_t pin, char *out, size_t size) {
    if (kbd::isMcp(pin)) {
        const uint8_t n = kbd::pinNumber(pin);
        snprintf(out, size, "GP%c%u", n < 8 ? 'A' : 'B', n & 7);
    } else {
        snprintf(out, size, "D%u", pin);
    }
}
