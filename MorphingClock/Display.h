// Panel driver + renderer: digits (with colour themes), colons, the rows above and below the
// digits, and full-screen messages used during WiFi setup.
//
// Panel layout (64x32):
//   rows  0-7   top row     temperature, animated weather, humidity (or "TIMER" / "TIME UP")
//   rows  9-23  six digits  HH:MM:SS, Hari's original positions
//   rows 24-31  bottom row  Vietnamese weekday and date (or "SYNC TIME")
#pragma once
#include <stdint.h>
#include "MorphEngine.h"

#define NUM_DIGITS 6

// Zero these before filling them in: the renderer compares them as memory to skip redraws.
// A text replaces the normal content of its row. The look comes from lmirel's MorphingClockRemix.
struct TopRow {
  char text[11];
  bool weather;         // the fields below are valid
  bool isDay, fahrenheit;
  int16_t temp, humidity, code;
};
struct BottomRow {
  char text[11];
  int16_t day, month, year, wday;   // wday: 0 = Sunday
  bool showLunar;                    // show the lunar date instead of the date (LUNAR_DATE builds)
  bool lunarLeap;
  int16_t lunarDay, lunarMonth;
};

struct FrameInfo {
  morph::Cell* cells;   // NUM_DIGITS cells, left to right (H H : M M : S S)
  bool colonOn;
  TopRow top;
  BottomRow bottom;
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
