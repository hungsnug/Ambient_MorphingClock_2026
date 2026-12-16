#include "Lunar.h"
#include <math.h>

// A straight port of Ho Ngoc Duc's published algorithm. Doubles throughout: it runs once a day.
static const double TZ = 7.0;   // Vietnam

static long jdFromDate(long dd, long mm, long yy) {
  long a = (14 - mm) / 12, y = yy + 4800 - a, m = mm + 12 * a - 3;
  long jd = dd + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045;
  if (jd < 2299161) jd = dd + (153 * m + 2) / 5 + 365 * y + y / 4 - 32083;
  return jd;
}

static double newMoon(long k) {
  double T = k / 1236.85, T2 = T * T, T3 = T2 * T, dr = M_PI / 180;
  double Jd1 = 2415020.75933 + 29.53058868 * k + 0.0001178 * T2 - 0.000000155 * T3;
  Jd1 = Jd1 + 0.00033 * sin((166.56 + 132.87 * T - 0.009173 * T2) * dr);
  double M = 359.2242 + 29.10535608 * k - 0.0000333 * T2 - 0.00000347 * T3;
  double Mpr = 306.0253 + 385.81691806 * k + 0.0107306 * T2 + 0.00001236 * T3;
  double F = 21.2964 + 390.67050646 * k - 0.0016528 * T2 - 0.00000239 * T3;
  double C1 = (0.1734 - 0.000393 * T) * sin(M * dr) + 0.0021 * sin(2 * dr * M);
  C1 = C1 - 0.4068 * sin(Mpr * dr) + 0.0161 * sin(dr * 2 * Mpr);
  C1 = C1 - 0.0004 * sin(dr * 3 * Mpr);
  C1 = C1 + 0.0104 * sin(dr * 2 * F) - 0.0051 * sin(dr * (M + Mpr));
  C1 = C1 - 0.0074 * sin(dr * (M - Mpr)) + 0.0004 * sin(dr * (2 * F + M));
  C1 = C1 - 0.0004 * sin(dr * (2 * F - M)) - 0.0006 * sin(dr * (2 * F + Mpr));
  C1 = C1 + 0.0010 * sin(dr * (2 * F - Mpr)) + 0.0005 * sin(dr * (2 * Mpr + M));
  double deltat = T < -11 ? 0.001 + 0.000839 * T + 0.0002261 * T2 - 0.00000845 * T3 - 0.000000081 * T * T3
                          : -0.000278 + 0.000265 * T + 0.000262 * T2;
  return Jd1 + C1 - deltat;
}

static double sunLongitude(double jdn) {
  double T = (jdn - 2451545.0) / 36525, T2 = T * T, dr = M_PI / 180;
  double M = 357.52910 + 35999.05030 * T - 0.0001559 * T2 - 0.00000048 * T * T2;
  double L0 = 280.46645 + 36000.76983 * T + 0.0003032 * T2;
  double DL = (1.914600 - 0.004817 * T - 0.000014 * T2) * sin(dr * M);
  DL = DL + (0.019993 - 0.000101 * T) * sin(dr * 2 * M) + 0.000290 * sin(dr * 3 * M);
  double L = (L0 + DL) * dr;
  return L - M_PI * 2 * floor(L / (M_PI * 2));
}

static long sunSector(long day) { return (long)floor(sunLongitude(day - 0.5 - TZ / 24) / M_PI * 6); }
static long newMoonDay(long k) { return (long)floor(newMoon(k) + 0.5 + TZ / 24); }

static long lunarMonth11(long yy) {
  long k = (long)floor((jdFromDate(31, 12, yy) - 2415021) / 29.530588853);
  long nm = newMoonDay(k);
  if (sunSector(nm) >= 9) nm = newMoonDay(k - 1);
  return nm;
}

static long leapMonthOffset(long a11) {
  long k = (long)floor((a11 - 2415021.076998695) / 29.530588853 + 0.5);
  long i = 1, last;
  long arc = sunSector(newMoonDay(k + i));
  do {
    last = arc;
    i++;
    arc = sunSector(newMoonDay(k + i));
  } while (arc != last && i < 14);
  return i - 1;
}

LunarDate solarToLunar(int dd, int mm, int yy) {
  long day = jdFromDate(dd, mm, yy);
  long k = (long)floor((day - 2415021.076998695) / 29.530588853);
  long monthStart = newMoonDay(k + 1);
  if (monthStart > day) monthStart = newMoonDay(k);
  long a11 = lunarMonth11(yy), b11 = a11, lyear;
  if (a11 >= monthStart) {
    lyear = yy;
    a11 = lunarMonth11(yy - 1);
  } else {
    lyear = yy + 1;
    b11 = lunarMonth11(yy + 1);
  }
  long diff = (long)floor((monthStart - a11) / 29.0);
  long lmonth = diff + 11;
  bool leap = false;
  if (b11 - a11 > 365) {
    long leapDiff = leapMonthOffset(a11);
    if (diff >= leapDiff) {
      lmonth = diff + 10;
      if (diff == leapDiff) leap = true;
    }
  }
  if (lmonth > 12) lmonth -= 12;
  if (lmonth >= 11 && diff < 4) lyear -= 1;
  LunarDate r = { (int16_t)(day - monthStart + 1), (int16_t)lmonth, (int16_t)lyear, leap };
  return r;
}
