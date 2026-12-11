// ============================================================
//  sensors.h – odczyt czujnikow: BME280, BH1750, VL53L0X
// ============================================================
#pragma once
#include <Arduino.h>

// Wszystkie aktualne pomiary w jednym miejscu.
// Kazdy czujnik ma flage "ok" – jesli jest false, wartosc
// jest nieaktualna i nie nalezy jej pokazywac.
struct SensorData {
  // BME280
  bool  envOk = false;
  float temperatureC = NAN;
  float humidity = NAN;
  float pressureHpa = NAN;

  // BH1750
  bool  lightOk = false;
  float lux = NAN;

  // VL53L0X
  bool     distanceReady = false;  // czujnik wystartowal
  bool     distanceOk = false;     // jest swiezy, poprawny pomiar
  float    distanceMm = NAN;       // srednia z ostatnich pomiarow
  uint8_t  rangeStatus = 255;      // status ostatniego pomiaru (0 = OK)
};

// Wywolaj raz w setup()
void sensorsBegin();

// Wywoluj w kazdym obiegu loop() – sama pilnuje, kiedy co odczytac
void sensorsUpdate();

// Dostep do aktualnych danych (tylko do odczytu)
const SensorData& sensorsGet();

// Wypisz skan magistrali I2C do Serial Monitora
void sensorsScanI2C();
