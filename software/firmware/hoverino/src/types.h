// Hoverino firmware: shared types.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <stdint.h>

enum class Mode : uint8_t { PC, PID, NET };
enum class RunState : uint8_t { STOPPED, RUNNING };
enum class Reading : uint8_t { VALID = 0, STALE = 1, INVALID = 2 };
enum class Fault : uint8_t { NONE = 0, FREEZE = 1, OFFSET = 2, SPIKES = 3, DROPOUT = 4 };
enum class Alarm : uint8_t { NONE, SENSOR_LOST, PC_LOST };
enum class AppEvent : uint8_t { START, STOP, NEXT, ALARM, MODE, FAULT, SCENARIO };

// Letter used for a mode on the serial line and in the M command: C = PC, I = PID, N = NET.
char modeLetter(Mode m);

// One period of telemetry, as sent in the D line.
struct Telemetry {
  uint32_t t_ms = 0;
  Mode mode = Mode::PID;
  RunState state = RunState::STOPPED;
  int16_t h_mm = 0;       // height seen by the controller (after the software fault, held when not valid)
  int16_t h_raw_mm = 0;   // height from the sensor, before the software fault
  Reading status = Reading::INVALID;   // status of the height seen by the controller
  uint8_t pwm = 0;
  int16_t ref_mm = 0;
  Fault fault = Fault::NONE;
  int16_t p = 0, i = 0, d = 0;   // PID terms in PWM units, 0 outside PID mode
};
