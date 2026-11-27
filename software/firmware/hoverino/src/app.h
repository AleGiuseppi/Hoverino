// Hoverino application logic: the panel as a remote control, the menu, serial commands and
// one control period. Independent of the hardware: the sketch feeds it and applies its outputs.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <stdint.h>
#include "types.h"
#include "settings.h"
#include "pid.h"
#include "measurement.h"
#include "supervisor.h"
#include "protocol.h"
#include "scenario.h"

enum class Ui : uint8_t { KNOB_UP, KNOB_DOWN, PUSH, CONFIRM, BACK, BACK_LONG };

// Menu items, in display order. SENSOR and INFO are read-only.
enum class Item : uint8_t { SCENARIO, MODE, PRESET, KP, KI, KD, ANTIWINDUP, FAULT, SENSOR, INFO, COUNT };

class App {
 public:
  explicit App(const Settings& s);

  // Panel input. Main screen: knob = reference, PUSH = menu, CONFIRM = start / NEXT,
  // BACK = stop / clear alarm, BACK_LONG = stop. Menu: knob = cursor or value, PUSH = edit,
  // BACK = cancel edit or close, CONFIRM = close.
  // In a scenario (chosen in the menu): PUSH = next step instead of the menu, and BACK, once the
  // blower is stopped and no alarm is shown, leaves the scenario. Every step starts from rest: a
  // PUSH while running stops the blower, and it starts again by itself when the ball is down.
  void ui(Ui e, uint32_t now_ms);

  // Serial command. Returns false if it must be answered with "# ERR". QUERY is answered by the sketch.
  bool command(const Command& c);

  // One control period: software fault, safety, control. Returns the PWM to apply.
  uint8_t period(uint32_t t_ms, Reading raw_status, float h_raw_mm);
  const Telemetry& telemetry() const { return tel_; }

  // Events for the serial line, oldest first.
  bool popEvent(AppEvent* e, int16_t* arg);

  bool menuOpen() const { return menuOpen_; }
  Item cursor() const { return cursor_; }
  bool editing() const { return editing_; }
  Mode shownMode() const { return editing_ && cursor_ == Item::MODE ? pendingMode_ : sup_.mode(); }

  // Scenario in progress (1..SCENARIO_COUNT, 0 = none) and its step (0-based).
  uint8_t scenario() const { return scenario_; }
  uint8_t scenarioStep() const { return step_; }
  // True between a change of step and the automatic restart: the ball is coming down.
  bool scenarioWaiting() const { return restart_; }
  uint8_t shownScenario() const { return editing_ && cursor_ == Item::SCENARIO ? pendingScenario_ : scenario_; }
  // The gains the controller uses now: those of the scenario step, or the settings.
  Gains gains() const { return scenario_ ? scenarioGains(scenario_, step_) : set_.gains; }

  const Settings& settings() const { return set_; }
  // True once after a change worth saving: a menu closed with changes, or the knob moved the reference.
  bool takeSettingsDirty();

  Fault fault() const { return faults_.get(); }
  Alarm alarm() const { return sup_.alarm(); }
  Reading rawStatus() const { return rawStatus_; }
  const Supervisor& supervisor() const { return sup_; }

 private:
  bool start();
  void stop();
  void changeMode(Mode m);
  void setFault(Fault f);
  void closeMenu(bool applyPendingMode = true);   // false on timeout: an unconfirmed mode is dropped
  void enterScenario(uint8_t scenario);
  void leaveScenario();
  void nextScenarioStep();
  void editValue(int8_t dir);
  void push(AppEvent e, int16_t arg = 0);

  Settings set_;
  Supervisor sup_;
  Pid pid_;
  FaultInjector faults_;
  Telemetry tel_;

  // Menu.
  bool menuOpen_ = false;
  bool editing_ = false;
  bool changedInMenu_ = false;
  bool dirty_ = false;
  Item cursor_ = Item::SCENARIO;
  Mode pendingMode_ = Mode::PID;

  // Scenario. Its gains and its reference are not settings: nothing of it is saved.
  uint8_t scenario_ = 0;
  uint8_t step_ = 0;
  uint8_t pendingScenario_ = 0;
  int16_t refBeforeScenario_ = 0;
  bool restart_ = false;          // start again when the ball has come to rest
  uint8_t restCount_ = 0;
  uint32_t restartSince_ = 0;
  Settings backup_;
  Fault backupFault_ = Fault::NONE;
  uint32_t lastUi_ = 0;
  uint32_t now_ = 0;   // latest time seen in ui() or period(), for commands that carry no time

  // Measurement and PC command.
  float lastRawH_ = 0;
  float lastSeenH_ = 0;
  Reading rawStatus_ = Reading::INVALID;
  uint8_t pcPwm_ = 0;
  bool pcCmd_ = false;

  // Event queue.
  static const uint8_t QUEUE = 4;
  AppEvent evType_[QUEUE];
  int16_t evArg_[QUEUE];
  uint8_t evHead_ = 0, evCount_ = 0;
};
