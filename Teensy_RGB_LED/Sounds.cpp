#include "Sounds.h"

// Step: { freqStart, freqEnd, durationMs, volStart, volEnd, wave }.
// A rest has both frequencies 0. The tiny speaker is weak below a few hundred
// hertz, so the lowest pitches here are around 250 Hz and kicks start higher.

// Night light: one soft, low, long note.
static const SoundStep kSwitchNight[] PROGMEM = {
  { 392, 392, 800, 70, 0, WAVE_TRIANGLE },
};
// Groove: quick pentatonic arpeggio going up, 430 ms in all.
static const SoundStep kSwitchGroove[] PROGMEM = {
  { 523, 523, 70, 180, 140, WAVE_PULSE },
  { 659, 659, 70, 180, 140, WAVE_PULSE },
  { 784, 784, 70, 180, 140, WAVE_PULSE },
  { 1047, 1047, 220, 180, 0, WAVE_PULSE },
};

static const SoundStep kKick[] PROGMEM = {
  { 600, 250, 90, 255, 0, WAVE_TRIANGLE },
};
// A short tonal body, then noise that decays: reads as a snare on a small speaker.
static const SoundStep kSnare[] PROGMEM = {
  { 330, 200, 14, 200, 120, WAVE_TRIANGLE },
  { 4500, 3000, 100, 230, 0, WAVE_NOISE },
};

#define COUNT(a) ((uint8_t)(sizeof(a) / sizeof((a)[0])))
#ifdef ARDUINO
#define SOUNDREF(n, a) { a, COUNT(a) }
#else
#define SOUNDREF(n, a) { n, a, COUNT(a) }
#endif

const SoundRef kSwitchSounds[2] = {
  SOUNDREF("switch_night_light", kSwitchNight),
  SOUNDREF("switch_groove", kSwitchGroove),
};

const SoundRef kSoundKick = SOUNDREF("kick", kKick);
const SoundRef kSoundSnare = SOUNDREF("snare", kSnare);

const SoundRef *const kAllSounds[] = {
  &kSwitchSounds[0], &kSwitchSounds[1], &kSoundKick, &kSoundSnare,
};
const uint8_t kAllSoundsCount = 4;
