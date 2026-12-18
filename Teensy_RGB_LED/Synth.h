// Program 3: Synth. The pot is a keyboard of 15 pentatonic notes, see docs/design.md.
#ifndef SYNTH_H
#define SYNTH_H

#include "Program.h"

void synthStart(Ctx &c);
void synthPause(Ctx &c);
void synthResume(Ctx &c);
void synthUpdate(Ctx &c);

// Frequency in Hz of note 0..14 (C5 D5 E5 G5 A5, then the same two octaves higher).
uint16_t synthNoteHz(uint8_t note);

#endif
