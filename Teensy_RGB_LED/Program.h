// Program interface. The three programs (Night light, Synth, Drums) plug in through this.
#ifndef PROGRAM_H
#define PROGRAM_H

#include <stdint.h>
#include "Leds.h"
#include "Pot.h"

class Audio;

// Everything a program may use. Programs never touch pins or registers.
struct Ctx {
  unsigned long now;
  Leds &leds;
  const PotLogic &pot;
  bool shortPress;     // a short press was completed in this loop pass
  bool potMoved;       // the pot really moved at this loop pass (not just noise)
  Audio *audio;        // may be 0 (no sound)
};

struct Program {
  void (*start)(Ctx &);    // fresh start from defaults, whenever the program is switched to
  void (*update)(Ctx &);   // every loop pass while running
};

static const uint8_t kProgramCount = 3;
extern const Program kPrograms[kProgramCount];

#endif
