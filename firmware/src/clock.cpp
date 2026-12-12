// ============================================================
//  clock.cpp – czas liczony od momentu kompilacji
// ============================================================
#include "clock.h"

// __DATE__ = "Dec 12 2026", __TIME__ = "11:58:03"
static int monthFromName(const char* m) {
  const char* names = "JanFebMarAprMayJunJulAugSepOctNovDec";
  for (int i = 0; i < 12; i++) {
    if (strncmp(m, names + i * 3, 3) == 0) return i + 1;
  }
  return 1;
}

static bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

static int daysInMonth(int m, int y) {
  static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return (m == 2 && isLeap(y)) ? 29 : d[m - 1];
}

// Dzien tygodnia (algorytm Sakamoto), 0 = niedziela
static int weekdayOf(int d, int m, int y) {
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y -= 1;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

ClockTime clockNow() {
  static const char* D = __DATE__;
  static const char* T = __TIME__;

  int month = monthFromName(D);
  int day   = atoi(D + 4);
  int year  = atoi(D + 7);
  uint32_t startSec = atoi(T) * 3600UL + atoi(T + 3) * 60UL + atoi(T + 6);

  // ~20 s na wgranie programu po kompilacji
  uint32_t total = startSec + 20 + millis() / 1000;
  uint32_t extraDays = total / 86400;
  uint32_t secOfDay  = total % 86400;

  for (uint32_t i = 0; i < extraDays; i++) {
    if (++day > daysInMonth(month, year)) {
      day = 1;
      if (++month > 12) { month = 1; year++; }
    }
  }

  ClockTime ct;
  ct.hour = secOfDay / 3600;
  ct.minute = (secOfDay / 60) % 60;
  ct.second = secOfDay % 60;
  ct.day = day; ct.month = month; ct.year = year;
  ct.weekday = weekdayOf(day, month, year);
  return ct;
}
