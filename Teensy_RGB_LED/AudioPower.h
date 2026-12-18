// Power state of the audio output: off when silent, soft start after a long pause.
// Pure logic with time as an input. Design: docs/audio-engine.md
#ifndef AUDIO_POWER_H
#define AUDIO_POWER_H

#include <stdint.h>

static const unsigned long kAudioDischargeMs = 60;     // drive low, discharge the capacitor
static const unsigned long kAudioRampMs = 60;          // ramp the duty up to 50 %
static const unsigned long kAudioLingerMs = 50;        // stay on after the last sound
static const unsigned long kAudioLongPauseMs = 10000;  // after this, a soft start is needed
static const unsigned long kAudioPrepareHoldMs = 3000; // how long prepare() keeps the output on

class AudioPower {
 public:
  // What the hardware glue must apply.
  struct Out {
    bool carrier;       // false: stop Timer 3 and make pin 9 an input (high impedance)
    bool sampleMode;    // true: duty = 256 + rendered sample. false: use 'duty'
    uint16_t duty;      // 0..511, used when sampleMode is false
  };

  AudioPower();

  // Wake the output for a sound that is about to play. Holds it on for holdMs
  // at least (0 = only until the sound ends, plus the linger time).
  void request(unsigned long now, unsigned long holdMs);
  // Call every loop pass. 'soundActive' is true while a sound plays or waits.
  Out update(unsigned long now, bool soundActive);

  // True when sounds may start (the carrier runs and the soft start is over).
  bool ready() const { return phase_ == RUN; }

 private:
  enum Phase { OFF, DISCHARGE, RAMP, RUN };
  void wake(unsigned long now);

  Phase phase_;
  bool capCharged_;
  unsigned long phaseSince_;
  unsigned long offSince_;
  unsigned long lastActive_;
  unsigned long holdStart_;
  unsigned long holdMs_;
  uint16_t duty_;
};

#endif
