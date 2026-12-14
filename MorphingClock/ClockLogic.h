// Pure functions (no hardware), so they can be unit-tested on a PC.
#pragma once
#include <stdint.h>
#include <time.h>
#include "Settings.h"

// Six digit values for HH:MM:SS (morph::BLANK for a hidden leading zero).
void clockDigits(const struct tm& t, bool h24, bool leadingZero, uint8_t out[6]);
// Countdown: remaining seconds -> H H : M M : S S (hours capped at 99).
void countdownDigits(uint32_t remaining, uint8_t out[6]);

void formatDate(const struct tm& t, uint8_t fmt, char* out, int outLen);   // fits in 10 characters

// Night window, wrapping past midnight (22:00-06:30 works).
bool inWindow(int minuteOfDay, int start, int end);

// Panel brightness 1..255 for a smoothed light reading.
// Calibration points may be in either order (some modules read high in the dark).
uint8_t autoBrightness(float raw, uint16_t rawDark, uint16_t rawBright, uint8_t minB, uint8_t maxB);

// Open-Meteo WMO weather code -> icon id used by Display.cpp
int8_t weatherIcon(int wmoCode, bool isDay);
void formatTemp(float t, bool fahrenheit, char* out, int outLen);   // "31\xF8""C"
