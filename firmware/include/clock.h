// ============================================================
//  clock.h – zegar bez internetu
//  Startuje od godziny kompilacji programu (__DATE__, __TIME__)
//  i liczy dalej z millis(). Po dodaniu Wi-Fi zastapimy go NTP.
// ============================================================
#pragma once
#include <Arduino.h>

struct ClockTime {
  int hour, minute, second;
  int day, month, year;   // month 1-12
  int weekday;            // 0 = niedziela
};

ClockTime clockNow();
