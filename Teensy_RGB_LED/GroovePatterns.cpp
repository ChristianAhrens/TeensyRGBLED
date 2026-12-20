#include "GroovePatterns.h"
#include "Config.h"
#include "Compat.h"

#define R kGrooveRest

// Instruments (sustained, see SynthSounds.cpp): 0 Pad, 1 Drone, 2 Organ, 3 Shimmer.
// Notes: 0 = C5 ... 9 = A6 (pentatonic). A note starts a chord tone that keeps
// sounding until the next note on the same line, so these are chord changes,
// not melodies. Line 0 is the upper tone (LED 1), line 1 the lower one (LED 2).
struct SynthPreset {
  uint8_t instrument[2];
  uint8_t note[2][16];
};

static const SynthPreset kSynthPresets[cfg::kGroovePresets] PROGMEM = {
  // 0 silent
  { { 0, 0 }, { { R, R, R, R, R, R, R, R, R, R, R, R, R, R, R, R },
                { R, R, R, R, R, R, R, R, R, R, R, R, R, R, R, R } } },
  // 1 dawn: two slow chords, A over C, then G over D
  { { 0, 1 }, { { 4, R, R, R, R, R, R, R, 3, R, R, R, R, R, R, R },
                { 0, R, R, R, R, R, R, R, 1, R, R, R, R, R, R, R } } },
  // 2 drift: four chords in a gentle circle
  { { 0, 2 }, { { 5, R, R, R, 4, R, R, R, 3, R, R, R, 4, R, R, R },
                { 2, R, R, R, 0, R, R, R, 1, R, R, R, 2, R, R, R } } },
  // 3 glass: a shimmering high tone over a drone, two chords
  { { 3, 1 }, { { 7, R, R, R, R, R, R, R, 6, R, R, R, R, R, R, R },
                { 3, R, R, R, R, R, R, R, 2, R, R, R, R, R, R, R } } },
  // 4 hall: organ chords rising and falling
  { { 2, 2 }, { { 3, R, R, R, 5, R, R, R, 4, R, R, R, 2, R, R, R },
                { 0, R, R, R, 0, R, R, R, 1, R, R, R, 0, R, R, R } } },
  // 5 stillness: one wide chord held through the whole loop
  { { 0, 1 }, { { 8, R, R, R, R, R, R, R, R, R, R, R, R, R, R, R },
                { 3, R, R, R, R, R, R, R, R, R, R, R, R, R, R, R } } },
  // 6 sinking: shimmer and pad stepping down
  { { 3, 0 }, { { 4, R, R, R, 3, R, R, R, 2, R, R, R, 1, R, R, R },
                { 1, R, R, R, R, R, R, R, 0, R, R, R, R, R, R, R } } },
  // 7 rising: the whole chord climbs, one step every four
  { { 0, 2 }, { { 2, R, R, R, 3, R, R, R, 4, R, R, R, 5, R, R, R },
                { 0, R, R, R, 0, R, R, R, 1, R, R, R, 2, R, R, R } } },
};

uint8_t grooveNote(uint8_t preset, uint8_t line, uint8_t step)
{
  if (preset >= cfg::kGroovePresets) preset = cfg::kGroovePresets - 1;
  return pgm_read_byte(&kSynthPresets[preset].note[line & 1][step & 15]);
}

uint8_t grooveInstrument(uint8_t preset, uint8_t line)
{
  if (preset >= cfg::kGroovePresets) preset = cfg::kGroovePresets - 1;
  return pgm_read_byte(&kSynthPresets[preset].instrument[line & 1]);
}

// Beats from sparse to busy. Bit i = step i.
static const uint16_t kKick[cfg::kGroovePresets] PROGMEM = {
  0x0000,   // 0 silent
  0x4001,   // 1 half time: steps 0, 14
  0x0501,   // 2 basic rock: 0, 8, 10
  0x1111,   // 3 four on the floor: 0, 4, 8, 12
  0x1111,   // 4 off-beat snare over the same kick
  0x0405,   // 5 breakbeat: 0, 2, 10
  0x0949,   // 6 syncopated: 0, 3, 6, 8, 11
  0x4949,   // 7 busy: 0, 3, 6, 8, 11, 14
};
static const uint16_t kSnare[cfg::kGroovePresets] PROGMEM = {
  0x0000,   // 0 silent
  0x0100,   // 1: step 8
  0x1010,   // 2: 4, 12
  0x1010,   // 3: 4, 12
  0x4444,   // 4: 2, 6, 10, 14
  0x2010,   // 5: 4, 13
  0x9010,   // 6: 4, 12, 15
  0x9090,   // 7: 4, 7, 12, 15
};

uint16_t grooveKick(uint8_t beat)
{
  if (beat >= cfg::kGroovePresets) beat = cfg::kGroovePresets - 1;
  return pgm_read_word(&kKick[beat]);
}

uint16_t grooveSnare(uint8_t beat)
{
  if (beat >= cfg::kGroovePresets) beat = cfg::kGroovePresets - 1;
  return pgm_read_word(&kSnare[beat]);
}
