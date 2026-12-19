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

// Instruments. The step frequencies are per-mille of the note (1000 = the note
// itself), so each instrument is a few steps in flash for all 15 notes.
// All values are untuned starting points.

// 1 Beep: a clean square with a short decay.
static const SoundStep kBeep[] PROGMEM = {
  { 1000, 1000, 40, 230, 200, WAVE_SQUARE },
  { 1000, 1000, 200, 200, 0, WAVE_SQUARE },
};
// 2 Pluck: fast attack, quick decay.
static const SoundStep kPluck[] PROGMEM = {
  { 1000, 1000, 6, 0, 255, WAVE_PULSE },
  { 1000, 1000, 90, 255, 70, WAVE_PULSE },
  { 1000, 1000, 160, 70, 0, WAVE_PULSE },
};
// 3 Bell: a soft attack and a long decay (a single partial).
static const SoundStep kBell[] PROGMEM = {
  { 1000, 1000, 8, 0, 210, WAVE_TRIANGLE },
  { 1000, 1000, 1000, 210, 0, WAVE_TRIANGLE },
};
// 4 Pad: slow attack, a sustained tone with vibrato, then a release.
static const SoundStep kPad[] PROGMEM = {
  { 1000, 1000, 140, 0, 200, WAVE_TRIANGLE },
  { 1000, 1008, 90, 200, 200, WAVE_TRIANGLE },
  { 1008, 1000, 90, 200, 200, WAVE_TRIANGLE },
  { 1000, 992, 90, 200, 200, WAVE_TRIANGLE },
  { 992, 1000, 90, 200, 200, WAVE_TRIANGLE },
  { 1000, 1008, 90, 200, 200, WAVE_TRIANGLE },
  { 1008, 1000, 90, 200, 200, WAVE_TRIANGLE },
  { 1000, 992, 90, 200, 200, WAVE_TRIANGLE },
  { 992, 1000, 90, 200, 200, WAVE_TRIANGLE },
  { 1000, 1000, 400, 200, 0, WAVE_TRIANGLE },
};

#define COUNT(a) ((uint8_t)(sizeof(a) / sizeof((a)[0])))

const SoundStep *synthSteps(uint8_t instrument, uint8_t &count)
{
  switch (instrument) {
    case 0: count = COUNT(kBeep); return kBeep;
    case 1: count = COUNT(kPluck); return kPluck;
    case 2: count = COUNT(kBell); return kBell;
    default: count = COUNT(kPad); return kPad;
  }
}

#ifndef ARDUINO
const char *synthInstrumentName(uint8_t instrument)
{
  static const char *const names[kSynthInstrumentCount] = { "beep", "pluck", "bell", "pad" };
  return names[instrument < kSynthInstrumentCount ? instrument : 0];
}
#endif
