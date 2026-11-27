// SH1106 128x64 OLED through the U8x8 text API (no frame buffer in RAM).
// On the hardware I2C bus or on two ordinary pins, as hw_pins.h says.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include "src/screen.h"

void displayBegin();
// Writes at most one row that differs from what is on the display (a double-size row counts as one).
// Call once per period: a full refresh then takes a few periods, and the I2C bus is never busy for long.
// On the software bus a row takes about twice as long as on the hardware bus.
void displayUpdate(const Screen& s);
// Forgets what is on the display, so that every row is drawn again (after an I2C error).
void displayInvalidate();
