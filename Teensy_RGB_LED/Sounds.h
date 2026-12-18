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

// The six selection sounds, in program order, see "Selection sounds" in design.md.
extern const SoundRef kSelectionSounds[6];

// Dice result jingles, one per option: a short lead-in, then a pentatonic note
// that rises with the option (C5 D5 E5 G5 A5 C6).
extern const SoundRef kDiceJingles[6];

// Safe cracker.
extern const SoundRef kSoundSafeFound;    // a number was found: a right-sounding chime
extern const SoundRef kSoundSafeNope;     // wrong position: a soft low buzz
extern const SoundRef kSoundSafeFanfare;  // the safe opens

// Other sounds.
extern const SoundRef kSoundEntryChirp;   // the 2 s hold is reached
extern const SoundRef kSoundConfirm;      // a program is selected
extern const SoundRef kSoundTick;         // short noise tick
extern const SoundRef kSoundKick;         // falling sweep, a kick for the rhythm machine

// Every sound, for the host renderer.
extern const SoundRef *const kAllSounds[];
extern const uint8_t kAllSoundsCount;

#endif
