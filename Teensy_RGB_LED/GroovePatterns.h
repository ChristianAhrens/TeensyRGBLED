// The Groove's data: eight synth presets and eight beats, as plain lookups, so
// that the program and the host tools (the WAV renderer) share them.
// Preset 0 of each kind is silent. All values are untuned starting points.
#ifndef GROOVE_PATTERNS_H
#define GROOVE_PATTERNS_H

#include <stdint.h>

static const uint8_t kGrooveRest = 255;   // "no note on this step"

// Synth preset 0..7, line 0 or 1, step 0..15: a note 0..14 (see synthNoteHz) or kGrooveRest.
uint8_t grooveNote(uint8_t preset, uint8_t line, uint8_t step);
// Instrument 0..3 (see SynthSounds.h) that a preset uses on a line.
uint8_t grooveInstrument(uint8_t preset, uint8_t line);

// Beat 0..7: one bit per step (bit 0 = step 0), set = the drum sounds.
uint16_t grooveKick(uint8_t beat);
uint16_t grooveSnare(uint8_t beat);

#endif
