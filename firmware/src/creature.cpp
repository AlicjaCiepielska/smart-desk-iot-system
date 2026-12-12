// ============================================================
//  creature.cpp – sprite'y stworka Mochi
//  Kazdy znak = jeden piksel:
//    . przezroczysty  o kontur   p cialo    l blysk
//    k oczy/buzia     r rumience  b opaska   z "zzz"
// ============================================================
#include "creature.h"
#include "config.h"

const char* const MOCHI_HAPPY[16] = {
  "................",
  "....oooooooo....",
  "..oollppppppoo..",
  ".olllpppppppppo.",
  ".ollppppppppppo.",
  "olpppppppppppppo",
  "oppppppppppppppo",
  "opppkppppppkpppo",
  "opppkppppppkpppo",
  "oprrppkppkpprrpo",
  "oppppppkkppppppo",
  ".oppppppppppppo.",
  "..oppppppppppo..",
  "...oooooooooo...",
  "................",
  "................",
};
const char* const MOCHI_BLINK[16] = {
  "................",
  "....oooooooo....",
  "..oollppppppoo..",
  ".olllpppppppppo.",
  ".ollppppppppppo.",
  "olpppppppppppppo",
  "oppppppppppppppo",
  "oppppppppppppppo",
  "oppkkppppppkkppo",
  "oprrppkppkpprrpo",
  "oppppppkkppppppo",
  ".oppppppppppppo.",
  "..oppppppppppo..",
  "...oooooooooo...",
  "................",
  "................",
};
const char* const MOCHI_SLEEPY[16] = {
  ".............zzz",
  "....oooooooo..z.",
  "..oollppppppozzz",
  ".olllpppppppppo.",
  ".ollppppppppppo.",
  "olpppppppppppppo",
  "oppppppppppppppo",
  "oppppppppppppppo",
  "oppkkppppppkkppo",
  "oprrpppppppprrpo",
  "oppppppkkppppppo",
  ".oppppppppppppo.",
  "..oppppppppppo..",
  "...oooooooooo...",
  "................",
  "................",
};
const char* const MOCHI_FOCUS[16] = {
  "................",
  "....oooooooo....",
  "..oollppppppoo..",
  ".olllpppppppppob",
  ".obbbbbbbbbbbbb.",
  "olpppppppppppppb",
  "oppkkppppppkkppo",
  "opppkppppppkpppo",
  "opppkppppppkpppo",
  "oppppppppppppppo",
  "oppppppkkppppppo",
  ".oppppppppppppo.",
  "..oppppppppppo..",
  "...oooooooooo...",
  "................",
  "................",
};

static uint16_t pixelColor(char c) {
  switch (c) {
    case 'o': return rgb565(0x5A, 0x30, 0x50);
    case 'p': return rgb565(0xFF, 0xB3, 0xCF);
    case 'l': return rgb565(0xFF, 0xE6, 0xEF);
    case 'k': return rgb565(0x3A, 0x22, 0x36);
    case 'r': return rgb565(0xFF, 0x7A, 0xA8);
    case 'b': return rgb565(0xE8, 0x47, 0x6F);
    case 'z': return rgb565(0xB0, 0x8F, 0xC0);
    case 'w': return rgb565(0xFF, 0xFF, 0xFF);
    default:  return 0;
  }
}

void creatureDraw(Adafruit_GFX& gfx, int x, int y, int scale, Mood mood, uint16_t bg) {
  const char* const* rows = MOCHI_HAPPY;
  switch (mood) {
    case Mood::Blink:  rows = MOCHI_BLINK;  break;
    case Mood::Sleepy: rows = MOCHI_SLEEPY; break;
    case Mood::Focus:  rows = MOCHI_FOCUS;  break;
    default: break;
  }

  for (int r = 0; r < 16; r++) {
    // Kolejne piksele tego samego koloru rysujemy jednym prostokatem
    int c = 0;
    while (c < 16) {
      char ch = rows[r][c];
      int end = c;
      while (end < 16 && rows[r][end] == ch) end++;
      uint16_t color = (ch == '.') ? bg : pixelColor(ch);
      gfx.fillRect(x + c * scale, y + r * scale, (end - c) * scale, scale, color);
      c = end;
    }
  }
}
