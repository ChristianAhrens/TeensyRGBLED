#include "Color.h"
#include "Compat.h"
#include "Config.h"

// Gamma 2.2: round(255 * (i / 255) ^ 2.2). Note that the lowest values map to
// 0, so features that need a visible dim floor must add their own minimum.
static const uint8_t kGamma[256] PROGMEM = {
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2,
  3, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6,
  6, 7, 7, 7, 8, 8, 8, 9, 9, 9, 10, 10, 11, 11, 11, 12,
  12, 13, 13, 13, 14, 14, 15, 15, 16, 16, 17, 17, 18, 18, 19, 19,
  20, 20, 21, 22, 22, 23, 23, 24, 25, 25, 26, 26, 27, 28, 28, 29,
  30, 30, 31, 32, 33, 33, 34, 35, 35, 36, 37, 38, 39, 39, 40, 41,
  42, 43, 43, 44, 45, 46, 47, 48, 49, 49, 50, 51, 52, 53, 54, 55,
  56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71,
  73, 74, 75, 76, 77, 78, 79, 81, 82, 83, 84, 85, 87, 88, 89, 90,
  91, 93, 94, 95, 97, 98, 99, 100, 102, 103, 105, 106, 107, 109, 110, 111,
  113, 114, 116, 117, 119, 120, 121, 123, 124, 126, 127, 129, 130, 132, 133, 135,
  137, 138, 140, 141, 143, 145, 146, 148, 149, 151, 153, 154, 156, 158, 159, 161,
  163, 165, 166, 168, 170, 172, 173, 175, 177, 179, 181, 182, 184, 186, 188, 190,
  192, 194, 196, 197, 199, 201, 203, 205, 207, 209, 211, 213, 215, 217, 219, 221,
  223, 225, 227, 229, 231, 234, 236, 238, 240, 242, 244, 246, 248, 251, 253, 255,
};

uint8_t gamma8(uint8_t v)
{
  return pgm_read_byte(&kGamma[v]);
}

void hueToRgb(uint16_t hue, uint8_t &r, uint8_t &g, uint8_t &b)
{
  hue = hue % kHueSteps;
  uint8_t seg = (uint8_t)(hue >> 8);
  uint8_t f = (uint8_t)(hue & 0xFF);
  switch (seg) {
    case 0:  r = 255;     g = f;       b = 0;       break;  // red to yellow
    case 1:  r = 255 - f; g = 255;     b = 0;       break;  // yellow to green
    case 2:  r = 0;       g = 255;     b = f;       break;  // green to cyan
    case 3:  r = 0;       g = 255 - f; b = 255;     break;  // cyan to blue
    case 4:  r = f;       g = 0;       b = 255;     break;  // blue to magenta
    default: r = 255;     g = 0;       b = 255 - f; break;  // magenta to red
  }
}

void ledBalance(uint8_t &r, uint8_t &g, uint8_t &b)
{
  (void)r;
  g = (uint8_t)((g * (uint16_t)cfg::kLedGreenPct + 50) / 100);
  b = (uint8_t)((b * (uint16_t)cfg::kLedBluePct + 50) / 100);
}

void ledColour(uint16_t hue, uint8_t level, uint8_t &r, uint8_t &g, uint8_t &b)
{
  hueToRgb(hue, r, g, b);
  ledBalance(r, g, b);
  r = (uint8_t)((r * (uint16_t)level + 127) / 255);
  g = (uint8_t)((g * (uint16_t)level + 127) / 255);
  b = (uint8_t)((b * (uint16_t)level + 127) / 255);
}
