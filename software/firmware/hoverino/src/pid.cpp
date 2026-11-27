// SPDX-License-Identifier: CC-BY-NC-4.0
#include "pid.h"

Gains presetGains(Preset p) {
  switch (p) {
    case Preset::P_LOW: return Gains{0.35f, 0.0f, 0.0f};
    case Preset::P_HIGH: return Gains{0.7f, 0.0f, 0.0f};
    case Preset::P_I: return Gains{0.5f, 0.2f, 0.0f};
    default: return Gains{0.5f, 0.2f, 0.2f};
  }
}

void Pid::reset(float h_mm) {
  p = i = d = 0;
  last_h_ = h_mm;
}

float Pid::update(float ref_mm, float h_mm, const Gains& g, bool antiwindup, float dt) {
  const float e = ref_mm - h_mm;
  const float di = g.ki * e * dt;
  i += di;
  p = g.kp * e;
  d = -g.kd * (h_mm - last_h_) / dt;
  last_h_ = h_mm;
  float u = p + i + d;
  if (antiwindup && (u < 0 || u > 255)) i -= di;
  if (i > 10000.0f) i = 10000.0f;
  if (i < -10000.0f) i = -10000.0f;
  if (u < 0) u = 0;
  if (u > 255) u = 255;
  return u;
}
