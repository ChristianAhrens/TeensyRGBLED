#include "Sounds.h"

// Step: { freqStart, freqEnd, durationMs, volStart, volEnd, wave }.
// A rest has both frequencies 0. The tiny speaker is weak below a few hundred
// hertz, so the lowest pitches here are around 250 Hz and kicks start higher.

// Night light: one soft, low, long note.
static const SoundStep kSwitchNight[] PROGMEM = {
  { 392, 392, 800, 70, 0, WAVE_TRIANGLE },
};
// Synth: a soft rising chord, C E G, 600 ms in all.
static const SoundStep kSwitchSynth[] PROGMEM = {
  { 523, 523, 140, 90, 80, WAVE_TRIANGLE },
  { 659, 659, 140, 90, 80, WAVE_TRIANGLE },
  { 784, 784, 320, 90, 0, WAVE_TRIANGLE },
};
// Drums: three quick tom hits, 400 ms in all.
static const SoundStep kSwitchDrums[] PROGMEM = {
  { 330, 170, 90, 230, 0, WAVE_TRIANGLE },
  { 0, 0, 40, 0, 0, WAVE_SQUARE },
  { 330, 170, 90, 230, 0, WAVE_TRIANGLE },
  { 0, 0, 40, 0, 0, WAVE_SQUARE },
  { 330, 170, 140, 230, 0, WAVE_TRIANGLE },
};

static const SoundStep kKick[] PROGMEM = {
  { 600, 250, 90, 255, 0, WAVE_TRIANGLE },
};
// A short tonal body, then noise that decays: reads as a snare on a small speaker.
static const SoundStep kSnare[] PROGMEM = {
  { 330, 200, 14, 200, 120, WAVE_TRIANGLE },
  { 4500, 3000, 100, 230, 0, WAVE_NOISE },
};
// A short, high burst of noise.
static const SoundStep kHat[] PROGMEM = {
  { 5500, 4500, 45, 160, 0, WAVE_NOISE },
};
// A tom: a slower, lower sweep than the kick.
static const SoundStep kTom[] PROGMEM = {
  { 400, 220, 150, 230, 0, WAVE_TRIANGLE },
};

#define COUNT(a) ((uint8_t)(sizeof(a) / sizeof((a)[0])))
#ifdef ARDUINO
#define SOUNDREF(n, a) { a, COUNT(a) }
#else
#define SOUNDREF(n, a) { n, a, COUNT(a) }
#endif

const SoundRef kSwitchSounds[3] = {
  SOUNDREF("switch_night_light", kSwitchNight),
  SOUNDREF("switch_synth", kSwitchSynth),
  SOUNDREF("switch_drums", kSwitchDrums),
};

const SoundRef kSoundKick = SOUNDREF("kick", kKick);
const SoundRef kSoundSnare = SOUNDREF("snare", kSnare);
const SoundRef kSoundHat = SOUNDREF("hat", kHat);
const SoundRef kSoundTom = SOUNDREF("tom", kTom);

const SoundRef *const kAllSounds[] = {
  &kSwitchSounds[0], &kSwitchSounds[1], &kSwitchSounds[2],
  &kSoundKick, &kSoundSnare, &kSoundHat, &kSoundTom,
};
const uint8_t kAllSoundsCount = 7;
