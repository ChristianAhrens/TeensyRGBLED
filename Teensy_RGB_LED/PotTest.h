// Pot test mode, compiled into the sketch only with POT_TEST defined in Config.h.
// The six LED channels show the raw pot reading as a bar graph, and the raw
// value with its minimum and maximum is printed on USB Serial. The pure parts
// are here so that they can be tested on the host.
#ifndef POT_TEST_H
#define POT_TEST_H

#include <stdint.h>

// Brightness 0..255 of LED channel 0..5 for a raw reading 0..1023: the six
// channels fill up one after the other, the one at the front fades in.
uint8_t potMeterLevel(uint16_t raw, uint8_t channel);

// Smallest and largest raw reading since the last reset.
struct PotStats {
  PotStats() { reset(); }
  void reset() { min = 1023; max = 0; count = 0; }
  void add(uint16_t raw)
  {
    if (raw > 1023) raw = 1023;
    if (raw < min) min = raw;
    if (raw > max) max = raw;
    count++;
  }
  uint16_t min;
  uint16_t max;
  uint16_t count;
};

#endif
