// Ultra: one combined Wi-Fi/settings record uses 0x200000 / 0x201000 as an A/B pair. Other targets retain
// separate legacy pairs. A pair is used only when its sectors are erased or hold our record; writes are
// verified by read-back. Read-only mode (crash-loop safe boot) never writes.
#pragma once
#include <Arduino.h>
#include "settings.h"

bool storeBegin(bool readOnly);
bool storeOk();          // Wi-Fi storage usable
bool storeSettingsOk();  // settings storage usable
bool storeLoad(String &ssid, String &pass);
bool storeSave(const String &ssid, const String &pass);
bool storeLoadSettings(Settings &s);
bool storeSaveSettings(const Settings &s);
