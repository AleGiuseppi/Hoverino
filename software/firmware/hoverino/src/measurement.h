// Sensor reading rules and software faults.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <stdint.h>
#include "types.h"

// Classifies one VL53L0X sample, with the rules of demo_video.ino:
//   I2C error, status register 0xFF or range > 8191 (a failed read returns all ones) -> INVALID;
//   device status 6 or 9 (phase fail) or range 8190/8191 -> nothing in range, read as
//   cfg::FAR_DISTANCE_MM (ball at the bottom); range 0 -> INVALID; otherwise VALID.
// range_status_reg is the raw RESULT_RANGE_STATUS register (device status in bits 6..3).
// distance_mm is written only for a VALID reading.
Reading classify(bool i2c_ok, uint8_t range_status_reg, uint16_t range_mm, float* distance_mm);

// Height of the ball from the sensor distance, clamped to 0..cfg::H_TUBE_MM.
float heightFromDistance(float distance_mm);

// Software faults, applied to the height seen by the controller.
class FaultInjector {
 public:
  // h_now: the height seen at this moment, held by FREEZE.
  void set(Fault f, float h_now);
  Fault get() const { return fault_; }
  void apply(Reading* status, float* h_mm);

 private:
  Fault fault_ = Fault::NONE;
  float frozen_ = 0;
  uint32_t rng_ = 2463534242u;
  uint32_t next();
};
