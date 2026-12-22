#include "Chords.h"
#include "Config.h"
#include "Compat.h"

// Five chords of C major, I - vi - IV - V and iii, as close voicings: from one
// chord to the next the middle voice mostly stays put and the others move by a
// step or two, so any order the pot visits them in sounds smooth. Values are Hz.
//   C  = G4 C5 E5     Am = A4 C5 E5     F = A4 C5 F5     G = B4 D5 G5     Em = G4 B4 E5
static const uint16_t kChordHz[cfg::kSynthChords][cfg::kSynthVoices] PROGMEM = {
  { 392, 523, 659 },
  { 440, 523, 659 },
  { 440, 523, 698 },
  { 494, 587, 784 },
  { 392, 494, 659 },
};

// Warm orange, magenta, green, blue, yellow-green: at least 250 steps apart on the wheel.
static const uint16_t kChordHue[cfg::kSynthChords] PROGMEM = { 100, 1300, 600, 1000, 350 };

// Per-mille offsets per voice: a slight detune makes a slow beating shimmer
// (about 2 Hz) instead of three perfectly locked tones.
static const int8_t kDetune[cfg::kSynthVoices] = { 0, 3, -3 };

uint16_t chordHz(uint8_t chord, uint8_t voice)
{
  if (chord >= cfg::kSynthChords) chord = cfg::kSynthChords - 1;
  if (voice >= cfg::kSynthVoices) voice = cfg::kSynthVoices - 1;
  uint16_t hz = pgm_read_word(&kChordHz[chord][voice]);
  return (uint16_t)((uint32_t)hz * (uint16_t)(1000 + kDetune[voice]) / 1000UL);
}

uint16_t chordHue(uint8_t chord)
{
  if (chord >= cfg::kSynthChords) chord = cfg::kSynthChords - 1;
  return pgm_read_word(&kChordHue[chord]);
}

// A soft triangle: half a second of swell from a quiet start (so the change from
// one chord to the next is a swell and not a gap), then eight minutes of steady
// tone, then a short fade. The program starts it again if it ever ends.
// Peak volume 85: three voices at full gain stay within the 9-bit range.
static const SoundStep kPad[] PROGMEM = {
  { 1000, 1000, 500, 40, 85, WAVE_TRIANGLE },
  { 1000, 1000, 60000, 85, 85, WAVE_TRIANGLE },
  { 1000, 1000, 60000, 85, 85, WAVE_TRIANGLE },
  { 1000, 1000, 60000, 85, 85, WAVE_TRIANGLE },
  { 1000, 1000, 60000, 85, 85, WAVE_TRIANGLE },
  { 1000, 1000, 60000, 85, 85, WAVE_TRIANGLE },
  { 1000, 1000, 60000, 85, 85, WAVE_TRIANGLE },
  { 1000, 1000, 60000, 85, 85, WAVE_TRIANGLE },
  { 1000, 1000, 60000, 85, 85, WAVE_TRIANGLE },
  { 1000, 1000, 500, 85, 0, WAVE_TRIANGLE },
};

const SoundStep *chordSteps(uint8_t &count)
{
  count = (uint8_t)(sizeof(kPad) / sizeof(kPad[0]));
  return kPad;
}

#ifndef ARDUINO
const char *chordName(uint8_t chord)
{
  static const char *const names[cfg::kSynthChords] = { "C", "Am", "F", "G", "Em" };
  return names[chord < cfg::kSynthChords ? chord : 0];
}
#endif
