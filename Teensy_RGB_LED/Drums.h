// Program 3: Drums. A drum machine with four patterns. The pot picks the pattern
// or, after a short press, sets the loudness. See docs/design.md.
#ifndef DRUMS_H
#define DRUMS_H

#include "Program.h"

void drumsStart(Ctx &c);
void drumsUpdate(Ctx &c);

#endif
