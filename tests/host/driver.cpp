#include <Arduino.h>
#include <PxMatrix.h>
#include "Settings.h"
#include "MorphEngine.h"
#include "Display.h"
#include "App.h"
#include <vector>
#include <fstream>
extern uint64_t g_ms; extern time_t g_epoch0; extern int g_light; extern std::string g_httpBody; extern PxMATRIX* g_panel;
void setup(); void loop();
static int fails = 0;
#define CHECK(c, m) do { if (c) printf("  ok   %s\n", m); else { printf("  FAIL %s\n", m); fails++; } } while (0)

static std::ofstream out("frames.txt");
static void snap(const char* tag) {
  out << tag << ' ' << (int)g_panel->bright << ' ';
  for (int y = 0; y < 32; y++) for (int x = 0; x < 64; x++) { char b[5]; snprintf(b, 5, "%04x", g_panel->fb[y][x]); out << b; }
  out << '\n';
}
// Run the firmware for `ms` milliseconds in 5 ms loop steps; record a frame every `every` ms under `tag`.
static void run(uint32_t ms, const char* tag = nullptr, uint32_t every = 30) {
  uint64_t end = g_ms + ms, next = g_ms;
  while (g_ms < end) { loop(); if (tag && g_ms >= next) { snap(tag); next += every; } g_ms += 5; }
}
static time_t localEpoch(int y, int mo, int d, int h, int mi, int s) {   // interpret in the current TZ
  struct tm t = {}; t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = d; t.tm_hour = h; t.tm_min = mi; t.tm_sec = s; t.tm_isdst = -1;
  return mktime(&t);
}
// Jump the clock so that "now" is the given local time at a whole-second boundary.
static void setClock(time_t e) { g_ms = (g_ms / 1000 + 1) * 1000; g_epoch0 = e - (time_t)(g_ms / 1000); }

// Does the digit area of the panel show exactly these six digits (any colour) and nothing else?
static const int DX[6] = { 2, 11, 23, 32, 44, 53 };
static bool panelShows(const uint8_t d[6]) {
  for (int i = 0; i < 6; i++) {
    morph::Bitmap b; morph::drawDigit(b, d[i]);
    for (int y = 0; y < morph::CELL_H; y++) for (int x = 0; x <= morph::SW + 1; x++)
      if ((g_panel->fb[31 - (y + 8)][DX[i] + x] != 0) != b.get(x, y)) return false;
  }
  return true;
}
static bool shows(const char* s) { uint8_t d[6]; for (int i = 0; i < 6; i++) d[i] = s[i] == ' ' ? morph::BLANK : s[i] - '0'; return panelShows(d); }
static int rowPixels(int y0) { int n = 0; for (int y = y0; y < y0 + 8; y++) for (int x = 0; x < 64; x++) n += g_panel->fb[y][x] != 0; return n; }

int main() {
  g_httpBody = "{\"latitude\":10.8,\"current\":{\"time\":\"2026-12-08T23:45\",\"temperature_2m\":27.6,\"weather_code\":2,\"is_day\":0}}";
  g_light = 600;
  setup();
  printf("Boot and first sync\n");
  setClock(localEpoch(2026, 12, 8, 23, 59, 50));
  run(3000);
  CHECK(shows("235952") || shows("235953"), "clock shows 23:59:5x after boot");
  CHECK(rowPixels(0) > 20, "weather row drawn (top)");
  CHECK(rowPixels(24) > 20, "date row drawn (bottom)");
  { int stray = 0; for (int y = 8; y < 24; y++) for (int x = 0; x < 64; x++) {
      bool inDigit = false; for (int i = 0; i < 6; i++) if (x >= DX[i] && x <= DX[i] + 7 && y >= 9) inDigit = true;
      bool inColon = (x == 20 || x == 21 || x == 41 || x == 42) && (y == 13 || y == 14 || y == 18 || y == 19);
      if (!inDigit && !inColon && g_panel->fb[y][x]) stray++; }
    CHECK(stray == 0, "no stray pixels left from the boot/WiFi message screens"); }

  printf("Midnight, classic style: all six digits morph at the same time\n");
  run(6400 - 5, nullptr);                     // to just before 23:59:59.9 -> roughly
  setClock(localEpoch(2026, 12, 8, 23, 59, 59));
  run(1000, "midnight_classic", 30);          // now exactly 00:00:00.000
  uint64_t t0 = g_ms;
  run(60, "midnight_classic", 30);           // 60 ms into the new second
  bool midOld = shows("235959"), midNew = shows("000000");
  CHECK(!midOld && !midNew, "60 ms after midnight the digits are between 23:59:59 and 00:00:00 (animating)");
  run(400, "midnight_classic", 30);
  CHECK(shows("000000"), "midnight morph ends exactly on 00:00:00 (includes the fixed 2->0 hours digit)");
  (void)t0;

  printf("Flow style, any-to-any (jump from 00:00:00 to 12:59:58), then 13:00 with the hourly rainbow sweep\n");
  settings.style = morph::STYLE_FLOW;
  setClock(localEpoch(2026, 12, 9, 12, 59, 58));
  run(1000, "flow_jump", 30);
  CHECK(shows("125958") || shows("125959"), "flow morph from 00:00:0x lands on 12:59:5x");
  run(1000);
  run(1600, "hour_flow", 30);
  CHECK(shows("130001"), "flow morphs end on 13:00:01");

  printf("12-hour mode without leading zero\n");
  settings.h24 = false; settings.hourLeadingZero = false; renderInvalidate();
  run(1000);
  CHECK(shows(" 10002"), "13:00:02 shows as ' 1:00:02' (blank tens digit)");
  settings.h24 = true; settings.hourLeadingZero = true;

  printf("Countdown timer (descending digits use Flow even in Classic style)\n");
  settings.style = morph::STYLE_CLASSIC;
  timerStart(12);
  run(1500, "timer", 30);
  CHECK(shows("000011") || shows("000010"), "timer shows 00:00:1x");
  run(11000);
  CHECK(!timerRunning(), "timer finished");
  run(1000, "timeup", 60);
  timerStop();
  run(1000);
  CHECK(!shows("000000"), "back to the clock after stopping");

  printf("Automatic brightness\n");
  settings.autoBright = true; settings.rawDark = 1000; settings.rawBright = 100; settings.minBright = 8; settings.maxBright = 255;
  g_light = 1000; run(8000);
  CHECK(g_panel->bright <= 10, "dark room -> near minimum brightness");
  g_light = 100; run(15000);
  CHECK(g_panel->bright >= 250, "bright room -> near maximum brightness");
  g_light = 550; run(8000);
  printf("       mid-light brightness = %d\n", g_panel->bright);
  CHECK(g_panel->bright > 40 && g_panel->bright < 120, "half-way light -> low-middle brightness (squared curve)");

  printf("Night mode\n");
  settings.nightOn = true; settings.nightStart = 22 * 60; settings.nightEnd = 6 * 60 + 30; settings.nightBright = 10;
  setClock(localEpoch(2026, 12, 9, 23, 15, 0));
  run(5000, nullptr);
  snap("night");
  CHECK(g_panel->bright == 10, "night brightness applied at 23:15");
  bool allRed = true;
  for (int y = 9; y < 24; y++) for (int x = 0; x < 64; x++) { uint16_t c = g_panel->fb[y][x]; if (c && (c & 0x07FF)) allRed = false; }
  CHECK(allRed, "digits are red at night");
  settings.nightOn = false; settings.autoBright = false; renderInvalidate();

  printf("Themes\n");
  const char* names[] = { "theme_solid", "theme_gradient", "theme_rainbow", "theme_daycycle" };
  settings.color1 = 0x00A0FF; settings.color2 = 0xFF3080;
  setClock(localEpoch(2026, 12, 9, 18, 42, 7));
  for (int th = 0; th < 4; th++) { settings.theme = th; renderInvalidate(); run(800); snap(names[th]); }
  settings.theme = THEME_SOLID; settings.color1 = 0x0000FF;

  printf("Vietnamese date format\n");
  settings.dateFmt = DATE_VI; renderInvalidate(); run(300); snap("date_vi"); settings.dateFmt = DATE_EN;

  printf("Daylight saving (US Eastern, 2027-03-14 01:59:58 -> 03:00:00)\n");
  strcpy(settings.tz, "EST5EDT,M3.2.0,M11.1.0"); settingsChanged(true, false);
  setClock(localEpoch(2027, 3, 14, 1, 59, 58));
  run(1700);
  CHECK(shows("015959"), "01:59:59 EST");
  run(1000);
  CHECK(shows("030000"), "jumps to 03:00:00 EDT");

  printf("\n%s (%d failures)\n", fails ? "FAILED" : "ALL PASSED", fails);
  return fails;
}
