// Program 2: Synth. Three voices hold a chord. The pot picks one of four chords
// or, after a short press, sets the loudness. See docs/design.md.
#ifndef SYNTH_H
#define SYNTH_H

#include "Program.h"

void synthStart(Ctx &c);
void synthUpdate(Ctx &c);

#endif
