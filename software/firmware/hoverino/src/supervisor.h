// Run state, mode and safety rules.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <stdint.h>
#include "types.h"

class Supervisor {
 public:
  void start(uint32_t t_ms);       // RUNNING; clears the alarm and restarts the timers
  void stop(Alarm a = Alarm::NONE);
  void setMode(Mode m);            // always stops the blower
  // Call once per period. pc_cmd: a U command arrived since the previous period.
  // Returns true if the safety rules have just stopped the blower. The limits are times on the
  // clock, so they hold even if periods are late:
  //   PID/NET: no VALID reading for cfg::ONBOARD_SENSOR_TIMEOUT_MS -> SENSOR_LOST;
  //   PC: no VALID reading for cfg::PC_SENSOR_TIMEOUT_MS -> SENSOR_LOST;
  //       no command for cfg::PC_WATCHDOG_MS -> PC_LOST.
  bool period(uint32_t t_ms, Reading status, bool pc_cmd);
  RunState state() const { return state_; }
  Mode mode() const { return mode_; }
  Alarm alarm() const { return alarm_; }
  void clearAlarm() { alarm_ = Alarm::NONE; }

 private:
  RunState state_ = RunState::STOPPED;
  Mode mode_ = Mode::PID;
  Alarm alarm_ = Alarm::NONE;
  uint32_t lastValid_ = 0;
  uint32_t lastCmd_ = 0;
};
