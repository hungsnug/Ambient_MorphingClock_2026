// Current weather from Open-Meteo (free, no API key). Plain HTTP: Open-Meteo allows it, and it
// avoids a multi-second TLS handshake that would freeze the animation on an ESP8266.
#pragma once
#include <stdint.h>

struct WeatherState {
  bool valid;
  float temp;
  int code;      // WMO weather code
  bool isDay;
  uint32_t fetchedAt;
  // extra values for the Remix layout
  int humidity;   // %
  int pressure;   // hPa, sea level
  float tMin, tMax;
  bool haveDaily;
};
extern WeatherState weather;

void weatherRequestNow();                    // e.g. after the location or units change
void weatherUpdate(uint32_t now, bool okToBlock);
