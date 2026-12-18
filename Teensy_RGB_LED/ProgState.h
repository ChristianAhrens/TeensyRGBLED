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

struct StudioState {
  uint16_t hue[2];           // hue wheel step 0..1535 of LED 1 and LED 2
  uint8_t level[2];          // brightness on the pot's scale 0..255, before gamma
  uint8_t step;              // 0..3 = edit colour 1, brightness 1, colour 2, brightness 2; 4 = steady
  bool armed;                // the pot has moved since the program (re)started or resumed
  unsigned long flashStart;  // the edit flash starts a cycle here
};

union ProgState {
  StudioState studio;
  StubState stub;
  NightState night;
};

extern ProgState g_progState;

#endif
