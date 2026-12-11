#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>

#include <Adafruit_BME280.h>
#include <Adafruit_VL53L0X.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

// ======================================
// 1. KONFIGURACJA
// ======================================

// I2C - czujniki
#define I2C_SDA 21
#define I2C_SCL 22

// SPI - wyswietlacz
#define TFT_CS  27
#define TFT_DC  26
#define TFT_RST 25

// Adresy czujnikow
#define BH1750_ADDR 0x23
#define BME280_ADDR 0x76
#define VL53L0X_ADDR 0x29

// XSHUT czujnika odleglosci podlaczony do GPIO 4
// (jesli XSHUT idzie do 3V3 lub jest niepodlaczony, nic sie nie stanie)
#define XSHUT_PIN 4

// ======================================
// 2. OBIEKTY I ZMIENNE
// ======================================

Adafruit_BME280 bme;
Adafruit_VL53L0X lox;

Adafruit_ST7789 tft(
    TFT_CS, TFT_DC, TFT_RST
);

bool bmeReady = false;
bool bhReady = false;
bool loxReady = false;

// ======================================
// 3. SKANOWANIE MAGISTRALI I2C
// ======================================

bool checkAddress(uint8_t address) {
    Wire.beginTransmission(address);
    return Wire.endTransmission() == 0;
}

void scanI2C() {
    Serial.println();
    Serial.println("=== SKAN I2C ===");

    int found = 0;

    for (int address = 1; address < 127; address++) {
        if (checkAddress(address)) {

            Serial.print("Znaleziono: 0x");

            if (address < 16) {
                Serial.print("0");
            }

            Serial.println(address, HEX);
            found++;
        }
    }

    if (found == 0) {
        Serial.println("BRAK URZADZEN I2C!");
    }

    Serial.println("================");
    Serial.println();
}

// ======================================
// 4. RYSOWANIE INTERFEJSU
// ======================================

void drawInterface() {
    uint16_t pink = tft.color565(255, 215, 232);
    uint16_t dark = tft.color565(80, 48, 70);

    tft.fillScreen(pink);

    tft.setTextColor(dark);
    tft.setTextSize(2);
    tft.setCursor(16, 14);
    tft.print("SMART DESK");

    // Bialy panel
    tft.fillRoundRect(
        8, 44, 304, 162, 12, ST77XX_WHITE
    );

    const char* labels[] = {
        "Temp.",
        "Wilgotn.",
        "Cisnienie",
        "Swiatlo",
        "Odleglosc"
    };

    for (int i = 0; i < 5; i++) {
        int y = 55 + i * 29;

        tft.setCursor(16, y);
        tft.setTextSize(2);
        tft.setTextColor(dark);
        tft.print(labels[i]);

        if (i < 4) {
            tft.drawFastHLine(
                16, y + 23, 288,
                tft.color565(240, 230, 235)
            );
        }
    }

    tft.setTextSize(1);
    tft.setCursor(16, 218);
    tft.print("ESP32 | I2C + SPI");
}

// ======================================
// 5. WYSWIETLANIE WARTOSCI
// ======================================

void showValue(int row, float value,
               int decimals, const char* unit) {

    int y = 55 + row * 29;

    tft.fillRect(
        170, y - 2, 139, 22, ST77XX_WHITE
    );

    tft.setTextSize(2);
    tft.setTextColor(ST77XX_BLACK);
    tft.setCursor(170, y);

    tft.print(value, decimals);
    tft.print(unit);
}

void showError(int row, const char* message) {
    int y = 55 + row * 29;

    tft.fillRect(
        170, y - 2, 139, 22, ST77XX_WHITE
    );

    tft.setTextSize(2);
    tft.setTextColor(ST77XX_RED);
    tft.setCursor(170, y);
    tft.print(message);
}

// ======================================
// 6. SETUP
// ======================================

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("SMART DESK - START");

    // Uruchomienie ekranu
    tft.init(240, 320);
    tft.setRotation(1);
    tft.setTextWrap(false);

    drawInterface();

    // Uruchomienie I2C
    Wire.begin(I2C_SDA, I2C_SCL);
    Wire.setClock(100000);   // 100 kHz - standard dla VL53L0X

    // Wykrywanie wszystkich urzadzen
    scanI2C();

    // BME280
    if (checkAddress(BME280_ADDR)) {
        bmeReady = bme.begin(BME280_ADDR, &Wire);
    }

    Serial.println(
        bmeReady ? "BME280: OK" : "BME280: BLAD"
    );

    // BH1750
    if (checkAddress(BH1750_ADDR)) {
        Wire.beginTransmission(BH1750_ADDR);
        Wire.write(0x10);

        bhReady = (Wire.endTransmission() == 0);
    }

    Serial.println(
        bhReady ? "BH1750: OK" : "BH1750: BLAD"
    );
    delay(500);
    // VL53L0X
    if (checkAddress(VL53L0X_ADDR)) {
        Serial.println("VL53L0X wykryty pod 0x29");

        // Reset czujnika przez XSHUT przed inicjalizacja
        pinMode(XSHUT_PIN, OUTPUT);
        digitalWrite(XSHUT_PIN, LOW);
        delay(20);
        digitalWrite(XSHUT_PIN, HIGH);
        delay(20);

        // Tryb dalekiego zasiegu (LONG_RANGE)
        loxReady = lox.begin(
            VL53L0X_ADDR, true, &Wire,
            Adafruit_VL53L0X::VL53L0X_SENSE_LONG_RANGE
        );
    } else {
        Serial.println("BRAK odpowiedzi z 0x29!");
    }

    Serial.println(
        loxReady ? "VL53L0X: OK" : "VL53L0X: BLAD"
    );

    Serial.println("================");
    Serial.println("Koniec inicjalizacji");

    delay(200);
}

// ======================================
// 7. LOOP - ODCZYTY POMIAROW
// ======================================

void loop() {

    // BME280
    if (bmeReady) {
        float temp = bme.readTemperature();
        float hum = bme.readHumidity();
        float press = bme.readPressure() / 100.0f;

        showValue(0, temp, 1, " C");
        showValue(1, hum, 1, " %");
        showValue(2, press, 1, " hPa");

        Serial.print("Temperatura: ");
        Serial.println(temp);

        Serial.print("Wilgotnosc: ");
        Serial.println(hum);

        Serial.print("Cisnienie: ");
        Serial.println(press);
    } else {
        showError(0, "BRAK");
        showError(1, "BRAK");
        showError(2, "BRAK");
    }

    // BH1750
    if (bhReady) {
        int received = Wire.requestFrom(
            BH1750_ADDR, (uint8_t)2
        );

        if (received == 2) {
            uint16_t raw =
                (Wire.read() << 8) | Wire.read();

            float lux = raw / 1.2f;

            showValue(3, lux, 1, " lx");

            Serial.print("Swiatlo: ");
            Serial.println(lux);
        } else {
            showError(3, "BLAD");
        }
    } else {
        showError(3, "BRAK");
    }

    // VL53L0X
    if (loxReady) {
        VL53L0X_RangingMeasurementData_t measure;

        lox.rangingTest(&measure, false);

        if (measure.RangeStatus == 0) {
            float distance = measure.RangeMilliMeter;

            showValue(4, distance, 0, " mm");

            Serial.print("Odleglosc: ");
            Serial.print(distance);
            Serial.println(" mm");
        } else {
            showError(4, "POZA ZAS.");
            Serial.print("VL53L0X RangeStatus: ");
            Serial.println(measure.RangeStatus);
        }
    } else {
        showError(4, "BRAK");
    }

    Serial.println("--------------------");

    delay(1000);
}
