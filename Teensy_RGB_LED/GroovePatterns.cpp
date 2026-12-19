#include "GroovePatterns.h"
#include "Config.h"
#include "Compat.h"

#define R kGrooveRest

// Instruments: 0 Beep, 1 Pluck, 2 Bell, 3 Pad. Notes: 0 = C5 ... 14 = A7 (pentatonic).
// Line 0 is the lead (LED 1), line 1 the lower line (LED 2).
struct SynthPreset {
  uint8_t instrument[2];
  uint8_t note[2][16];
};

static const SynthPreset kSynthPresets[cfg::kGroovePresets] PROGMEM = {
  // 0 silent
  { { 0, 0 }, { { R, R, R, R, R, R, R, R, R, R, R, R, R, R, R, R },
                { R, R, R, R, R, R, R, R, R, R, R, R, R, R, R, R } } },
  // 1 lullaby: slow bell tune over a soft pad
  { { 2, 3 }, { { 5, R, R, R, 7, R, R, R, 8, R, R, R, 7, R, R, R },
                { 0, R, R, R, R, R, R, R, 3, R, R, R, R, R, R, R } } },
  // 2 arpeggio: a plucked run up and down over a beeping bass
  { { 1, 0 }, { { 5, 7, 8, 10, 8, 7, 5, R, 3, 5, 7, 8, 7, 5, 3, R },
                { 0, R, R, R, 0, R, R, R, 3, R, R, R, 2, R, R, R } } },
  // 3 pulse: steady beeps on the off steps
  { { 0, 1 }, { { 8, R, 8, R, 7, R, 7, R, 5, R, 5, R, 7, R, 8, R },
                { 0, R, 0, R, 0, R, 0, R, 3, R, 3, R, 2, R, 2, R } } },
  // 4 chimes: two bells answering each other
  { { 2, 2 }, { { 10, R, R, 8, R, R, 7, R, 5, R, R, 7, R, R, 8, R },
                { 5, R, R, R, R, R, R, R, 3, R, R, R, R, R, R, R } } },
  // 5 scale: a plucked climb and fall over a pad
  { { 1, 3 }, { { 0, 1, 2, 3, 4, 5, 6, 7, 8, 7, 6, 5, 4, 3, 2, 1 },
                { 0, R, R, R, R, R, R, R, 4, R, R, R, R, R, R, R } } },
  // 6 bounce: beeps leaping up, a doubled bass
  { { 0, 0 }, { { 5, R, 7, R, 8, R, 10, R, 12, R, 10, R, 8, R, 7, R },
                { 0, 0, R, R, 2, 2, R, R, 3, 3, R, R, 2, 2, R, R } } },
  // 7 sparkle: high plucks over a slow bell
  { { 1, 2 }, { { 12, 10, R, 13, R, 8, 10, R, 14, R, 12, R, 10, R, 13, 8 },
                { 0, R, R, R, R, R, R, R, 2, R, R, R, R, R, R, R } } },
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
