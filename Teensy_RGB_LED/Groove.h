// Program 2: Groove. Two synth lines and two drums that play constantly, see
// docs/design.md. A short press toggles between editing the synth presets and
// the beat, the pot picks the preset of the part being edited.
#ifndef GROOVE_H
#define GROOVE_H

#include "Program.h"

void grooveStart(Ctx &c);
void grooveUpdate(Ctx &c);

#endif
