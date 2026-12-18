#include "RhythmPatterns.h"
#include "Config.h"
#include "Compat.h"

// Presets from sparse to busy, see docs/design.md. Zone 0 is silent.
static const uint16_t kBankA[cfg::kRhythmZones] PROGMEM = {   // low thump
  0x0000, 0x0001, 0x0101, 0x1111, 0x1449, 0x4545, 0x4D4D, 0xB5AD,
};
static const uint16_t kBankB[cfg::kRhythmZones] PROGMEM = {   // high tick
  0x0000, 0x1010, 0x4444, 0x5555, 0x555D, 0x7575, 0x76ED, 0xFFFF,
};

uint16_t rhythmPattern(uint8_t bank, uint8_t zone)
{
  if (zone >= cfg::kRhythmZones) zone = cfg::kRhythmZones - 1;
  return pgm_read_word(bank == 0 ? &kBankA[zone] : &kBankB[zone]);
}

uint8_t rhythmGain(uint8_t level)
{
  // Squared, so the lower half of the pot is not almost the same as loud.
  return (uint8_t)(((uint16_t)level * level) / 255);
}
