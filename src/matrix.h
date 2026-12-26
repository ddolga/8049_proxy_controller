// The keyboard matrix, scanned as described by keyboard_config.h.
#pragma once

// Sets up every pin the configuration uses. Needs the MCP23017 started.
void initKeyboardPins();

// One scan of the whole matrix and the direct keys. Changes that have
// passed the debounce are logged and sent on to keys_out.
void scanMatrix();

// The first scan after start-up: records keys that already read as pressed
// and logs them, but sends nothing to the PC.
void primeMatrix();
