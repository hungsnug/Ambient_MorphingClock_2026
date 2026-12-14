// Panel driver + renderer: digits (with colour themes), colons, the text rows above and
// below the digits, and full-screen messages used during WiFi setup.
//
// Panel layout (64x32):
//   rows  0-7   top row     (weather, date or off)
//   rows  9-23  six digits  HH:MM:SS, Hari's original positions
//   rows 24-31  bottom row  (date, weather or off)
#pragma once
#include <stdint.h>
#include "MorphEngine.h"

#define NUM_DIGITS 6

enum RowKind : uint8_t { RK_NONE = 0, RK_TEXT, RK_WEATHER };

struct RowInfo {
  RowKind kind;
  char text[16];
  int8_t icon;          // weather icon id (see Display.cpp), -1 = none
};

// lmirel's MorphingClockRemix rows (tiny 3x5 font):
//   top    y=1: temperature (coloured by value), 10x5 weather icon, humidity %
//   bottom y=26: Vietnamese weekday (THU 2..THU 7, CN) and date DD.MM.YYYY
// (lmirel's pressure and min/max are left out; their fields are still filled but not drawn)
struct RemixInfo {
  bool show;            // draw the Remix rows instead of top/bottom
  int16_t day, month, year, wday;   // wday: 0 = Sunday
  bool wValid, haveDaily, isDay, fahrenheit;
  int16_t temp, humidity, pressure, tMin, tMax, code;
};

struct FrameInfo {
  RemixInfo remix;
  morph::Cell* cells;   // NUM_DIGITS cells, left to right (H H : M M : S S)
  bool colonOn;
  RowInfo top, bottom;
  float hourOfDay;      // local time 0..24, for the day-cycle theme
  bool night;           // night mode active
  float flourish;       // 0..1 while the hourly rainbow sweep runs, else < 0
  bool blinkOff;        // countdown finished: digits flash
};

void panelBegin();
void panelRefresh(bool on);          // stop the refresh during OTA flashing
void panelBrightness(uint8_t b);
uint8_t panelGetBrightness();

void renderInvalidate();             // redraw everything on the next frame (settings changed)
void renderFrame(const FrameInfo& f);
void showMessage(const char* l0, const char* l1, const char* l2);   // three lines, ~10 chars each
void showPortalScreen(const char* ap, const char* pw);

// Exposed for the simulator/tests: colour of a digit pixel at panel (x, y).
uint32_t themeColor(int x, int y, const FrameInfo& f, uint32_t nowMs);
