// Turns the power state of the audio output into hardware operations.
// Pure logic: the hardware is reached through the audiohw_* functions below,
// implemented by Audio_avr.cpp on the box and by a mock in test/ on the host.
// Design: docs/audio-engine.md
#ifndef AUDIO_DRIVER_H
#define AUDIO_DRIVER_H

#include <stdint.h>
#include "Audio.h"

// Hardware operations on Timer 3 and pin 9. All of them are safe to call from
// the main loop (they switch the interrupt off while they work).
void audiohw_attach(AudioCore *core);  // the core the interrupt renders from
void audiohw_off();                    // timer stopped, pin 9 an input (high impedance)
void audiohw_low();                    // timer stopped, pin 9 driven low (discharges the capacitor)
void audiohw_fixed(uint16_t duty);     // carrier running at a fixed duty, 1..511 of 512
void audiohw_sample();                 // carrier running, the interrupt renders samples

class AudioDriver {
 public:
  explicit AudioDriver(Audio &audio);
  void begin();                        // attach and switch the output off
  void update(unsigned long now);      // every loop pass: runs the Audio and applies its state
  bool isOn() const { return mode_ != OFF; }

 private:
  enum Mode { OFF, LOW_LEVEL, FIXED, SAMPLE };
  Audio &audio_;
  Mode mode_;
  uint16_t duty_;
};

#endif
