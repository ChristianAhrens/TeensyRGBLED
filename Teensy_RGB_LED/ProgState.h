// State of the running program. Only one program runs at a time and a
// different program always starts clean, so the states share one union.
#ifndef PROG_STATE_H
#define PROG_STATE_H

#include <stdint.h>

struct StubState {
  bool bright;
};

struct NightState {
  bool sun;                  // false = moonlight, true = sunlight
  unsigned long lastInput;   // last short press or pot movement
  unsigned long pausedAt;    // when the selection mode opened
};

union ProgState {
  StubState stub;
  NightState night;
};

extern ProgState g_progState;

#endif
