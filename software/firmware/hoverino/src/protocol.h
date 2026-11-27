// Hoverino serial protocol: command parsing and line formatting.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <stdint.h>
#include "types.h"

enum class Cmd : uint8_t { NONE, PWM, START, STOP, MODE, REF, GAINS, ANTIWINDUP, FAULT, SCENARIO, QUERY, ERROR };

struct Command {
  Cmd type = Cmd::NONE;
  int16_t value = 0;      // PWM, reference, anti-windup flag, fault number, or scenario (-1: next step)
  Mode mode = Mode::PID;  // for MODE
  float gains[3] = {0, 0, 0};   // for GAINS: kp, ki, kd
};

// Collects characters into lines. feed() returns true when a line is complete; line() is valid
// until the next feed(). '\r' is ignored. A line that is too long, or contains a byte that is not
// printable ASCII (noise when the port opens), is returned as "\x01", which parseLine() rejects.
// A partial line is dropped if more than 100 ms pass between two bytes, so leftover noise does not
// swallow the next command.
class LineReader {
 public:
  bool feed(char c, uint32_t now_ms);
  const char* line() const { return buf_; }

 private:
  static const uint8_t SIZE = 32;
  char buf_[SIZE] = {0};
  uint8_t len_ = 0;
  bool bad_ = false;
  bool started_ = false;
  uint32_t lastByte_ = 0;
};

// Parses one command line: "U <0..255>", "S", "X", "M <C|I|N>", "R <0..500>", "G <kp> <ki> <kd>"
// (each 0..10), "A <0|1>", "F <0..4>", "N <0..3>" (start a scenario, 0 leaves it), "N" (its next step),
// "?". An empty line gives NONE; anything else invalid gives ERROR.
Command parseLine(const char* s);

// "D,<t>,<mode>,<state>,<h>,<h_raw>,<status>,<pwm>,<ref>,<fault>,<p>,<i>,<d>" (p, i, d clamped to +-999).
// Returns the length written, without the terminating zero.
uint8_t formatData(const Telemetry& t, char* buf, uint8_t n);

// "E,<t>,START" / "STOP" / "NEXT" / "ALARM,SENSOR|PC" / "MODE,<letter>" / "FAULT,<0..4>" /
// "SCN,<n>" (n = 10 * scenario + step, both from 1; 0 when the scenario ends).
uint8_t formatEvent(uint32_t t_ms, AppEvent e, int16_t arg, char* buf, uint8_t n);
