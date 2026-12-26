#include <Arduino.h>
#include "keys_out.h"
#include <HID-Project.h>
#include "keyboard_config.h"
#include "pins.h"

namespace {
using namespace kbd;

// ---- Keyboard reports ------------------------------------------------------
// The report holds the state of every key, so a report that USB didn't take
// is kept and re-sent from keysOutPoll() until it goes through. Otherwise a
// lost release (e.g. while the PC is still setting up the keyboard after
// power-up) leaves the key held down on the PC.
bool reportPending = false;

void sendPendingReport() {
    if (!cfg::HID_OUTPUT || !reportPending || !USBDevice.configured()) return;
    const int sent = BootKeyboard.send();
    if (sent > 0) {
        reportPending = false;
    } else {
        char buf[48];
        snprintf(buf, sizeof(buf), "  HID report not sent (%d), will retry", sent);
        Serial.println(buf);
    }
}

// ---- Num Lock navigation ---------------------------------------------------
// With Num Lock off, keypad 0-9 and '.' are sent as their navigation keys
// (arrows, Home/End, PgUp/PgDn, Ins/Del) instead of relying on the PC to
// translate them. The PC owns the Num Lock state and reports it to us in the
// keyboard LED report. KP5 has no navigation meaning and is sent unchanged.
constexpr uint8_t KEYPAD_NAV_FIRST = KEYPAD_1;  // 0x59 .. 0x63 (KEYPAD_DOT)
constexpr uint8_t KEYPAD_NAV_MAP[] = {
    KEY_END, KEY_DOWN_ARROW, KEY_PAGE_DOWN,     // 1 2 3
    KEY_LEFT_ARROW, KEYPAD_5, KEY_RIGHT_ARROW,  // 4 5 6
    KEY_HOME, KEY_UP_ARROW, KEY_PAGE_UP,        // 7 8 9
    KEY_INSERT, KEY_DELETE,                     // 0 .
};
constexpr uint8_t KEYPAD_NAV_COUNT = sizeof(KEYPAD_NAV_MAP);
// The code actually sent for each keypad key while held, so the release
// matches the press even if Num Lock changes in between.
uint8_t keypadSentCode[KEYPAD_NAV_COUNT] = {};

uint16_t translateKeypad(uint16_t code, bool pressed) {
    if (!cfg::NUMLOCK_NAVIGATION) return code;
    if (code < KEYPAD_NAV_FIRST || code >= KEYPAD_NAV_FIRST + KEYPAD_NAV_COUNT) return code;
    const uint8_t i = code - KEYPAD_NAV_FIRST;
    if (pressed) {
        const bool numLock = BootKeyboard.getLeds() & LED_NUM_LOCK;
        keypadSentCode[i] = numLock ? code : KEYPAD_NAV_MAP[i];
    }
    return keypadSentCode[i] ? keypadSentCode[i] : code;
}

// ---- Lock LEDs ---------------------------------------------------------------
uint8_t lastLeds = 0xFF;  // forces the first update, so a latch starts in sync

bool ledLevel(const LockLed &l, uint8_t leds) {
    const bool lit = leds & l.ledBit;
    return lit == l.activeHigh;
}

// Puts each LED on this latch onto its data pin, pulses the clock, then
// gives the data pins back to the matrix (inputs, MCP latch LOW). Runs
// between scans, when no matrix line is being driven.
void writeLatch(uint8_t clock, uint8_t leds) {
    for (uint8_t i = 0; i < cfg::LOCK_LED_COUNT; i++) {
        const LockLed &l = cfg::LOCK_LEDS[i];
        if (l.latchClock != clock) continue;
        pinWrite(l.pin, ledLevel(l, leds));
        if (isMcp(l.pin)) mcpSetDirection(pinNumber(l.pin), false);
        else pinMode(l.pin, OUTPUT);
    }
    pinWrite(clock, true);
    delayMicroseconds(1);
    pinWrite(clock, false);
    for (uint8_t i = 0; i < cfg::LOCK_LED_COUNT; i++) {
        const LockLed &l = cfg::LOCK_LEDS[i];
        if (l.latchClock != clock) continue;
        if (isMcp(l.pin)) {
            mcpSetDirection(pinNumber(l.pin), true);
            pinWrite(l.pin, false);
        } else {
            pinMode(l.pin, INPUT_PULLUP);
        }
    }
}

void updateLockLeds() {
    if (cfg::LOCK_LED_COUNT == 0) return;
    const uint8_t leds = BootKeyboard.getLeds();
    if (leds == lastLeds) return;
    lastLeds = leds;

    for (uint8_t i = 0; i < cfg::LOCK_LED_COUNT; i++) {
        const LockLed &l = cfg::LOCK_LEDS[i];
        if (l.latchClock == NO_PIN) {
            pinWrite(l.pin, ledLevel(l, leds));
            continue;
        }
        // One pulse per latch: skip it if an earlier LED used the same clock.
        bool done = false;
        for (uint8_t j = 0; j < i; j++) done |= cfg::LOCK_LEDS[j].latchClock == l.latchClock;
        if (!done) writeLatch(l.latchClock, leds);
    }
}
} // namespace

void keysOutBegin() {
    if (!cfg::HID_OUTPUT) return;
    BootKeyboard.begin();
    if constexpr (cfg::USES_CONSUMER) Consumer.begin();
}

void keysOutEvent(uint16_t code, bool pressed) {
    if (!cfg::HID_OUTPUT || code == 0) return;

    if (code & CONSUMER) {
        if constexpr (cfg::USES_CONSUMER) {
            const ConsumerKeycode c = ConsumerKeycode(code & ~CONSUMER);
            if (pressed) Consumer.press(c);
            else Consumer.release(c);
        }
        return;
    }

    code = translateKeypad(code, pressed);
    // add() returns 0 when the report already holds 6 normal keys.
    const size_t added = pressed ? BootKeyboard.add(KeyboardKeycode(code))
                                 : BootKeyboard.remove(KeyboardKeycode(code));
    if (pressed && !added) {
        Serial.println("  HID: more than 6 keys held, key not sent");
    }
    reportPending = true;
    sendPendingReport();
}

void keysOutPoll() {
    sendPendingReport();
    if (cfg::HID_OUTPUT) updateLockLeds();
}
