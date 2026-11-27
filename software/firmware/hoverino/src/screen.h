// What the 128x64 display shows, as text: 8 rows of 16 characters (8x8 font).
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <stdint.h>
#include "app.h"

struct Screen {
  char text[8][17];   // zero-terminated rows; a big row holds 8 characters
  uint8_t big;        // bit r: row r starts a double-size row covering rows r and r+1
  uint8_t inverse;    // bit r: row r is drawn inverted
};

struct Stats {
  uint16_t maxPeriodMs;   // longest period measured by the sketch
  uint16_t overruns;      // periods that took longer than cfg::TS_MS
};

// Main screen: mode and state, big height and reference, PWM bar, bottom line (alarm, fault or hint).
// Menu: one row per item, the cursor row inverted, the value in [ ] while it is being edited.
void render(const App& app, const Stats& stats, Screen* s);
