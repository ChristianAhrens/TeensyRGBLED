// Colour helpers: gamma correction and the hue wheel.
#ifndef COLOR_H
#define COLOR_H

#include <stdint.h>

static const uint16_t kHueSteps = 1536;   // six segments of 256 steps

uint8_t gamma8(uint8_t v);                // 0..255 -> 0..255, gamma 2.2

// Full-saturation hue wheel: red, yellow, green, cyan, blue, magenta, back to red.
// hue is taken modulo kHueSteps (about 30 degrees = 128).
void hueToRgb(uint16_t hue, uint8_t &r, uint8_t &g, uint8_t &b);

#endif
