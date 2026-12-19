// State of the running program. Only one program runs at a time and a
// different program always starts clean, so the states share one union.
#ifndef PROG_STATE_H
#define PROG_STATE_H

#include <stdint.h>

struct NightState {
  bool sun;                  // false = moonlight, true = sunlight
  unsigned long lastInput;   // last short press or pot movement
};

struct GrooveState {
  uint8_t edit;              // 0 = the pot picks the synth preset, 1 = the beat
  uint8_t zone[2];           // preset 0..7 of the synth and of the beat
  uint8_t step;              // next step to play, 0..15
  bool armed;                // the pot has moved since the program started
  uint8_t note[2];           // last note of each line, for the LED colours
  unsigned long nextStep;    // when that step is due
  unsigned long lastHit[2];  // when the kick and the snare last sounded, for the flashes
};

union ProgState {
  GrooveState groove;
  NightState night;
};

extern ProgState g_progState;

#endif
