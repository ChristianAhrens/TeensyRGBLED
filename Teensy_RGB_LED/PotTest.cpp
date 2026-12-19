#include "PotTest.h"

uint8_t potMeterLevel(uint16_t raw, uint8_t channel)
{
  if (raw > 1023) raw = 1023;
  // Position in 1/256 of a channel: 0 at raw 0, 6 * 256 at raw 1023.
  uint32_t pos = ((uint32_t)raw * 6 * 256 + 511) / 1023;
  uint32_t start = (uint32_t)channel * 256;
  if (pos <= start) return 0;
  if (pos >= start + 256) return 255;
  return (uint8_t)(pos - start);
}
