// The Synth's four chords as plain data, so that the program and the host tools
// (the WAV renderer) play exactly the same notes.
#ifndef CHORDS_H
#define CHORDS_H

#include <stdint.h>
#include "AudioCore.h"

// Chord 0..3 (C, Am, F, G), voice 0..2 (low, middle, high): the note in Hz, with
// the voice's small detune applied so that the three voices shimmer slowly.
uint16_t chordHz(uint8_t chord, uint8_t voice);

// The colour of a chord on the hue wheel (see Color.h).
uint16_t chordHue(uint8_t chord);

// The sustained tone every chord voice plays: a slow swell, minutes of steady
// tone and a fade at the very end. The frequencies are per-mille of the note.
const SoundStep *chordSteps(uint8_t &count);

#ifndef ARDUINO
const char *chordName(uint8_t chord);   // host only
#endif

#endif
