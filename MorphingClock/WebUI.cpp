#include "WebUI.h"
#include "WebPage.h"
#include "Config.h"
#include "Settings.h"
#include "Light.h"
#include "Weather.h"
#include "Display.h"
#include "Net.h"
#include "App.h"
#include "Perf.h"
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <ArduinoJson.h>
#include <time.h>

static ESP8266WebServer server(80);
static ESP8266HTTPUpdateServer updater;

static void sendJson(JsonDocument& doc, int code = 200) {
  String out;
  serializeJson(doc, out);
  server.send(code, "application/json", out);
}

static void handleGetSettings() {
  JsonDocument doc;
  settingsToJson(settings, doc);
  sendJson(doc);
}

static void handlePostSettings() {
  JsonDocument in;
  if (deserializeJson(in, server.arg("plain"))) {
    server.send(400, "text/plain", "Bad JSON");
    return;
  }
  char oldTz[sizeof(settings.tz)];
  strlcpy(oldTz, settings.tz, sizeof(oldTz));
  float oldLat = settings.lat, oldLon = settings.lon;
  bool oldF = settings.fahrenheit;
  uint8_t oldTop = settings.topRow, oldBottom = settings.bottomRow, oldLayout = settings.layout;

  if (settingsFromJson(settings, in.as<JsonVariantConst>())) {
    if (!settingsSave()) { server.send(500, "text/plain", "Could not save settings"); return; }
    bool weatherNowShown = (settings.topRow == ROW_WEATHER || settings.bottomRow == ROW_WEATHER) &&
                           oldTop != ROW_WEATHER && oldBottom != ROW_WEATHER;
    weatherNowShown |= settings.layout == LAYOUT_REMIX && oldLayout != LAYOUT_REMIX;
    settingsChanged(strcmp(oldTz, settings.tz) != 0,
                    oldLat != settings.lat || oldLon != settings.lon || oldF != settings.fahrenheit || weatherNowShown);
  }
  handleGetSettings();
}

static void handleStatus() {
  JsonDocument doc;
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  char buf[32];
  strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &t);
  doc["time"] = timeValid() ? buf : "not synced yet";
  doc["synced"] = timeValid();
  doc["lastSyncSec"] = lastTimeSync() ? (millis() - lastTimeSync()) / 1000 : -1;
  doc["light"] = (int)lightRaw();
  doc["brightness"] = panelGetBrightness();
  JsonObject w = doc["weather"].to<JsonObject>();
  w["valid"] = weather.valid;
  if (weather.valid) { w["temp"] = weather.temp; w["code"] = weather.code; w["ageMin"] = (millis() - weather.fetchedAt) / 60000; }
  JsonObject tm = doc["timer"].to<JsonObject>();
  tm["running"] = timerRunning();
  tm["remaining"] = timerRemaining();
  doc["ssid"] = WiFi.SSID();
  doc["rssi"] = WiFi.RSSI();
  doc["ip"] = WiFi.localIP().toString();
  doc["heap"] = ESP.getFreeHeap();
  doc["uptimeMin"] = millis() / 60000;
  doc["version"] = FW_VERSION;
  sendJson(doc);
}

// Panel refresh timing since the last call (see Perf.h). Reading it starts a new measurement.
static void handlePerf() {
  static const char* const NAMES[PS_COUNT] = { "net", "web", "light", "logic", "step", "digits", "rows", "weather" };
  PerfData p = perf;
  JsonDocument doc;
  doc["seconds"] = (millis() - p.sinceMs) / 1000;
  doc["refreshes"] = p.refreshes;
  doc["gapMaxUs"] = p.gapMaxUs;
  doc["late4ms"] = p.late4;
  doc["late8ms"] = p.late8;
  doc["late16ms"] = p.late16;
  doc["showMaxUs"] = p.showMaxUs;
  for (int i = 0; i < PS_COUNT; i++) {
    doc["maxUs"][NAMES[i]] = p.secMaxUs[i];
    doc["late"][NAMES[i]] = p.secLate[i];
  }
  sendJson(doc);
  perfReset();
}

static void handleCalibrate() {
  String p = server.arg("point");
  uint16_t v = (uint16_t)lightRaw();
  if (p == "dark") settings.rawDark = v;
  else if (p == "bright") settings.rawBright = v;
  else { server.send(400, "text/plain", "point must be dark or bright"); return; }
  settingsSave();
  handleGetSettings();
}

static void handleTimer() {
  if (server.hasArg("stop")) timerStop();
  else if (server.hasArg("seconds")) {
    long s = server.arg("seconds").toInt();
    if (s <= 0 || s > 99L * 3600L) { server.send(400, "text/plain", "seconds out of range"); return; }
    timerStart((uint32_t)s);
  }
  handleStatus();
}

void webBegin() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", WEB_PAGE); });
  server.on("/api/settings", HTTP_GET, handleGetSettings);
  server.on("/api/settings", HTTP_POST, handlePostSettings);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/perf", HTTP_GET, handlePerf);
  server.on("/api/calibrate", HTTP_POST, handleCalibrate);
  server.on("/api/timer", HTTP_POST, handleTimer);
  server.on("/api/restart", HTTP_POST, []() {
    server.send(200, "text/plain", "Restarting");
    delay(300);
    ESP.restart();
  });
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  // Firmware upload page. Protected with user "admin" and the OTA password, if one is set.
  if (settings.otaPass[0]) updater.setup(&server, "/update", "admin", settings.otaPass);
  else updater.setup(&server, "/update");
  server.begin();
}

void webLoop() { server.handleClient(); }
