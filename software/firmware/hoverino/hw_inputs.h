// Encoder (pin-change interrupt) and the three buttons of the M75-1.3 module.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <stdint.h>
#include "src/app.h"

// The pins are in hw_pins.h.
void inputsBegin();
// Turns encoder detents and button presses into App::ui() events.
void inputsPoll(App& app, uint32_t now_ms);
