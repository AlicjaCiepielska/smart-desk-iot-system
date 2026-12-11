// ============================================================
//  sensors.cpp – odczyt czujnikow bez blokowania programu
// ============================================================
#include "sensors.h"
#include "config.h"

#include <Wire.h>
#include <Adafruit_BME280.h>
#include <Adafruit_VL53L0X.h>

// ---------- Obiekty i stan ----------
static Adafruit_BME280 bme;
static Adafruit_VL53L0X lox;
static SensorData data;

static bool bmeReady = false;
static bool bhReady  = false;

// "Zegary" poszczegolnych zadan
static uint32_t lastEnvMs = 0;
static uint32_t lastDistanceMs = 0;
static uint32_t lastRetryMs = 0;
static uint32_t lastValidDistanceMs = 0;

// Liczniki bledow z rzedu – po kilku uznajemy czujnik za odlaczony
static uint8_t bmeFailStreak = 0;
static uint8_t bhFailStreak = 0;
static uint8_t loxFailStreak = 0;
constexpr uint8_t MAX_FAIL_STREAK = 3;

// Bufor do usredniania odleglosci
static uint16_t distanceBuf[DISTANCE_AVG_COUNT];
static uint8_t  distanceCount = 0;   // ile pomiarow jest w buforze
static uint8_t  distanceIndex = 0;   // gdzie wpisac nastepny

// ============================================================
//  Pomocnicze
// ============================================================

static bool checkAddress(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

void sensorsScanI2C() {
  Serial.println("\n=== SKAN I2C ===");
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    if (checkAddress(addr)) {
      Serial.printf("Znaleziono: 0x%02X\n", addr);
      found++;
    }
  }
  if (found == 0) Serial.println("BRAK URZADZEN I2C!");
  Serial.println("================\n");
}

// ============================================================
//  Inicjalizacja poszczegolnych czujnikow
// ============================================================

static bool initBme() {
  if (!checkAddress(ADDR_BME280)) return false;
  return bme.begin(ADDR_BME280, &Wire);
}

static bool initBh() {
  if (!checkAddress(ADDR_BH1750)) return false;
  // 0x10 = tryb ciagly, wysoka rozdzielczosc (1 lx)
  Wire.beginTransmission(ADDR_BH1750);
  Wire.write(0x10);
  return Wire.endTransmission() == 0;
}

static bool initLox() {
  // Reset czujnika przez XSHUT
  pinMode(PIN_LOX_XSHUT, OUTPUT);
  digitalWrite(PIN_LOX_XSHUT, LOW);
  delay(20);
  digitalWrite(PIN_LOX_XSHUT, HIGH);
  delay(20);

  if (!checkAddress(ADDR_VL53L0X)) return false;

  return lox.begin(ADDR_VL53L0X, false, &Wire,
                   Adafruit_VL53L0X::VL53L0X_SENSE_LONG_RANGE);
}

static void clearDistanceBuffer() {
  distanceCount = 0;
  distanceIndex = 0;
}

void sensorsBegin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(I2C_CLOCK_HZ);

  sensorsScanI2C();

  bmeReady = initBme();
  Serial.println(bmeReady ? "BME280: OK" : "BME280: BLAD");

  bhReady = initBh();
  Serial.println(bhReady ? "BH1750: OK" : "BH1750: BLAD");

  data.distanceReady = initLox();
  Serial.println(data.distanceReady ? "VL53L0X: OK (long range)" : "VL53L0X: BLAD");

  Serial.println("================\n");
}

// ============================================================
//  Odczyty
// ============================================================

static void readEnvironment() {
  // --- BME280 ---
  if (bmeReady) {
    float t = bme.readTemperature();
    float h = bme.readHumidity();
    float p = bme.readPressure() / 100.0f;

    if (!isnan(t) && !isnan(h) && !isnan(p)) {
      data.temperatureC = t;
      data.humidity = h;
      data.pressureHpa = p;
      data.envOk = true;
      bmeFailStreak = 0;
    } else if (++bmeFailStreak >= MAX_FAIL_STREAK) {
      bmeReady = false;          // sprobujemy pozniej od nowa
      data.envOk = false;
      Serial.println("BME280: utracono polaczenie");
    }
  } else {
    data.envOk = false;
  }

  // --- BH1750 ---
  if (bhReady) {
    if (Wire.requestFrom(ADDR_BH1750, (size_t)2) == 2) {
      uint16_t raw = (Wire.read() << 8) | Wire.read();
      data.lux = raw / 1.2f;
      data.lightOk = true;
      bhFailStreak = 0;
    } else if (++bhFailStreak >= MAX_FAIL_STREAK) {
      bhReady = false;
      data.lightOk = false;
      Serial.println("BH1750: utracono polaczenie");
    }
  } else {
    data.lightOk = false;
  }
}

static void readDistance(uint32_t now) {
  if (!data.distanceReady) {
    data.distanceOk = false;
    return;
  }

  VL53L0X_RangingMeasurementData_t m;
  VL53L0X_Error err = lox.rangingTest(&m, false);

  if (err != VL53L0X_ERROR_NONE) {
    // Blad komunikacji (a nie po prostu "nic nie widze")
    if (++loxFailStreak >= MAX_FAIL_STREAK) {
      data.distanceReady = false;
      data.distanceOk = false;
      clearDistanceBuffer();
      Serial.println("VL53L0X: utracono polaczenie");
    }
    return;
  }
  loxFailStreak = 0;
  data.rangeStatus = m.RangeStatus;

  if (m.RangeStatus == 0) {
    // Poprawny pomiar – dodaj do bufora
    distanceBuf[distanceIndex] = m.RangeMilliMeter;
    distanceIndex = (distanceIndex + 1) % DISTANCE_AVG_COUNT;
    if (distanceCount < DISTANCE_AVG_COUNT) distanceCount++;
    lastValidDistanceMs = now;
  }

  // Jesli dawno nie bylo poprawnego pomiaru – czyscimy bufor,
  // zeby nie pokazywac starej wartosci
  if (now - lastValidDistanceMs > DISTANCE_TIMEOUT_MS) {
    clearDistanceBuffer();
  }

  if (distanceCount > 0) {
    uint32_t sum = 0;
    for (uint8_t i = 0; i < distanceCount; i++) sum += distanceBuf[i];
    data.distanceMm = (float)sum / distanceCount;
    data.distanceOk = true;
  } else {
    data.distanceOk = false;
  }
}

// Co kilka sekund probujemy ponownie uruchomic czujniki, ktore nie dzialaja
static void retryFailedSensors() {
  if (!bmeReady) {
    bmeReady = initBme();
    if (bmeReady) { bmeFailStreak = 0; Serial.println("BME280: ponownie OK"); }
  }
  if (!bhReady) {
    bhReady = initBh();
    if (bhReady) { bhFailStreak = 0; Serial.println("BH1750: ponownie OK"); }
  }
  if (!data.distanceReady) {
    data.distanceReady = initLox();
    if (data.distanceReady) { loxFailStreak = 0; Serial.println("VL53L0X: ponownie OK"); }
  }
}

// ============================================================
//  Glowna funkcja – wywolywana w kazdym obiegu loop()
// ============================================================

void sensorsUpdate() {
  uint32_t now = millis();

  if (now - lastEnvMs >= INTERVAL_ENV_MS) {
    lastEnvMs = now;
    readEnvironment();
  }

  if (now - lastDistanceMs >= INTERVAL_DISTANCE_MS) {
    lastDistanceMs = now;
    readDistance(now);
  }

  if (now - lastRetryMs >= INTERVAL_RETRY_MS) {
    lastRetryMs = now;
    retryFailedSensors();
  }
}

const SensorData& sensorsGet() {
  return data;
}
