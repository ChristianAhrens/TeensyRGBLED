#include "Synth.h"
#include "ProgState.h"
#include "Config.h"
#include "Audio.h"
#include "Color.h"
#include "AudioCore.h"

// C major pentatonic from C5 to A7. The pot is split into 15 zones, one per note.
static const uint16_t kNoteHz[cfg::kSynthNotes] PROGMEM = {
  523, 587, 659, 784, 880,
  1047, 1175, 1319, 1568, 1760,
  2093, 2349, 2637, 3136, 3520,
};

uint16_t synthNoteHz(uint8_t note)
{
  return pgm_read_word(&kNoteHz[note < cfg::kSynthNotes ? note : cfg::kSynthNotes - 1]);
}

// Instruments. The step frequencies are per-mille of the note (1000 = the note
// itself), so each instrument is a few steps in flash for all 15 notes.
// All values are untuned starting points.

// 1 Beep: a clean square with a short decay.
static const SoundStep kBeep[] PROGMEM = {
  { 1000, 1000, 40, 230, 200, WAVE_SQUARE },
  { 1000, 1000, 200, 200, 0, WAVE_SQUARE },
};
// 2 Pluck: fast attack, quick decay.
static const SoundStep kPluck[] PROGMEM = {
  { 1000, 1000, 6, 0, 255, WAVE_PULSE },
  { 1000, 1000, 90, 255, 70, WAVE_PULSE },
  { 1000, 1000, 160, 70, 0, WAVE_PULSE },
};
// 3 Bell: two voices, a little detuned from each other, with a long decay.
static const SoundStep kBellA[] PROGMEM = {
  { 1000, 1000, 8, 0, 210, WAVE_TRIANGLE },
  { 1000, 1000, 1000, 210, 0, WAVE_TRIANGLE },
};
static const SoundStep kBellB[] PROGMEM = {
  { 1007, 1007, 8, 0, 150, WAVE_TRIANGLE },
  { 1007, 1007, 1000, 150, 0, WAVE_TRIANGLE },
};
// 4 Pad: slow attack, a sustained tone with vibrato, then a release.
static const SoundStep kPad[] PROGMEM = {
  { 1000, 1000, 140, 0, 200, WAVE_TRIANGLE },
  { 1000, 1008, 90, 200, 200, WAVE_TRIANGLE },
  { 1008, 1000, 90, 200, 200, WAVE_TRIANGLE },
  { 1000, 992, 90, 200, 200, WAVE_TRIANGLE },
  { 992, 1000, 90, 200, 200, WAVE_TRIANGLE },
  { 1000, 1008, 90, 200, 200, WAVE_TRIANGLE },
  { 1008, 1000, 90, 200, 200, WAVE_TRIANGLE },
  { 1000, 992, 90, 200, 200, WAVE_TRIANGLE },
  { 992, 1000, 90, 200, 200, WAVE_TRIANGLE },
  { 1000, 1000, 400, 200, 0, WAVE_TRIANGLE },
};

#define COUNT(a) ((uint8_t)(sizeof(a) / sizeof((a)[0])))

static const uint8_t kInstruments = 4;

static void playNote(Ctx &c, uint8_t note)
{
  SynthState &s = g_progState.synth;
  s.note = note;
  if (!c.audio) return;
  uint16_t hz = synthNoteHz(note);
  c.audio->prepare(c.now);               // keep the output awake while the owner plays
  switch (s.instrument) {
    case 0: c.audio->play(s.nextVoice, kBeep, COUNT(kBeep), c.now, hz); s.nextVoice ^= 1; break;
    case 1: c.audio->play(s.nextVoice, kPluck, COUNT(kPluck), c.now, hz); s.nextVoice ^= 1; break;
    case 2:
      c.audio->play(0, kBellA, COUNT(kBellA), c.now, hz);
      c.audio->play(1, kBellB, COUNT(kBellB), c.now, hz);
      break;
    default: c.audio->play(s.nextVoice, kPad, COUNT(kPad), c.now, hz); s.nextVoice ^= 1; break;
  }
}

// Both LEDs show the hue of the current note, as bright as the loudest voice.
static void show(Ctx &c)
{
  const SynthState &s = g_progState.synth;
  uint8_t level = 0;
  if (c.audio) {
    uint8_t a0 = c.audio->core().amp(0), a1 = c.audio->core().amp(1);
    level = gamma8(a0 > a1 ? a0 : a1);
  }
  uint8_t r, g, b;
  hueToRgb((uint16_t)((uint32_t)s.note * kHueSteps / cfg::kSynthNotes), r, g, b);
  r = (uint8_t)((r * (uint16_t)level + 127) / 255);
  g = (uint8_t)((g * (uint16_t)level + 127) / 255);
  b = (uint8_t)((b * (uint16_t)level + 127) / 255);
  c.leds.set(0, r); c.leds.set(1, g); c.leds.set(2, b);
  c.leds.set(3, r); c.leds.set(4, g); c.leds.set(5, b);
}

void synthStart(Ctx &c)
{
  SynthState &s = g_progState.synth;
  s.instrument = 0;
  s.zone = c.pot.zone(cfg::kSynthNotes, PotLogic::kNoZone);   // no note until the pot moves on
  s.note = s.zone;
  s.nextVoice = 0;
  s.armed = true;
  if (c.audio) c.audio->prepare(c.now);
  show(c);
}

void synthPause(Ctx &)
{
}

void synthResume(Ctx &c)
{
  // The pot was used for the selection: it must not play a note until it is moved again.
  g_progState.synth.armed = false;
  show(c);
}

void synthUpdate(Ctx &c)
{
  SynthState &s = g_progState.synth;
  if (c.potMoved) s.armed = true;

  if (c.shortPress) {
    s.instrument = (uint8_t)((s.instrument + 1) % kInstruments);
    playNote(c, cfg::kSynthDemoNote);          // the demo note, so the new sound is heard
  } else if (s.armed) {
    uint8_t zone = c.pot.zone(cfg::kSynthNotes, s.zone);
    if (zone != s.zone) {
      s.zone = zone;
      playNote(c, zone);
    }
  }
  show(c);
}
