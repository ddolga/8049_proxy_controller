#include "mcp_fast.h"
#include <Wire.h>

namespace {
constexpr uint8_t REG_IODIR = 0x00;
constexpr uint8_t REG_GPIO = 0x12;
constexpr uint8_t REG_OLAT = 0x14;

uint8_t address = 0x20;
uint8_t iodir[2];
uint8_t olat[2];

constexpr uint8_t portOf(uint8_t pin) { return pin >> 3; }
constexpr uint8_t maskOf(uint8_t pin) { return 1 << (pin & 7); }

void writeReg(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(address);
    Wire.write(reg);
    Wire.write(value);
    Wire.endTransmission();
}

// Reads `count` registers from `reg` on. With IOCON.SEQOP = 0 (the
// power-on default) the address steps from port A to port B.
void readRegs(uint8_t reg, uint8_t *out, uint8_t count) {
    Wire.beginTransmission(address);
    Wire.write(reg);
    Wire.endTransmission(false);
    Wire.requestFrom(address, count);
    for (uint8_t i = 0; i < count; i++) out[i] = Wire.read();
}
} // namespace

void mcpFastBegin(uint8_t i2cAddress) { address = i2cAddress; }

void mcpLoadCache() {
    readRegs(REG_IODIR, iodir, 2);
    readRegs(REG_OLAT, olat, 2);
}

void mcpSetDirection(uint8_t pin, bool input) {
    const uint8_t port = portOf(pin);
    const uint8_t value = input ? (iodir[port] | maskOf(pin)) : (iodir[port] & ~maskOf(pin));
    if (value != iodir[port]) {
        iodir[port] = value;
        writeReg(REG_IODIR + port, value);
    }
}

void mcpWriteLatch(uint16_t mask, uint16_t values) {
    for (uint8_t port = 0; port < 2; port++) {
        const uint8_t m = mask >> (8 * port);
        const uint8_t v = values >> (8 * port);
        const uint8_t next = (olat[port] & ~m) | (v & m);
        if (next != olat[port]) {
            olat[port] = next;
            writeReg(REG_OLAT + port, next);
        }
    }
}

bool mcpLatchBit(uint8_t pin) { return olat[portOf(pin)] & maskOf(pin); }

uint16_t mcpReadAll() {
    uint8_t gpio[2];
    readRegs(REG_GPIO, gpio, 2);
    return gpio[0] | (uint16_t(gpio[1]) << 8);
}

bool mcpReadPin(uint8_t pin) {
    uint8_t gpio;
    readRegs(REG_GPIO + portOf(pin), &gpio, 1);
    return gpio & maskOf(pin);
}
