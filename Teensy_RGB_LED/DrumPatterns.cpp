#include "DrumPatterns.h"
#include "Config.h"
#include "Compat.h"

// Four patterns that differ in tempo, density and which drums play, so they can
// be told apart by ear and by the LEDs. Bit i = step i. All values are untuned.
struct DrumPattern {
  uint16_t stepMs;
  uint16_t mask[kDrumCount];     // kick, snare, hat, tom
  uint16_t hue;
};

static const DrumPattern kPatterns[cfg::kDrumPatterns] PROGMEM = {
  // 0 house: 125 BPM, four on the floor, a clap on 2 and 4, hats on the off-beats
  { 120, { 0x1111, 0x1010, 0x4444, 0x0000 }, 1000 },
  // 1 rock: 100 BPM, kick on 1, 3 and the "and" of 3, snare on 2 and 4, steady eighth hats
  { 150, { 0x0501, 0x1010, 0x5555, 0x0000 }, 560 },
  // 2 breakbeat: 88 BPM, a broken kick, a snare with a ghost note, busy hats, a tom fill
  { 170, { 0x0409, 0x9010, 0xFFFF, 0x2000 }, 1300 },
  // 3 slow: 65 BPM, sparse and spacious, one snare, light hats, one tom at the end
  { 230, { 0x0041, 0x0100, 0x2222, 0x8000 }, 300 },
  // 4 tribal: 150 BPM, toms carry the groove, no hat, a sparse kick and snare
  { 100, { 0x0101, 0x4040, 0x0000, 0x2A2A }, 780 },
};

static uint8_t clampPattern(uint8_t p) { return p < cfg::kDrumPatterns ? p : (uint8_t)(cfg::kDrumPatterns - 1); }

unsigned long drumStepMs(uint8_t pattern)
{
  return pgm_read_word(&kPatterns[clampPattern(pattern)].stepMs);
}

uint16_t drumMask(uint8_t pattern, uint8_t drum)
{
  if (drum >= kDrumCount) return 0;
  return pgm_read_word(&kPatterns[clampPattern(pattern)].mask[drum]);
}

uint16_t drumHue(uint8_t pattern)
{
  return pgm_read_word(&kPatterns[clampPattern(pattern)].hue);
}

#ifndef ARDUINO
const char *drumPatternName(uint8_t pattern)
{
  static const char *const names[cfg::kDrumPatterns] = { "house", "rock", "breakbeat", "slow", "tribal" };
  return names[clampPattern(pattern)];
}
#endif
