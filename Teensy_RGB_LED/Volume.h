// The pot as a loudness knob: a squared curve, so the lower half is not nearly as
// loud as the upper half, from a minimum gain (never silent) up to 255.
#ifndef VOLUME_H
#define VOLUME_H

#include <stdint.h>
#include "Config.h"

inline uint8_t volumeGain(uint16_t pot)          // pot 0..1023 -> gain kVolumeMinGain..255
{
  uint16_t lvl = (uint16_t)(pot >> 2);           // 0..255
  uint16_t sq = (uint16_t)((uint32_t)lvl * lvl / 255);   // 0..255
  return (uint8_t)(cfg::kVolumeMinGain + (uint32_t)sq * (255 - cfg::kVolumeMinGain) / 255);
}

#endif
