// The three programs of docs/design.md. A long press switches to the next one.
#include "Program.h"
#include "ProgState.h"
#include "NightLight.h"
#include "Synth.h"
#include "Drums.h"

// Only one program's state exists at a time: a program always starts clean,
// so the states share one union (see ProgState.h and docs/architecture.md).
ProgState g_progState;

const Program kPrograms[kProgramCount] = {
  { nightStart, nightUpdate },
  { synthStart, synthUpdate },
  { drumsStart, drumsUpdate },
};
