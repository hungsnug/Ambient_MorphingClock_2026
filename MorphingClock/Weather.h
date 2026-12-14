// Current weather from Open-Meteo (free, no API key). Plain HTTP: Open-Meteo allows it, and it
// avoids a TLS handshake, which needs a lot of memory and time on an ESP8266.
#pragma once
#include <stdint.h>

struct WeatherState {
  bool valid;
  float temp;
  int code;      // WMO weather code
  bool isDay;
  uint32_t fetchedAt;
  int humidity;  // %
};
extern WeatherState weather;

void weatherRequestNow();                    // e.g. after the location or units change
void weatherUpdate(uint32_t now);            // call from loop(); never waits for the network
