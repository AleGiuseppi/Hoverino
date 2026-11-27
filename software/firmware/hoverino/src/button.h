// Debounced push button with short and long presses.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <stdint.h>

class Button {
 public:
  enum Event : uint8_t { NONE, SHORT, LONG };
  // pressed: the raw level (true = pressed). LONG is sent once, after cfg::LONG_PRESS_MS of holding;
  // SHORT is sent on release, only if LONG was not sent. Works across millis() wrap-around.
  Event update(bool pressed, uint32_t now_ms);

 private:
  bool raw_ = false;
  bool stable_ = false;
  bool longSent_ = false;
  uint32_t changed_ = 0;
  uint32_t pressedAt_ = 0;
};
