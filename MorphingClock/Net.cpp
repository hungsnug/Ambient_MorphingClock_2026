#include "Net.h"
#include "Config.h"
#include "Settings.h"
#include "Display.h"
#include <ESP8266WiFi.h>
#include <DNSServer.h>
#include <ESP8266WebServer.h>
#include <WiFiManager.h>          // tzapu 2.0.x
#include <DoubleResetDetector.h>  // datacute
#include <ArduinoOTA.h>
#include <ESP8266mDNS.h>          // MDNS.addService
#include <coredecls.h>            // settimeofday_cb
#include <time.h>

static DoubleResetDetector drd(DRD_TIMEOUT, DRD_ADDRESS);
static bool otaRunning = false;
static uint32_t syncedAt = 0;

// ---------- WiFi with fallback (from the wifi-fallback branch) ----------
static void onPortalStart(WiFiManager*) {
  Serial.print("Setup portal open at ");
  Serial.println(WiFi.softAPIP());
  drd.stop();   // a reset from now on is not a double reset
}

static bool connectSaved(const char* ssid) {
  Serial.printf("Connecting to saved WiFi: %s\n", ssid);
  showMessage("Connecting", ssid, "");
  WiFi.mode(WIFI_STA);
  WiFi.hostname(settings.hostname);
  WiFi.begin();   // no arguments: the SSID and password saved in flash
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_S * 1000UL) delay(250);
  return WiFi.status() == WL_CONNECTED;
}

static void connectWiFi() {
  WiFiManager wm;
  wm.setTitle("Morphing Clock");
  wm.setAPCallback(onPortalStart);
  wm.setConfigPortalTimeout(PORTAL_TIMEOUT_S);
  wm.setHostname(settings.hostname);

  char ssid[33];
  strlcpy(ssid, wm.getWiFiSSID(true).c_str(), sizeof(ssid));
  bool haveSaved = wm.getWiFiIsSaved() && ssid[0];
  bool portalFirst = drd.detectDoubleReset() || !haveSaved;
  if (portalFirst) Serial.println(haveSaved ? "Double reset: opening setup portal" : "No saved WiFi");

  // No LED_BUILTIN here: it is GPIO2 (D4), which had a panel wire on it in an earlier wiring.
  bool ok = portalFirst ? false : connectSaved(ssid);
  while (!ok) {
    if (!portalFirst) { showMessage("No WiFi:", ssid, "Setup..."); delay(3000); }
    portalFirst = false;
    showPortalScreen(AP_NAME, AP_PASSWORD);
    ok = wm.startConfigPortal(AP_NAME, AP_PASSWORD);
    if (!ok) {   // timed out: the old network may simply be back
      strlcpy(ssid, wm.getWiFiSSID(true).c_str(), sizeof(ssid));
      if (ssid[0]) ok = connectSaved(ssid);
    }
  }
  drd.stop();
  WiFi.setAutoReconnect(true);
  WiFi.persistent(true);

  // Show where the web page is. The IP is split over two lines (10 characters per line).
  String ip = WiFi.localIP().toString();
  int second = ip.indexOf('.', ip.indexOf('.') + 1);
  String a = ip.substring(0, second + 1), b = ip.substring(second + 1);
  Serial.printf("WiFi connected, IP %s, http://%s.local\n", ip.c_str(), settings.hostname);
  showMessage("WiFi OK", a.c_str(), b.c_str());
  delay(3000);
}

// ---------- time ----------
void applyTimezone() { setTZ(settings.tz); }
bool timeValid() { return time(nullptr) > 1700000000; }   // any time after Nov 2023 means SNTP has answered
uint32_t lastTimeSync() { return syncedAt; }

// ---------- OTA ----------
static void beginOTA() {
  ArduinoOTA.setHostname(settings.hostname);
  if (settings.otaPass[0]) ArduinoOTA.setPassword(settings.otaPass);
  ArduinoOTA.onStart([]() {
    otaRunning = true;
    panelRefresh(false);   // the panel refresh competes with flash writes; pause it
  });
  ArduinoOTA.onEnd([]() { otaRunning = false; });
  ArduinoOTA.onError([](ota_error_t e) {
    Serial.printf("OTA error %u\n", e);
    otaRunning = false;
    panelRefresh(true);
    renderInvalidate();
  });
  ArduinoOTA.begin(true);   // also starts mDNS: http://<hostname>.local
  MDNS.addService("http", "tcp", 80);
}

void netBegin() {
  connectWiFi();
  settimeofday_cb([](bool fromSntp) { if (fromSntp) syncedAt = millis(); });
  configTime(settings.tz, NTP_SERVER_1, NTP_SERVER_2);   // re-syncs every hour by itself
  beginOTA();
}

void netLoop() { ArduinoOTA.handle(); }
bool otaInProgress() { return otaRunning; }
