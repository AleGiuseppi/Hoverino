// SPDX-License-Identifier: CC-BY-NC-4.0
#include "protocol.h"
#include "config.h"
#include "pgm.h"
#include <stdio.h>
#include <string.h>

char modeLetter(Mode m) {
  switch (m) {
    case Mode::PC: return 'C';
    case Mode::PID: return 'I';
    default: return 'N';
  }
}

bool LineReader::feed(char c, uint32_t now_ms) {
  if (started_ && (uint32_t)(now_ms - lastByte_) > 100) {   // stale partial line: drop it
    len_ = 0;
    bad_ = false;
    started_ = false;
  }
  lastByte_ = now_ms;
  if (c == '\r') return false;
  if (c == '\n') {
    if (bad_) {
      buf_[0] = '\x01';
      buf_[1] = 0;
    } else {
      buf_[len_] = 0;
    }
    len_ = 0;
    bad_ = false;
    started_ = false;
    return true;
  }
  started_ = true;
  const uint8_t u = (uint8_t)c;
  if ((u < 0x20 && c != '\t') || u > 0x7E || len_ >= SIZE - 1) {
    bad_ = true;
    return false;
  }
  if (!bad_) buf_[len_++] = c;
  return false;
}

// Splits s (modified in place) into at most max tokens separated by spaces. Returns the count,
// or max + 1 if there are more.
static uint8_t tokenize(char* s, char** tok, uint8_t max) {
  uint8_t n = 0;
  while (*s) {
    while (*s == ' ' || *s == '\t') *s++ = 0;
    if (!*s) break;
    if (n == max) return max + 1;
    tok[n++] = s;
    while (*s && *s != ' ' && *s != '\t') s++;
  }
  return n;
}

// Unsigned decimal with at most `decimals` digits after an optional point ("12", "0.5", ".5", "2.").
// The result is scaled by 10^decimals. No sign, no exponent. Smaller than strtol + strtod on the AVR.
static bool parseFixed(const char* s, uint8_t decimals, long maxScaled, long* out) {
  long v = 0;
  uint8_t intDigits = 0, fracDigits = 0;
  bool point = false;
  for (; *s; s++) {
    if (*s == '.' && !point && decimals > 0) {
      point = true;
      continue;
    }
    if (*s < '0' || *s > '9') return false;
    if (point) {
      if (++fracDigits > decimals) return false;
    } else if (++intDigits > 6) {
      return false;
    }
    v = v * 10 + (*s - '0');
  }
  if (intDigits + fracDigits == 0) return false;
  for (; fracDigits < decimals; fracDigits++) v *= 10;
  if (v > maxScaled) return false;
  *out = v;
  return true;
}

static bool toInt(const char* s, long hi, int16_t* out) {
  long v;
  if (!parseFixed(s, 0, hi, &v)) return false;
  *out = (int16_t)v;
  return true;
}

static bool toGain(const char* s, float* out) {
  long milli;
  if (!parseFixed(s, 3, (long)(cfg::GAIN_MAX * 1000), &milli)) return false;
  *out = milli / 1000.0f;
  return true;
}

Command parseLine(const char* line) {
  Command c;
  char buf[40];
  strncpy(buf, line, sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = 0;
  char* tok[5];
  uint8_t n = tokenize(buf, tok, 4);
  if (n == 0) return c;   // empty line: NONE
  c.type = Cmd::ERROR;
  if (n > 4 || strlen(tok[0]) != 1) return c;
  const uint8_t args = n - 1;
  switch (tok[0][0]) {
    case 'U':
      if (args == 1 && toInt(tok[1], 255, &c.value)) c.type = Cmd::PWM;
      break;
    case 'S':
      if (args == 0) c.type = Cmd::START;
      break;
    case 'X':
      if (args == 0) c.type = Cmd::STOP;
      break;
    case '?':
      if (args == 0) c.type = Cmd::QUERY;
      break;
    case 'M':
      if (args == 1 && strlen(tok[1]) == 1) {
        const char m = tok[1][0];
        if (m == 'C') { c.mode = Mode::PC; c.type = Cmd::MODE; }
        if (m == 'I') { c.mode = Mode::PID; c.type = Cmd::MODE; }
        if (m == 'N') { c.mode = Mode::NET; c.type = Cmd::MODE; }
      }
      break;
    case 'R':
      if (args == 1 && toInt(tok[1], cfg::REF_CMD_MAX_MM, &c.value)) c.type = Cmd::REF;
      break;
    case 'A':
      if (args == 1 && toInt(tok[1], 1, &c.value)) c.type = Cmd::ANTIWINDUP;
      break;
    case 'F':
      if (args == 1 && toInt(tok[1], 4, &c.value)) c.type = Cmd::FAULT;
      break;
    case 'N':
      if (args == 0) {
        c.value = -1;
        c.type = Cmd::SCENARIO;
      } else if (args == 1 && toInt(tok[1], 3, &c.value)) {
        c.type = Cmd::SCENARIO;
      }
      break;
    case 'G':
      if (args == 3 && toGain(tok[1], &c.gains[0]) && toGain(tok[2], &c.gains[1]) && toGain(tok[3], &c.gains[2]))
        c.type = Cmd::GAINS;
      break;
    default:
      break;
  }
  return c;
}

static int clamp999(int16_t v) { return v > 999 ? 999 : (v < -999 ? -999 : v); }

static uint8_t finish(int len, uint8_t n) {
  if (len < 0) len = 0;
  return (uint8_t)(len < n ? len : n - 1);
}

uint8_t formatData(const Telemetry& t, char* buf, uint8_t n) {
  int len = snprintf_P(buf, n, PSTR("D,%lu,%c,%c,%d,%d,%d,%d,%d,%d,%d,%d,%d"),
                       (unsigned long)t.t_ms, modeLetter(t.mode), t.state == RunState::RUNNING ? 'R' : 'S',
                       (int)t.h_mm, (int)t.h_raw_mm, (int)t.status, (int)t.pwm, (int)t.ref_mm, (int)t.fault,
                       clamp999(t.p), clamp999(t.i), clamp999(t.d));
  return finish(len, n);
}

uint8_t formatEvent(uint32_t t_ms, AppEvent e, int16_t arg, char* buf, uint8_t n) {
  char what[16];
  switch (e) {
    case AppEvent::START: strcpy_P(what, PSTR("START")); break;
    case AppEvent::STOP: strcpy_P(what, PSTR("STOP")); break;
    case AppEvent::NEXT: strcpy_P(what, PSTR("NEXT")); break;
    case AppEvent::ALARM:
      if (arg == (int16_t)Alarm::PC_LOST) strcpy_P(what, PSTR("ALARM,PC"));
      else strcpy_P(what, PSTR("ALARM,SENSOR"));
      break;
    case AppEvent::MODE: snprintf_P(what, sizeof(what), PSTR("MODE,%c"), modeLetter((Mode)arg)); break;
    case AppEvent::FAULT: snprintf_P(what, sizeof(what), PSTR("FAULT,%d"), (int)arg); break;
    case AppEvent::SCENARIO: snprintf_P(what, sizeof(what), PSTR("SCN,%d"), (int)arg); break;
    default: what[0] = 0; break;
  }
  return finish(snprintf_P(buf, n, PSTR("E,%lu,%s"), (unsigned long)t_ms, what), n);
}
