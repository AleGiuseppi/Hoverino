// SPDX-License-Identifier: CC-BY-NC-4.0
#include "button.h"
#include "config.h"

Button::Event Button::update(bool pressed, uint32_t now_ms) {
  if (pressed != raw_) {
    raw_ = pressed;
    changed_ = now_ms;
  }
  if (raw_ != stable_ && (uint32_t)(now_ms - changed_) >= cfg::DEBOUNCE_MS) {
    stable_ = raw_;
    if (stable_) {
      pressedAt_ = changed_;
      longSent_ = false;
    } else if (!longSent_) {
      return SHORT;
    }
  }
  if (stable_ && !longSent_ && (uint32_t)(now_ms - pressedAt_) >= cfg::LONG_PRESS_MS) {
    longSent_ = true;
    return LONG;
  }
  return NONE;
}
