#include "Display.h"
#include "Config.h"
#include "Settings.h"
#include "Perf.h"
#include "WeatherAnim.h"
#include <math.h>
#include <string.h>

#ifdef ARDUINO
#include <PxMatrix.h>
#include <Ticker.h>
// Single buffer on purpose: morphs draw onto what is already on screen.
static PxMATRIX display(PANEL_W, PANEL_H, P_LAT, P_OE, P_A, P_B, P_C, P_D, P_E);
static Ticker refreshTicker;
static volatile uint32_t lastRefreshUs = 0;
static void refresh() {
  lastRefreshUs = micros();
  perfRefreshStart(lastRefreshUs);
  display.display(PANEL_SHOW_TIME);
  perfRefreshEnd(micros());
}
// The refresh runs from a software timer, which only fires when loop() lets the system run.
// Call this inside long drawing jobs so the panel does not go dim while they work.
static inline void keepRefreshing() { if (micros() - lastRefreshUs > 1500) yield(); }
static inline uint32_t nowMs() { return millis(); }
#else
#include "HostPanel.h"   // used by the PC tests and the simulator export
static HostPanel display;
static inline uint32_t nowMs() { return hostMillis(); }
static inline void keepRefreshing() {}
#endif

static uint8_t brightness = 255;
static bool forceAll = true;

// Hari's digit positions (x offset of each digit, left to right) and the shared y offset.
static const int16_t DIGIT_X[NUM_DIGITS] = { 2, 11, 23, 32, 44, 53 };
static const int16_t DIGIT_Y = 8;
static inline int16_t screenY(int y) { return PANEL_H - 1 - (y + DIGIT_Y); }

static inline uint16_t to565(uint32_t c) {
  return ((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F);
}

// ---------- panel ----------
void panelBegin() {
#ifdef ARDUINO
  display.begin(PANEL_SCAN);
  display.setColorOrder(PANEL_COLOR_ORDER);
  display.cp437(true);              // so (char)248 is the degree sign
  display.setTextWrap(false);
  display.fillScreen(0);
  refreshTicker.attach(0.002, refresh);
#endif
}
void panelRefresh(bool on) {
#ifdef ARDUINO
  if (on) refreshTicker.attach(0.002, refresh);
  else { refreshTicker.detach(); display.fillScreen(0); display.display(0); }
#else
  (void)on;
#endif
}
void panelBrightness(uint8_t b) { brightness = b; display.setBrightness(b); }
uint8_t panelGetBrightness() { return brightness; }
void renderInvalidate() { forceAll = true; }

// ---------- colour ----------
static uint32_t rgb(int r, int g, int b) {
  r = r < 0 ? 0 : r > 255 ? 255 : r; g = g < 0 ? 0 : g > 255 ? 255 : g; b = b < 0 ? 0 : b > 255 ? 255 : b;
  return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}
static uint32_t hsv(float h, float s, float v) {
  h = fmodf(h, 360.0f); if (h < 0) h += 360.0f;
  float c = v * s, x = c * (1 - fabsf(fmodf(h / 60.0f, 2) - 1)), m = v - c, r, g, b;
  if (h < 60) { r = c; g = x; b = 0; } else if (h < 120) { r = x; g = c; b = 0; }
  else if (h < 180) { r = 0; g = c; b = x; } else if (h < 240) { r = 0; g = x; b = c; }
  else if (h < 300) { r = x; g = 0; b = c; } else { r = c; g = 0; b = x; }
  return rgb((int)((r + m) * 255), (int)((g + m) * 255), (int)((b + m) * 255));
}
static uint32_t mix(uint32_t a, uint32_t b, float t) {
  int ar = a >> 16, ag = (a >> 8) & 255, ab = a & 255, br = b >> 16, bg = (b >> 8) & 255, bb = b & 255;
  return rgb((int)(ar + (br - ar) * t), (int)(ag + (bg - ag) * t), (int)(ab + (bb - ab) * t));
}

// Day cycle: colour follows the time of day.
static const float DC_H[] = { 0, 5, 6.5f, 9, 12, 16.5f, 18.5f, 20, 22, 24 };
static const uint32_t DC_C[] = { 0x780028, 0x780028, 0xFF6400, 0xFFC850, 0xC8E6FF, 0xFFD070, 0xFF7030, 0xA040C8, 0x3C14A0, 0x780028 };
static uint32_t dayCycle(float hour) {
  for (int i = 0; i < 9; i++)
    if (hour <= DC_H[i + 1]) return mix(DC_C[i], DC_C[i + 1], (hour - DC_H[i]) / (DC_H[i + 1] - DC_H[i]));
  return DC_C[0];
}

static uint32_t themeColorAll(int x, int y, const FrameInfo& f, uint32_t now) {
  if (f.night && settings.nightRed) return 0xFF0000;
  if (f.flourish >= 0) return hsv(x * 9.0f + f.flourish * 720.0f, 1, 1);
  switch (settings.theme) {
    case THEME_GRADIENT: {
      float t = (y - screenY(morph::CELL_H - 1)) / 14.0f;   // digits span rows 9..23
      return mix(settings.color1, settings.color2, t < 0 ? 0 : t > 1 ? 1 : t);
    }
    case THEME_RAINBOW: return hsv(x * 5.0f + now / 25.0f, 1, 1);
    case THEME_DAYCYCLE: return dayCycle(f.hourOfDay);
    default: return settings.color1;
  }
}

// Digits and colons. On a panel with dead blue LEDs in the digit area, blue is never used there
// (themes still work, without their blue part). The rows above and below are not affected.
uint32_t themeColor(int x, int y, const FrameInfo& f, uint32_t now) {
  uint32_t c = themeColorAll(x, y, f, now);
  return DIGITS_NO_BLUE ? c & 0xFFFF00 : c;
}

// ---------- top and bottom rows ----------
// Tiny font from MorphingClockRemix (TinyFont.cpp): ' '..'Z', 5 rows, bit 3..1 = the 3 lit columns.
static const uint8_t TINY[][5] = {
  {0x0,0x0,0x0,0x0,0x0}, {0x8,0x8,0x8,0x0,0x8}, {0xA,0xA,0x0,0x0,0x0}, {0xA,0xF,0xA,0xF,0xA},  // space ! " #
  {0xE,0xC,0xE,0x6,0xE}, {0xA,0x2,0x4,0x8,0xA}, {0xE,0xA,0xE,0xA,0xF}, {0x4,0x4,0x0,0x0,0x0},  // $ % & '
  {0x0,0x0,0x0,0x0,0x0}, {0x0,0x0,0x0,0x0,0x0}, {0x0,0x0,0x0,0x0,0x0}, {0x0,0x4,0xE,0x4,0x0},  // ( ) * +
  {0x0,0x0,0x0,0x4,0x8}, {0x0,0x0,0xE,0x0,0x0}, {0x0,0x0,0x0,0x0,0x4}, {0x2,0x2,0x4,0x8,0x8},  // , - . /
  {0xE,0xA,0xA,0xA,0xE}, {0x2,0x2,0x2,0x2,0x2}, {0xE,0x2,0xE,0x8,0xE}, {0xE,0x2,0xE,0x2,0xE},  // 0 1 2 3
  {0xA,0xA,0xE,0x2,0x2}, {0xE,0x8,0xE,0x2,0xE}, {0x8,0x8,0xE,0xA,0xE}, {0xE,0x2,0x2,0x2,0x2},  // 4 5 6 7
  {0xE,0xA,0xE,0xA,0xE}, {0xE,0xA,0xE,0x2,0x2},                                              // 8 9
  {0x0,0x0,0x0,0x0,0x0}, {0x0,0x0,0x0,0x0,0x0}, {0x0,0x0,0x0,0x0,0x0}, {0x0,0x0,0x0,0x0,0x0},  // : ; < =
  {0x0,0x0,0x0,0x0,0x0}, {0x0,0x0,0x0,0x0,0x0}, {0x0,0x0,0x0,0x0,0x0},                        // > ? @
  {0xC,0xA,0xE,0xA,0xA}, {0xC,0xA,0xE,0xA,0xE}, {0xE,0x8,0x8,0x8,0xE}, {0xC,0xA,0xA,0xA,0xE},  // A B C D
  {0xE,0x8,0xE,0x8,0xE}, {0xE,0x8,0xC,0x8,0x8}, {0xC,0x8,0xE,0xA,0xE}, {0xA,0xA,0xE,0xA,0xA},  // E F G H
  {0x4,0x4,0x4,0x4,0x4}, {0x2,0x2,0x2,0xA,0xE}, {0xA,0xA,0xC,0xA,0xA}, {0x8,0x8,0x8,0x8,0xE},  // I J K L
  {0xA,0xE,0xA,0xA,0xA}, {0xE,0xA,0xA,0xA,0xA}, {0x4,0xA,0xA,0xA,0x4}, {0xC,0xA,0xC,0x8,0x8},  // M N O P
  {0x4,0xA,0xA,0xA,0x5}, {0xC,0xA,0xC,0xA,0xA}, {0xE,0x8,0xE,0x2,0xE}, {0xE,0x4,0x4,0x4,0x4},  // Q R S T
  {0xA,0xA,0xA,0xA,0xE}, {0xA,0xA,0xA,0xA,0x4}, {0xA,0xA,0xA,0xE,0xA}, {0xA,0xA,0x4,0xA,0xA},  // U V W X
  {0xA,0xA,0x4,0x4,0x4}, {0xE,0x2,0xE,0x8,0xE},                                              // Y Z
};
static const int TF_W = 4;   // character pitch

static void tinyChar(char ch, int x0, int y0, uint16_t c) {
  if (ch >= 'a' && ch <= 'z') ch -= 32;
  int i = ch - ' ';
  if (i < 0 || i >= (int)(sizeof(TINY) / sizeof(TINY[0]))) i = 0;
  for (int r = 0; r < 5; r++)
    for (int j = 0; j < 4; j++)   // same mapping as lmirel: bit j -> column x0 + 4 - j
      display.drawPixel(x0 + 4 - j, y0 + r, (TINY[i][r] & (1 << j)) ? c : 0);
}
static void tinyText(const char* s, int x0, int y0, uint16_t c) {
  for (; *s && x0 < PANEL_W; s++, x0 += TF_W) { keepRefreshing(); tinyChar(*s, x0, y0, c); }
}

// Draws text with 1 dark column between characters, using only the columns each one lights, so
// narrow ones ("1", ".") leave no wide gaps. Returns the width; draw = false only measures.
static int tinyProp(const char* s, int x0, int y0, uint16_t c, bool draw) {
  int x = x0;
  for (; *s; s++) {
    const bool hat = *s == '\x01';   // A with a circumflex, for the lunar label
    const bool dotBelow = *s == '\x02';   // I with a dot below
    const char ch = hat ? 'A' : dotBelow ? 'I' : *s;
    int i = ch - ' ';
    if (i <= 0 || i >= (int)(sizeof(TINY) / sizeof(TINY[0]))) { x += 2; continue; }   // space
    uint8_t any = 0;
    for (int r = 0; r < 5; r++) any |= TINY[i][r];
    if (!any) continue;
    int hi = 3; while (!(any & (1 << hi))) hi--;
    int lo = 0; while (!(any & (1 << lo))) lo++;
    if (ch == '.') x++;   // a dot gets 2 dark columns on each side, to set day, month and year apart
    if (draw) {
      keepRefreshing();
      for (int r = 0; r < 5; r++)
        for (int b = hi; b >= lo; b--)
          if (TINY[i][r] & (1 << b)) display.drawPixel(x + hi - b, y0 + r, c);
      if (hat) {   // circumflex: middle pixel two rows up, outer columns one row up
        display.drawPixel(x + (hi - lo) / 2, y0 - 2, c);
        display.drawPixel(x, y0 - 1, c);
        display.drawPixel(x + hi - lo, y0 - 1, c);
      }
      if (dotBelow) display.drawPixel(x + (hi - lo) / 2, y0 + 5, c);   // the row under the letters
    }
    x += hi - lo + 2;
    if (ch == '.') x++;
  }
  return x - x0 - 1;
}

// Animated weather scene between temperature and humidity. Only pixels that changed are drawn.
static int animX = 0;
static uint16_t animShown[WA_W * WA_H];
static uint32_t animLast = 0;

static void drawWeatherAnim(const TopRow& m, bool nightRed, uint32_t now, bool restart) {
  if (!m.weather || (!restart && now - animLast < WA_FRAME_MS)) return;
  animLast = now;
  if (restart) memset(animShown, 0, sizeof(animShown));   // the row was just cleared to black
  uint16_t frame[WA_W * WA_H];
  weatherAnimFrame(m.code, m.isDay, (int)((now / WA_FRAME_MS) & 0xFFFFFF), frame);
  for (int i = 0; i < WA_W * WA_H; i++) {
    if (i % WA_W == 0) keepRefreshing();
    uint16_t c = frame[i];
    if (nightRed && c) {   // keep the shading, in red only
      uint16_t r = c >> 11, g = (c >> 6) & 31, b = c & 31;
      uint16_t mx = r > g ? r : g; if (b > mx) mx = b;
      c = mx << 11;
    }
    if (c == animShown[i]) continue;
    animShown[i] = c;
    display.drawPixel(animX + i % WA_W, i / WA_W, c);
  }
}

// Colours come from the web page; night mode can turn everything red.
static uint16_t rowColor(uint32_t rgb, bool nightRed) { return to565(nightRed ? 0xFF0000 : rgb); }

static void rowText(const char* s, int y0, uint16_t c) {   // up to 10 characters, normal font, centred
  display.setTextColor(c);
  display.setCursor((PANEL_W - ((int)strlen(s) * 6 - 1)) / 2, y0);
  display.print(s);
}

static void drawTopRow(const TopRow& m, bool nightRed, uint32_t now) {
  static TopRow shown;
  static bool shownRed = false;
  if (!forceAll && shownRed == nightRed && memcmp(&shown, &m, sizeof(m)) == 0) {
    if (!m.text[0]) drawWeatherAnim(m, nightRed, now, false);
    return;
  }
  shown = m; shownRed = nightRed;
  const uint16_t c = rowColor(settings.topColor, nightRed);
  display.fillRect(0, 0, PANEL_W, 8, 0);
  if (m.text[0]) { rowText(m.text, 0, c); return; }
  if (!m.weather) return;

  char temp[8], hum[8];
  snprintf(temp, sizeof(temp), "%d%c", m.temp, m.fahrenheit ? 'F' : 'C');
  snprintf(hum, sizeof(hum), "%d%%", m.humidity);
  // Centre "temp  icon  humidity" as one group. A tiny-font string of n characters lights
  // columns x0+1 .. x0+4n-1, so it is 4n-1 pixels wide.
  const int GAP = 2;
  int tw = 4 * (int)strlen(temp) - 1, hw = 4 * (int)strlen(hum) - 1;
  int left = (PANEL_W - (tw + GAP + WA_W + GAP + hw)) / 2;
  if (left < 0) left = 0;
  animX = left + tw + GAP;
  tinyText(temp, left - 1, 1, c);
  drawWeatherAnim(m, nightRed, now, true);
  tinyText(hum, animX + WA_W + GAP - 1, 1, c);
}

static void drawBottomRow(const BottomRow& m, bool nightRed) {
  static BottomRow shown;
  static bool shownRed = false;
  if (!forceAll && shownRed == nightRed && memcmp(&shown, &m, sizeof(m)) == 0) return;
  shown = m; shownRed = nightRed;
  display.fillRect(0, 24, PANEL_W, 8, 0);
  if (m.text[0]) { rowText(m.text, 24, rowColor(settings.dateColor, nightRed)); return; }

  // Vietnamese weekday, then the date: Monday = THU 2 .. Saturday = THU 7, Sunday = CN.
  // At most 61 of 64 pixels wide; day and date are centred together.
  char day[12], date[24];
  if (m.wday == 0) strcpy(day, "CN");
  else snprintf(day, sizeof(day), "THU %d", (m.wday % 7) + 1);
  if (m.showLunar) {   // "AM LICH 8/11" with its accents (characters 1 and 2); N marks a leap month
    strcpy(day, "\x01M L\x02" "CH");
    snprintf(date, sizeof(date), "%d/%d%s", m.lunarDay, m.lunarMonth, m.lunarLeap ? "N" : "");
  } else {
    snprintf(date, sizeof(date), "%02d.%02d.%04d", m.day, m.month, m.year);
  }
  const int DAY_GAP = 5;
  int dw = tinyProp(day, 0, 0, 0, false), tw = tinyProp(date, 0, 0, 0, false);
  int x = (PANEL_W - (dw + DAY_GAP + tw)) / 2;
  tinyProp(day, x, 26, rowColor(settings.dayColor, nightRed), true);
  tinyProp(date, x + dw + DAY_GAP, 26, rowColor(settings.dateColor, nightRed), true);
}

// ---------- digits and colons ----------
static void drawCell(int i, const FrameInfo& f, uint32_t now) {
  const morph::Bitmap& b = f.cells[i].bitmap();
  for (int y = 0; y < morph::CELL_H; y++) {
    keepRefreshing();
    for (int x = 0; x <= morph::SW + 1; x++) {   // columns -1 and 8 are only ever cleared, never lit
      int sx = DIGIT_X[i] + x, sy = screenY(y);
      bool on = !f.blinkOff && b.get(x, y);
      display.drawPixel(sx, sy, on ? to565(themeColor(sx, sy, f, now)) : 0);
    }
  }
}

static void drawColons(const FrameInfo& f, uint32_t now) {
  const int colonDigit[2] = { 2, 4 };   // colons sit just left of these digits
  for (int k = 0; k < 2; k++) {
    int x = DIGIT_X[colonDigit[k]] - 3;
    const int ys[2] = { screenY(morph::SH - 1), screenY(morph::SH + 4) };
    for (int j = 0; j < 2; j++) {
      uint16_t c = (f.colonOn && !f.blinkOff) ? to565(themeColor(x, ys[j], f, now)) : 0;
      display.fillRect(x, ys[j], 2, 2, c);
    }
  }
}

void renderFrame(const FrameInfo& f) {
  static uint32_t lastFull = 0;
  static bool lastColon = false, lastBlink = false, lastNight = false;
  uint32_t now = nowMs();

  bool animated = (settings.theme == THEME_RAINBOW && !(f.night && settings.nightRed)) || f.flourish >= 0;
  bool slowRefresh = settings.theme == THEME_DAYCYCLE && now - lastFull > 1000;
  bool all = forceAll || animated || slowRefresh || f.blinkOff != lastBlink || f.night != lastNight;
  // A full redraw starts from a black panel, so nothing from a message screen survives in the
  // gaps between digits (only the digit cells, colons and rows are repainted below).
  if (forceAll) display.fillScreen(0);

  {
    PerfScope ps(PS_DIGITS);
    for (int i = 0; i < NUM_DIGITS; i++) {
      morph::Cell& c = f.cells[i];
      if (all || c.dirty) drawCell(i, f, now);
      c.dirty = false;
    }
    if (all || f.colonOn != lastColon) drawColons(f, now);
  }
  bool nr = f.night && settings.nightRed;
  PerfScope ps(PS_ROWS);
  drawTopRow(f.top, nr, now);
  drawBottomRow(f.bottom, nr);

  if (all) lastFull = now;
  lastColon = f.colonOn; lastBlink = f.blinkOff; lastNight = f.night;
  forceAll = false;
}

void showMessage(const char* l0, const char* l1, const char* l2) {
  display.fillScreen(0);
  display.setTextColor(to565(settings.color1));
  const char* lines[3] = { l0, l1, l2 };
  for (int i = 0; i < 3; i++) { display.setCursor(2, 2 + i * 10); display.print(lines[i]); }
  forceAll = true;
}

void showPortalScreen(const char* ap, const char* pw) {
  // Hari's original layout
  display.fillScreen(0);
  display.setTextColor(to565(settings.color1));
  const int r0 = 2, r1 = 12, r2 = 22;
  display.setCursor(1, r0);  display.print("AP");
  display.setCursor(11, r0); display.print(":");
  display.setCursor(16, r0); display.print(ap);
  display.setCursor(1, r1);  display.print("Pw");
  display.setCursor(11, r1); display.print(":");
  display.setCursor(16, r1); display.print(pw);
  display.setCursor(1, r2); display.print("192");
  display.setCursor(1 + 3 * 6 - 1, r2); display.print(".168");
  display.setCursor(1 + 3 * 6 - 1 + 5 + 3 * 6, r2); display.print(".4");
  display.setCursor(1 + 3 * 6 - 1 + 5 + 3 * 6 + 5 + 6, r2); display.print(".1");
  forceAll = true;
}
