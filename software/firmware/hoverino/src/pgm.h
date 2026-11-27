// Constant strings in flash on the Arduino (they would otherwise take RAM), plain strings on the PC.
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#ifdef __AVR__
#include <avr/pgmspace.h>
#else
#include <stdio.h>
#include <string.h>
#define PROGMEM
#define PSTR(s) (s)
#define snprintf_P snprintf
#define strcpy_P strcpy
#define strncpy_P strncpy
#define memcpy_P memcpy
#endif
// Never pass a PSTR() as a %s argument: copy it into RAM with strcpy_P first.
