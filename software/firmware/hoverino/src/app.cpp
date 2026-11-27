// SPDX-License-Identifier: CC-BY-NC-4.0
#include "app.h"
#include "config.h"
#include <math.h>

App::App(const Settings& s) : set_(settingsOrDefault(s)) {
  if (set_.mode == Mode::NET && !cfg::NET_AVAILABLE) set_.mode = Mode::PID;
  sup_.setMode(set_.mode);
  backup_ = set_;
  tel_.mode = set_.mode;
  tel_.ref_mm = set_.ref_mm;
}

void App::push(AppEvent e, int16_t arg) {
  if (evCount_ == QUEUE) return;   // full: the newest event is dropped
  const uint8_t k = (uint8_t)((evHead_ + evCount_) % QUEUE);
  evType_[k] = e;
  evArg_[k] = arg;
  evCount_++;
}

bool App::popEvent(AppEvent* e, int16_t* arg) {
  if (evCount_ == 0) return false;
  *e = evType_[evHead_];
  *arg = evArg_[evHead_];
  evHead_ = (uint8_t)((evHead_ + 1) % QUEUE);
  evCount_--;
  return true;
}

bool App::takeSettingsDirty() {
  const bool d = dirty_;
  dirty_ = false;
  return d;
}

bool App::start() {
  if (sup_.mode() == Mode::NET && !cfg::NET_AVAILABLE) return false;
  if (sup_.mode() != Mode::PC && rawStatus_ == Reading::INVALID) {
    // On board there is nothing to control without a reading: refuse, and say why on the display.
    if (sup_.alarm() != Alarm::SENSOR_LOST) push(AppEvent::ALARM, (int16_t)Alarm::SENSOR_LOST);
    sup_.stop(Alarm::SENSOR_LOST);
    return false;
  }
  pid_.reset(lastSeenH_);
  pcPwm_ = 0;
  pcCmd_ = false;
  restart_ = false;
  sup_.start(now_);
  push(AppEvent::START);
  return true;
}

void App::stop() {
  if (sup_.state() == RunState::RUNNING) push(AppEvent::STOP);
  sup_.stop();
  restart_ = false;
}

void App::changeMode(Mode m) {
  if (m == sup_.mode()) return;
  stop();
  sup_.setMode(m);
  set_.mode = m;
  if (menuOpen_) changedInMenu_ = true;   // a mode chosen on the panel is saved
  push(AppEvent::MODE, (int16_t)m);
}

void App::setFault(Fault f) {
  if (f == faults_.get()) return;
  faults_.set(f, lastSeenH_);
  push(AppEvent::FAULT, (int16_t)f);
}

void App::closeMenu(bool applyPendingMode) {
  if (editing_ && cursor_ == Item::MODE && applyPendingMode) changeMode(pendingMode_);
  menuOpen_ = false;
  editing_ = false;
  if (changedInMenu_) dirty_ = true;
  changedInMenu_ = false;
}

static float stepGain(float g, float step, int8_t dir) {
  float v = g + dir * step;
  if (v < 0) v = 0;
  if (v > cfg::GAIN_MAX) v = cfg::GAIN_MAX;
  return roundf(v * 100.0f) / 100.0f;   // keeps repeated steps exact to two decimals
}

static bool modeAvailable(Mode m) { return m != Mode::NET || cfg::NET_AVAILABLE; }

void App::enterScenario(uint8_t scenario) {
  stop();                                      // a scenario starts from rest, with CONFIRM
  changeMode(Mode::PID);
  if (scenario_ == 0) refBeforeScenario_ = set_.ref_mm;
  scenario_ = scenario;
  step_ = 0;
  set_.ref_mm = scenarioReference(scenario);
  menuOpen_ = false;
  editing_ = false;
  if (changedInMenu_) dirty_ = true;
  changedInMenu_ = false;
  push(AppEvent::SCENARIO, (int16_t)(scenario * 10 + 1));
}

void App::leaveScenario() {
  if (scenario_ == 0) return;
  scenario_ = 0;
  step_ = 0;
  restart_ = false;
  set_.ref_mm = refBeforeScenario_;
  push(AppEvent::SCENARIO, 0);
}

void App::nextScenarioStep() {               // after the last step, the first again
  step_ = (uint8_t)((step_ + 1) % scenarioSteps(scenario_));
  push(AppEvent::SCENARIO, (int16_t)(scenario_ * 10 + step_ + 1));
  if (sup_.state() == RunState::RUNNING) {     // every step starts from rest: see period()
    stop();
    restart_ = true;
    restCount_ = 0;
    restartSince_ = now_;
  }
}

void App::editValue(int8_t dir) {
  switch (cursor_) {
    case Item::SCENARIO: {
      const int8_t s = (int8_t)pendingScenario_ + dir;
      if (s >= 0 && s <= (int8_t)SCENARIO_COUNT) pendingScenario_ = (uint8_t)s;
      return;   // started when editing ends
    }
    case Item::MODE: {
      int8_t m = (int8_t)pendingMode_;
      do {
        m += dir;
      } while (m >= 0 && m <= (int8_t)Mode::NET && !modeAvailable((Mode)m));
      if (m >= 0 && m <= (int8_t)Mode::NET) pendingMode_ = (Mode)m;
      return;   // applied when editing ends
    }
    case Item::PRESET: {
      int8_t p = (int8_t)set_.preset + dir;
      if (p < 0 || p > (int8_t)Preset::CUSTOM) return;
      set_.preset = (Preset)p;
      if (set_.preset != Preset::CUSTOM) set_.gains = presetGains(set_.preset);
      break;
    }
    case Item::KP: set_.gains.kp = stepGain(set_.gains.kp, cfg::KP_STEP, dir); set_.preset = Preset::CUSTOM; break;
    case Item::KI: set_.gains.ki = stepGain(set_.gains.ki, cfg::KI_STEP, dir); set_.preset = Preset::CUSTOM; break;
    case Item::KD: set_.gains.kd = stepGain(set_.gains.kd, cfg::KD_STEP, dir); set_.preset = Preset::CUSTOM; break;
    case Item::ANTIWINDUP: set_.antiwindup = set_.antiwindup ? 0 : 1; break;
    case Item::FAULT: {
      int8_t f = (int8_t)faults_.get() + dir;
      if (f < 0 || f > (int8_t)Fault::DROPOUT) return;
      setFault((Fault)f);
      return;   // faults are not saved
    }
    default: return;
  }
  changedInMenu_ = true;
}

void App::ui(Ui e, uint32_t now_ms) {
  lastUi_ = now_ms;
  now_ = now_ms;
  if (e == Ui::BACK_LONG) {
    stop();
    return;
  }
  if (!menuOpen_) {
    switch (e) {
      case Ui::KNOB_UP:
      case Ui::KNOB_DOWN: {
        int16_t r = set_.ref_mm + (e == Ui::KNOB_UP ? cfg::REF_STEP_MM : -cfg::REF_STEP_MM);
        if (r > cfg::REF_MAX_MM) r = cfg::REF_MAX_MM;
        if (r < cfg::REF_MIN_MM) r = cfg::REF_MIN_MM;
        if (r != set_.ref_mm) {
          set_.ref_mm = r;
          if (!scenario_) dirty_ = true;       // the reference of a scenario is not a setting
        }
        break;
      }
      case Ui::PUSH:
        if (scenario_) {
          nextScenarioStep();
          break;
        }
        menuOpen_ = true;
        editing_ = false;
        changedInMenu_ = false;
        cursor_ = Item::SCENARIO;
        break;
      case Ui::CONFIRM:
        if (sup_.state() == RunState::STOPPED) start();
        else push(AppEvent::NEXT);
        break;
      case Ui::BACK:
        if (sup_.state() == RunState::RUNNING) stop();
        else if (sup_.alarm() != Alarm::NONE) sup_.clearAlarm();
        else leaveScenario();
        break;
      default:
        break;
    }
    return;
  }
  // Menu open.
  if (!editing_) {
    switch (e) {
      case Ui::KNOB_UP:
        if ((uint8_t)cursor_ + 1 < (uint8_t)Item::COUNT) cursor_ = (Item)((uint8_t)cursor_ + 1);
        break;
      case Ui::KNOB_DOWN:
        if ((uint8_t)cursor_ != 0) cursor_ = (Item)((uint8_t)cursor_ - 1);
        break;
      case Ui::PUSH:
        if (cursor_ == Item::SENSOR || cursor_ == Item::INFO) break;
        editing_ = true;
        backup_ = set_;
        backupFault_ = faults_.get();
        pendingMode_ = sup_.mode();
        pendingScenario_ = 0;
        break;
      case Ui::CONFIRM:
      case Ui::BACK:
        closeMenu();
        break;
      default:
        break;
    }
    return;
  }
  // Editing a value.
  switch (e) {
    case Ui::KNOB_UP: editValue(+1); break;
    case Ui::KNOB_DOWN: editValue(-1); break;
    case Ui::PUSH:
      if (cursor_ == Item::MODE) changeMode(pendingMode_);
      editing_ = false;
      if (cursor_ == Item::SCENARIO && pendingScenario_ != 0) enterScenario(pendingScenario_);
      break;
    case Ui::BACK: {
      const Mode keep = set_.mode;
      set_ = backup_;
      set_.mode = keep;
      setFault(backupFault_);
      editing_ = false;
      break;
    }
    case Ui::CONFIRM:
      closeMenu();
      break;
    default:
      break;
  }
}

bool App::command(const Command& c) {
  switch (c.type) {
    case Cmd::NONE:
    case Cmd::QUERY:
      return true;
    case Cmd::ERROR:
      return false;
    case Cmd::PWM:
      if (sup_.mode() == Mode::PC && sup_.state() == RunState::RUNNING) {
        pcPwm_ = (uint8_t)c.value;
        pcCmd_ = true;
      }
      return true;
    case Cmd::START:
      return sup_.state() == RunState::RUNNING ? true : start();
    case Cmd::STOP:
      stop();
      return true;
    case Cmd::MODE:
      if (!modeAvailable(c.mode)) return false;
      leaveScenario();                         // the PC takes over
      changeMode(c.mode);
      return true;
    case Cmd::REF:
      set_.ref_mm = c.value;
      return true;
    case Cmd::GAINS:
      leaveScenario();                         // the PC takes over
      set_.gains.kp = c.gains[0];
      set_.gains.ki = c.gains[1];
      set_.gains.kd = c.gains[2];
      set_.preset = Preset::CUSTOM;
      return true;
    case Cmd::ANTIWINDUP:
      set_.antiwindup = c.value ? 1 : 0;
      return true;
    case Cmd::FAULT:
      setFault((Fault)c.value);
      return true;
    case Cmd::SCENARIO:
      if (c.value < 0) {
        if (!scenario_) return false;
        nextScenarioStep();
      } else if (c.value == 0) {
        leaveScenario();
      } else {
        enterScenario((uint8_t)c.value);
      }
      return true;
  }
  return false;
}

static int16_t roundTerm(float v) {
  if (v > 30000.0f) return 30000;
  if (v < -30000.0f) return -30000;
  return (int16_t)lroundf(v);
}

uint8_t App::period(uint32_t t_ms, Reading raw_status, float h_raw_mm) {
  now_ = t_ms;
  if (menuOpen_ && (uint32_t)(t_ms - lastUi_) >= cfg::MENU_TIMEOUT_MS) closeMenu(false);

  // Measurement: the raw reading, then the height seen by the controller.
  rawStatus_ = raw_status;
  if (raw_status == Reading::VALID) lastRawH_ = h_raw_mm;
  Reading seen = raw_status;
  float h = raw_status == Reading::VALID ? h_raw_mm : lastSeenH_;
  faults_.apply(&seen, &h);
  if (seen == Reading::VALID) lastSeenH_ = h;
  else h = lastSeenH_;

  // Safety.
  // A real sensor loss counts even while a software fault (FREEZE) makes the seen height look valid.
  const Reading safety = raw_status == Reading::INVALID ? Reading::INVALID : seen;
  if (sup_.period(t_ms, safety, pcCmd_)) push(AppEvent::ALARM, (int16_t)sup_.alarm());
  pcCmd_ = false;

  // Scenario: after a change of step, start again once the ball has come to rest.
  if (restart_) {
    if (sup_.alarm() != Alarm::NONE || (uint32_t)(t_ms - restartSince_) >= cfg::SCENARIO_REST_TIMEOUT_MS) {
      restart_ = false;
    } else if (seen == Reading::VALID && h <= cfg::SCENARIO_REST_MM) {
      if (++restCount_ >= cfg::SCENARIO_REST_PERIODS) start();
    } else {
      restCount_ = 0;
    }
  }

  // Control.
  uint8_t pwm = 0;
  tel_.p = tel_.i = tel_.d = 0;
  if (sup_.state() == RunState::RUNNING) {
    if (sup_.mode() == Mode::PC) {
      pwm = pcPwm_;
    } else if (sup_.mode() == Mode::PID) {
      pwm = (uint8_t)pid_.update(set_.ref_mm, h, gains(), set_.antiwindup != 0, cfg::TS_S);
      tel_.p = roundTerm(pid_.p);
      tel_.i = roundTerm(pid_.i);
      tel_.d = roundTerm(pid_.d);
    }
  } else {
    pcPwm_ = 0;
  }

  tel_.t_ms = t_ms;
  tel_.mode = sup_.mode();
  tel_.state = sup_.state();
  tel_.h_mm = (int16_t)lroundf(h);
  tel_.h_raw_mm = (int16_t)lroundf(lastRawH_);
  tel_.status = seen;
  tel_.pwm = pwm;
  tel_.ref_mm = set_.ref_mm;
  tel_.fault = faults_.get();
  return pwm;
}
