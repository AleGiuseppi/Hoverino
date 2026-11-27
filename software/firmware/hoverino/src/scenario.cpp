// SPDX-License-Identifier: CC-BY-NC-4.0
#include "scenario.h"
#include "pgm.h"

// The values come from runs on the first prototype (20/11/2026): see the README of the firmware,
// "Scenarios", for what each step shows.
static const Gains P_STEPS[] PROGMEM = {
    {0.30f, 0.0f, 0.0f}, {0.40f, 0.0f, 0.0f}, {0.50f, 0.0f, 0.0f}, {0.60f, 0.0f, 0.0f}};
static const Gains I_STEPS[] PROGMEM = {
    {0.30f, 0.00f, 0.0f}, {0.30f, 0.03f, 0.0f}, {0.30f, 0.05f, 0.0f}, {0.30f, 0.15f, 0.0f}};
static const Gains D_STEPS[] PROGMEM = {
    {0.50f, 0.20f, 0.00f}, {0.50f, 0.20f, 0.06f}, {0.50f, 0.20f, 0.20f}, {0.50f, 0.20f, 0.80f}};

static const uint8_t STEPS[SCENARIO_COUNT] = {
    sizeof(P_STEPS) / sizeof(Gains), sizeof(I_STEPS) / sizeof(Gains), sizeof(D_STEPS) / sizeof(Gains)};
// Scenario 1 needs a high reference: P alone gives Kp times the error and nothing else, and the
// ball leaves its seat only above PWM 105-115.
static const int16_t REFERENCE[SCENARIO_COUNT] = {400, 300, 300};

uint8_t scenarioSteps(uint8_t scenario) {
  return (scenario >= 1 && scenario <= SCENARIO_COUNT) ? STEPS[scenario - 1] : 0;
}

Gains scenarioGains(uint8_t scenario, uint8_t step) {
  const Gains* table = scenario == 2 ? I_STEPS : (scenario == 3 ? D_STEPS : P_STEPS);
  if (step >= scenarioSteps(scenario)) {
    table = P_STEPS;
    step = 0;
  }
  Gains g;
  memcpy_P(&g, &table[step], sizeof(g));
  return g;
}

char scenarioLetter(uint8_t scenario) { return scenario == 2 ? 'i' : (scenario == 3 ? 'd' : 'p'); }

int16_t scenarioReference(uint8_t scenario) {
  return (scenario >= 1 && scenario <= SCENARIO_COUNT) ? REFERENCE[scenario - 1] : 300;
}
