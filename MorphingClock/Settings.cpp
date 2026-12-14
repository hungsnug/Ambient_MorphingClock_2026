#include "Settings.h"
#include "Config.h"
#include "MorphEngine.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

Settings settings;

static void copyStr(char* dst, const char* src, size_t n) {
  if (!src) src = "";
  strncpy(dst, src, n - 1);
  dst[n - 1] = '\0';
}

void settingsDefaults(Settings& s) {
  memset(&s, 0, sizeof(s));
  copyStr(s.tz, DEFAULT_TZ, sizeof(s.tz));
  s.h24 = true;
  s.hourLeadingZero = true;
  s.colonBlink = false;
  s.style = morph::STYLE_CLASSIC;
  s.frameMs = 30;
  s.flowFrames = 10;
  s.theme = THEME_SOLID;
  s.color1 = 0x0000FF;      // Hari's blue
  s.color2 = 0x00FFFF;
  s.textColor = 0x404040;
  s.topColor = 0xFF0000;
  s.dayColor = 0xFFFFFF;
  s.dateColor = 0x00FF00;
  s.layout = LAYOUT_REMIX;
  s.topRow = ROW_WEATHER;
  s.bottomRow = ROW_DATE;
  s.dateFmt = DATE_EN;
  s.hourlyFlourish = true;
  s.autoBright = false;     // turn on after fitting the light sensor
  s.manualBright = 200;
  s.minBright = 8;
  s.maxBright = 255;
  s.rawDark = 1000;         // typical LM393 module: AO is high in the dark, low in light
  s.rawBright = 100;
  s.nightOn = false;
  s.nightStart = 22 * 60;
  s.nightEnd = 6 * 60 + 30;
  s.nightBright = 10;
  s.nightRed = true;
  s.lat = DEFAULT_LAT;
  s.lon = DEFAULT_LON;
  s.fahrenheit = false;
  copyStr(s.hostname, DEFAULT_HOSTNAME, sizeof(s.hostname));
  s.otaPass[0] = '\0';
}

uint32_t parseColor(const char* hex, uint32_t fallback) {
  if (!hex) return fallback;
  if (*hex == '#') hex++;
  if (strlen(hex) != 6) return fallback;
  char* end;
  unsigned long v = strtoul(hex, &end, 16);
  return *end ? fallback : (uint32_t)v;
}

void formatColor(uint32_t c, char* out) { snprintf(out, 8, "#%06lx", (unsigned long)(c & 0xFFFFFF)); }

void tzFromHours(float hours, char* out, int outLen) {
  long mins = lroundf(hours * 60.0f);
  if (mins == 0) { snprintf(out, outLen, "UTC0"); return; }
  char sign = mins > 0 ? '+' : '-';
  long a = labs(mins), h = a / 60, m = a % 60;
  // POSIX offsets have the opposite sign: UTC+7 is written "-7"
  if (m) snprintf(out, outLen, "<%c%02ld%02ld>%c%ld:%02ld", sign, h, m, mins > 0 ? '-' : '+', h, m);
  else   snprintf(out, outLen, "<%c%02ld>%c%ld", sign, h, mins > 0 ? '-' : '+', h);
}

void settingsToJson(const Settings& s, JsonDocument& d) {
  char c[8];
  d["tz"] = s.tz;
  d["h24"] = s.h24;
  d["hourLeadingZero"] = s.hourLeadingZero;
  d["colonBlink"] = s.colonBlink;
  d["style"] = s.style;
  d["frameMs"] = s.frameMs;
  d["flowFrames"] = s.flowFrames;
  d["theme"] = s.theme;
  formatColor(s.color1, c); d["color1"] = c;
  formatColor(s.color2, c); d["color2"] = c;
  formatColor(s.textColor, c); d["textColor"] = c;
  formatColor(s.topColor, c); d["topColor"] = c;
  formatColor(s.dayColor, c); d["dayColor"] = c;
  formatColor(s.dateColor, c); d["dateColor"] = c;
  d["layout"] = s.layout;
  d["topRow"] = s.topRow;
  d["bottomRow"] = s.bottomRow;
  d["dateFmt"] = s.dateFmt;
  d["hourlyFlourish"] = s.hourlyFlourish;
  d["autoBright"] = s.autoBright;
  d["manualBright"] = s.manualBright;
  d["minBright"] = s.minBright;
  d["maxBright"] = s.maxBright;
  d["rawDark"] = s.rawDark;
  d["rawBright"] = s.rawBright;
  d["nightOn"] = s.nightOn;
  d["nightStart"] = s.nightStart;
  d["nightEnd"] = s.nightEnd;
  d["nightBright"] = s.nightBright;
  d["nightRed"] = s.nightRed;
  d["lat"] = s.lat;
  d["lon"] = s.lon;
  d["fahrenheit"] = s.fahrenheit;
  d["hostname"] = s.hostname;
  d["otaPassSet"] = s.otaPass[0] != '\0';   // the password itself is never sent out
}

// Helpers: only apply a key if it is present and valid.
template <typename T>
static bool setNum(JsonVariantConst v, T& field, long lo, long hi) {
  if (!v.is<long>() && !v.is<double>()) return false;
  long x = v.as<long>();
  if (x < lo) x = lo;
  if (x > hi) x = hi;
  if ((long)field == x) return false;
  field = (T)x;
  return true;
}
static bool setBool(JsonVariantConst v, bool& field) {
  if (!v.is<bool>()) return false;
  bool x = v.as<bool>();
  if (field == x) return false;
  field = x;
  return true;
}
static bool setFloat(JsonVariantConst v, float& field, float lo, float hi) {
  if (!v.is<double>() && !v.is<long>()) return false;
  float x = v.as<float>();
  if (!(x >= lo && x <= hi)) return false;
  if (field == x) return false;
  field = x;
  return true;
}
static bool setColor(JsonVariantConst v, uint32_t& field) {
  if (!v.is<const char*>()) return false;
  uint32_t x = parseColor(v.as<const char*>(), field);
  if (x == field) return false;
  field = x;
  return true;
}
static bool setStr(JsonVariantConst v, char* field, size_t n, bool allowEmpty) {
  if (!v.is<const char*>()) return false;
  const char* x = v.as<const char*>();
  if (!allowEmpty && !*x) return false;
  if (strlen(x) >= n) return false;
  if (strcmp(field, x) == 0) return false;
  copyStr(field, x, n);
  return true;
}
static bool validHostname(const char* h) {
  if (!*h || strlen(h) > 31) return false;
  for (const char* p = h; *p; p++)
    if (!((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '-')) return false;
  return h[0] != '-';
}

bool settingsFromJson(Settings& s, JsonVariantConst d) {
  bool ch = false;
  ch |= setStr(d["tz"], s.tz, sizeof(s.tz), false);
  ch |= setBool(d["h24"], s.h24);
  ch |= setBool(d["hourLeadingZero"], s.hourLeadingZero);
  ch |= setBool(d["colonBlink"], s.colonBlink);
  ch |= setNum(d["style"], s.style, 0, 1);
  ch |= setNum(d["frameMs"], s.frameMs, 10, 120);
  ch |= setNum(d["flowFrames"], s.flowFrames, 2, 30);
  ch |= setNum(d["theme"], s.theme, 0, THEME_COUNT - 1);
  ch |= setColor(d["color1"], s.color1);
  ch |= setColor(d["color2"], s.color2);
  ch |= setColor(d["textColor"], s.textColor);
  ch |= setColor(d["topColor"], s.topColor);
  ch |= setColor(d["dayColor"], s.dayColor);
  ch |= setColor(d["dateColor"], s.dateColor);
  ch |= setNum(d["layout"], s.layout, 0, LAYOUT_COUNT - 1);
  ch |= setNum(d["topRow"], s.topRow, 0, ROW_COUNT - 1);
  ch |= setNum(d["bottomRow"], s.bottomRow, 0, ROW_COUNT - 1);
  ch |= setNum(d["dateFmt"], s.dateFmt, 0, DATE_COUNT - 1);
  ch |= setBool(d["hourlyFlourish"], s.hourlyFlourish);
  ch |= setBool(d["autoBright"], s.autoBright);
  ch |= setNum(d["manualBright"], s.manualBright, 1, 255);
  ch |= setNum(d["minBright"], s.minBright, 1, 255);
  ch |= setNum(d["maxBright"], s.maxBright, 1, 255);
  ch |= setNum(d["rawDark"], s.rawDark, 0, 1024);
  ch |= setNum(d["rawBright"], s.rawBright, 0, 1024);
  ch |= setBool(d["nightOn"], s.nightOn);
  ch |= setNum(d["nightStart"], s.nightStart, 0, 1439);
  ch |= setNum(d["nightEnd"], s.nightEnd, 0, 1439);
  ch |= setNum(d["nightBright"], s.nightBright, 1, 255);
  ch |= setBool(d["nightRed"], s.nightRed);
  ch |= setFloat(d["lat"], s.lat, -90, 90);
  ch |= setFloat(d["lon"], s.lon, -180, 180);
  ch |= setBool(d["fahrenheit"], s.fahrenheit);
  if (d["hostname"].is<const char*>() && validHostname(d["hostname"].as<const char*>()))
    ch |= setStr(d["hostname"], s.hostname, sizeof(s.hostname), false);
  ch |= setStr(d["otaPass"], s.otaPass, sizeof(s.otaPass), true);
  if (s.minBright > s.maxBright) { uint8_t t = s.minBright; s.minBright = s.maxBright; s.maxBright = t; }
  return ch;
}

void settingsMigrateV1(Settings& s, JsonVariantConst old) {
  const char* tz = old["timezone"] | "";
  if (*tz) tzFromHours((float)atof(tz), s.tz, sizeof(s.tz));
  const char* mil = old["military"] | "";
  if (*mil == 'N' || *mil == 'n') s.h24 = false;
}

#ifdef ARDUINO
#include <LittleFS.h>

bool settingsLoad() {
  settingsDefaults(settings);
  JsonDocument doc;
  File f = LittleFS.open("/settings.json", "r");
  if (f) {
    DeserializationError e = deserializeJson(doc, f);
    f.close();
    if (!e) { settingsFromJson(settings, doc.as<JsonVariantConst>()); return true; }
    Serial.printf("settings.json unreadable (%s), using defaults\n", e.c_str());
    return false;
  }
  // First boot of v2: pick up the v1 time zone and 12/24 h setting if they exist.
  f = LittleFS.open("/config.json", "r");
  if (f) {
    if (!deserializeJson(doc, f)) settingsMigrateV1(settings, doc.as<JsonVariantConst>());
    f.close();
    settingsSave();
    return true;
  }
  return false;
}

bool settingsSave() {
  JsonDocument doc;
  settingsToJson(settings, doc);
  doc.remove("otaPassSet");
  doc["otaPass"] = settings.otaPass;
  File f = LittleFS.open("/settings.json.tmp", "w");   // write then rename, so a power cut can't leave half a file
  if (!f) return false;
  bool ok = serializeJson(doc, f) > 0;
  f.close();
  if (!ok) return false;
  LittleFS.remove("/settings.json");
  return LittleFS.rename("/settings.json.tmp", "/settings.json");
}
#endif
