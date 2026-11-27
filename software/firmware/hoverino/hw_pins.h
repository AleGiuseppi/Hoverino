// Where each wire goes on the Arduino Uno R3. The only file to change when the wiring changes.
// SPDX-License-Identifier: CC-BY-NC-4.0
//
// In the development tree the bring-up sketches keep a copy of this file (tools/sync_bringup.py copies it,
// and the host tests complain if the copies differ).
#pragma once
#include <stdint.h>

// 1: the wiring of the diagram (in the hardware folder). The display shares the hardware I2C bus
//    (A4/A5, the same as the SDA/SCL pins) with the sensor.
// 2: first prototype (20/11/2026). The whole M75-1.3 module is on D6-D12, display included: the
//    display then has its own I2C bus, driven in software. The sensor stays on A4/A5.
#define HOVERINO_WIRING 2

namespace pins {

// Blower: enable input of the L298N. Do not move it without checking the PWM frequency.
const uint8_t PWM = 3;

#if HOVERINO_WIRING == 1

#define HOVERINO_DISPLAY_SOFT_I2C 0
const uint8_t TRA = 2;    // encoder A
const uint8_t TRB = 4;    // encoder B
const uint8_t PSH = 5;    // encoder push
const uint8_t CON = 6;    // CONFIRM button
const uint8_t BAK = 7;    // BACK button
const uint8_t DISPLAY_SDA = 18;   // A4: not used by the code, the Wire library owns the pin
const uint8_t DISPLAY_SCL = 19;   // A5

#elif HOVERINO_WIRING == 2

// The module's pins in the order of its connector, from D12 down. Not from D13: that pin also
// drives the on-board LED, which holds it low (a button there never reads as released).
#define HOVERINO_DISPLAY_SOFT_I2C 1
const uint8_t CON = 12;   // CONFIRM button
const uint8_t DISPLAY_SDA = 11;
const uint8_t DISPLAY_SCL = 10;
const uint8_t PSH = 9;    // encoder push
const uint8_t TRA = 8;    // encoder A
const uint8_t TRB = 7;    // encoder B
const uint8_t BAK = 6;    // BACK button

#else
#error "HOVERINO_WIRING must be 1 or 2"
#endif

// Pins the panel may use: D2, D4-D12 and A0-A3 (14-17). D0/D1 are the serial port, D3 is the
// blower, D13 has the on-board LED, A4/A5 (18/19) are the hardware I2C bus of the sensor.
constexpr bool freeForPanel(uint8_t p) { return p == 2 || (p >= 4 && p <= 12) || (p >= 14 && p <= 17); }
constexpr bool allDifferent(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e) {
  return a != b && a != c && a != d && a != e && b != c && b != d && b != e && c != d && c != e && d != e;
}
static_assert(freeForPanel(TRA) && freeForPanel(TRB) && freeForPanel(PSH) && freeForPanel(CON) && freeForPanel(BAK),
              "panel pins must be D2, D4-D12 or A0-A3");
static_assert(allDifferent(TRA, TRB, PSH, CON, BAK), "two panel signals are on the same pin");
#if HOVERINO_DISPLAY_SOFT_I2C
static_assert(freeForPanel(DISPLAY_SDA) && freeForPanel(DISPLAY_SCL) && DISPLAY_SDA != DISPLAY_SCL,
              "display pins must be D2, D4-D12 or A0-A3");
static_assert(allDifferent(DISPLAY_SDA, TRA, TRB, PSH, CON) && allDifferent(DISPLAY_SCL, TRA, TRB, PSH, CON) &&
              DISPLAY_SDA != BAK && DISPLAY_SCL != BAK, "a display pin is also used by the panel");
#endif

}  // namespace pins
