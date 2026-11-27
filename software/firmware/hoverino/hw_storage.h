// Settings in EEPROM (address 0).
// SPDX-License-Identifier: CC-BY-NC-4.0
#pragma once
#include "src/settings.h"

Settings storageLoad();                 // defaults if the EEPROM is blank or corrupted
void storageSave(const Settings& s);    // writes only the bytes that changed
