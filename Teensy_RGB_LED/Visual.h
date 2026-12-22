// Small helpers for the LED visuals of the Synth and the Drums.
#ifndef VISUAL_H
#define VISUAL_H

#include <stdint.h>
#include "Color.h"

// A level 0..255 (a pot scale value) as a PWM brightness: gamma corrected, with a
// floor so that a quiet setting still shows a dim light and never looks broken.
inline uint8_t ledLevel(uint8_t level)
{
  return (uint8_t)(8 + (uint16_t)gamma8(level) * 247 / 255);
}

// A triangle wave 0..255..0 with the given period, from the clock.
inline uint8_t triangleWave(unsigned long now, unsigned long period)
{
  unsigned long half = period / 2;
  unsigned long ph = now % period;
  unsigned long v = ph < half ? ph : period - ph;
  return (uint8_t)(v * 255 / half);
}

#endif
