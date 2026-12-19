#include "Groove.h"
#include "ProgState.h"
#include "Config.h"
#include "Audio.h"
#include "Sounds.h"
#include "Color.h"
#include "GroovePatterns.h"
#include "SynthSounds.h"

// Voices: 0 and 1 = the two synth lines, 2 = kick, 3 = snare.
static const uint8_t kVoiceKick = 2;
static const uint8_t kVoiceSnare = 3;

static void applyGains(Ctx &c)
{
  if (!c.audio) return;
  c.audio->setGain(0, cfg::kGrooveGainSynth);
  c.audio->setGain(1, cfg::kGrooveGainSynth);
  c.audio->setGain(kVoiceKick, cfg::kGrooveGainKick);
  c.audio->setGain(kVoiceSnare, cfg::kGrooveGainSnare);
}

// Brightness (pot scale) of the flash of drum d (0 kick, 1 snare) at the moment 'now'.
static uint8_t flash(const GrooveState &s, uint8_t d, unsigned long now)
{
  bool editBeat = s.edit == 1;
  unsigned long decay = editBeat ? cfg::kGrooveEditMs : cfg::kGrooveFlashMs;
  uint16_t peak = editBeat ? cfg::kGrooveEditPeak : cfg::kGrooveFlashPeak;
  unsigned long age = now - s.lastHit[d];
  if (age >= decay) return 0;
  return (uint8_t)(peak * (decay - age) / decay);
}

// Each LED shows the colour of the last note of its line, glows softly, and a
// drum hit (kick on LED 1, snare on LED 2) flashes it.
static void show(Ctx &c)
{
  const GrooveState &s = g_progState.groove;
  uint8_t glow = s.edit == 0 ? cfg::kGrooveGlowSynth : cfg::kGrooveGlowBeat;
  for (uint8_t line = 0; line < 2; line++) {
    uint8_t r, g, b;
    hueToRgb((uint16_t)((uint32_t)s.note[line] * kHueSteps / cfg::kSynthNotes), r, g, b);
    uint8_t f = flash(s, line, c.now);
    uint8_t level = gamma8(f > glow ? f : glow);
    c.leds.set(line * 3 + 0, (uint8_t)((r * (uint16_t)level + 127) / 255));
    c.leds.set(line * 3 + 1, (uint8_t)((g * (uint16_t)level + 127) / 255));
    c.leds.set(line * 3 + 2, (uint8_t)((b * (uint16_t)level + 127) / 255));
  }
}

void grooveStart(Ctx &c)
{
  GrooveState &s = g_progState.groove;
  s.edit = 0;
  s.zone[0] = cfg::kGrooveDefaultSynth;
  s.zone[1] = cfg::kGrooveDefaultBeat;
  s.step = 0;
  s.armed = false;                       // the defaults play until the pot is touched
  s.note[0] = 5;                         // the colours before the first notes
  s.note[1] = 0;
  s.nextStep = c.now + cfg::kGrooveStartDelayMs;
  s.lastHit[0] = s.lastHit[1] = c.now - 1000;
  if (c.audio) c.audio->prepare(c.now);
  show(c);
}

static void playNote(Ctx &c, uint8_t line, uint8_t note)
{
  GrooveState &s = g_progState.groove;
  s.note[line] = note;
  if (!c.audio) return;
  uint8_t count;
  const SoundStep *steps = synthSteps(grooveInstrument(s.zone[0], line), count);
  c.audio->play(line, steps, count, c.now, synthNoteHz(note));
}

static void playDrum(Ctx &c, uint8_t drum)
{
  GrooveState &s = g_progState.groove;
  s.lastHit[drum] = c.now;
  if (!c.audio) return;
  const SoundRef &sound = drum == 0 ? kSoundKick : kSoundSnare;
  c.audio->play(drum == 0 ? kVoiceKick : kVoiceSnare, sound.steps, sound.count, c.now);
}

void grooveUpdate(Ctx &c)
{
  GrooveState &s = g_progState.groove;
  if (c.potMoved) s.armed = true;

  if (c.shortPress) {
    s.edit ^= 1;
    s.armed = true;                      // the preset jumps to the pot position
  }
  if (s.armed) {
    s.zone[s.edit] = c.pot.zone(cfg::kGroovePresets, s.zone[s.edit]);
  }

  // The step clock advances by exactly one step each time, so it never drifts.
  // Notes and drums start on the step, so everything stays on the beat grid.
  if ((long)(c.now - s.nextStep) >= 0) {
    uint8_t step = s.step;
    s.step = (uint8_t)((s.step + 1) % cfg::kGrooveSteps);
    s.nextStep += cfg::kGrooveStepMs;
    if (c.audio) {
      c.audio->prepare(c.now);           // keeps the output awake, so no hit is late
      applyGains(c);
    }
    for (uint8_t line = 0; line < 2; line++) {
      uint8_t note = grooveNote(s.zone[0], line, step);
      if (note != kGrooveRest) playNote(c, line, note);
    }
    if (grooveKick(s.zone[1]) & (1U << step)) playDrum(c, 0);
    if (grooveSnare(s.zone[1]) & (1U << step)) playDrum(c, 1);
  }
  show(c);
}
