// ============================================================
//  config.h – wszystkie ustawienia projektu w jednym miejscu
//  (piny, adresy, czasy odswiezania, kolory, progi)
// ============================================================
#pragma once
#include <Arduino.h>

// ---------- I2C (czujniki) ----------
constexpr uint8_t PIN_I2C_SDA = 21;
constexpr uint8_t PIN_I2C_SCL = 22;
constexpr uint32_t I2C_CLOCK_HZ = 100000;   // 100 kHz

// ---------- SPI (ekran ST7789) ----------
// SCK = GPIO 18, MOSI = GPIO 23 (domyslne SPI ESP32)
constexpr uint8_t PIN_TFT_CS  = 27;
constexpr uint8_t PIN_TFT_DC  = 26;
constexpr uint8_t PIN_TFT_RST = 25;

// ---------- VL53L0X ----------
constexpr uint8_t PIN_LOX_XSHUT = 4;        // reset czujnika odleglosci

// ---------- Adresy I2C ----------
constexpr uint8_t ADDR_BH1750  = 0x23;
constexpr uint8_t ADDR_VL53L0X = 0x29;
constexpr uint8_t ADDR_BME280  = 0x76;

// ---------- Czasy (w milisekundach) ----------
// Kazde zadanie ma wlasny "zegar" – zamiast jednego delay(1000).
constexpr uint32_t INTERVAL_ENV_MS      = 1000;  // BME280 + BH1750
constexpr uint32_t INTERVAL_DISTANCE_MS = 200;   // VL53L0X
constexpr uint32_t INTERVAL_DISPLAY_MS  = 250;   // odswiezanie ekranu
constexpr uint32_t INTERVAL_SERIAL_MS   = 1000;  // log w Serial Monitorze
constexpr uint32_t INTERVAL_RETRY_MS    = 5000;  // ponowna proba startu czujnika

// Jesli przez tyle czasu nie bylo poprawnego pomiaru odleglosci,
// pokazujemy "POZA ZAS."
constexpr uint32_t DISTANCE_TIMEOUT_MS = 1000;

// Ile ostatnich pomiarow odleglosci usredniamy
constexpr uint8_t DISTANCE_AVG_COUNT = 5;

// ---------- Tryb dzien / noc ----------
// Ponizej LUX_NIGHT_BELOW przez NIGHT_SWITCH_MS -> ekran nocny,
// powyzej LUX_DAY_ABOVE przez NIGHT_SWITCH_MS -> ekran dzienny.
// Dwa rozne progi (histereza), zeby ekran nie mrugal na granicy.
constexpr float    LUX_NIGHT_BELOW = 15.0f;
constexpr float    LUX_DAY_ABOVE   = 40.0f;
constexpr uint32_t NIGHT_SWITCH_MS = 3000;

// Mruganie stworka (tylko w dzien)
constexpr uint32_t BLINK_EVERY_MS = 3200;
constexpr uint32_t BLINK_LEN_MS   = 160;

// ---------- Kolory (RGB565) ----------
// Funkcja liczy kolor w formacie ekranu z "zwyklego" RGB 0-255.
constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

constexpr uint16_t COLOR_BG      = rgb565(255, 215, 232);  // pastelowy roz
constexpr uint16_t COLOR_PANEL   = rgb565(255, 255, 255);  // bialy panel
constexpr uint16_t COLOR_TEXT    = rgb565(80, 48, 70);     // ciemna sliwka
constexpr uint16_t COLOR_VALUE   = rgb565(0, 0, 0);        // wartosci
constexpr uint16_t COLOR_LINE    = rgb565(240, 230, 235);  // linie podzialu
constexpr uint16_t COLOR_ERROR   = rgb565(220, 40, 80);    // bledy
constexpr uint16_t COLOR_MUTED   = rgb565(150, 110, 135);  // drobny tekst
