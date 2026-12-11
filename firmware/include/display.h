// ============================================================
//  display.h – ekran ST7789: uklad i wyswietlanie pomiarow
// ============================================================
#pragma once
#include "sensors.h"

// Wywolaj raz w setup() – uruchamia ekran i rysuje uklad
void displayBegin();

// Wywoluj w loop() – sama pilnuje, kiedy odswiezyc.
// Przerysowuje tylko te pola, ktorych tekst sie zmienil
// (dzieki temu ekran nie migocze).
void displayUpdate(const SensorData& data);
