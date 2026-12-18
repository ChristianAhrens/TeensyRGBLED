// Program 1: Colour studio. The pot paints the two LEDs, see docs/design.md.
#ifndef COLOUR_STUDIO_H
#define COLOUR_STUDIO_H

#include "Program.h"

void studioStart(Ctx &c);
void studioPause(Ctx &c);
void studioResume(Ctx &c);
void studioUpdate(Ctx &c);

#endif
