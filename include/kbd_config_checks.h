// Compile-time checks on a generated keyboard_config.h. Included at the end
// of that header, so a configuration that breaks a rule fails the build
// with a message saying which rule. Needs C++17 (set in platformio.ini).
#pragma once
#include "kbd_config_types.h"

namespace kbd {
namespace check {

// Pro Micro pins broken out on the controller board, minus D2/D3 (I2C to the
// MCP23017) and D17 (the Pro Micro's own RX LED, blinked by the firmware).
constexpr bool validProMicroPin(uint8_t d) {
    return d == 0 || d == 1 || (d >= 4 && d <= 10) || d == 14 || d == 15 || d == 16 || (d >= 18 && d <= 21);
}

constexpr bool validPin(uint8_t pin) {
    if (pin == NO_PIN) return false;
    return isMcp(pin) ? pinNumber(pin) < 16 : validProMicroPin(pin);
}

template <typename T, size_t N>
constexpr size_t countOf(const T (&)[N]) { return N; }

// An empty list is written with one placeholder entry, so its array holds
// max(count, 1) entries.
constexpr size_t storedCount(size_t count) { return count ? count : 1; }

template <size_t N>
constexpr bool groupsValid(const MuxGroup (&groups)[N], uint8_t count) {
    for (uint8_t g = 0; g < count; g++) {
        const MuxGroup &m = groups[g];
        if (m.bits < 1 || m.bits > MAX_GROUP_BITS || !validPin(m.data)) return false;
        for (uint8_t b = 0; b < m.bits; b++) {
            if (!validPin(m.select[b])) return false;
            for (uint8_t c = 0; c < b; c++) if (m.select[c] == m.select[b]) return false;
        }
    }
    return true;
}

template <size_t N>
constexpr bool groupsValid(const DecoderGroup (&groups)[N], uint8_t count) {
    for (uint8_t g = 0; g < count; g++) {
        const DecoderGroup &d = groups[g];
        if (d.bits < 1 || d.bits > MAX_GROUP_BITS) return false;
        for (uint8_t b = 0; b < d.bits; b++) {
            if (!validPin(d.select[b])) return false;
            for (uint8_t c = 0; c < b; c++) if (d.select[c] == d.select[b]) return false;
        }
    }
    return true;
}

constexpr bool sameLine(const Line &a, const Line &b) {
    return a.kind == b.kind && a.pinOrGroup == b.pinOrGroup && a.index == b.index;
}

template <size_t N>
constexpr bool linesUnique(const Line (&lines)[N], uint8_t count) {
    for (uint8_t i = 0; i < count; i++)
        for (uint8_t j = 0; j < i; j++)
            if (sameLine(lines[i], lines[j])) return false;
    return true;
}

// ---- Every pin has one job ------------------------------------------------
// Select pins may be shared by several groups (e.g. two '151s on the same
// select lines), so they are collected separately and de-duplicated, then
// checked against every other pin. A latched lock LED's data pin is allowed
// to double as a matrix line and is not collected.
constexpr uint8_t MAX_PINS = 80;

struct PinList {
    uint8_t pins[MAX_PINS];
    uint8_t count;
    bool overflow;

    constexpr bool has(uint8_t pin) const {
        for (uint8_t i = 0; i < count; i++) if (pins[i] == pin) return true;
        return false;
    }
    constexpr void add(uint8_t pin) {
        if (count < MAX_PINS) pins[count++] = pin; else overflow = true;
    }
    constexpr void addOnce(uint8_t pin) { if (!has(pin)) add(pin); }
};

constexpr bool noDuplicates(const PinList &l) {
    if (l.overflow) return false;
    for (uint8_t i = 0; i < l.count; i++)
        for (uint8_t j = 0; j < i; j++)
            if (l.pins[i] == l.pins[j]) return false;
    return true;
}

} // namespace check
} // namespace kbd

namespace cfg {
namespace check_ {
using namespace kbd;
using namespace kbd::check;

constexpr PinList allPins() {
    PinList selects{};
    for (uint8_t g = 0; g < MUX_COUNT; g++)
        for (uint8_t b = 0; b < MUXES[g].bits; b++) selects.addOnce(MUXES[g].select[b]);
    for (uint8_t g = 0; g < DECODER_COUNT; g++)
        for (uint8_t b = 0; b < DECODERS[g].bits; b++) selects.addOnce(DECODERS[g].select[b]);

    PinList l{};
    for (uint8_t i = 0; i < selects.count; i++) l.add(selects.pins[i]);
    for (uint8_t g = 0; g < MUX_COUNT; g++) l.add(MUXES[g].data);
    for (uint8_t i = 0; i < DRIVE_COUNT; i++)
        if (DRIVE_LINES[i].kind == LINE_PIN) l.add(DRIVE_LINES[i].pinOrGroup);
    for (uint8_t i = 0; i < READ_COUNT; i++)
        if (READ_LINES[i].kind == LINE_PIN) l.add(READ_LINES[i].pinOrGroup);
    for (uint8_t i = 0; i < DIRECT_KEY_COUNT; i++) l.add(DIRECT_KEYS[i].pin);
    for (uint8_t i = 0; i < LOCK_LED_COUNT; i++) {
        if (LOCK_LEDS[i].latchClock == NO_PIN) l.add(LOCK_LEDS[i].pin);
        else l.addOnce(LOCK_LEDS[i].latchClock);  // one latch may hold several LEDs
    }
    if (STATUS_LED != NO_PIN) l.add(STATUS_LED);
    return l;
}

constexpr bool driveLinesValid() {
    uint8_t decoderLines = 0;
    for (uint8_t i = 0; i < DRIVE_COUNT; i++) {
        const Line &d = DRIVE_LINES[i];
        if (d.kind == LINE_PIN) {
            if (!validPin(d.pinOrGroup)) return false;
        } else if (d.kind == LINE_DEC_OUT) {
            if (d.pinOrGroup >= DECODER_COUNT || d.index >= (1u << DECODERS[d.pinOrGroup].bits)) return false;
            // A decoder always has one output active, so it is the only
            // decoder in the scan and plain pins can't be driven alongside it.
            if (d.pinOrGroup != 0) return false;
            decoderLines++;
        } else {
            return false;
        }
    }
    return decoderLines == 0 || decoderLines == DRIVE_COUNT;
}

constexpr bool readLinesValid() {
    for (uint8_t i = 0; i < READ_COUNT; i++) {
        const Line &r = READ_LINES[i];
        if (r.kind == LINE_PIN) {
            if (!validPin(r.pinOrGroup)) return false;
        } else if (r.kind == LINE_MUX_CH) {
            if (r.pinOrGroup >= MUX_COUNT || r.index >= (1u << MUXES[r.pinOrGroup].bits)) return false;
        } else {
            return false;
        }
    }
    return true;
}

constexpr bool directKeysValid() {
    for (uint8_t i = 0; i < DIRECT_KEY_COUNT; i++)
        if (!validPin(DIRECT_KEYS[i].pin)) return false;
    return true;
}

constexpr bool lockLedsValid() {
    for (uint8_t i = 0; i < LOCK_LED_COUNT; i++) {
        const LockLed &l = LOCK_LEDS[i];
        if (!validPin(l.pin)) return false;
        if (l.latchClock != NO_PIN && !validPin(l.latchClock)) return false;
    }
    return true;
}

static_assert(countOf(MUXES) == storedCount(MUX_COUNT), "MUXES size doesn't match MUX_COUNT");
static_assert(countOf(DECODERS) == storedCount(DECODER_COUNT), "DECODERS size doesn't match DECODER_COUNT");
static_assert(DRIVE_COUNT > 0 && READ_COUNT > 0, "the Scan needs at least one driven and one read line");
static_assert(countOf(DRIVE_LINES) == DRIVE_COUNT, "DRIVE_LINES size doesn't match DRIVE_COUNT");
static_assert(countOf(READ_LINES) == READ_COUNT, "READ_LINES size doesn't match READ_COUNT");
static_assert(countOf(DRIVE_NAMES) == DRIVE_COUNT, "DRIVE_NAMES size doesn't match DRIVE_COUNT");
static_assert(countOf(READ_NAMES) == READ_COUNT, "READ_NAMES size doesn't match READ_COUNT");
static_assert(countOf(DIRECT_KEYS) == storedCount(DIRECT_KEY_COUNT), "DIRECT_KEYS size doesn't match DIRECT_KEY_COUNT");
static_assert(countOf(DIRECT_KEY_NAMES) == storedCount(DIRECT_KEY_COUNT), "DIRECT_KEY_NAMES size doesn't match");
static_assert(countOf(DIRECT_PIN_NAMES) == storedCount(DIRECT_KEY_COUNT), "DIRECT_PIN_NAMES size doesn't match");
static_assert(countOf(LOCK_LEDS) == storedCount(LOCK_LED_COUNT), "LOCK_LEDS size doesn't match LOCK_LED_COUNT");
static_assert(sizeof(KEYMAP) == sizeof(uint16_t) * DRIVE_COUNT * READ_COUNT, "KEYMAP must be [DRIVE_COUNT][READ_COUNT]");
static_assert(sizeof(KEY_NAMES) == LABEL_LEN * DRIVE_COUNT * READ_COUNT, "KEY_NAMES must be [DRIVE_COUNT][READ_COUNT][LABEL_LEN]");

static_assert(groupsValid(MUXES, MUX_COUNT), "a Mux has a bad pin, a repeated select pin, or not 1-4 select pins");
static_assert(groupsValid(DECODERS, DECODER_COUNT), "a Decoder has a bad pin, a repeated select pin, or not 1-4 select pins");
static_assert(driveLinesValid(), "a driven line is invalid: bad pin, bad decoder output, or decoder outputs mixed with pins");
static_assert(readLinesValid(), "a read line is invalid: bad pin or bad mux channel");
static_assert(linesUnique(DRIVE_LINES, DRIVE_COUNT), "the same line is driven twice in the Scan");
static_assert(linesUnique(READ_LINES, READ_COUNT), "the same line is read twice in the Scan");
static_assert(directKeysValid(), "a direct key is on a pin the board doesn't have");
static_assert(lockLedsValid(), "a lock LED is on a pin the board doesn't have");
static_assert(STATUS_LED == NO_PIN || validPin(STATUS_LED), "the status LED is on a pin the board doesn't have");
static_assert(noDuplicates(allPins()), "a pin is used for more than one job");
static_assert(DEBOUNCE_MS < 200, "Debounce must be under 200 ms");

} // namespace check_
} // namespace cfg
