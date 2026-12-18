// The Synth's notes and instruments as plain data and two lookup functions, so
// that the host tools (the WAV renderer) can use exactly what the firmware plays.
#ifndef SYNTH_SOUNDS_H
#define SYNTH_SOUNDS_H

#include <stdint.h>
#include "AudioCore.h"

static const uint8_t kSynthInstrumentCount = 4;   // Beep, Pluck, Bell, Pad

// Frequency in Hz of note 0..14 (C5 D5 E5 G5 A5, then the same one and two octaves higher).
uint16_t synthNoteHz(uint8_t note);

// The steps of an instrument for one voice (0 = main voice, 1 = second voice).
// Step frequencies are per-mille of the note, so play them with the note as
// the base. Only the Bell has a second voice, for the others this returns 0.
const SoundStep *synthSteps(uint8_t instrument, uint8_t voice, uint8_t &count);

#ifndef ARDUINO
const char *synthInstrumentName(uint8_t instrument);   // host only: string literals would use scarce RAM
#endif

#endif
