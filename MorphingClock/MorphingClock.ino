// Morphing Clock v2
// Based on the Morphing Clock by Hari Wiguna (HariFun #166, July 2018), whose digit morphs
// are kept as the "Classic" style.
//
// New in v2: all digits morph at once without blocking, any-digit-to-any-digit "Flow" morphs,
// time zones with daylight saving, a settings web page (http://morphclock.local), OTA updates,
// automatic brightness from a light sensor on A0, night mode, date and weather rows,
// colour themes and a countdown timer. See CHANGES.md.
//
// Board: NodeMCU 1.0 (ESP-12E) or Wemos D1 mini, 160 MHz recommended. 64x32 HUB75 panel.
//
// Thanks to:
// Hari Wiguna for the original Morphing Clock
// Dominic Buchstaller for PxMatrix
// Tzapu for WifiManager
// Stephen Denne aka Datacute for DoubleResetDetector
// Brian Lough aka WitnessMeNow for tutorials on the matrix and WifiManager

#include <LittleFS.h>
#include <time.h>
#include "Config.h"
#include "Settings.h"
#include "MorphEngine.h"
#include "Display.h"
#include "ClockLogic.h"
#include "Light.h"
#include "Weather.h"
#include "Net.h"
#include "WebUI.h"
#include "App.h"
#include "Perf.h"

static morph::Cell cells[NUM_DIGITS];
static bool haveTime = false;
static uint32_t lastFrameMs = 0;
static uint32_t secondStartMs = 0;
static int lastSecond = -1;
static uint8_t curBrightness = 0;
static uint32_t lastBrightStep = 0;
static int lastFlourishHour = -1;
static uint32_t flourishStart = 0;
static bool flourishOn = false;

// ---------- countdown timer ----------
static bool tRunning = false;
static uint32_t tEndMs = 0;
static uint32_t tFinishedAt = 0;
static bool tFlashing = false;
static const uint32_t TIMER_FLASH_MS = 30000;

void timerStart(uint32_t s) { tRunning = true; tEndMs = millis() + s * 1000UL; tFlashing = false; }
void timerStop() { tRunning = false; tFlashing = false; renderInvalidate(); }
bool timerRunning() { return tRunning; }
uint32_t timerRemaining() {
  if (!tRunning) return 0;
  int32_t ms = (int32_t)(tEndMs - millis());
  return ms <= 0 ? 0 : (uint32_t)((ms + 999) / 1000);   // round up, so it shows 00:01 before 00:00
}

void settingsChanged(bool tzChanged, bool weatherChanged) {
  if (tzChanged) applyTimezone();
  if (weatherChanged) weatherRequestNow();
  renderInvalidate();
}

// ---------- helpers ----------
static void buildRow(uint8_t mode, const struct tm& t, RowInfo& r) {
  r.kind = RK_NONE; r.text[0] = 0; r.icon = -1;
  if (mode == ROW_DATE) {
    r.kind = RK_TEXT;
    formatDate(t, settings.dateFmt, r.text, sizeof(r.text));
  } else if (mode == ROW_WEATHER) {
    r.kind = RK_WEATHER;
    if (weather.valid) {
      formatTemp(weather.temp, settings.fahrenheit, r.text, sizeof(r.text));
      r.icon = weatherIcon(weather.code, weather.isDay);
    } else {
      strlcpy(r.text, "--", sizeof(r.text));
    }
  }
}

static bool anyAnimating() {
  for (auto& c : cells) if (c.animating()) return true;
  return false;
}

// ---------- setup ----------
void setup() {
  Serial.begin(115200, SERIAL_8N1, SERIAL_TX_ONLY);   // RX (GPIO3) drives the panel's C line
  Serial.println();
  Serial.println("Morphing Clock v" FW_VERSION);

  if (!LittleFS.begin()) Serial.println("LittleFS mount failed, using default settings");
  settingsLoad();

  morph::initTables();
  for (auto& c : cells) c.snap(morph::BLANK);

  panelBegin();
  curBrightness = settings.autoBright ? settings.maxBright : settings.manualBright;
  panelBrightness(curBrightness);
  showMessage("Morphing", "Clock", "v" FW_VERSION);
  delay(1500);

  netBegin();          // WiFi (setup portal if needed), time sync, OTA, mDNS
  webBegin();
  renderInvalidate();
  perfReset();
}

// ---------- loop ----------
void loop() {
  { PerfScope ps(PS_NET); netLoop(); }
  if (otaInProgress()) return;   // nothing else while firmware is being written
  { PerfScope ps(PS_WEB); webLoop(); }

  const uint32_t now = millis();
  { PerfScope ps(PS_LIGHT); lightUpdate(now); }

  // Time and digit targets
  time_t epoch = time(nullptr);
  struct tm t;
  localtime_r(&epoch, &t);
  bool valid = timeValid();

  if (valid && t.tm_sec != lastSecond) { lastSecond = t.tm_sec; secondStartMs = now; }

  int minuteOfDay = t.tm_hour * 60 + t.tm_min;
  bool night = valid && settings.nightOn && inWindow(minuteOfDay, settings.nightStart, settings.nightEnd);

  if (tRunning && timerRemaining() == 0) { tRunning = false; tFlashing = true; tFinishedAt = now; }
  if (tFlashing && now - tFinishedAt > TIMER_FLASH_MS) { tFlashing = false; renderInvalidate(); }

  uint8_t digits[NUM_DIGITS];
  bool showDigits = valid || tRunning || tFlashing;
  if (tRunning || tFlashing) countdownDigits(timerRemaining(), digits);
  else if (valid) clockDigits(t, settings.h24, settings.hourLeadingZero, digits);

  if (showDigits) {
    PerfScope ps(PS_LOGIC);
    if (!haveTime) {   // first time on screen: draw without morphing, like Hari's original
      for (int i = 0; i < NUM_DIGITS; i++) cells[i].snap(digits[i]);
      haveTime = true;
    } else {
      for (int i = 0; i < NUM_DIGITS; i++)
        if (cells[i].value() != digits[i])
          cells[i].setTarget(digits[i], (morph::Style)settings.style, settings.flowFrames);
    }
  }

  // Animation: every digit advances one step per frame, all at the same time
  if (now - lastFrameMs >= settings.frameMs) {
    PerfScope ps(PS_STEP);
    lastFrameMs = now;
    for (auto& c : cells) c.step();
  }

  // Hourly rainbow sweep (3 s)
  if (valid && settings.hourlyFlourish && !night && t.tm_min == 0 && t.tm_sec == 0 && t.tm_hour != lastFlourishHour) {
    lastFlourishHour = t.tm_hour;
    flourishStart = now;
    flourishOn = true;
  }
  float flourish = -1;
  if (flourishOn) {
    flourish = (now - flourishStart) / 3000.0f;
    if (flourish >= 1) { flourishOn = false; flourish = -1; renderInvalidate(); }
  }

  // Brightness: night > automatic > manual, eased so it never jumps
  uint8_t target = night ? settings.nightBright
                 : settings.autoBright ? autoBrightness(lightRaw(), settings.rawDark, settings.rawBright, settings.minBright, settings.maxBright)
                 : settings.manualBright;
  if (now - lastBrightStep >= 40 && target != curBrightness) {
    lastBrightStep = now;
    int diff = (int)target - curBrightness;
    int stepB = diff / 6;
    if (stepB == 0) stepB = diff > 0 ? 1 : -1;
    curBrightness += stepB;
    panelBrightness(curBrightness);
  }

  // Draw
  FrameInfo f;
  memset(&f.remix, 0, sizeof(f.remix));   // zeroed so the renderer can memcmp it to skip redraws
  f.remix.show = valid && settings.layout == LAYOUT_REMIX && !tRunning && !tFlashing;
  if (f.remix.show) {
    f.remix.day = t.tm_mday; f.remix.month = t.tm_mon + 1; f.remix.year = t.tm_year + 1900; f.remix.wday = t.tm_wday;
    f.remix.fahrenheit = settings.fahrenheit;
    f.remix.wValid = weather.valid;
    if (weather.valid) {
      f.remix.temp = (int16_t)lroundf(weather.temp);
      f.remix.code = weather.code;
      f.remix.isDay = weather.isDay;
      f.remix.humidity = weather.humidity;
      f.remix.pressure = weather.pressure;
      f.remix.haveDaily = weather.haveDaily;
      f.remix.tMin = (int16_t)lroundf(weather.tMin);
      f.remix.tMax = (int16_t)lroundf(weather.tMax);
    }
  }
  f.cells = cells;
  f.colonOn = showDigits && (!settings.colonBlink || tRunning || now - secondStartMs < 500);
  f.hourOfDay = t.tm_hour + t.tm_min / 60.0f;
  f.night = night;
  f.flourish = flourish;
  f.blinkOff = tFlashing && ((now - tFinishedAt) / 250) % 2;
  if (!valid) {
    f.top.kind = RK_NONE; f.top.text[0] = 0; f.top.icon = -1;
    f.bottom.kind = RK_TEXT; strlcpy(f.bottom.text, "SYNC TIME", sizeof(f.bottom.text)); f.bottom.icon = -1;
  } else {
    buildRow(settings.topRow, t, f.top);
    buildRow(settings.bottomRow, t, f.bottom);
    if (tRunning || tFlashing) { f.top.kind = RK_TEXT; strlcpy(f.top.text, tFlashing ? "TIME UP" : "TIMER", sizeof(f.top.text)); f.top.icon = -1; }
  }
  renderFrame(f);

  // Weather fetch blocks for up to a few hundred ms: only do it right after the seconds morph has finished.
  uint32_t intoSecond = now - secondStartMs;
  PerfScope ps(PS_WEATHER);
  weatherUpdate(now, valid && !anyAnimating() && intoSecond > 300 && intoSecond < 450);
}
