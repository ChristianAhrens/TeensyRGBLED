// Skeleton programs. Each lights its own colour channel dimly, and a short
// press toggles dim and bright, which proves the event path on the real box.
// The six real programs (docs/design.md) replace these one by one.
#include "Program.h"
#include "Config.h"
#include "NightLight.h"
#include "ColourStudio.h"
#include "Dice.h"
#include "SafeCracker.h"
#include "Synth.h"

#include "ProgState.h"

// Only one program's state exists at a time: a different program always
// starts clean, so a union saves RAM (see docs/architecture.md).
ProgState g_progState;
#define g_state g_progState

static void stubShow(Ctx &c, uint8_t channel)
{
  c.leds.clear();
  c.leds.set(channel, g_state.stub.bright ? cfg::kStubBright : cfg::kStubDim);
}

#define DEFINE_STUB(N)                                      \
  static void start##N(Ctx &c)  { g_state.stub.bright = false; stubShow(c, N); } \
  static void pause##N(Ctx &)   {}                          \
  static void resume##N(Ctx &c) { stubShow(c, N); }         \
  static void update##N(Ctx &c)                             \
  {                                                         \
    if (c.shortPress) {                                     \
      g_state.stub.bright = !g_state.stub.bright;           \
      stubShow(c, N);                                       \
    }                                                       \
  }

DEFINE_STUB(1)

// Program 1 to 6 = channels LED 1 R, G, B and LED 2 R, G, B.
const Program kPrograms[kProgramCount] = {
  { studioStart, studioPause, studioResume, studioUpdate },
  { start1, pause1, resume1, update1 },
  { synthStart, synthPause, synthResume, synthUpdate },
  { safeStart, safePause, safeResume, safeUpdate },
  { diceStart, dicePause, diceResume, diceUpdate },
  { nightStart, nightPause, nightResume, nightUpdate },
};
