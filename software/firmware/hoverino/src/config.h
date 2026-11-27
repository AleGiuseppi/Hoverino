// Hoverino firmware: constants shared by the logic and the hardware layer.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <stdint.h>
#include "pgm.h"

namespace cfg {

// Firmware version, printed in the boot banner and in the reply to '?'. Kept in flash: read it with strcpy_P.
static const char VERSION[] PROGMEM = "1.0.0";

// Control period.
const uint16_t TS_MS = 50;
const float TS_S = TS_MS / 1000.0f;

// Geometry. H_TUBE: the range the sensor measures with the ball resting at the bottom, so that the
// height is 0 there. Measured on the first prototype on 20/11/2026: 488 mm (484 to 493).
// It was 520 until then (from demo_video.ino: resting range plus 20 mm), and the rest read 32 mm.
const float H_TUBE_MM = 488.0f;
// "Nothing in range" is read as this distance. Not less than H_TUBE: it then reads as the ball at rest.
const float FAR_DISTANCE_MM = 500.0f;

// Reference set with the knob.
const int16_t REF_MIN_MM = 50;
const int16_t REF_MAX_MM = 450;
const int16_t REF_STEP_MM = 10;
const int16_t REF_DEFAULT_MM = 300;
const int16_t REF_CMD_MAX_MM = 500;    // the R command may go a little beyond the knob range

// Safety, in milliseconds (measured on the clock, not counted in periods: a period stretched by a
// hung I2C bus must not stretch the limits too).
const uint16_t ONBOARD_SENSOR_TIMEOUT_MS = 1000;   // no valid reading for 1 s (20 periods)
const uint16_t PC_SENSOR_TIMEOUT_MS = 5000;        // no valid reading for 5 s in PC mode
const uint16_t PC_WATCHDOG_MS = 500;               // no U command for 500 ms

// Panel.
const uint16_t DEBOUNCE_MS = 20;
const uint16_t LONG_PRESS_MS = 1000;
const uint8_t TRANSITIONS_PER_DETENT = 4;    // confirmed on the prototype (bringup_inputs, 20/11/2026)
const bool ENCODER_REVERSED = true;          // on the prototype clockwise counts down (bringup_inputs, 20/11/2026)
const uint32_t MENU_TIMEOUT_MS = 30000;

// Scenarios: after a change of step the blower stops, and starts again by itself once the ball
// has been at rest (not higher than SCENARIO_REST_MM) for SCENARIO_REST_PERIODS periods in a row.
// If that does not happen within SCENARIO_REST_TIMEOUT_MS it stays stopped.
const int16_t SCENARIO_REST_MM = 15;
const uint8_t SCENARIO_REST_PERIODS = 10;
const uint16_t SCENARIO_REST_TIMEOUT_MS = 6000;

// Gain editing steps.
const float KP_STEP = 0.05f;
const float KI_STEP = 0.01f;
const float KD_STEP = 0.05f;
const float GAIN_MAX = 10.0f;

// Software faults.
const float FAULT_OFFSET_MM = 50.0f;
const float FAULT_SPIKE_MM = 150.0f;
const uint8_t FAULT_SPIKE_PERCENT = 10;

// The NET mode becomes available when a trained network (net_weights.h) is added.
const bool NET_AVAILABLE = false;

}  // namespace cfg
