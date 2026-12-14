#include "Weather.h"
#include "BgGet.h"
#include "Config.h"
#include "Settings.h"
#include <ESP8266WiFi.h>
#include <ArduinoJson.h>

WeatherState weather = { false, 0, 0, true, 0, 0 };
static uint32_t nextFetch = 5000;    // first fetch a few seconds after boot
static const uint32_t RETRY_MS = 60UL * 1000UL;
static const uint32_t STALE_MS = 3600UL * 1000UL;

void weatherRequestNow() {
  bgGetStop();   // an answer still on its way would be for the old place or unit
  nextFetch = millis();
  weather.valid = false;
}

static bool startFetch() {
  char path[256];
  snprintf(path, sizeof(path),
           "/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,relative_humidity_2m,weather_code,is_day%s",
           settings.lat, settings.lon, settings.fahrenheit ? "&temperature_unit=fahrenheit" : "");
  return bgGetStart("api.open-meteo.com", path, 2048);
}

static bool readAnswer() {
  const char* body = bgGetBody();
  if (!body) { Serial.println("Weather: no valid answer"); return false; }
  JsonDocument filter;
  JsonObject want = filter["current"].to<JsonObject>();
  want["temperature_2m"] = want["relative_humidity_2m"] = want["weather_code"] = want["is_day"] = true;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, body, DeserializationOption::Filter(filter));
  JsonObjectConst cur = doc["current"];
  if (err || !cur["temperature_2m"].is<float>()) {
    Serial.printf("Weather: bad response (%s)\n", err.c_str());
    return false;
  }
  weather.temp = cur["temperature_2m"].as<float>();
  weather.code = cur["weather_code"] | 3;
  weather.isDay = (cur["is_day"] | 1) != 0;
  weather.humidity = (int)lroundf(cur["relative_humidity_2m"] | 0.0f);
  weather.valid = true;
  weather.fetchedAt = millis();
  Serial.printf("Weather: %.1f, code %d, hum %d%%\n", weather.temp, weather.code, weather.humidity);
  return true;
}

void weatherUpdate(uint32_t now) {
  // Signed maths: fetchedAt is taken with millis() and can be slightly later than `now`.
  if (weather.valid && (int32_t)(now - weather.fetchedAt) > (int32_t)STALE_MS) weather.valid = false;

  switch (bgGetPoll()) {
    case BG_BUSY:
      return;
    case BG_DONE:
    case BG_FAILED: {
      bool ok = readAnswer();
      bgGetStop();
      nextFetch = now + (ok ? WEATHER_EVERY_MS : RETRY_MS);
      return;
    }
    default:
      if ((int32_t)(now - nextFetch) < 0 || WiFi.status() != WL_CONNECTED) return;
      if (!startFetch()) nextFetch = now + RETRY_MS;
  }
}
