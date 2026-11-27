// SPDX-License-Identifier: CC-BY-NC-4.0
#include "supervisor.h"
#include "config.h"

void Supervisor::start(uint32_t t_ms) {
  state_ = RunState::RUNNING;
  alarm_ = Alarm::NONE;
  lastValid_ = t_ms;
  lastCmd_ = t_ms;
}

void Supervisor::stop(Alarm a) {
  state_ = RunState::STOPPED;
  if (a != Alarm::NONE) alarm_ = a;
}

void Supervisor::setMode(Mode m) {
  stop();
  mode_ = m;
}

bool Supervisor::period(uint32_t t_ms, Reading status, bool pc_cmd) {
  if (state_ != RunState::RUNNING) return false;
  const bool pc = mode_ == Mode::PC;
  if (pc_cmd) lastCmd_ = t_ms;
  if (pc && (uint32_t)(t_ms - lastCmd_) >= cfg::PC_WATCHDOG_MS) {
    stop(Alarm::PC_LOST);
    return true;
  }
  if (status == Reading::VALID) lastValid_ = t_ms;
  const uint16_t limit = pc ? cfg::PC_SENSOR_TIMEOUT_MS : cfg::ONBOARD_SENSOR_TIMEOUT_MS;
  if ((uint32_t)(t_ms - lastValid_) >= limit) {
    stop(Alarm::SENSOR_LOST);
    return true;
  }
  return false;
}
