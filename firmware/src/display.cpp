// ============================================================
//  display.cpp – ekran ST7789 (320x240, poziomo)
// ============================================================
#include "display.h"
#include "config.h"

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

static Adafruit_ST7789 tft(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

// ---------- Uklad ----------
constexpr int ROW_COUNT    = 5;
constexpr int ROW_Y0       = 55;    // y pierwszego wiersza
constexpr int ROW_STEP     = 29;    // odstep miedzy wierszami
constexpr int VALUE_X      = 170;   // gdzie zaczynaja sie wartosci
constexpr int VALUE_W      = 139;
constexpr int VALUE_H      = 22;
constexpr int FOOTER_Y     = 218;

enum Row { ROW_TEMP, ROW_HUM, ROW_PRESS, ROW_LIGHT, ROW_DIST };

// Zapamietany tekst kazdego pola – przerysowujemy tylko po zmianie
static char lastText[ROW_COUNT][16] = {};
static char lastFooter[32] = {};
static uint32_t lastDisplayMs = 0;

// ============================================================
//  Rysowanie stalego ukladu (tylko raz na starcie)
// ============================================================

static void drawLayout() {
  tft.fillScreen(COLOR_BG);

  tft.setTextColor(COLOR_TEXT);
  tft.setTextSize(2);
  tft.setCursor(16, 14);
  tft.print("SMART DESK");

  // Bialy panel
  tft.fillRoundRect(8, 44, 304, 162, 12, COLOR_PANEL);

  const char* labels[ROW_COUNT] = {
    "Temp.", "Wilgotn.", "Cisnienie", "Swiatlo", "Odleglosc"
  };

  for (int i = 0; i < ROW_COUNT; i++) {
    int y = ROW_Y0 + i * ROW_STEP;
    tft.setCursor(16, y);
    tft.setTextColor(COLOR_TEXT);
    tft.print(labels[i]);

    if (i < ROW_COUNT - 1) {
      tft.drawFastHLine(16, y + 23, 288, COLOR_LINE);
    }
  }
}

// ============================================================
//  Aktualizacja pojedynczego pola
// ============================================================

static void drawField(int row, const char* text, uint16_t color) {
  // Nic sie nie zmienilo – nie rysujemy (brak migotania)
  if (strcmp(lastText[row], text) == 0) return;
  strncpy(lastText[row], text, sizeof(lastText[row]) - 1);

  int y = ROW_Y0 + row * ROW_STEP;
  tft.fillRect(VALUE_X, y - 2, VALUE_W, VALUE_H, COLOR_PANEL);
  tft.setTextSize(2);
  tft.setTextColor(color);
  tft.setCursor(VALUE_X, y);
  tft.print(text);
}

static void drawValue(int row, float value, int decimals, const char* unit) {
  char buf[16];
  snprintf(buf, sizeof(buf), "%.*f%s", decimals, value, unit);
  drawField(row, buf, COLOR_VALUE);
}

static void drawError(int row, const char* message) {
  drawField(row, message, COLOR_ERROR);
}

static void drawFooter() {
  uint32_t s = millis() / 1000;
  char buf[32];
  snprintf(buf, sizeof(buf), "czas pracy %02lu:%02lu:%02lu",
           (unsigned long)(s / 3600),
           (unsigned long)((s / 60) % 60),
           (unsigned long)(s % 60));

  if (strcmp(lastFooter, buf) == 0) return;
  strncpy(lastFooter, buf, sizeof(lastFooter) - 1);

  tft.fillRect(16, FOOTER_Y, 200, 10, COLOR_BG);
  tft.setTextSize(1);
  tft.setTextColor(COLOR_MUTED);
  tft.setCursor(16, FOOTER_Y);
  tft.print(buf);
}

// ============================================================
//  Publiczne funkcje
// ============================================================

void displayBegin() {
  tft.init(240, 320);
  tft.setRotation(1);
  tft.setTextWrap(false);
  drawLayout();
}

void displayUpdate(const SensorData& d) {
  uint32_t now = millis();
  if (now - lastDisplayMs < INTERVAL_DISPLAY_MS) return;
  lastDisplayMs = now;

  if (d.envOk) {
    drawValue(ROW_TEMP,  d.temperatureC, 1, " C");
    drawValue(ROW_HUM,   d.humidity,     1, " %");
    drawValue(ROW_PRESS, d.pressureHpa,  1, " hPa");
  } else {
    drawError(ROW_TEMP,  "BRAK");
    drawError(ROW_HUM,   "BRAK");
    drawError(ROW_PRESS, "BRAK");
  }

  if (d.lightOk) drawValue(ROW_LIGHT, d.lux, 0, " lx");
  else           drawError(ROW_LIGHT, "BRAK");

  if (!d.distanceReady)   drawError(ROW_DIST, "BRAK");
  else if (d.distanceOk)  drawValue(ROW_DIST, d.distanceMm / 10.0f, 1, " cm");
  else                    drawError(ROW_DIST, "POZA ZAS.");

  drawFooter();
}
