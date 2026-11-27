// Direct port access to an Uno pin whose number is known at compile time, and the open-drain
// pin pair that SoftI2C (src/softi2c.h) needs.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

// PIN is the Arduino number: 0-7 are port D, 8-13 port B, 14-19 (A0-A5) port C.
// With a constant PIN every function below is one or two machine instructions. They are always
// inlined: the timing of the software I2C bus counts on it.
template <uint8_t PIN>
struct FastPin {
  static const uint8_t BIT = PIN < 8 ? PIN : (PIN < 14 ? PIN - 8 : PIN - 14);
  static const uint8_t MASK = (uint8_t)(1u << BIT);

  static inline bool isHigh() __attribute__((always_inline)) {
    if (PIN < 8) return (PIND & MASK) != 0;
    if (PIN < 14) return (PINB & MASK) != 0;
    return (PINC & MASK) != 0;
  }

  // Open drain, high: the pin becomes an input with the internal pull-up, as the Wire library
  // does. The pin is never an output at 5 V, not even for an instant (input first, pull-up after).
  static inline void release() __attribute__((always_inline)) {
    if (PIN < 8) { DDRD &= (uint8_t)~MASK; PORTD |= MASK; }
    else if (PIN < 14) { DDRB &= (uint8_t)~MASK; PORTB |= MASK; }
    else { DDRC &= (uint8_t)~MASK; PORTC |= MASK; }
  }

  // Open drain, low (pull-up off first, output after).
  static inline void driveLow() __attribute__((always_inline)) {
    if (PIN < 8) { PORTD &= (uint8_t)~MASK; DDRD |= MASK; }
    else if (PIN < 14) { PORTB &= (uint8_t)~MASK; DDRB |= MASK; }
    else { PORTC &= (uint8_t)~MASK; DDRC |= MASK; }
  }
};

// The Pins class of SoftI2C on two Uno pins. One bit takes about 5 us (about 200 kHz): slower than
// the 400 kHz of the hardware bus, to leave the pull-ups of the module the time to raise the lines.
template <uint8_t SDA_PIN, uint8_t SCL_PIN>
struct SoftI2CPins {
  static inline void sda(bool high) __attribute__((always_inline)) {
    if (high) FastPin<SDA_PIN>::release(); else FastPin<SDA_PIN>::driveLow();
  }
  static inline void scl(bool high) __attribute__((always_inline)) {
    if (high) FastPin<SCL_PIN>::release(); else FastPin<SCL_PIN>::driveLow();
  }
  static inline bool sdaIsHigh() __attribute__((always_inline)) { return FastPin<SDA_PIN>::isHigh(); }
  static inline void waitLow() __attribute__((always_inline)) { _delay_us(1.25); }
  static inline void waitHigh() __attribute__((always_inline)) { _delay_us(2.0); }
};
