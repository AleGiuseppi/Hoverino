// SPDX-License-Identifier: CC-BY-NC-4.0
#include "screen.h"
#include "config.h"
#include "pgm.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// The name functions copy a string kept in flash into out (at least 8 bytes).
static void modeName(Mode m, char* out) {
  switch (m) {
    case Mode::PC: strcpy_P(out, PSTR("PC")); break;
    case Mode::PID: strcpy_P(out, PSTR("PID")); break;
    default: strcpy_P(out, PSTR("NET")); break;
  }
}

static void presetName(Preset p, char* out) {
  switch (p) {
    case Preset::P_LOW: strcpy_P(out, PSTR("P low")); break;
    case Preset::P_HIGH: strcpy_P(out, PSTR("P high")); break;
    case Preset::P_I: strcpy_P(out, PSTR("PI")); break;
    case Preset::PID: strcpy_P(out, PSTR("PID")); break;
    default: strcpy_P(out, PSTR("custom")); break;
  }
}

static void faultName(Fault f, char* out) {
  switch (f) {
    case Fault::FREEZE: strcpy_P(out, PSTR("freeze")); break;
    case Fault::OFFSET: strcpy_P(out, PSTR("offset")); break;
    case Fault::SPIKES: strcpy_P(out, PSTR("spikes")); break;
    case Fault::DROPOUT: strcpy_P(out, PSTR("drop")); break;
    default: strcpy_P(out, PSTR("none")); break;
  }
}

// Pads row to 16 characters with spaces.
static void pad(char* row) {
  size_t n = strlen(row);
  while (n < 16) row[n++] = ' ';
  row[16] = 0;
}

static void gainText(float g, char* out, uint8_t n) {
  const long c = lroundf(g * 100.0f);
  snprintf_P(out, n, PSTR("%ld.%02ld"), c / 100, c % 100);
}

// label (in flash) on the left, value (in RAM) right-aligned, in [ ] if edited; 16 characters in all.
// Built by hand: avr-libc does not print "%*s" (it stops the output there), although the PC does.
static void itemRow(char* row, const char* labelP, const char* value, bool edited) {
  char v[12];
  if (edited) snprintf_P(v, sizeof(v), PSTR("[%s]"), value);
  else snprintf_P(v, sizeof(v), PSTR("%s"), value);
  strcpy_P(row, labelP);
  uint8_t n = (uint8_t)strlen(row);
  const uint8_t width = (uint8_t)strlen(v);
  uint8_t start = width < 16 ? (uint8_t)(16 - width) : 0;
  if (start < n + 1) start = (uint8_t)(n + 1);   // at least one space after the label
  while (n < start && n < 16) row[n++] = ' ';
  for (uint8_t k = 0; v[k] != 0 && n < 16; k++) row[n++] = v[k];
  row[n] = 0;
  pad(row);
}

// Row 7: an alarm or a software fault if there is one; otherwise empty (false is returned).
static bool statusRow(const App& app, Screen* s) {
  char name[8];
  if (app.alarm() == Alarm::SENSOR_LOST) {
    strcpy_P(s->text[7], PSTR("! SENSOR LOST"));
    s->inverse |= 1 << 7;
  } else if (app.alarm() == Alarm::PC_LOST) {
    strcpy_P(s->text[7], PSTR("! PC LOST"));
    s->inverse |= 1 << 7;
  } else if (app.fault() != Fault::NONE) {
    faultName(app.fault(), name);
    snprintf_P(s->text[7], 17, PSTR("FAULT %s"), name);
  } else {
    return false;
  }
  return true;
}

static void heightRow(const Telemetry& t, Screen* s) {
  if (t.status == Reading::INVALID) strcpy_P(s->text[1], PSTR("h  ---mm"));
  else snprintf_P(s->text[1], 17, PSTR("h %4dmm"), (int)t.h_mm);
}

// Scenario screen: the gain being tuned in large type under the height.
static void renderScenario(const App& app, Screen* s) {
  const Telemetry& t = app.telemetry();
  const bool running = app.supervisor().state() == RunState::RUNNING;
  const uint8_t n = app.scenario();
  const char letter = scenarioLetter(n);
  const Gains g = app.gains();
  char v[8], w[8];
  snprintf_P(s->text[0], 17, PSTR("%c gain %u/%u  %s"), (char)(letter - 32), (unsigned)(app.scenarioStep() + 1),
             (unsigned)scenarioSteps(n), running ? "RUN" : "STOP");
  heightRow(t, s);
  gainText(letter == 'p' ? g.kp : (letter == 'i' ? g.ki : g.kd), v, sizeof(v));
  snprintf_P(s->text[3], 17, PSTR("K%c  %s"), letter, v);
  s->big = (1 << 1) | (1 << 3);
  snprintf_P(s->text[5], 17, PSTR("r %3d   PWM %3d"), (int)t.ref_mm, (int)t.pwm);
  // The two gains the scenario keeps fixed.
  gainText(letter == 'p' ? g.ki : g.kp, v, sizeof(v));
  gainText(letter == 'd' ? g.ki : g.kd, w, sizeof(w));
  snprintf_P(s->text[6], 17, PSTR("K%c %s  K%c %s"), letter == 'p' ? 'i' : 'p', v, letter == 'd' ? 'i' : 'd', w);
  if (!statusRow(app, s)) {
    if (running) snprintf_P(s->text[7], 17, PSTR("push = next K%c"), letter);
    else if (app.scenarioWaiting()) strcpy_P(s->text[7], PSTR("wait: ball down"));
    else strcpy_P(s->text[7], PSTR("CONFIRM = start"));
  }
  pad(s->text[0]);
  pad(s->text[5]);
  pad(s->text[6]);
  pad(s->text[7]);
}

static void renderMain(const App& app, Screen* s) {
  const Telemetry& t = app.telemetry();
  const Supervisor& sup = app.supervisor();
  char name[8];
  modeName(sup.mode(), name);
  snprintf_P(s->text[0], 17, PSTR("%-12s%s"), name, sup.state() == RunState::RUNNING ? "RUN " : "STOP");
  heightRow(t, s);
  snprintf_P(s->text[3], 17, PSTR("r %4dmm"), (int)t.ref_mm);
  s->big = (1 << 1) | (1 << 3);

  char bar[9];
  const uint8_t cells = (uint8_t)((uint16_t)t.pwm * 8 / 255);
  for (uint8_t k = 0; k < 8; k++) bar[k] = k < cells ? '#' : ' ';
  bar[8] = 0;
  snprintf_P(s->text[6], 17, PSTR("PWM %3d %s"), (int)t.pwm, bar);

  if (!statusRow(app, s) && sup.state() == RunState::STOPPED) strcpy_P(s->text[7], PSTR("CONFIRM = start"));
  pad(s->text[0]);
  pad(s->text[6]);
  pad(s->text[7]);
}

static void renderItem(const App& app, const Stats& stats, Item it, char* row) {
  const Settings& set = app.settings();
  const bool edited = app.editing() && app.cursor() == it;
  char v[12];
  switch (it) {
    case Item::SCENARIO:
      switch (app.shownScenario()) {
        case 1: strcpy_P(v, PSTR("1 P")); break;
        case 2: strcpy_P(v, PSTR("2 PI")); break;
        case 3: strcpy_P(v, PSTR("3 PID")); break;
        default: strcpy_P(v, PSTR("off")); break;
      }
      itemRow(row, PSTR("Scenario"), v, edited);
      break;
    case Item::MODE: modeName(app.shownMode(), v); itemRow(row, PSTR("Mode"), v, edited); break;
    case Item::PRESET: presetName(set.preset, v); itemRow(row, PSTR("Preset"), v, edited); break;
    case Item::KP: gainText(set.gains.kp, v, sizeof(v)); itemRow(row, PSTR("Kp"), v, edited); break;
    case Item::KI: gainText(set.gains.ki, v, sizeof(v)); itemRow(row, PSTR("Ki"), v, edited); break;
    case Item::KD: gainText(set.gains.kd, v, sizeof(v)); itemRow(row, PSTR("Kd"), v, edited); break;
    case Item::ANTIWINDUP:
      strcpy_P(v, set.antiwindup ? PSTR("on") : PSTR("off"));
      itemRow(row, PSTR("Anti-windup"), v, edited);
      break;
    case Item::FAULT: faultName(app.fault(), v); itemRow(row, PSTR("Fault"), v, edited); break;
    case Item::SENSOR:
      if (app.rawStatus() == Reading::INVALID) strcpy_P(v, PSTR("--- bad"));
      else snprintf_P(v, sizeof(v), PSTR("%d %s"), (int)app.telemetry().h_raw_mm,
                      app.rawStatus() == Reading::VALID ? "ok" : "old");
      itemRow(row, PSTR("Sensor"), v, false);
      break;
    default: {
      char version[8];
      strcpy_P(version, cfg::VERSION);
      snprintf_P(row, 17, PSTR("v%s %3ums x%u"), version, (unsigned)stats.maxPeriodMs, (unsigned)stats.overruns);
      pad(row);
      break;
    }
  }
}

void render(const App& app, const Stats& stats, Screen* s) {
  for (uint8_t r = 0; r < 8; r++) s->text[r][0] = 0;
  s->big = 0;
  s->inverse = 0;
  if (!app.menuOpen()) {
    if (app.scenario()) renderScenario(app, s);
    else renderMain(app, s);
  } else {
    const uint8_t cursor = (uint8_t)app.cursor();
    const uint8_t first = cursor > 7 ? cursor - 7 : 0;
    for (uint8_t r = 0; r < 8 && first + r < (uint8_t)Item::COUNT; r++) {
      renderItem(app, stats, (Item)(first + r), s->text[r]);
      if (first + r == cursor) s->inverse |= 1 << r;
    }
  }
  for (uint8_t r = 0; r < 8; r++) {
    if (r > 0 && (s->big & (1 << (r - 1)))) continue;   // lower half of a big row: stays empty
    if (s->text[r][0] == 0 && !(s->big & (1 << r))) pad(s->text[r]);
  }
}
