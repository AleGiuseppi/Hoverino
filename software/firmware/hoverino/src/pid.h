// The on-board PID of Lesson 9a.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <stdint.h>

struct Gains {
  float kp, ki, kd;
};

// The gains of the Lesson 9a videos, plus CUSTOM for gains edited by hand.
enum class Preset : uint8_t { P_LOW, P_HIGH, P_I, PID, CUSTOM };
Gains presetGains(Preset p);   // CUSTOM returns the PID preset

// Same algorithm as demo_video.ino: derivative on the measurement, and, with anti-windup on,
// conditional integration (the last integral step is undone when the output saturates).
// Output in PWM units, clamped to 0..255. The integral is kept within +-10000 in any case.
class Pid {
 public:
  void reset(float h_mm);
  float update(float ref_mm, float h_mm, const Gains& g, bool antiwindup, float dt);
  float p = 0, i = 0, d = 0;   // terms of the last update, in PWM units

 private:
  float last_h_ = 0;
};
