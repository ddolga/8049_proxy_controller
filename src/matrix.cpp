#include "matrix.h"
#include "keyboard_config.h"
#include "keys_out.h"
#include "pins.h"

namespace {
using namespace kbd;

constexpr uint16_t MATRIX_KEYS = uint16_t(cfg::DRIVE_COUNT) * cfg::READ_COUNT;
constexpr uint16_t TOTAL_KEYS = MATRIX_KEYS + cfg::DIRECT_KEY_COUNT;

// Debounce: a key's new state is only accepted once its raw reading has
// stayed the same for DEBOUNCE_MS. Times are stored as the low 8 bits of
// millis(), which is enough for windows under 255 ms. Index: matrix keys
// first (drive * READ_COUNT + read), then the direct keys.
bool keyState[TOTAL_KEYS] = {};  // debounced state
bool rawState[TOTAL_KEYS] = {};  // last raw reading
uint8_t rawChangeMs[TOTAL_KEYS] = {};
bool primingScan = false;

// The order the read lines are visited in: plain pins first, then each
// mux's channels in Gray-code order so each step changes one select pin.
uint8_t readOrder[cfg::READ_COUNT];

constexpr bool readHasMcpPins() {
    for (uint8_t r = 0; r < cfg::READ_COUNT; r++)
        if (cfg::READ_LINES[r].kind == LINE_PIN && isMcp(cfg::READ_LINES[r].pinOrGroup)) return true;
    return false;
}

// Puts `value` on a group's select pins, bit 0 first. The MCP pins change
// together, with one write per port that changes.
void writeSelect(const uint8_t *select, uint8_t bits, uint8_t value) {
    uint16_t mask = 0, values = 0;
    for (uint8_t b = 0; b < bits; b++) {
        const uint8_t pin = select[b];
        const bool high = (value >> b) & 1;
        if (isMcp(pin)) {
            mask |= mcpBit(pin);
            if (high) values |= mcpBit(pin);
        } else {
            digitalWrite(pin, high ? HIGH : LOW);
        }
    }
    if (mask) mcpWriteLatch(mask, values);
}

void driveLine(uint8_t d, bool on) {
    const Line &l = cfg::DRIVE_LINES[d];
    if (l.kind == LINE_PIN) {
        if (on) pinDriveLow(l.pinOrGroup);
        else pinRelease(l.pinOrGroup);
    } else if (on) {  // LINE_DEC_OUT: the decoder drives the output itself
        const DecoderGroup &g = cfg::DECODERS[l.pinOrGroup];
        writeSelect(g.select, g.bits, l.index);
    }
}

// mcpLevels: the MCP's input levels, read once for this driven line.
bool readLinePressed(uint8_t r, uint16_t mcpLevels) {
    const Line &l = cfg::READ_LINES[r];
    bool high, activeHigh;
    if (l.kind == LINE_PIN) {
        const uint8_t pin = l.pinOrGroup;
        high = isMcp(pin) ? (mcpLevels & mcpBit(pin)) : (digitalRead(pin) == HIGH);
        activeHigh = l.activeHigh;
    } else {  // LINE_MUX_CH
        const MuxGroup &g = cfg::MUXES[l.pinOrGroup];
        writeSelect(g.select, g.bits, l.index);
        high = pinRead(g.data);
        activeHigh = g.activeHigh;
    }
    return high == activeHigh;
}

// Logs e.g. "MAKE  PAD7        R11 x C6". Unmapped spots show as "?".
void logKeyEvent(uint16_t key, bool pressed) {
    char name[LABEL_LEN];
    char where[2 * LABEL_LEN + 4];
    if (key < MATRIX_KEYS) {
        const uint8_t d = key / cfg::READ_COUNT;
        const uint8_t r = key % cfg::READ_COUNT;
        char dn[LABEL_LEN], rn[LABEL_LEN];
        strcpy_P(name, cfg::KEY_NAMES[d][r]);
        strcpy_P(dn, cfg::DRIVE_NAMES[d]);
        strcpy_P(rn, cfg::READ_NAMES[r]);
        snprintf(where, sizeof(where), "%s x %s", dn, rn);
    } else {
        const uint8_t k = key - MATRIX_KEYS;
        strcpy_P(name, cfg::DIRECT_KEY_NAMES[k]);
        strcpy_P(where, cfg::DIRECT_PIN_NAMES[k]);
    }
    char buf[64];
    snprintf(buf, sizeof(buf), "%-5s %-11s %s", pressed ? "MAKE" : "BREAK", name[0] ? name : "?", where);
    Serial.println(buf);
}

uint16_t keyCode(uint16_t key) {
    if (key < MATRIX_KEYS) {
        return pgm_read_word(&cfg::KEYMAP[key / cfg::READ_COUNT][key % cfg::READ_COUNT]);
    }
    return cfg::DIRECT_KEYS[key - MATRIX_KEYS].code;
}

void updateKey(uint16_t key, bool pressed) {
    const uint8_t now = (uint8_t)millis();

    if (primingScan) {
        rawState[key] = pressed;
        rawChangeMs[key] = now;
        if (pressed != keyState[key]) {
            keyState[key] = pressed;
            Serial.print("At start-up, reads as pressed: ");
            logKeyEvent(key, pressed);
        }
        return;
    }

    // Any change in the raw reading restarts the debounce window.
    if (pressed != rawState[key]) {
        rawState[key] = pressed;
        rawChangeMs[key] = now;
        return;
    }

    if (pressed != keyState[key] && (uint8_t)(now - rawChangeMs[key]) >= cfg::DEBOUNCE_MS) {
        keyState[key] = pressed;
        logKeyEvent(key, pressed);
        keysOutEvent(keyCode(key), pressed);
    }
}
} // namespace

void initKeyboardPins() {
    // 1. Pin modes through the library, which also sets the MCP pull-ups.
    //    Latched LED data pins first: they may also be matrix lines, which
    //    are set up after them.
    for (uint8_t i = 0; i < cfg::LOCK_LED_COUNT; i++) {
        const LockLed &l = cfg::LOCK_LEDS[i];
        if (l.latchClock == NO_PIN) {
            pinSetupMode(l.pin, OUTPUT);
        } else {
            pinSetupMode(l.pin, INPUT_PULLUP);
            pinSetupMode(l.latchClock, OUTPUT);
        }
    }
    for (uint8_t g = 0; g < cfg::MUX_COUNT; g++) {
        for (uint8_t b = 0; b < cfg::MUXES[g].bits; b++) pinSetupMode(cfg::MUXES[g].select[b], OUTPUT);
        pinSetupMode(cfg::MUXES[g].data, INPUT_PULLUP);
    }
    for (uint8_t g = 0; g < cfg::DECODER_COUNT; g++)
        for (uint8_t b = 0; b < cfg::DECODERS[g].bits; b++) pinSetupMode(cfg::DECODERS[g].select[b], OUTPUT);
    for (uint8_t d = 0; d < cfg::DRIVE_COUNT; d++)
        if (cfg::DRIVE_LINES[d].kind == LINE_PIN) pinSetupMode(cfg::DRIVE_LINES[d].pinOrGroup, INPUT_PULLUP);
    for (uint8_t r = 0; r < cfg::READ_COUNT; r++)
        if (cfg::READ_LINES[r].kind == LINE_PIN) pinSetupMode(cfg::READ_LINES[r].pinOrGroup, INPUT_PULLUP);
    for (uint8_t k = 0; k < cfg::DIRECT_KEY_COUNT; k++) pinSetupMode(cfg::DIRECT_KEYS[k].pin, INPUT_PULLUP);

    // 2. From here on the MCP goes through the register cache.
    mcpLoadCache();

    // 3. Latch levels, written directly (see mcp_fast.h for why): driven
    //    pins LOW, so making one an output drives it low; select pins and
    //    latch clocks LOW; LEDs off. Pro Micro outputs get the same levels;
    //    Pro Micro inputs are left alone, since writing LOW would drop their
    //    pull-up. A decoder starts on output 0.
    uint16_t mask = 0, values = 0;
    auto setLevel = [&](uint8_t pin, bool high, bool isOutput) {
        if (isMcp(pin)) {
            mask |= mcpBit(pin);
            if (high) values |= mcpBit(pin);
        } else if (isOutput) {
            digitalWrite(pin, high ? HIGH : LOW);
        }
    };
    for (uint8_t d = 0; d < cfg::DRIVE_COUNT; d++)
        if (cfg::DRIVE_LINES[d].kind == LINE_PIN) setLevel(cfg::DRIVE_LINES[d].pinOrGroup, false, false);
    for (uint8_t g = 0; g < cfg::MUX_COUNT; g++)
        for (uint8_t b = 0; b < cfg::MUXES[g].bits; b++) setLevel(cfg::MUXES[g].select[b], false, true);
    for (uint8_t g = 0; g < cfg::DECODER_COUNT; g++)
        for (uint8_t b = 0; b < cfg::DECODERS[g].bits; b++) setLevel(cfg::DECODERS[g].select[b], false, true);
    for (uint8_t i = 0; i < cfg::LOCK_LED_COUNT; i++) {
        const LockLed &l = cfg::LOCK_LEDS[i];
        if (l.latchClock == NO_PIN) {
            setLevel(l.pin, !l.activeHigh, true);
        } else {
            setLevel(l.pin, false, false);
            setLevel(l.latchClock, false, true);
        }
    }
    if (mask) mcpWriteLatch(mask, values);

    // 4. The read order.
    uint8_t n = 0;
    for (uint8_t r = 0; r < cfg::READ_COUNT; r++)
        if (cfg::READ_LINES[r].kind == LINE_PIN) readOrder[n++] = r;
    for (uint8_t g = 0; g < cfg::MUX_COUNT; g++) {
        const uint8_t channels = 1 << cfg::MUXES[g].bits;
        for (uint8_t i = 0; i < channels; i++) {
            const uint8_t channel = i ^ (i >> 1);
            for (uint8_t r = 0; r < cfg::READ_COUNT; r++) {
                const Line &l = cfg::READ_LINES[r];
                if (l.kind == LINE_MUX_CH && l.pinOrGroup == g && l.index == channel) readOrder[n++] = r;
            }
        }
    }
}

void scanMatrix() {
    for (uint8_t d = 0; d < cfg::DRIVE_COUNT; d++) {
        driveLine(d, true);
        delayMicroseconds(cfg::SETTLE_US);
        const uint16_t mcpLevels = readHasMcpPins() ? mcpReadAll() : 0;
        for (uint8_t i = 0; i < cfg::READ_COUNT; i++) {
            const uint8_t r = readOrder[i];
            updateKey(uint16_t(d) * cfg::READ_COUNT + r, readLinePressed(r, mcpLevels));
        }
        driveLine(d, false);
    }
    for (uint8_t k = 0; k < cfg::DIRECT_KEY_COUNT; k++) {
        updateKey(MATRIX_KEYS + k, !pinRead(cfg::DIRECT_KEYS[k].pin));  // switch to ground
    }
}

void primeMatrix() {
    primingScan = true;
    scanMatrix();
    primingScan = false;
}
