// SPDX-License-Identifier: CC-BY-NC-4.0
#include <Arduino.h>
#include <U8x8lib.h>
#include <string.h>
#include "hw_display.h"
#include "hw_pins.h"

#if HOVERINO_DISPLAY_SOFT_I2C
#include "hw_softoled.h"
static SoftOled<pins::DISPLAY_SDA, pins::DISPLAY_SCL> oled;   // its own bus, on two ordinary pins
#else
static U8X8_SH1106_128X64_NONAME_HW_I2C oled(U8X8_PIN_NONE);  // on the hardware bus, with the sensor
#endif

// What is on the display, kept as one 16-bit hash per row (text and attributes) instead of the
// text itself: 16 bytes of RAM instead of 138.
static uint16_t shown[8];
static const uint16_t COVERED = 0;   // lower half of a big row
static uint8_t nextRow = 0;

static uint16_t rowHash(const Screen& s, uint8_t r) {
  uint16_t h = 0x1D0F ^ (uint16_t)(((s.big >> r) & 1) << 1 | ((s.inverse >> r) & 1));
  for (const char* p = s.text[r]; *p; p++) {   // CRC-16/CCITT
    h ^= (uint16_t)((uint8_t)*p) << 8;
    for (uint8_t b = 0; b < 8; b++) h = (h & 0x8000) ? (uint16_t)((h << 1) ^ 0x1021) : (uint16_t)(h << 1);
  }
  return h == COVERED ? 1 : h;
}

void displayBegin() {
  oled.setBusClock(400000);   // hardware bus only; the software bus has its own timing (hw_fastpin.h)
  oled.begin();
  oled.setFont(u8x8_font_chroma48medium8_r);
  oled.clearDisplay();
  for (uint8_t r = 0; r < 8; r++) shown[r] = 0xFFFF;   // unknown: forces a full draw
}

void displayInvalidate() {
  for (uint8_t r = 0; r < 8; r++) shown[r] = 0xFFFF;
}

void displayUpdate(const Screen& s) {
  for (uint8_t k = 0; k < 8; k++) {
    const uint8_t r = (uint8_t)((nextRow + k) % 8);
    if (r > 0 && (s.big & (1 << (r - 1)))) continue;   // lower half of a big row
    const uint16_t h = rowHash(s, r);
    if (h == shown[r]) continue;
    const uint8_t bit = 1 << r;
    if (s.big & bit) {
      char t[9];
      strncpy(t, s.text[r], 8);
      t[8] = 0;
      for (uint8_t i = (uint8_t)strlen(t); i < 8; i++) t[i] = ' ';
      oled.setInverseFont(0);
      oled.draw2x2String(0, r, t);
      if (r < 7) shown[r + 1] = COVERED;   // redrawn when it becomes a normal row again
    } else {
      // This row was the lower half of a big row: drawing it breaks that big row, so the big row
      // must be drawn again when it comes back (even if its own text did not change).
      if (shown[r] == COVERED && r > 0) shown[r - 1] = 0xFFFF;
      oled.setInverseFont((s.inverse & bit) ? 1 : 0);
      oled.drawString(0, r, s.text[r]);
      oled.setInverseFont(0);
    }
    shown[r] = h;
    nextRow = (uint8_t)((r + 1) % 8);
    return;
  }
}
