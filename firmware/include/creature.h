// ============================================================
//  creature.h – stworek (pixel art 16x16)
// ============================================================
#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>

enum class Mood { Happy, Blink, Sleepy, Focus };

// Rysuje stworka w (x, y), kazdy piksel jako kwadrat scale x scale.
// bg = kolor tla pod przezroczystymi pikselami.
void creatureDraw(Adafruit_GFX& gfx, int x, int y, int scale, Mood mood, uint16_t bg);
