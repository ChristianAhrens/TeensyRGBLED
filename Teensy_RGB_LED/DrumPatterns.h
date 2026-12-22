// The Drums' four patterns as plain data, so that the program and the host tools
// share them. A pattern is a tempo and, per drum, 16 bits (bit 0 = step 0).
#ifndef DRUM_PATTERNS_H
#define DRUM_PATTERNS_H

#include <stdint.h>

enum Drum { DRUM_KICK = 0, DRUM_SNARE = 1, DRUM_HAT = 2, DRUM_TOM = 3, kDrumCount = 4 };

// Pattern 0..4: house, rock, breakbeat, slow, tribal. Out-of-range values are clamped.
unsigned long drumStepMs(uint8_t pattern);               // the length of one 16th step
uint16_t drumMask(uint8_t pattern, uint8_t drum);        // which steps the drum sounds on
uint16_t drumHue(uint8_t pattern);                       // the colour of the pattern (see Color.h)

#ifndef ARDUINO
const char *drumPatternName(uint8_t pattern);            // host only
#endif

#endif
