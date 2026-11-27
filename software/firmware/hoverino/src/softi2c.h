// Write-only I2C master on two ordinary pins (bit-banged, open drain).
// SPDX-License-Identifier: CC-BY-NC-4.0
//
// For a display wired to pins that have no hardware I2C. The bus logic is here, with no Arduino
// dependency, so that it is tested on the PC; the pins and the timing come from the Pins class:
//
//   static void sda(bool high);   // true: release the line (a pull-up takes it high); false: drive it low
//   static void scl(bool high);
//   static bool sdaIsHigh();      // level of the SDA line
//   static void waitLow();        // time the clock stays low after SDA is set (data setup)
//   static void waitHigh();       // time the clock stays high
//
// The lines are never driven high, so a 3.3 V device with its own pull-ups is safe on a 5 V board.
// Clock stretching is not supported (the SH1106 display does not stretch the clock).
#pragma once
#include <stdint.h>

template <class Pins>
class SoftI2C {
 public:
  // Releases both lines: the idle state of the bus.
  static void begin() {
    Pins::sda(true);
    Pins::waitLow();
    Pins::scl(true);
    Pins::waitHigh();
  }

  // START, then the address byte. address8 is the 7-bit address shifted left, with the write bit (0).
  // Returns true if a device answered.
  static bool start(uint8_t address8) {
    Pins::sda(false);   // SDA falls while SCL is high
    Pins::waitHigh();
    Pins::scl(false);
    return write(address8);
  }

  // One byte, most significant bit first. Returns true if the device acknowledged it.
  static bool write(uint8_t b) {
    for (uint8_t mask = 0x80; mask != 0; mask >>= 1) {
      Pins::sda((b & mask) != 0);
      Pins::waitLow();
      Pins::scl(true);
      Pins::waitHigh();
      Pins::scl(false);
    }
    Pins::sda(true);    // ninth clock: the device pulls SDA low to acknowledge
    Pins::waitLow();
    Pins::scl(true);
    Pins::waitHigh();
    const bool ack = !Pins::sdaIsHigh();
    Pins::scl(false);
    return ack;
  }

  // STOP: SDA rises while SCL is high. Both lines are left released.
  static void stop() {
    Pins::sda(false);
    Pins::waitLow();
    Pins::scl(true);
    Pins::waitHigh();
    Pins::sda(true);
    Pins::waitHigh();   // bus free time before the next START
  }
};
