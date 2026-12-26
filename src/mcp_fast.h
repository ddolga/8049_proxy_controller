// Fast MCP23017 access for the scan loop.
//
// The Adafruit library reads a register before every write, so each pin
// change costs two or more I2C transfers. Here the direction (IODIR) and
// output latch (OLAT) registers are cached, so each change is a single
// register write, and only when the value actually changes.
//
// Never use mcp.digitalWrite() on a pin this module manages, and never use
// it to set up the cache: it reads the GPIO register (the pins' input
// levels) and writes that back as the latch, so inputs with pull-ups end up
// latched HIGH. Use mcpWriteLatch() instead.
//
// Register addresses are for IOCON.BANK = 0, the power-on default.
// Port 0 is A (GPA0..7), port 1 is B (GPB0..7); a pin is 0..15.
#pragma once
#include <stdint.h>

void mcpFastBegin(uint8_t i2cAddress);

// Re-reads IODIR and OLAT into the cache. Call after any library call that
// changes them (mcp.pinMode), before using the functions below.
void mcpLoadCache();

// Direction bit: input (keeps the pull-up set up earlier) or output.
void mcpSetDirection(uint8_t pin, bool input);

// Sets the latch bits in `mask` (bit n = pin n) to the matching bits of
// `values`, with one register write per port that changes.
void mcpWriteLatch(uint16_t mask, uint16_t values);

bool mcpLatchBit(uint8_t pin);

// The input level of every pin, GPA0 in bit 0 to GPB7 in bit 15, read in
// one I2C transfer.
uint16_t mcpReadAll();

// The input level of one pin (reads only its port).
bool mcpReadPin(uint8_t pin);
