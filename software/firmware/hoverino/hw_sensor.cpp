// SPDX-License-Identifier: CC-BY-NC-4.0
#include <Arduino.h>
#include <Wire.h>
#include <VL53L0X.h>
#include "hw_sensor.h"
#include "src/measurement.h"

static VL53L0X sensor;
static bool present = false;
static uint32_t lastInitTry = 0;
static uint8_t i2cErrors = 0;

static bool fresh = false;           // a sample arrived since the last sensorTake()
static Reading freshStatus = Reading::INVALID;
static float freshDistance = 0;
static uint32_t lastSampleAt = 0;

static const uint16_t SENSOR_STALE_LIMIT_MS = 150;    // three periods without a sample -> INVALID
static const uint16_t SENSOR_SILENT_LIMIT_MS = 500;   // then the sensor is initialised again
static const uint8_t I2C_ERROR_LIMIT = 20;            // as above, after this many I2C errors

static const uint8_t REG_SOFT_RESET = 0xBF;   // SOFT_RESET_GO2_SOFT_RESET_N
static const uint8_t REG_MODEL_ID = 0xC0;     // reads 0xEE on a VL53L0X that has booted

// Software reset: the sensor restarts as after power-on, whatever the previous run of the sketch
// left it doing (the Uno is reset far more often than the sensor loses power).
// Do NOT call stopContinuous() here instead. Before init() it writes 0 into register 0x91, a
// factory value that init() reads and startContinuous() writes back at every start. With that
// value lost the sensor still answers, but 95 % of its samples say "nothing in range", and it
// stays so until a reset (found on the prototype, 20/11/2026).
static bool softReset() {
  sensor.writeReg(REG_SOFT_RESET, 0x00);
  if (sensor.last_status != 0) return false;
  delay(2);
  sensor.writeReg(REG_SOFT_RESET, 0x01);
  for (uint8_t i = 0; i < 25; i++) {          // the boot takes about 2 ms; give up after 50 ms
    delay(2);
    if (sensor.readReg(REG_MODEL_ID) == 0xEE && sensor.last_status == 0) return true;
  }
  return false;
}

static bool tryInit() {
  sensor.setTimeout(30);
  if (!softReset()) return false;
  if (!sensor.init()) return false;
  sensor.setMeasurementTimingBudget(33000);   // default budget, about 33 ms per sample
  sensor.startContinuous(0);                  // back-to-back
  return true;
}

void sensorBegin() {
  present = tryInit();
  lastInitTry = millis();
  lastSampleAt = lastInitTry;
}

bool sensorPresent() { return present; }

void sensorPoll(uint32_t now_ms) {
  if (!present) {
    if (now_ms - lastInitTry >= 1000) {
      lastInitTry = now_ms;
      present = tryInit();
      i2cErrors = 0;
      lastSampleAt = now_ms;
    }
    return;
  }
  // A sensor that answers but no longer measures (reset by a brown-out, for example) is
  // initialised again, as is one that keeps failing on the bus.
  if (now_ms - lastSampleAt >= SENSOR_SILENT_LIMIT_MS || i2cErrors >= I2C_ERROR_LIMIT) {
    present = false;
    lastInitTry = now_ms - 1000;   // retry at the next call
    return;
  }
  static uint32_t lastPoll = 0;
  if (now_ms - lastPoll < 2) return;   // ask the sensor at most every 2 ms: leaves the bus to the display
  lastPoll = now_ms;
  const uint8_t irq = sensor.readReg(VL53L0X::RESULT_INTERRUPT_STATUS);
  if (sensor.last_status != 0) {
    i2cErrors++;
    fresh = true;
    freshStatus = Reading::INVALID;
    return;
  }
  if ((irq & 0x07) == 0) return;   // no new sample yet
  const uint8_t statusReg = sensor.readReg(VL53L0X::RESULT_RANGE_STATUS);
  const bool statusOk = sensor.last_status == 0;
  const uint16_t range = sensor.readRangeContinuousMillimeters();   // returns at once, clears the flag
  const bool ok = statusOk && sensor.last_status == 0 && !sensor.timeoutOccurred();
  i2cErrors = ok ? 0 : i2cErrors + 1;
  freshStatus = classify(ok, statusReg, range, &freshDistance);   // 0xFF / 0xFFFF from a failed read -> INVALID
  fresh = true;
  if (ok) lastSampleAt = now_ms;
}

Reading sensorTake(uint32_t now_ms, float* distance_mm) {
  if (!present) return Reading::INVALID;
  if (fresh) {
    fresh = false;
    if (freshStatus == Reading::VALID) *distance_mm = freshDistance;
    return freshStatus;
  }
  return (now_ms - lastSampleAt >= SENSOR_STALE_LIMIT_MS) ? Reading::INVALID : Reading::STALE;
}
