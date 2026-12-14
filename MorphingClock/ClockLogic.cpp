#include "ClockLogic.h"
#include "MorphEngine.h"
#include <stdio.h>
#include <math.h>

void clockDigits(const struct tm& t, bool h24, bool leadingZero, uint8_t out[6]) {
  int h = t.tm_hour;
  if (!h24) { h %= 12; if (h == 0) h = 12; }
  out[0] = h / 10;
  out[1] = h % 10;
  if (out[0] == 0 && !h24 && !leadingZero) out[0] = morph::BLANK;
  out[2] = t.tm_min / 10;
  out[3] = t.tm_min % 10;
  out[4] = t.tm_sec / 10;
  out[5] = t.tm_sec % 10;
}

void countdownDigits(uint32_t r, uint8_t out[6]) {
  uint32_t h = r / 3600; if (h > 99) h = 99;
  uint32_t m = (r / 60) % 60, s = r % 60;
  out[0] = h / 10; out[1] = h % 10; out[2] = m / 10; out[3] = m % 10; out[4] = s / 10; out[5] = s % 10;
}

static const char* const EN_DAY[7] = { "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT" };
static const char* const EN_MON[12] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };
static const char* const VI_DAY[7] = { "CN", "T2", "T3", "T4", "T5", "T6", "T7" };

void formatDate(const struct tm& t, uint8_t fmt, char* out, int n) {
  int wd = (t.tm_wday % 7 + 7) % 7, mo = (t.tm_mon % 12 + 12) % 12;
  switch (fmt) {
    case DATE_VI:  snprintf(out, n, "%s %02d/%02d", VI_DAY[wd], t.tm_mday, mo + 1); break;
    case DATE_ISO: snprintf(out, n, "%04d-%02d-%02d", t.tm_year + 1900, mo + 1, t.tm_mday); break;
    default:       snprintf(out, n, "%s %02d %s", EN_DAY[wd], t.tm_mday, EN_MON[mo]); break;
  }
}

bool inWindow(int m, int start, int end) {
  if (start == end) return false;
  return start < end ? (m >= start && m < end) : (m >= start || m < end);
}

uint8_t autoBrightness(float raw, uint16_t rawDark, uint16_t rawBright, uint8_t minB, uint8_t maxB) {
  float span = (float)rawBright - (float)rawDark;
  float t = fabsf(span) < 1 ? 1.0f : (raw - rawDark) / span;   // 0 = dark, 1 = bright
  if (t < 0) t = 0;
  if (t > 1) t = 1;
  // Eyes see brightness roughly logarithmically: square the curve so dim rooms get fine steps.
  float b = minB + (maxB - minB) * t * t;
  int v = (int)lroundf(b);
  return v < 1 ? 1 : v > 255 ? 255 : (uint8_t)v;
}

int8_t weatherIcon(int c, bool isDay) {
  if (c == 0) return isDay ? 0 : 1;
  if (c == 1 || c == 2) return isDay ? 2 : 1;
  if (c == 3) return 3;
  if (c == 45 || c == 48) return 4;
  if ((c >= 51 && c <= 67) || (c >= 80 && c <= 82)) return 5;
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return 6;
  if (c >= 95 && c <= 99) return 7;
  return 3;
}

void formatTemp(float t, bool f, char* out, int n) {
  snprintf(out, n, "%d%c%c", (int)lroundf(t), (char)248, f ? 'F' : 'C');   // 248 = degree sign (cp437)
}
