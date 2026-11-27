// Hoverino firmware: the air levitator of the Automazione course, for the classroom demos.
// SPDX-License-Identifier: CC-BY-NC-4.0
//
// Arduino Uno R3. Blower PWM on D3 (L298N enable), VL53L0X on I2C (A4/A5). The pins of the panel
// (SH1106 OLED, encoder, buttons) are in hw_pins.h. See the README beside this folder.
//
// Every 50 ms: read the sensor, run App::period() (software fault, safety, control), write the PWM,
// send one D line and any E lines. Between periods: serial commands, panel inputs, one display row.
// All decisions are in src/ (unit-tested on the PC); this file only wires them up.

#include <Wire.h>
#include "src/config.h"
#include "src/app.h"
#include "src/protocol.h"
#include "src/screen.h"
#include "hw_sensor.h"
#include "hw_inputs.h"
#include "hw_display.h"
#include "hw_storage.h"
#include "hw_pins.h"

static const uint8_t PIN_PWM = pins::PWM;
static const uint32_t SAVE_INTERVAL_MS = 10000;   // EEPROM writes at most this often
static const uint16_t LATE_MS = 10;               // a period starting this late counts as an overrun

static App app(defaultSettings());
static LineReader reader;
static Screen screen;
static Stats stats = {0, 0};
static uint32_t nextPeriod = 0;
static uint32_t lastSave = 0;
static bool savePending = false;
static float lastDistance = cfg::FAR_DISTANCE_MM;
static const uint16_t DISPLAY_PAUSE_MS = 5000;
static bool displayPaused = false;
static uint32_t displayPausedAt = 0;

static void sendLine(const char* s) { Serial.println(s); }

// Prints a gain with three decimals, without Print::printFloat (saves flash).
static void printGain(float g) {
  const long m = lroundf(g * 1000.0f);
  Serial.print(m / 1000);
  Serial.print('.');
  const long f = m % 1000;
  if (f < 100) Serial.print('0');
  if (f < 10) Serial.print('0');
  Serial.print(f);
}

static void printQuery() {
  const Settings& s = app.settings();
  const Gains g = app.gains();                 // those of the scenario step, if one is running
  const Telemetry& t = app.telemetry();
  Serial.print(F("# Hoverino firmware ")); Serial.println((const __FlashStringHelper*)cfg::VERSION);
  Serial.print(F("# mode=")); Serial.print(modeLetter(app.supervisor().mode()));
  Serial.print(F(" state=")); Serial.print(app.supervisor().state() == RunState::RUNNING ? 'R' : 'S');
  Serial.print(F(" ref=")); Serial.print(s.ref_mm);
  Serial.print(F(" kp=")); printGain(g.kp);
  Serial.print(F(" ki=")); printGain(g.ki);
  Serial.print(F(" kd=")); printGain(g.kd);
  Serial.print(F(" aw=")); Serial.print(s.antiwindup);
  Serial.print(F(" fault=")); Serial.print((int)app.fault());
  Serial.print(F(" alarm=")); Serial.println((int)app.alarm());
  Serial.print(F("# sensor=")); Serial.print(sensorPresent() ? F("present") : F("missing"));
  Serial.print(F(" h_raw=")); Serial.print(t.h_raw_mm);
  Serial.print(F(" max_period_ms=")); Serial.print(stats.maxPeriodMs);
  Serial.print(F(" overruns=")); Serial.println(stats.overruns);
}

static void readSerial() {
  while (Serial.available()) {
    if (!reader.feed((char)Serial.read(), millis())) continue;
    const Command c = parseLine(reader.line());
    if (c.type == Cmd::QUERY) {
      printQuery();
    } else if (!app.command(c)) {
      Serial.print(F("# ERR "));
      if (reader.line()[0] == '\x01') Serial.println(F("bad or too long line"));
      else Serial.println(reader.line());
    }
  }
}

static void runPeriod(uint32_t now) {
  const uint32_t t0 = millis();
  float d = lastDistance;
  const Reading st = sensorTake(now, &d);
  if (st == Reading::VALID) lastDistance = d;
  const uint8_t pwm = app.period(now, st, heightFromDistance(lastDistance));
  analogWrite(PIN_PWM, pwm);

  char line[64];
  formatData(app.telemetry(), line, sizeof(line));
  sendLine(line);
  AppEvent e;
  int16_t arg;
  while (app.popEvent(&e, &arg)) {
    formatEvent(now, e, arg, line, sizeof(line));
    sendLine(line);
  }

  // Display. If an I2C transfer times out (a loose wire holding the bus), the display is left
  // alone for a while: each row would otherwise cost dozens of 25 ms timeouts per period.
  if (displayPaused && millis() - displayPausedAt >= DISPLAY_PAUSE_MS) {
    displayPaused = false;
    displayInvalidate();
  }
  if (!displayPaused) {
    Wire.clearWireTimeoutFlag();
    render(app, stats, &screen);
    displayUpdate(screen);
    if (Wire.getWireTimeoutFlag()) {
      Wire.clearWireTimeoutFlag();
      displayPaused = true;
      displayPausedAt = millis();
      Serial.println(F("# I2C timeout: display paused for 5 s"));
    }
  }

  // Settings: saved only while the blower is stopped, because each EEPROM byte takes 3.4 ms.
  if (app.takeSettingsDirty()) savePending = true;
  if (savePending && app.supervisor().state() == RunState::STOPPED && now - lastSave >= SAVE_INTERVAL_MS) {
    storageSave(app.settings());
    lastSave = now;
    savePending = false;
  }

  const uint32_t took = millis() - t0;
  if (took > stats.maxPeriodMs) stats.maxPeriodMs = (uint16_t)took;
}

void setup() {
  pinMode(PIN_PWM, OUTPUT);
  analogWrite(PIN_PWM, 0);   // blower off until an explicit START
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);
  Wire.setWireTimeout(25000, true);   // a loose wire must not hang the bus
  displayBegin();
  Wire.setClock(400000);
  sensorBegin();
  inputsBegin();
  app = App(storageLoad());
  Serial.print(F("# Hoverino firmware ")); Serial.println((const __FlashStringHelper*)cfg::VERSION);
  Serial.println(F("# D,t_ms,mode,state,h_mm,h_raw_mm,status,pwm,ref_mm,fault,p,i,d"));
  if (!sensorPresent()) Serial.println(F("# sensor missing, retrying every second"));
  nextPeriod = millis();
}

void loop() {
  const uint32_t now = millis();
  sensorPoll(now);
  readSerial();
  inputsPoll(app, now);
  if ((int32_t)(now - nextPeriod) >= 0) {
    if (now - nextPeriod >= LATE_MS) {
      stats.overruns++;
      nextPeriod = now;   // do not try to catch up: the period restarts from now
    }
    nextPeriod += cfg::TS_MS;
    runPeriod(now);
  }
}
