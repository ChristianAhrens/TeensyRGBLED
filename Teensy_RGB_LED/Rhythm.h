// Program 2: Rhythm machine. Two 16-step patterns play together, see docs/design.md.
#ifndef RHYTHM_H
#define RHYTHM_H

#include "Program.h"

void rhythmStart(Ctx &c);
void rhythmPause(Ctx &c);
void rhythmResume(Ctx &c);
void rhythmUpdate(Ctx &c);

// The preset of a bank (0 = pattern A, the low thump; 1 = pattern B, the high
// tick), zone 0..7, as a 16-bit mask with bit 0 = step 1. Exposed for tests.
uint16_t rhythmPattern(uint8_t bank, uint8_t zone);
// Volume on the pot's scale (0..255) to the audio gain (0..255).
uint8_t rhythmGain(uint8_t level);

#endif
