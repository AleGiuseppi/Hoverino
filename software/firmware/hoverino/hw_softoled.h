// The SH1106 display of the M75-1.3 module on two ordinary pins: the U8x8 text API over SoftI2C.
// SPDX-License-Identifier: CC-BY-NC-4.0
//
// U8g2 has its own software I2C, but on the Uno it is either slow (several pin changes through
// digitalWrite for each bit) or, in its fast variant, drives the lines high at 5 V. This one is
// fast and open drain.
#pragma once
#include <U8x8lib.h>
#include "hw_fastpin.h"
#include "src/softi2c.h"

template <uint8_t SDA_PIN, uint8_t SCL_PIN>
class SoftOled : public U8X8 {
 public:
  typedef SoftI2C<SoftI2CPins<SDA_PIN, SCL_PIN> > Bus;

  SoftOled() : U8X8() {
    u8x8_Setup(getU8x8(), u8x8_d_sh1106_128x64_noname, u8x8_cad_ssd13xx_fast_i2c, byteCallback,
               u8x8_gpio_and_delay_arduino);
  }

  // True if a device answers at the 7-bit address (0x3C for the display). Usable before begin().
  static bool answers(uint8_t address7) {
    Bus::begin();
    const bool ack = Bus::start((uint8_t)(address7 << 1));
    Bus::stop();
    return ack;
  }

 private:
  static uint8_t byteCallback(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr) {
    switch (msg) {
      case U8X8_MSG_BYTE_SEND: {
        const uint8_t* p = (const uint8_t*)arg_ptr;
        for (; arg_int > 0; arg_int--) Bus::write(*p++);
        break;
      }
      case U8X8_MSG_BYTE_INIT:
        Bus::begin();
        break;
      case U8X8_MSG_BYTE_SET_DC:
        break;
      case U8X8_MSG_BYTE_START_TRANSFER:
        Bus::start(u8x8_GetI2CAddress(u8x8));
        break;
      case U8X8_MSG_BYTE_END_TRANSFER:
        Bus::stop();
        break;
      default:
        return 0;
    }
    return 1;
  }
};
