// SPDX-License-Identifier: CC-BY-NC-4.0
#include "settings.h"
#include "config.h"
#include <string.h>

static uint8_t mix(uint8_t sum, const void* p, uint8_t n) {
  const uint8_t* b = (const uint8_t*)p;
  for (uint8_t k = 0; k < n; k++) sum = (uint8_t)((sum << 1 | sum >> 7) ^ b[k]);
  return sum;
}

// Field by field, so that padding bytes (on the PC) never enter the checksum.
static uint8_t checksumOf(const Settings& s) {
  uint8_t c = 0xA5;
  c = mix(c, &s.version, 1);
  c = mix(c, &s.mode, 1);
  c = mix(c, &s.preset, 1);
  c = mix(c, &s.gains.kp, 4);
  c = mix(c, &s.gains.ki, 4);
  c = mix(c, &s.gains.kd, 4);
  c = mix(c, &s.antiwindup, 1);
  c = mix(c, &s.ref_mm, 2);
  return c;
}

Settings defaultSettings() {
  Settings s;
  memset(&s, 0, sizeof(s));
  s.mode = Mode::PID;
  s.preset = Preset::PID;
  s.gains = presetGains(Preset::PID);
  s.antiwindup = 1;
  s.ref_mm = cfg::REF_DEFAULT_MM;
  seal(&s);
  return s;
}

void seal(Settings* s) {
  s->version = SETTINGS_VERSION;
  s->checksum = checksumOf(*s);
}

static bool gainOk(float g) { return g >= 0.0f && g <= cfg::GAIN_MAX; }   // false for NaN too

bool isValid(const Settings& s) {
  return s.version == SETTINGS_VERSION && s.checksum == checksumOf(s) &&
         (uint8_t)s.mode <= (uint8_t)Mode::NET && (uint8_t)s.preset <= (uint8_t)Preset::CUSTOM &&
         gainOk(s.gains.kp) && gainOk(s.gains.ki) && gainOk(s.gains.kd) && s.antiwindup <= 1 &&
         s.ref_mm >= 0 && s.ref_mm <= cfg::REF_CMD_MAX_MM;
}

Settings settingsOrDefault(const Settings& stored) {
  return isValid(stored) ? stored : defaultSettings();
}
