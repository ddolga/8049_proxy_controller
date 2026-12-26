// Sending keys to the PC, and showing the lock states it sends back.
#pragma once
#include <stdint.h>

void keysOutBegin();

// A debounced key change. code is a kbd key code (0 = nothing to send).
void keysOutEvent(uint16_t code, bool pressed);

// Call every loop: retries a report the PC didn't take, and updates the
// lock LEDs when the PC changes Num/Caps/Scroll Lock.
void keysOutPoll();
