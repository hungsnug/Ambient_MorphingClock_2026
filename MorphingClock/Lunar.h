// Vietnamese lunar calendar (âm lịch), from Ho Ngoc Duc's astronomical algorithm, time zone UTC+7.
// Checked against Tết 2020-2027, the leap months of 2020, 2023 and 2025, and mid-autumn 2025.
#pragma once
#include <stdint.h>

struct LunarDate {
  int16_t day, month, year;
  bool leap;   // a leap month (tháng nhuận)
};

LunarDate solarToLunar(int day, int month, int year);
