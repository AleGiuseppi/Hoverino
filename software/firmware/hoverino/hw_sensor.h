// VL53L0X sensor, Pololu library, continuous ranging read without waiting.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include "src/types.h"

void sensorBegin();
// Call as often as possible: reads a new sample when the sensor has one, and retries the
// initialisation once a second while the sensor is missing.
void sensorPoll(uint32_t now_ms);
// Call once per period. VALID or INVALID for a sample that arrived since the previous call;
// STALE if none arrived but the last one is recent; INVALID if none arrived for
// SENSOR_STALE_LIMIT_MS (a hung sensor must not look stale forever) or the sensor is missing.
Reading sensorTake(uint32_t now_ms, float* distance_mm);
bool sensorPresent();
