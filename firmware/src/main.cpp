// ============================================================
//  Smart Desk IoT System – firmware ESP32
//  Etap 2: stabilny firmware lokalny (millis zamiast delay)
//
//  Struktura:
//    include/config.h   – piny, adresy, czasy, kolory
//    src/sensors.cpp    – odczyt czujnikow
//    src/display.cpp    – ekran ST7789
//    src/main.cpp       – ten plik: setup() i loop()
// ============================================================
#include <Arduino.h>
#include "config.h"
#include "sensors.h"
#include "display.h"

static uint32_t lastSerialMs = 0;

// Wypisuje wszystkie pomiary w jednej linijce
static void printToSerial(const SensorData& d) {
  uint32_t now = millis();
  if (now - lastSerialMs < INTERVAL_SERIAL_MS) return;
  lastSerialMs = now;

  Serial.printf("[%6lus] ", (unsigned long)(now / 1000));

  if (d.envOk) {
    Serial.printf("T=%.1fC  H=%.1f%%  P=%.1fhPa  ",
                  d.temperatureC, d.humidity, d.pressureHpa);
  } else {
    Serial.print("BME280: BRAK  ");
  }

  if (d.lightOk) Serial.printf("L=%.0flx  ", d.lux);
  else           Serial.print("BH1750: BRAK  ");

  if (!d.distanceReady)  Serial.print("VL53L0X: BRAK");
  else if (d.distanceOk) Serial.printf("D=%.1fcm", d.distanceMm / 10.0f);
  else                   Serial.printf("D=poza zas. (status %u)", d.rangeStatus);

  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(1000);   // jedyny delay – czas na otwarcie Serial Monitora
  Serial.println("\nSMART DESK - START");

  displayBegin();
  sensorsBegin();

  Serial.println("Koniec inicjalizacji\n");
}

void loop() {
  // Kazda funkcja sama sprawdza, czy juz czas cos zrobic.
  // loop() kreci sie bez przerwy – nic go nie blokuje.
  sensorsUpdate();

  const SensorData& data = sensorsGet();
  displayUpdate(data);
  printToSerial(data);

  // Tu w kolejnych etapach dojda:
  //   creatureUpdate(data);   – stworek
  //   focusUpdate();          – Focus Mode i przyciski
  //   ledsUpdate(data);       – WS2812B
}
