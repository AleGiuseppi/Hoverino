// Settings kept in EEPROM across resets.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <stdint.h>
#include "types.h"
#include "pid.h"

struct Settings {
  uint8_t version;
  Mode mode;
  Preset preset;
  Gains gains;
  uint8_t antiwindup;   // 0 or 1
  int16_t ref_mm;
  uint8_t checksum;
};

const uint8_t SETTINGS_VERSION = 1;

Settings defaultSettings();                   // PID mode, PID preset, anti-windup on, reference 300 mm
void seal(Settings* s);                       // sets version and checksum
bool isValid(const Settings& s);              // version, checksum and every field in range
Settings settingsOrDefault(const Settings& stored);
