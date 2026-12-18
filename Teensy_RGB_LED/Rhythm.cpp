#include "Rhythm.h"
#include "ProgState.h"
#include "Config.h"
#include "Audio.h"
#include "Sounds.h"
#include "Color.h"

// Presets from sparse to busy, see docs/design.md. Zone 0 is silent.
static const uint16_t kBankA[cfg::kRhythmZones] PROGMEM = {   // low thump
  0x0000, 0x0001, 0x0101, 0x1111, 0x1449, 0x4545, 0x4D4D, 0xB5AD,
};
static const uint16_t kBankB[cfg::kRhythmZones] PROGMEM = {   // high tick
  0x0000, 0x1010, 0x4444, 0x5555, 0x555D, 0x7575, 0x76ED, 0xFFFF,
};

uint16_t rhythmPattern(uint8_t bank, uint8_t zone)
{
  if (zone >= cfg::kRhythmZones) zone = cfg::kRhythmZones - 1;
  return pgm_read_word(bank == 0 ? &kBankA[zone] : &kBankB[zone]);
}

uint8_t rhythmGain(uint8_t level)
{
  // Squared, so the lower half of the pot is not almost the same as loud.
  return (uint8_t)(((uint16_t)level * level) / 255);
}

static void applyGains(Ctx &c)
{
  const RhythmState &s = g_progState.rhythm;
  if (!c.audio) return;
  c.audio->setGain(0, rhythmGain(s.level[0]));
  c.audio->setGain(1, rhythmGain(s.level[1]));
}

// Flash brightness (pot scale) of pattern 'p' at the moment 'now'.
static uint8_t flash(const RhythmState &s, uint8_t p, unsigned long now)
{
  bool editing = (s.state & 1) == p && s.state < 2;       // this pattern is being edited
  bool volume = (s.state & 1) == p && s.state >= 2;       // this pattern's volume is being edited
  unsigned long decay = editing ? cfg::kRhythmEditMs : cfg::kRhythmFlashMs;
  uint16_t peak = editing ? cfg::kRhythmEditPeak : cfg::kRhythmFlashPeak;
  if (volume) peak = (uint16_t)(60 + (uint16_t)s.level[p] * 195 / 255);   // the flash shows the volume

  uint16_t level = volume ? cfg::kRhythmGlow : 0;          // volume editing keeps a steady glow
  unsigned long age = now - s.lastHit[p];
  if (age < decay) {
    uint16_t f = (uint16_t)(peak * (decay - age) / decay);
    if (f > level) level = f;
  }
  return (uint8_t)(level > 255 ? 255 : level);
}

static void show(Ctx &c)
{
  const RhythmState &s = g_progState.rhythm;
  c.leds.clear();
  for (uint8_t p = 0; p < 2; p++) {
    uint8_t r, g, b;
    hueToRgb(p == 0 ? cfg::kRhythmHueA : cfg::kRhythmHueB, r, g, b);
    uint8_t level = gamma8(flash(s, p, c.now));
    c.leds.set(p * 3 + 0, (uint8_t)((r * (uint16_t)level + 127) / 255));
    c.leds.set(p * 3 + 1, (uint8_t)((g * (uint16_t)level + 127) / 255));
    c.leds.set(p * 3 + 2, (uint8_t)((b * (uint16_t)level + 127) / 255));
  }
}

void rhythmStart(Ctx &c)
{
  RhythmState &s = g_progState.rhythm;
  s.state = 0;
  s.zone[0] = cfg::kRhythmDefaultZoneA;
  s.zone[1] = cfg::kRhythmDefaultZoneB;
  s.level[0] = cfg::kRhythmDefaultLevel;
  s.level[1] = cfg::kRhythmDefaultLevel;
  s.step = 0;
  s.armed = false;                       // the defaults sound until the pot is touched
  s.nextStep = c.now + cfg::kRhythmStartDelayMs;
  s.lastHit[0] = s.lastHit[1] = c.now - 1000;
  s.pausedAt = c.now;
  if (c.audio) c.audio->prepare(c.now);
  applyGains(c);
  show(c);
}

void rhythmPause(Ctx &c)
{
  g_progState.rhythm.pausedAt = c.now;
  // The selection sounds share the voices, so they get the full gain.
  if (c.audio) {
    c.audio->setGain(0, 255);
    c.audio->setGain(1, 255);
  }
}

void rhythmResume(Ctx &c)
{
  RhythmState &s = g_progState.rhythm;
  unsigned long gap = c.now - s.pausedAt;
  s.nextStep += gap;                     // the beat stands still while the selection mode is open
  s.lastHit[0] += gap;
  s.lastHit[1] += gap;
  s.armed = false;                       // the pot must not edit until it is moved again
  applyGains(c);
  show(c);
}

// Plays a hit of pattern p: its drum sound on its own voice.
static void hit(Ctx &c, uint8_t p)
{
  RhythmState &s = g_progState.rhythm;
  s.lastHit[p] = c.now;
  if (!c.audio) return;
  c.audio->prepare(c.now);               // keeps the output awake, so no hit is late
  const SoundRef &drum = p == 0 ? kSoundKick : kSoundTick;
  c.audio->play(p, drum.steps, drum.count, c.now);
}

void rhythmUpdate(Ctx &c)
{
  RhythmState &s = g_progState.rhythm;
  if (c.potMoved) s.armed = true;

  if (c.shortPress) {
    s.state = (uint8_t)((s.state + 1) % 4);
    s.armed = true;                      // the value jumps to the pot position
  }

  if (s.armed) {
    uint16_t pot = c.pot.value();
    if (s.state < 2) {
      uint8_t p = s.state;
      s.zone[p] = c.pot.zone(cfg::kRhythmZones, s.zone[p]);
    } else {
      uint8_t p = (uint8_t)(s.state - 2);
      s.level[p] = (uint8_t)(pot >> 2);
      applyGains(c);
    }
  }

  // The step clock advances by exactly one step each time, so it never drifts.
  if ((long)(c.now - s.nextStep) >= 0) {
    uint8_t step = s.step;
    s.step = (uint8_t)((s.step + 1) % cfg::kRhythmSteps);
    s.nextStep += cfg::kRhythmStepMs;
    for (uint8_t p = 0; p < 2; p++) {
      if (rhythmPattern(p, s.zone[p]) & (1U << step)) hit(c, p);
    }
  }
  show(c);
}
