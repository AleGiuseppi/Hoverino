// SPDX-License-Identifier: CC-BY-NC-4.0
#include "measurement.h"
#include "config.h"

Reading classify(bool i2c_ok, uint8_t range_status_reg, uint16_t range_mm, float* distance_mm) {
  // A failed I2C read returns all ones (the Pololu library does not flag a failed read phase).
  if (!i2c_ok || range_status_reg == 0xFF || range_mm > 8191) return Reading::INVALID;
  const uint8_t device_status = (range_status_reg >> 3) & 0x0F;
  if (device_status == 6 || device_status == 9 || range_mm >= 8190) {
    *distance_mm = cfg::FAR_DISTANCE_MM;
    return Reading::VALID;
  }
  if (range_mm == 0) return Reading::INVALID;
  *distance_mm = range_mm;
  return Reading::VALID;
}

float heightFromDistance(float distance_mm) {
  float h = cfg::H_TUBE_MM - distance_mm;
  if (h < 0) h = 0;
  if (h > cfg::H_TUBE_MM) h = cfg::H_TUBE_MM;
  return h;
}

void FaultInjector::set(Fault f, float h_now) {
  fault_ = f;
  frozen_ = h_now;
}

uint32_t FaultInjector::next() {   // xorshift32
  rng_ ^= rng_ << 13;
  rng_ ^= rng_ >> 17;
  rng_ ^= rng_ << 5;
  return rng_;
}

void FaultInjector::apply(Reading* status, float* h_mm) {
  switch (fault_) {
    case Fault::NONE:
      break;
    case Fault::FREEZE:
      *status = Reading::VALID;
      *h_mm = frozen_;
      break;
    case Fault::OFFSET:
      if (*status == Reading::VALID) *h_mm += cfg::FAULT_OFFSET_MM;
      break;
    case Fault::SPIKES:
      if (*status == Reading::VALID) {
        const uint32_t r = next();
        if (r % 100 < cfg::FAULT_SPIKE_PERCENT) *h_mm += (r & 0x10000u) ? cfg::FAULT_SPIKE_MM : -cfg::FAULT_SPIKE_MM;
      }
      break;
    case Fault::DROPOUT:
      *status = Reading::INVALID;
      break;
  }
}
