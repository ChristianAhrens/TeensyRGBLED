#include "Synth.h"
#include "ProgState.h"
#include "Config.h"
#include "Audio.h"
#include "Color.h"
#include "SynthSounds.h"

static void playNote(Ctx &c, uint8_t note)
{
  SynthState &s = g_progState.synth;
  s.note = note;
  if (!c.audio) return;
  uint16_t hz = synthNoteHz(note);
  c.audio->prepare(c.now);               // keep the output awake while the owner plays
  uint8_t countMain, countSecond;
  const SoundStep *main = synthSteps(s.instrument, 0, countMain);
  const SoundStep *second = synthSteps(s.instrument, 1, countSecond);
  if (second) {
    // A two-voice instrument (the Bell) takes both voices.
    c.audio->play(0, main, countMain, c.now, hz);
    c.audio->play(1, second, countSecond, c.now, hz);
  } else {
    // A single-voice instrument takes the older voice, so the tail of the previous note keeps sounding.
    c.audio->play(s.nextVoice, main, countMain, c.now, hz);
    s.nextVoice ^= 1;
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
    s.instrument = (uint8_t)((s.instrument + 1) % kSynthInstrumentCount);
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
