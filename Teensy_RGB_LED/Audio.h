// Audio facade: sounds, voices and the power state together. Pure logic.
// The hardware glue (Audio_avr.cpp, later) calls update() every loop pass,
// applies the returned output state, and calls core().renderSample() from the
// timer interrupt. Design: docs/audio-engine.md
#ifndef AUDIO_H
#define AUDIO_H

#include "AudioCore.h"
#include "AudioPower.h"

class Audio {
 public:
  Audio();

  // Hint that a sound will probably be needed soon (a long press has begun,
  // or a program that makes sound starts). Wakes the output without a sound.
  void prepare(unsigned long now);

  // Play a sound on a voice. After a long pause the sound starts as soon as
  // the soft start is done (about 120 ms), otherwise at once.
  // baseHz: see AudioCore::play (step frequencies as per-mille of a note).
  void play(uint8_t voice, const SoundStep *steps, uint8_t count, unsigned long now,
            uint16_t baseHz = 0);
  void stop(uint8_t voice);
  bool busy(uint8_t voice) const;
  void setGain(uint8_t voice, uint8_t gain) { core_.setGain(voice, gain); }

  // Every loop pass.
  AudioPower::Out update(unsigned long now);

  // The sound a voice is playing or waiting to play, or 0 if it is silent.
  const SoundStep *playing(uint8_t voice) const;
  // True when the output is on and sounds start at once (for tests and debugging).
  bool ready() const { return power_.ready(); }

  AudioCore &core() { return core_; }

 private:
  struct Pending {
    const SoundStep *steps;
    uint8_t count;
    uint16_t base;
  };
  AudioCore core_;
  AudioPower power_;
  Pending pending_[kAudioVoices];
};

#endif
