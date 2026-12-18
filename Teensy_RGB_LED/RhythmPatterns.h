// The Rhythm machine's preset banks and volume curve as plain functions, so that
// the host tools (the WAV renderer) can use exactly what the firmware plays.
#ifndef RHYTHM_PATTERNS_H
#define RHYTHM_PATTERNS_H

#include <stdint.h>

// The preset of a bank (0 = pattern A, the low thump; 1 = pattern B, the high
// tick), zone 0..7, as a 16-bit mask with bit 0 = step 1.
uint16_t rhythmPattern(uint8_t bank, uint8_t zone);
// Volume on the pot's scale (0..255) to the audio gain (0..255).
uint8_t rhythmGain(uint8_t level);

#endif
