// SPDX-License-Identifier: CC-BY-NC-4.0
#include <Arduino.h>
#include <EEPROM.h>
#include "hw_storage.h"

Settings storageLoad() {
  Settings s;
  EEPROM.get(0, s);
  return settingsOrDefault(s);
}

void storageSave(const Settings& s) {
  Settings copy = s;
  seal(&copy);
  EEPROM.put(0, copy);   // put() uses update(): unchanged bytes are not rewritten
}
