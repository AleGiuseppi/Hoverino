// Quadrature decoder for the EC11 encoder.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <stdint.h>

class Quadrature {
 public:
  // ab = (A << 1) | B. Returns +1 or -1 for a valid step, 0 for no change or an invalid jump.
  // Safe to call from an interrupt; takeDetents() must then be called with interrupts disabled.
  int8_t update(uint8_t ab);
  // Whole detents since the last call (cfg::TRANSITIONS_PER_DETENT steps each); the rest is kept.
  int8_t takeDetents();

 private:
  uint8_t last_ = 0;
  int16_t steps_ = 0;
};
