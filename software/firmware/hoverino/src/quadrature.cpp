// SPDX-License-Identifier: CC-BY-NC-4.0
#include "quadrature.h"
#include "config.h"

// Index (old AB << 2) | new AB. +1 along 00 -> 01 -> 11 -> 10 -> 00, -1 the other way.
static const int8_t STEP[16] = {0, +1, -1, 0, -1, 0, 0, +1, +1, 0, 0, -1, 0, -1, +1, 0};

int8_t Quadrature::update(uint8_t ab) {
  ab &= 3;
  int8_t s = STEP[(last_ << 2) | ab];
  last_ = ab;
  if (s != 0 && steps_ > -1000 && steps_ < 1000) steps_ += s;
  return s;
}

int8_t Quadrature::takeDetents() {
  const int16_t n = cfg::TRANSITIONS_PER_DETENT;
  int16_t d = steps_ / n;   // truncates towards zero, so the remainder keeps its sign
  steps_ -= d * n;
  if (d > 127) d = 127;
  if (d < -127) d = -127;
  return (int8_t)(cfg::ENCODER_REVERSED ? -d : d);
}
