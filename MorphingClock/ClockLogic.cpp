#include "ClockLogic.h"
#include "MorphEngine.h"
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
