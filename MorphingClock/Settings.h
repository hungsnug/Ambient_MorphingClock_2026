// All user settings, stored as /settings.json on LittleFS and edited from the web page.
#pragma once
#include <stdint.h>
#include <ArduinoJson.h>

enum Theme : uint8_t { THEME_SOLID = 0, THEME_GRADIENT, THEME_RAINBOW, THEME_DAYCYCLE, THEME_COUNT };
enum RowMode : uint8_t { ROW_OFF = 0, ROW_DATE, ROW_WEATHER, ROW_COUNT };
enum Layout : uint8_t { LAYOUT_CLASSIC = 0, LAYOUT_REMIX, LAYOUT_COUNT };   // v2 rows / lmirel's Remix rows
enum DateFmt : uint8_t { DATE_EN = 0, DATE_VI, DATE_ISO, DATE_COUNT };   // "TUE 08 DEC" / "T3 08/12" / "2026-12-08"

struct Settings {
  // clock
  char tz[64];              // POSIX TZ string
  bool h24;
  bool hourLeadingZero;     // 12 h mode: "09:30" (true) or " 9:30" (false)
  bool colonBlink;
  // look
  uint8_t style;            // morph::Style
  uint8_t frameMs;          // ms per animation frame (Hari: 30)
  uint8_t flowFrames;       // frames per flow morph
  uint8_t theme;
  uint32_t color1, color2;  // 0xRRGGBB
  uint32_t textColor;       // Classic layout rows
  uint32_t topColor, dayColor, dateColor;   // Remix layout: temperature + humidity, weekday, date
  uint8_t layout;           // Layout: Remix = temp/icon/humidity/pressure on top, min/date/max below
  uint8_t topRow, bottomRow, dateFmt;
  bool hourlyFlourish;      // rainbow sweep at the top of each hour
  // brightness
  bool autoBright;
  uint8_t manualBright, minBright, maxBright;
  uint16_t rawDark, rawBright;   // A0 readings in a dark and a bright room (calibration)
  // night mode
  bool nightOn;
  uint16_t nightStart, nightEnd; // minutes after midnight
  uint8_t nightBright;
  bool nightRed;
  // weather
  float lat, lon;
  bool fahrenheit;
  // system
  char hostname[32];
  char otaPass[32];
};

extern Settings settings;

void settingsDefaults(Settings& s);
void settingsToJson(const Settings& s, JsonDocument& doc);
// Applies only the keys present in doc (so the web page can send a partial update).
// Values are range-checked. Returns true if anything changed.
bool settingsFromJson(Settings& s, JsonVariantConst doc);
// Old v1 config.json ({"timezone":"7","military":"N"}) -> settings
void settingsMigrateV1(Settings& s, JsonVariantConst old);
void tzFromHours(float hours, char* out, int outLen);   // 7 -> "<+07>-7", 5.5 -> "<+0530>-5:30"
uint32_t parseColor(const char* hex, uint32_t fallback);
void formatColor(uint32_t c, char* out);                // "#rrggbb", out >= 8 bytes

#ifdef ARDUINO
bool settingsLoad();   // false if nothing saved yet (defaults kept)
bool settingsSave();
#endif
