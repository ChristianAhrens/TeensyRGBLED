// Program 3: Synth. The pot is a keyboard of 15 pentatonic notes, see docs/design.md.
#ifndef SYNTH_H
#define SYNTH_H

#include "Program.h"
#include "SynthSounds.h"   // synthNoteHz()

void synthStart(Ctx &c);
void synthPause(Ctx &c);
void synthResume(Ctx &c);
void synthUpdate(Ctx &c);


#endif
