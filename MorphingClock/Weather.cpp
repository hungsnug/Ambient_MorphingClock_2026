#include "Weather.h"
#include "Config.h"
#include "Settings.h"
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>

WeatherState weather = { false, 0, 0, true, 0, 0, 0, 0, 0, false };
static uint32_t nextFetch = 5000;    // first fetch a few seconds after boot
static const uint32_t RETRY_MS = 60UL * 1000UL;

void weatherRequestNow() { nextFetch = millis(); weather.valid = false; }

static bool fetch() {
  char url[320];
  snprintf(url, sizeof(url),
           "http://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,relative_humidity_2m,pressure_msl,weather_code,is_day"
           "&daily=temperature_2m_max,temperature_2m_min&timezone=auto&forecast_days=1%s",
           settings.lat, settings.lon, settings.fahrenheit ? "&temperature_unit=fahrenheit" : "");
  WiFiClient client;
  HTTPClient http;
  http.useHTTP10(true);          // no chunked encoding, so the JSON can be parsed straight from the stream
  http.setTimeout(4000);
  if (!http.begin(client, url)) return false;
  int code = http.GET();
  if (code != 200) {
    Serial.printf("Weather: HTTP %d\n", code);
    http.end();
    return false;
  }
  JsonDocument filter;
  filter["current"]["temperature_2m"] = true;
  filter["current"]["weather_code"] = true;
  filter["current"]["is_day"] = true;
  filter["current"]["relative_humidity_2m"] = true;
  filter["current"]["pressure_msl"] = true;
  filter["daily"]["temperature_2m_max"] = true;
  filter["daily"]["temperature_2m_min"] = true;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  http.end();
  if (err || !doc["current"]["temperature_2m"].is<float>()) {
    Serial.printf("Weather: bad response (%s)\n", err.c_str());
    return false;
  }
  weather.temp = doc["current"]["temperature_2m"].as<float>();
  weather.code = doc["current"]["weather_code"] | 3;
  weather.isDay = (doc["current"]["is_day"] | 1) != 0;
  weather.humidity = (int)lroundf(doc["current"]["relative_humidity_2m"] | 0.0f);
  weather.pressure = (int)lroundf(doc["current"]["pressure_msl"] | 0.0f);
  JsonVariantConst mx = doc["daily"]["temperature_2m_max"][0], mn = doc["daily"]["temperature_2m_min"][0];
  weather.haveDaily = mx.is<float>() && mn.is<float>();
  if (weather.haveDaily) { weather.tMax = mx.as<float>(); weather.tMin = mn.as<float>(); }
  weather.valid = true;
  weather.fetchedAt = millis();
  Serial.printf("Weather: %.1f, code %d, hum %d%%, %d hPa, min %.1f max %.1f\n", weather.temp, weather.code,
                weather.humidity, weather.pressure, weather.tMin, weather.tMax);
  return true;
}

void weatherUpdate(uint32_t now, bool okToBlock) {
  // Stale after 1 hour without a successful update. Checked before fetching, with signed maths:
  // fetch() stamps fetchedAt with millis(), which is later than `now`, and the old unsigned
  // "now - fetchedAt" after the fetch wrapped to ~4e9 and threw away every fresh result.
  if (weather.valid && (int32_t)(now - weather.fetchedAt) > (int32_t)(3600UL * 1000UL)) weather.valid = false;
  if (settings.layout != LAYOUT_REMIX && settings.topRow != ROW_WEATHER && settings.bottomRow != ROW_WEATHER) return;
  if (!okToBlock || WiFi.status() != WL_CONNECTED) return;
  if ((int32_t)(now - nextFetch) < 0) return;
  nextFetch = now + (fetch() ? WEATHER_EVERY_MS : RETRY_MS);
}
