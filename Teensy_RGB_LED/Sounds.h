// Sound definitions, as arrays of steps in flash. All values are untuned
// starting points from docs/design.md and docs/audio-engine.md, to be tuned by
// ear, first on the Mac with the WAV renderer and then on the real speaker.
#ifndef SOUNDS_H
#define SOUNDS_H

#include "AudioCore.h"

struct SoundRef {
#ifndef ARDUINO
  const char *name;        // host only (WAV renderer): string literals would use scarce RAM on the AVR
#endif
  const SoundStep *steps;  // in flash
  uint8_t count;
};

// Played on voice 0 when a long press switches to a program: index 0 = Night
// light (one soft, low note), 1 = Synth (a soft rising chord), 2 = Drums (three
// quick tom hits).
extern const SoundRef kSwitchSounds[3];

// The drums.
extern const SoundRef kSoundKick;         // falling sweep
extern const SoundRef kSoundSnare;        // a short tone, then a burst of noise
extern const SoundRef kSoundHat;          // a short, high burst of noise
extern const SoundRef kSoundTom;          // a slower, lower sweep

// Every sound, for the host renderer and the audio bring-up mode.
extern const SoundRef *const kAllSounds[];
extern const uint8_t kAllSoundsCount;

#endif
