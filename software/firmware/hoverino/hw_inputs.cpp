// SPDX-License-Identifier: CC-BY-NC-4.0
#include <Arduino.h>
#include "hw_inputs.h"
#include "hw_pins.h"
#include "hw_fastpin.h"
#include "src/quadrature.h"
#include "src/button.h"

static const uint8_t PIN_TRA = pins::TRA;
static const uint8_t PIN_TRB = pins::TRB;
static const uint8_t PIN_PSH = pins::PSH;
static const uint8_t PIN_CON = pins::CON;
static const uint8_t PIN_BAK = pins::BAK;

static Quadrature quad;   // updated in the interrupt; read with interrupts disabled
static Button push, confirm, back;

static inline uint8_t readAB() {
  return (uint8_t)((FastPin<pins::TRA>::isHigh() ? 2 : 0) | (FastPin<pins::TRB>::isHigh() ? 1 : 0));
}

// The two encoder pins may be on any port, so the three pin-change vectors share one handler.
// Only the two encoder pins are enabled as interrupt sources.
ISR(PCINT0_vect) { quad.update(readAB()); }
ISR(PCINT1_vect, ISR_ALIASOF(PCINT0_vect));
ISR(PCINT2_vect, ISR_ALIASOF(PCINT0_vect));

static void enablePinChange(uint8_t pin) {
  *digitalPinToPCMSK(pin) |= _BV(digitalPinToPCMSKbit(pin));
  PCIFR = _BV(digitalPinToPCICRbit(pin));    // forget a change seen before this point
  PCICR |= _BV(digitalPinToPCICRbit(pin));
}

void inputsBegin() {
  pinMode(PIN_TRA, INPUT_PULLUP);
  pinMode(PIN_TRB, INPUT_PULLUP);
  pinMode(PIN_PSH, INPUT_PULLUP);
  pinMode(PIN_CON, INPUT_PULLUP);
  pinMode(PIN_BAK, INPUT_PULLUP);
  delay(2);
  noInterrupts();
  quad.update(readAB());   // start from the current position
  quad.takeDetents();
  enablePinChange(PIN_TRA);
  enablePinChange(PIN_TRB);
  interrupts();
}

void inputsPoll(App& app, uint32_t now_ms) {
  noInterrupts();
  int8_t detents = quad.takeDetents();
  interrupts();
  for (; detents > 0; detents--) app.ui(Ui::KNOB_UP, now_ms);
  for (; detents < 0; detents++) app.ui(Ui::KNOB_DOWN, now_ms);

  if (push.update(digitalRead(PIN_PSH) == LOW, now_ms) == Button::SHORT) app.ui(Ui::PUSH, now_ms);
  if (confirm.update(digitalRead(PIN_CON) == LOW, now_ms) == Button::SHORT) app.ui(Ui::CONFIRM, now_ms);
  const Button::Event b = back.update(digitalRead(PIN_BAK) == LOW, now_ms);
  if (b == Button::SHORT) app.ui(Ui::BACK, now_ms);
  if (b == Button::LONG) app.ui(Ui::BACK_LONG, now_ms);
}
