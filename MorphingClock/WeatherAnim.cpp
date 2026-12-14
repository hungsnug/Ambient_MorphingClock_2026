#include "WeatherAnim.h"

static uint16_t* fb;

// Everything between the two marks is plain integer code (no '/'), so that the PC preview can
// turn it into JavaScript line by line and show exactly what the clock draws.
// PREVIEW-BEGIN
static const int C_CLOUD = 0xC618;
static const int C_LIGHT = 0xFFFF;
static const int C_DARK = 0x738E;
static const int C_SUN = 0xFE00;
static const int C_MOON = 0xEF31;
static const int C_RAIN = 0x2C9F;
static const int C_TAIL = 0x1A4D;
static const int C_BOLT = 0xFFE0;
static const int C_BOLT2 = 0x8C40;
static const int RAY[4] = { 0x4200, 0x8400, 0xC580, 0xFFE0 };
static const int STAR[4] = { 0x2104, 0x632C, 0xAD55, 0xFFFF };
static const int CLOUD[4] = { 0x038, 0x0FE, 0x1FF, 0x0FE };
static const int MOON[6] = { 0x0E, 0x18, 0x30, 0x30, 0x19, 0x0E };
static const int BOLT_X[7] = { 7, 6, 5, 6, 7, 6, 5 };
static const int BOLT_Y[7] = { 3, 4, 5, 5, 5, 6, 7 };
static const int DROP_X[5] = { 3, 7, 5, 9, 6 };
static const int DROP_T[5] = { 0, 3, 5, 1, 6 };

static void px(int x, int y, int c) {
  if (x >= 0 && x < WA_W && y >= 0 && y < WA_H) fb[y * WA_W + x] = c;
}

// 0 1 2 .. n .. 2 1, repeating
static int swing(int t, int n) {
  int k = t % (2 * n);
  return k <= n ? k : 2 * n - k;
}

// 9 pixels wide, h (3 or 4) high: light top, darker underside on the 4-row version
static void cloud(int x0, int y0, int h, int top, int body, int under) {
  for (int r = 0; r < h; r++)
    for (int c = 0; c < 9; c++)
      if (CLOUD[r] & (0x100 >> c)) px(x0 + c, y0 + r, r == 0 ? top : r == 3 ? under : body);
}

static void sunScene(int f) {
  for (int y = 2; y < 6; y++)
    for (int x = 5; x < 9; x++)
      if (!((x == 5 || x == 8) && (y == 2 || y == 5))) px(x, y, C_SUN);
  int a = swing(f >> 1, 3);   // straight and diagonal rays fade in turn
  int b = 3 - a;
  px(6, 0, RAY[a]); px(7, 0, RAY[a]); px(6, 7, RAY[a]); px(7, 7, RAY[a]);
  px(3, 3, RAY[a]); px(3, 4, RAY[a]); px(10, 3, RAY[a]); px(10, 4, RAY[a]);
  px(4, 1, RAY[b]); px(9, 1, RAY[b]); px(4, 6, RAY[b]); px(9, 6, RAY[b]);
}

static void moon(int x0, int y0) {
  for (int r = 0; r < 6; r++)
    for (int c = 0; c < 6; c++)
      if (MOON[r] & (0x20 >> c)) px(x0 + c, y0 + r, C_MOON);
}

static void moonScene(int f) {
  moon(2, 1);
  px(9, 1, STAR[swing(f >> 1, 3)]);
  px(12, 3, STAR[swing((f >> 1) + 2, 3)]);
  px(10, 6, STAR[swing((f >> 1) + 4, 3)]);
}

static void partlyScene(int f, int day) {
  if (day) {
    for (int y = 2; y < 5; y++)
      for (int x = 2; x < 5; x++) px(x, y, C_SUN);
    int a = swing(f >> 1, 3);
    int b = 3 - a;
    px(3, 0, RAY[a]); px(0, 3, RAY[a]); px(3, 6, RAY[a]); px(6, 3, RAY[a]);
    px(1, 1, RAY[b]); px(5, 1, RAY[b]); px(1, 5, RAY[b]);
  } else {
    moon(0, 0);
    px(9, 1, STAR[swing(f >> 1, 3)]);
  }
  cloud(3 + swing(f >> 3, 2), 4, 4, C_LIGHT, C_CLOUD, C_DARK);
}

static void overcastScene(int f) {
  cloud(5 - swing(f >> 3, 5), 0, 4, C_DARK, C_DARK, C_DARK);
  cloud(swing(f >> 3, 5), 3, 4, C_LIGHT, C_CLOUD, C_DARK);
}

static void fogScene(int f) {
  for (int k = 0; k < 4; k++) {
    int s = (f >> 2) % 9;
    if (k & 1) s = 9 - s;   // neighbouring bands drift in opposite directions
    for (int x = 0; x < WA_W; x++)
      if ((x + s + k * 4) % 9 < 6) px(x, 1 + 2 * k, (k & 1) ? C_DARK : C_CLOUD);
  }
}

static void drops(int t, int n) {
  for (int i = 0; i < n; i++) {
    int y = 3 + (t + DROP_T[i]) % 7;
    px(DROP_X[i], y, C_RAIN);
    if (y > 3) px(DROP_X[i], y - 1, C_TAIL);
  }
}

static void rainScene(int f, int level) {   // level 0 light, 1 steady, 2 heavy
  drops(level == 0 ? f >> 1 : level == 1 ? (f * 3) >> 2 : f, 3 + level);
  cloud(2, 0, 3, C_LIGHT, C_CLOUD, C_DARK);
}

static void snowScene(int f) {
  for (int i = 0; i < 4; i++) {
    int t = (f >> 2) + DROP_T[i];
    px(DROP_X[i] + ((t >> 1) & 1), 3 + t % 6, C_LIGHT);
  }
  cloud(2, 0, 3, C_CLOUD, C_CLOUD, C_DARK);
}

static void thunderScene(int f) {
  int t = f % 40;   // one double flash every 4 seconds
  int flash = t < 2 || (t >= 4 && t < 6);
  drops(f, 4);
  if (flash) cloud(2, 0, 3, C_LIGHT, C_LIGHT, C_LIGHT);
  else cloud(2, 0, 3, C_CLOUD, C_DARK, C_DARK);
  if (t < 9)
    for (int i = 0; i < 7; i++) px(BOLT_X[i], BOLT_Y[i], flash ? C_BOLT : C_BOLT2);
}

static void scene(int code, int day, int f) {
  if (code <= 1) { if (day) sunScene(f); else moonScene(f); }
  else if (code == 2) partlyScene(f, day);
  else if (code == 3) overcastScene(f);
  else if (code == 45 || code == 48) fogScene(f);
  else if ((code >= 71 && code <= 77) || code == 85 || code == 86) snowScene(f);
  else if (code >= 95) thunderScene(f);
  else if (code == 65 || code == 67 || code == 82) rainScene(f, 2);
  else if (code == 63 || code == 81 || code == 55) rainScene(f, 1);
  else rainScene(f, 0);
}
// PREVIEW-END

void weatherAnimFrame(int code, bool isDay, int f, uint16_t* out) {
  fb = out;
  for (int i = 0; i < WA_W * WA_H; i++) fb[i] = 0;
  scene(code, isDay ? 1 : 0, f);
}
