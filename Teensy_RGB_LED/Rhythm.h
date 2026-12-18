// Program 2: Rhythm machine. Two 16-step patterns play together, see docs/design.md.
#ifndef RHYTHM_H
#define RHYTHM_H

#include "Program.h"
#include "RhythmPatterns.h"   // rhythmPattern(), rhythmGain()

void rhythmStart(Ctx &c);
void rhythmPause(Ctx &c);
void rhythmResume(Ctx &c);
void rhythmUpdate(Ctx &c);

#endif
