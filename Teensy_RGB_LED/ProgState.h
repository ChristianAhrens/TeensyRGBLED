// State of the running program. Only one program runs at a time and a
// different program always starts clean, so the states share one union.
#ifndef PROG_STATE_H
#define PROG_STATE_H

#include <stdint.h>
#include "Settle.h"

struct NightState {
  bool sun;                  // false = moonlight, true = sunlight
  unsigned long lastInput;   // last short press or pot movement
};

struct SynthState {
  uint8_t edit;              // 0 = the pot picks the chord, 1 = the pot sets the loudness
  uint8_t chord;             // 0..3
  Settle pick;               // where the knob rests, until it counts as the choice
  uint8_t gain;              // loudness as a voice gain, kVolumeMinGain..255
  bool armed;                // the pot has moved since the program started or the last press
  uint16_t hue;              // the colour the LEDs show now, gliding towards the chord's colour
  uint16_t voiceHz[3];       // the note each voice was started with, 0 = none yet
  unsigned long hueTime;     // when the hue was last moved
};

struct DrumState {
  uint8_t edit;              // 0 = the pot picks the pattern, 1 = the pot sets the loudness
  uint8_t pattern;           // 0..3
  Settle pick;               // where the knob rests, until it counts as the choice
  uint8_t gain;              // loudness as a voice gain, kVolumeMinGain..255
  bool armed;                // as in SynthState
  uint8_t step;              // next step to play, 0..15
  unsigned long nextStep;    // when that step is due
  unsigned long lastHit[4];  // when each drum last sounded, for the flashes
};

union ProgState {
  SynthState synth;
  DrumState drums;
  NightState night;
};

extern ProgState g_progState;

#endif
