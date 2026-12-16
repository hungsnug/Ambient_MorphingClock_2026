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
#include "Lunar.h"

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
  memset(&f.top, 0, sizeof(f.top));         // zeroed so the renderer can compare them to skip redraws
  memset(&f.bottom, 0, sizeof(f.bottom));
  if (tRunning || tFlashing) {
    strlcpy(f.top.text, tFlashing ? "TIME UP" : "TIMER", sizeof(f.top.text));
  } else if (valid && weather.valid) {
    f.top.weather = true;
    f.top.isDay = weather.isDay;
    f.top.fahrenheit = settings.fahrenheit;
    f.top.temp = (int16_t)lroundf(weather.temp);
    f.top.humidity = weather.humidity;
    f.top.code = weather.code;
  }
  if (valid) {
    f.bottom.day = t.tm_mday; f.bottom.month = t.tm_mon + 1; f.bottom.year = t.tm_year + 1900; f.bottom.wday = t.tm_wday;
#if LUNAR_DATE
    static int lunarFor = -1;   // the day the cached lunar date belongs to
    static LunarDate lunar;
    int today = t.tm_year * 400 + t.tm_yday;
    if (today != lunarFor) { lunarFor = today; lunar = solarToLunar(t.tm_mday, t.tm_mon + 1, t.tm_year + 1900); }
    f.bottom.lunarDay = lunar.day; f.bottom.lunarMonth = lunar.month; f.bottom.lunarLeap = lunar.leap;
    f.bottom.showLunar = (epoch / 5) % 2;
#endif
  } else {
    strlcpy(f.bottom.text, "SYNC TIME", sizeof(f.bottom.text));
  }
  f.cells = cells;
  f.colonOn = showDigits && (!settings.colonBlink || tRunning || now - secondStartMs < 500);
  f.hourOfDay = t.tm_hour + t.tm_min / 60.0f;
  f.night = night;
  f.flourish = flourish;
  f.blinkOff = tFlashing && ((now - tFinishedAt) / 250) % 2;
  renderFrame(f);

  PerfScope ps(PS_WEATHER);
  weatherUpdate(now);
}
