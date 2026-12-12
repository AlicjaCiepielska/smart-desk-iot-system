// ============================================================
//  display.cpp – ekran ST7789 (320x240, poziomo)
//  Uklad "Polaczenie 3": duzy zegar, data, pasek pomiarow,
//  stworek w lewym dolnym rogu. Wersja dzienna (jasna)
//  i nocna (ciemna) przelaczane czujnikiem swiatla.
// ============================================================
#include "display.h"
#include "config.h"
#include "creature.h"
#include "clock.h"

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

static Adafruit_ST7789 tft(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

// ---------- Motywy ----------
struct Theme {
  uint16_t frame, inner, text, muted, line;
  uint16_t iconTemp, iconHum, iconPress, iconLight, iconDist;
  const char* name;
};

static const Theme DAY = {
  rgb565(0xFF, 0xD7, 0xE8), rgb565(0xFF, 0xF6, 0xFA), rgb565(0x50, 0x30, 0x46),
  rgb565(0x7A, 0x5A, 0x70), rgb565(0xF4, 0xB9, 0xCF),
  rgb565(0xFF, 0x6F, 0x91), rgb565(0x4F, 0xA8, 0xE8), rgb565(0x7A, 0x5A, 0x70),
  rgb565(0xE8, 0xA8, 0x00), rgb565(0x3F, 0xAF, 0x85),
  "DZIEN"
};

static const Theme NIGHT = {
  rgb565(0xFF, 0xD7, 0xE8), rgb565(0x1D, 0x15, 0x20), rgb565(0xFF, 0xE6, 0xEF),
  rgb565(0xC9, 0xAF, 0xC4), rgb565(0x4A, 0x35, 0x50),
  rgb565(0xFF, 0x6F, 0x91), rgb565(0x7F, 0xC8, 0xFF), rgb565(0xC9, 0xAF, 0xC4),
  rgb565(0xFF, 0xD8, 0x6B), rgb565(0x8F, 0xD9, 0xB6),
  "NOC"
};

// ---------- Uklad (piksele ekranu 320x240) ----------
constexpr int INNER_X = 7, INNER_Y = 7, INNER_W = 306, INNER_H = 226, INNER_R = 13;
constexpr int TIME_SIZE = 7, TIME_Y = 57;           // czcionka 6x8 * 7 = 42x56 na znak
constexpr int DATE_SIZE = 2, DATE_Y = 125;
constexpr int LINE_Y = 172;
constexpr int CREATURE_X = 14, CREATURE_Y = 179, CREATURE_SCALE = 3;
constexpr int STATS_X0 = 66, STATS_X1 = 314;        // obszar 5 kolumn pomiarow
constexpr int ICON_Y = 180, VALUE_Y = 197, LABEL_Y = 216;
constexpr int STAT_COUNT = 5;

// ---------- Ikonki 7x7 (te same co na makiecie) ----------
static const char* const ICON_THERM[7] = {"..#....", ".#.#...", ".#.#...", ".#.#...", "#####..", "#####..", ".###..."};
static const char* const ICON_DROP[7]  = {"...#...", "..###..", ".#####.", ".#####.", "#######", ".#####.", "..###.."};
static const char* const ICON_GAUGE[7] = {".#####.", "#.....#", "#..#..#", "#...#.#", "#.....#", ".#####.", "......."};
static const char* const ICON_BULB[7]  = {"..###..", ".#####.", ".#####.", "..###..", "..###..", ".......", "..###.."};
static const char* const ICON_DIST[7]  = {".......", ".#...#.", "##...##", "#######", "##...##", ".#...#.", "......."};

static const char* const LABELS[STAT_COUNT] = {"TEMP C", "WILG %", "HPA", "LX", "CM"};

// Bez polskich znakow – wbudowana czcionka ich nie ma
static const char* const WEEKDAYS[7] = {"NIE", "PON", "WT", "SR", "CZW", "PT", "SOB"};
static const char* const MONTHS[12] = {"STYCZNIA", "LUTEGO", "MARCA", "KWIETNIA", "MAJA", "CZERWCA",
                                       "LIPCA", "SIERPNIA", "WRZESNIA", "PAZDZIERNIKA", "LISTOPADA", "GRUDNIA"};

// ---------- Stan ----------
static const Theme* theme = &DAY;
static bool night = false;
static uint32_t candidateSinceMs = 0;   // od kiedy swiatlo "chce" zmienic tryb
static uint32_t lastDisplayMs = 0;
static uint32_t lastBlinkMs = 0;
static bool blinking = false;
static Mood shownMood = Mood::Happy;

static char lastTime[8] = "";
static char lastDate[32] = "";
static char lastStat[STAT_COUNT][8] = {};

// ============================================================
//  Pomocnicze
// ============================================================

static int statCenterX(int i) {
  float w = (STATS_X1 - STATS_X0) / (float)STAT_COUNT;
  return STATS_X0 + (int)(w * i + w / 2);
}

static int textWidth(const char* s, int size) {
  return strlen(s) * 6 * size - size;   // ostatnia kolumna znaku jest pusta
}

static void drawIcon(const char* const* map, int x, int y, int scale, uint16_t color) {
  for (int r = 0; r < 7; r++)
    for (int c = 0; c < 7; c++)
      if (map[r][c] == '#') tft.fillRect(x + c * scale, y + r * scale, scale, scale, color);
}

// Tekst wysrodkowany w poziomie wokol cx; czysci stary tekst o szerokosci clearW
static void drawCentered(const char* s, int cx, int y, int size, uint16_t color, int clearW) {
  int h = 8 * size;
  tft.fillRect(cx - clearW / 2, y, clearW, h, theme->inner);
  tft.setTextSize(size);
  tft.setTextColor(color);
  tft.setCursor(cx - textWidth(s, size) / 2, y);
  tft.print(s);
}

// ============================================================
//  Rysowanie
// ============================================================

static void drawStatic() {
  tft.fillScreen(theme->frame);
  tft.fillRoundRect(INNER_X, INNER_Y, INNER_W, INNER_H, INNER_R, theme->inner);

  // Naglowek
  tft.setTextSize(1);
  tft.setTextColor(theme->muted);
  tft.setCursor(18, 16);
  tft.print("SMART DESK");
  tft.setCursor(INNER_X + INNER_W - 12 - textWidth(theme->name, 1), 16);
  tft.print(theme->name);

  // Linia nad pomiarami
  tft.drawFastHLine(18, LINE_Y, INNER_W - 22, theme->line);

  // Ikonki i podpisy pomiarow
  const char* const* icons[STAT_COUNT] = {ICON_THERM, ICON_DROP, ICON_GAUGE, ICON_BULB, ICON_DIST};
  uint16_t colors[STAT_COUNT] = {theme->iconTemp, theme->iconHum, theme->iconPress,
                                 theme->iconLight, theme->iconDist};
  for (int i = 0; i < STAT_COUNT; i++) {
    int cx = statCenterX(i);
    drawIcon(icons[i], cx - 7, ICON_Y, 2, colors[i]);
    drawCentered(LABELS[i], cx, LABEL_Y, 1, theme->muted, 46);
  }

  // Wyczysc pamiec pol, zeby wszystko sie przerysowalo
  lastTime[0] = lastDate[0] = 0;
  for (int i = 0; i < STAT_COUNT; i++) lastStat[i][0] = 0;
}

static void drawClock() {
  ClockTime t = clockNow();

  char buf[8];
  snprintf(buf, sizeof(buf), "%02d:%02d", t.hour, t.minute);
  if (strcmp(buf, lastTime) != 0) {
    strcpy(lastTime, buf);
    drawCentered(buf, 160, TIME_Y, TIME_SIZE, theme->text, 216);
  }

  char date[32];
  snprintf(date, sizeof(date), "%s, %d %s", WEEKDAYS[t.weekday], t.day, MONTHS[t.month - 1]);
  if (strcmp(date, lastDate) != 0) {
    strcpy(lastDate, date);
    drawCentered(date, 160, DATE_Y, DATE_SIZE, theme->muted, 290);
  }
}

static void drawStat(int i, const char* text) {
  if (strcmp(lastStat[i], text) == 0) return;
  strncpy(lastStat[i], text, sizeof(lastStat[i]) - 1);
  drawCentered(text, statCenterX(i), VALUE_Y, 2, theme->text, 48);
}

static void drawStats(const SensorData& d) {
  char buf[8];

  if (d.envOk) snprintf(buf, sizeof(buf), "%.1f", d.temperatureC); else strcpy(buf, "--");
  drawStat(0, buf);

  if (d.envOk) snprintf(buf, sizeof(buf), "%.0f", d.humidity); else strcpy(buf, "--");
  drawStat(1, buf);

  if (d.envOk) snprintf(buf, sizeof(buf), "%.0f", d.pressureHpa); else strcpy(buf, "--");
  drawStat(2, buf);

  if (d.lightOk) snprintf(buf, sizeof(buf), "%.0f", d.lux); else strcpy(buf, "--");
  drawStat(3, buf);

  if (d.distanceOk) snprintf(buf, sizeof(buf), "%.0f", d.distanceMm / 10.0f); else strcpy(buf, "--");
  drawStat(4, buf);
}

static void drawCreature(Mood mood, bool force) {
  if (!force && mood == shownMood) return;
  shownMood = mood;
  creatureDraw(tft, CREATURE_X, CREATURE_Y, CREATURE_SCALE, mood, theme->inner);
}

// ============================================================
//  Tryb dzien / noc
// ============================================================

static void updateDayNight(const SensorData& d, uint32_t now) {
  if (!d.lightOk) { candidateSinceMs = 0; return; }   // bez czujnika zostajemy w obecnym trybie

  bool wantNight = night ? (d.lux < LUX_DAY_ABOVE) : (d.lux < LUX_NIGHT_BELOW);
  if (wantNight == night) { candidateSinceMs = 0; return; }

  if (candidateSinceMs == 0) candidateSinceMs = now;
  if (now - candidateSinceMs < NIGHT_SWITCH_MS) return;

  // Zmiana trybu – przerysowujemy caly ekran
  night = wantNight;
  theme = night ? &NIGHT : &DAY;
  candidateSinceMs = 0;
  Serial.println(night ? "Ekran: tryb NOCNY" : "Ekran: tryb DZIENNY");
  drawStatic();
  drawCreature(night ? Mood::Sleepy : Mood::Happy, true);
}

// ============================================================
//  Publiczne funkcje
// ============================================================

void displayBegin() {
  tft.init(240, 320);
  tft.setRotation(1);
  tft.setTextWrap(false);
  drawStatic();
  drawCreature(Mood::Happy, true);
}

void displayUpdate(const SensorData& d) {
  uint32_t now = millis();

  // Mruganie: krotko co BLINK_EVERY_MS, tylko w dzien
  if (!night) {
    if (!blinking && now - lastBlinkMs >= BLINK_EVERY_MS) {
      blinking = true;
      lastBlinkMs = now;
      drawCreature(Mood::Blink, false);
    } else if (blinking && now - lastBlinkMs >= BLINK_LEN_MS) {
      blinking = false;
      drawCreature(Mood::Happy, false);
    }
  }

  if (now - lastDisplayMs < INTERVAL_DISPLAY_MS) return;
  lastDisplayMs = now;

  updateDayNight(d, now);
  drawClock();
  drawStats(d);
}
