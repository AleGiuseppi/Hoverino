// Guided scenarios: short lists of gain settings that the lecturer steps through on the panel,
// to show what each term of the PID does. Scenario 1 varies Kp, 2 varies Ki, 3 varies Kd.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <stdint.h>
#include "pid.h"

const uint8_t SCENARIO_COUNT = 3;

// Number of steps of scenario 1..SCENARIO_COUNT; 0 for any other number.
uint8_t scenarioSteps(uint8_t scenario);
// Gains of a step (0-based). Out-of-range arguments give the first step of scenario 1.
Gains scenarioGains(uint8_t scenario, uint8_t step);
// The gain the scenario varies: 'p', 'i' or 'd'.
char scenarioLetter(uint8_t scenario);
// Reference set when the scenario starts, in mm.
int16_t scenarioReference(uint8_t scenario);
