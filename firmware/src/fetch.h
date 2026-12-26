// The clock fetches its own outside data over plain HTTP (no TLS on the ESP8266), so it works while the Mac sleeps:
// weather from OpenWeather every 15 min, the air-raid alert for the chosen region from ubilling every 30 s.
#pragma once
#include <Arduino.h>
#include "info.h"

struct WeatherRange { int low=0, high=0; uint32_t at=0; };
const WeatherRange &weatherRange();
Info &infoState();
void fetchTick(uint32_t now);   // one request at a time, only with Wi-Fi up and the source configured
void fetchSoon();               // settings changed: fetch again right away

// Last HTTP result of each source (diagnostics in /status): 0 never asked, -1 no connection, else the HTTP status.
struct FetchDiag { uint32_t weatherAt=0; String city; int wxCode = 0, alertCode = 0, fcCode = 0; };
const FetchDiag &fetchDiag();
