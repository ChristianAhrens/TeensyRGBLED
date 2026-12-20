#include "SynthSounds.h"
#include "Config.h"

// C major pentatonic from C5 to A7. The pot is split into 15 zones, one per note.
static const uint16_t kNoteHz[cfg::kSynthNotes] PROGMEM = {
  523, 587, 659, 784, 880,
  1047, 1175, 1319, 1568, 1760,
  2093, 2349, 2637, 3136, 3520,
};

uint16_t synthNoteHz(uint8_t note)
{
  return pgm_read_word(&kNoteHz[note < cfg::kSynthNotes ? note : cfg::kSynthNotes - 1]);
}

// Instruments: sustained, soft tones for chords, not hits. Step frequencies are
// per-mille of the note (1000 = the note itself). Every sound lasts longer than
// a whole 16-step loop (2.4 s), so a chord keeps sounding until the next note
// replaces it, and it starts at a low (not zero) volume so that a change from
// one chord to the next is a soft swell instead of a gap. The last step is a
// short fade, only reached when nothing replaces the chord (for example after
// switching to the silent preset). All values are untuned starting points.

// 1 Pad: a slow swell, then a sustained triangle with a slow, shallow vibrato.
static const SoundStep kPad[] PROGMEM = {
  { 1000, 1000, 450, 70, 130, WAVE_TRIANGLE },
  { 1000, 1006, 380, 130, 130, WAVE_TRIANGLE },
  { 1006, 1000, 380, 130, 130, WAVE_TRIANGLE },
  { 1000, 994, 380, 130, 130, WAVE_TRIANGLE },
  { 994, 1000, 380, 130, 130, WAVE_TRIANGLE },
  { 1000, 1006, 380, 130, 130, WAVE_TRIANGLE },
  { 1006, 1000, 380, 130, 130, WAVE_TRIANGLE },
  { 1000, 1000, 400, 130, 0, WAVE_TRIANGLE },
};
// 2 Drone: a very slow swell and a perfectly steady tone.
static const SoundStep kDrone[] PROGMEM = {
  { 1000, 1000, 700, 60, 120, WAVE_TRIANGLE },
  { 1000, 1000, 2200, 120, 120, WAVE_TRIANGLE },
  { 1000, 1000, 400, 120, 0, WAVE_TRIANGLE },
};
// 3 Organ: a soft, thin pulse, quieter than the others because it is brighter.
static const SoundStep kOrgan[] PROGMEM = {
  { 1000, 1000, 400, 40, 70, WAVE_PULSE },
  { 1000, 1000, 2400, 70, 70, WAVE_PULSE },
  { 1000, 1000, 400, 70, 0, WAVE_PULSE },
};
// 4 Shimmer: a triangle with a slow tremolo (the volume breathes).
static const SoundStep kShimmer[] PROGMEM = {
  { 1000, 1000, 300, 60, 130, WAVE_TRIANGLE },
  { 1000, 1000, 250, 130, 85, WAVE_TRIANGLE },
  { 1000, 1000, 250, 85, 130, WAVE_TRIANGLE },
  { 1000, 1000, 250, 130, 85, WAVE_TRIANGLE },
  { 1000, 1000, 250, 85, 130, WAVE_TRIANGLE },
  { 1000, 1000, 250, 130, 85, WAVE_TRIANGLE },
  { 1000, 1000, 250, 85, 130, WAVE_TRIANGLE },
  { 1000, 1000, 250, 130, 85, WAVE_TRIANGLE },
  { 1000, 1000, 250, 85, 130, WAVE_TRIANGLE },
  { 1000, 1000, 250, 130, 85, WAVE_TRIANGLE },
  { 1000, 1000, 250, 85, 130, WAVE_TRIANGLE },
  { 1000, 1000, 400, 130, 0, WAVE_TRIANGLE },
};

#define COUNT(a) ((uint8_t)(sizeof(a) / sizeof((a)[0])))

const SoundStep *synthSteps(uint8_t instrument, uint8_t &count)
{
  switch (instrument) {
    case 0: count = COUNT(kPad); return kPad;
    case 1: count = COUNT(kDrone); return kDrone;
    case 2: count = COUNT(kOrgan); return kOrgan;
    default: count = COUNT(kShimmer); return kShimmer;
  }
}

#ifndef ARDUINO
const char *synthInstrumentName(uint8_t instrument)
{
  static const char *const names[kSynthInstrumentCount] = { "pad", "drone", "organ", "shimmer" };
  return names[instrument < kSynthInstrumentCount ? instrument : 0];
}
#endif
