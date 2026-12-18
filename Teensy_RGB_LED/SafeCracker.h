// Program 4: Safe cracker. Find a hidden combination of three pot positions,
// guided by a hot-cold light and speeding ticks. See docs/design.md.
#ifndef SAFE_CRACKER_H
#define SAFE_CRACKER_H

#include "Program.h"

void safeStart(Ctx &c);
void safePause(Ctx &c);
void safeResume(Ctx &c);
void safeUpdate(Ctx &c);

// Draws three positions at least kSafeMinSeparation apart, away from the ends. Exposed for tests.
void safeDraw(Random &rng, uint16_t target[3]);
// Distance beyond the hit window (0 inside it) of a pot position from a target.
uint16_t safeDistance(uint16_t pot, uint16_t target);
// Interval between hint ticks for a distance beyond the window.
unsigned long safeTickMs(uint16_t distance);
// Hue wheel step of the hint LED: red (0) inside the window, blue (1024) far away.
uint16_t safeHue(uint16_t distance);

#endif
