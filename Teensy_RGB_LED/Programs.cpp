// The six programs of docs/design.md, in selection order: program 1 to 6 sit on
// the six colour channels LED 1 R, G, B and LED 2 R, G, B in the selection mode.
#include "Program.h"
#include "ProgState.h"
#include "ColourStudio.h"
#include "Rhythm.h"
#include "Synth.h"
#include "SafeCracker.h"
#include "Dice.h"
#include "NightLight.h"

// Only one program's state exists at a time: a different program always
// starts clean, so the states share one union (see ProgState.h and docs/architecture.md).
ProgState g_progState;

const Program kPrograms[kProgramCount] = {
  { studioStart, studioPause, studioResume, studioUpdate },
  { rhythmStart, rhythmPause, rhythmResume, rhythmUpdate },
  { synthStart, synthPause, synthResume, synthUpdate },
  { safeStart, safePause, safeResume, safeUpdate },
  { diceStart, dicePause, diceResume, diceUpdate },
  { nightStart, nightPause, nightResume, nightUpdate },
};
