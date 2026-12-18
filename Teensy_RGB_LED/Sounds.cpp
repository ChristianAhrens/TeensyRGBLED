#include "Sounds.h"

// Step: { freqStart, freqEnd, durationMs, volStart, volEnd, wave }.
// A rest has both frequencies 0. The tiny speaker is weak below a few hundred
// hertz, so the lowest pitches here are around 250 Hz and kicks start higher.
#define REST(ms) { 0, 0, (ms), 0, 0, WAVE_SQUARE }
#define TICK(ms) { 4000, 4000, (ms), 200, 0, WAVE_NOISE }

// 1 Colour studio: gentle rising two-note bloop (up a third).
static const SoundStep kSel1[] PROGMEM = {
  { 523, 523, 90, 200, 150, WAVE_TRIANGLE },
  { 659, 659, 180, 200, 0, WAVE_TRIANGLE },
};
// 2 Rhythm machine: boom, ta-ta.
static const SoundStep kSel2[] PROGMEM = {
  { 500, 220, 110, 255, 0, WAVE_TRIANGLE },
  REST(50),
  TICK(25),
  REST(60),
  TICK(25),
};
// 3 Synth: quick pentatonic arpeggio going up.
static const SoundStep kSel3[] PROGMEM = {
  { 523, 523, 70, 180, 140, WAVE_PULSE },
  { 659, 659, 70, 180, 140, WAVE_PULSE },
  { 784, 784, 70, 180, 140, WAVE_PULSE },
  { 1047, 1047, 220, 180, 0, WAVE_PULSE },
};
// 4 Safe cracker: accelerating ticks ending in a soft chime.
static const SoundStep kSel4[] PROGMEM = {
  TICK(10), REST(120),
  TICK(10), REST(90),
  TICK(10), REST(65),
  TICK(10), REST(45),
  { 1319, 1319, 260, 200, 0, WAVE_TRIANGLE },
};
// 5 Dice: a rattle of noise clicks, ending in a low drop.
static const SoundStep kSel5[] PROGMEM = {
  TICK(12), REST(25),
  TICK(12), REST(18),
  TICK(12), REST(30),
  TICK(12), REST(14),
  TICK(12), REST(22),
  { 400, 200, 200, 220, 0, WAVE_TRIANGLE },
};
// 6 Night light: one soft, low, long note.
static const SoundStep kSel6[] PROGMEM = {
  { 392, 392, 800, 70, 0, WAVE_TRIANGLE },
};

static const SoundStep kChirp[] PROGMEM = {
  { 600, 1500, 80, 180, 0, WAVE_TRIANGLE },
};
static const SoundStep kConfirm[] PROGMEM = {
  { 1000, 1000, 60, 200, 0, WAVE_SQUARE },
};
static const SoundStep kTick[] PROGMEM = {
  TICK(8),
};
static const SoundStep kKick[] PROGMEM = {
  { 600, 250, 90, 255, 0, WAVE_TRIANGLE },
};

static const SoundStep kSafeFound[] PROGMEM = {
  { 1319, 1319, 60, 200, 160, WAVE_TRIANGLE },
  { 1760, 1760, 160, 220, 0, WAVE_TRIANGLE },
};
static const SoundStep kSafeNope[] PROGMEM = {
  { 150, 110, 140, 170, 0, WAVE_PULSE },
};
// C5 E5 G5, then a long C6.
static const SoundStep kSafeFanfare[] PROGMEM = {
  { 523, 523, 120, 220, 200, WAVE_PULSE },
  { 659, 659, 120, 220, 200, WAVE_PULSE },
  { 784, 784, 120, 220, 200, WAVE_PULSE },
  { 1047, 1047, 480, 230, 0, WAVE_PULSE },
};

#define JINGLE(note) { \
  { 392, 392, 90, 200, 120, WAVE_TRIANGLE }, \
  { note, note, 320, 220, 0, WAVE_TRIANGLE }, \
}
static const SoundStep kJingle1[] PROGMEM = JINGLE(523);
static const SoundStep kJingle2[] PROGMEM = JINGLE(587);
static const SoundStep kJingle3[] PROGMEM = JINGLE(659);
static const SoundStep kJingle4[] PROGMEM = JINGLE(784);
static const SoundStep kJingle5[] PROGMEM = JINGLE(880);
static const SoundStep kJingle6[] PROGMEM = JINGLE(1047);

#define COUNT(a) ((uint8_t)(sizeof(a) / sizeof((a)[0])))
#ifdef ARDUINO
#define SOUNDREF(n, a) { a, COUNT(a) }
#else
#define SOUNDREF(n, a) { n, a, COUNT(a) }
#endif

const SoundRef kSelectionSounds[6] = {
  SOUNDREF("select1_colour_studio", kSel1),
  SOUNDREF("select2_rhythm_machine", kSel2),
  SOUNDREF("select3_synth", kSel3),
  SOUNDREF("select4_safe_cracker", kSel4),
  SOUNDREF("select5_dice", kSel5),
  SOUNDREF("select6_night_light", kSel6),
};

const SoundRef kDiceJingles[6] = {
  SOUNDREF("dice_jingle1", kJingle1),
  SOUNDREF("dice_jingle2", kJingle2),
  SOUNDREF("dice_jingle3", kJingle3),
  SOUNDREF("dice_jingle4", kJingle4),
  SOUNDREF("dice_jingle5", kJingle5),
  SOUNDREF("dice_jingle6", kJingle6),
};

const SoundRef kSoundSafeFound = SOUNDREF("safe_found", kSafeFound);
const SoundRef kSoundSafeNope = SOUNDREF("safe_nope", kSafeNope);
const SoundRef kSoundSafeFanfare = SOUNDREF("safe_fanfare", kSafeFanfare);

const SoundRef kSoundEntryChirp = SOUNDREF("entry_chirp", kChirp);
const SoundRef kSoundConfirm = SOUNDREF("confirm", kConfirm);
const SoundRef kSoundTick = SOUNDREF("tick", kTick);
const SoundRef kSoundKick = SOUNDREF("kick", kKick);

const SoundRef *const kAllSounds[] = {
  &kSelectionSounds[0], &kSelectionSounds[1], &kSelectionSounds[2],
  &kSelectionSounds[3], &kSelectionSounds[4], &kSelectionSounds[5],
  &kSoundEntryChirp, &kSoundConfirm, &kSoundTick, &kSoundKick,
  &kDiceJingles[0], &kDiceJingles[1], &kDiceJingles[2],
  &kDiceJingles[3], &kDiceJingles[4], &kDiceJingles[5],
  &kSoundSafeFound, &kSoundSafeNope, &kSoundSafeFanfare,
};
const uint8_t kAllSoundsCount = 19;
