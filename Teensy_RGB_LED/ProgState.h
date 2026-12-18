// State of the running program. Only one program runs at a time and a
// different program always starts clean, so the states share one union.
#ifndef PROG_STATE_H
#define PROG_STATE_H

#include <stdint.h>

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

struct DiceState {
  uint8_t phase;             // 0 = preview, 1 = rolling, 2 = result
  uint8_t sides;             // 2..6
  uint8_t zone;              // pot zone 0..4 behind 'sides', for the hysteresis
  bool armed;                // the pot has moved since the program (re)started or resumed
  uint8_t hops;              // total hops of this roll
  uint8_t hop;               // hops done so far
  uint8_t winner;            // 0..sides-1
  unsigned long nextHop;     // when the light moves on
  unsigned long pausedAt;    // when the selection mode opened
};

struct SafeState {
  uint16_t target[3];        // the combination, pot counts
  uint8_t found;             // numbers found so far, 0..3 (3 = the safe is opening)
  unsigned long lastTick;    // when the last hint tick played
  unsigned long flashStart;  // start of the 'nope' flash, 0 = none
  unsigned long celebStart;  // start of the opening celebration
  unsigned long pausedAt;    // when the selection mode opened
};

struct SynthState {
  uint8_t instrument;        // 0..3: Beep, Pluck, Bell, Pad
  uint8_t zone;              // pot zone 0..14 of the last note, for the hysteresis
  uint8_t note;              // note whose hue the LEDs show
  uint8_t nextVoice;         // voice for the next single-voice note (the older one)
  bool armed;                // the pot has moved since the program (re)started or resumed
};

struct RhythmState {
  uint8_t state;             // 0 pattern A, 1 pattern B, 2 volume A, 3 volume B
  uint8_t zone[2];           // preset 0..7 of pattern A and B
  uint8_t level[2];          // volume on the pot's scale 0..255
  uint8_t step;              // next step to play, 0..15
  bool armed;                // the pot has moved since the program (re)started or resumed
  unsigned long nextStep;    // when that step is due
  unsigned long lastHit[2];  // when each pattern last sounded, for the flash
  unsigned long pausedAt;    // when the selection mode opened
};

union ProgState {
  RhythmState rhythm;
  SynthState synth;
  SafeState safe;
  DiceState dice;
  StudioState studio;
  NightState night;
};

extern ProgState g_progState;

#endif
