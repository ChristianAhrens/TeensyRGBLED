#include "Drums.h"
#include "ProgState.h"
#include "Config.h"
#include "Audio.h"
#include "Sounds.h"
#include "DrumPatterns.h"
#include "Volume.h"
#include "Settle.h"
#include "Visual.h"
#include "Color.h"

// One voice per drum, in the order of enum Drum: kick, snare, hat, tom.
static const SoundRef *const kDrumSounds[kDrumCount] = { &kSoundKick, &kSoundSnare, &kSoundHat, &kSoundTom };
// The balance between the drums at full loudness (0..255).
static const uint8_t kDrumBalance[kDrumCount] = { 255, 200, 120, 220 };
// How the LEDs flash for each drum: peak brightness and how long it takes to fade.
static const uint8_t kFlashPeak[kDrumCount] = { 255, 255, 170, 255 };
static const unsigned long kFlashMs[kDrumCount] = { 130, 130, 55, 160 };
// The colour of each flash: a hue, or white for the hat (hue 0xFFFF).
static const uint16_t kFlashHue[kDrumCount] = { 0, 256, 0xFFFF, 100 };

static void applyGains(Ctx &c)
{
  if (!c.audio) return;
  uint8_t gain = g_progState.drums.gain;
  for (uint8_t d = 0; d < kDrumCount; d++) {
    c.audio->setGain(d, (uint8_t)((uint16_t)kDrumBalance[d] * gain / 255));
  }
}

// The brightness (pot scale) of drum d's flash now.
static uint8_t flash(const DrumState &s, uint8_t d, unsigned long now)
{
  unsigned long age = now - s.lastHit[d];
  if (age >= kFlashMs[d]) return 0;
  return (uint8_t)(kFlashPeak[d] * (kFlashMs[d] - age) / kFlashMs[d]);
}

static void addFlash(uint16_t rgb[3], const DrumState &s, uint8_t d, unsigned long now)
{
  uint8_t f = flash(s, d, now);
  if (f == 0) return;
  uint8_t level = gamma8(f);
  uint8_t r, g, b;
  if (kFlashHue[d] == 0xFFFF) {
    r = g = b = level;
    ledBalance(r, g, b);
  } else {
    ledColour(kFlashHue[d], level, r, g, b);
  }
  rgb[0] += r; rgb[1] += g; rgb[2] += b;
}

// Both LEDs glow in the pattern's colour: dimly while the pattern is chosen, as
// bright as the loudness while the loudness is set. Over the glow the drums
// flash: kick (red) and tom (orange) on LED 1, snare (yellow) and hat (white) on LED 2.
static void show(Ctx &c)
{
  const DrumState &s = g_progState.drums;
  uint8_t glow = ledLevel(s.edit == 0 ? cfg::kDrumGlow : s.gain);
  uint8_t gr, gg, gb;
  ledColour(drumHue(s.pattern), glow, gr, gg, gb);
  for (uint8_t led = 0; led < 2; led++) {
    uint16_t rgb[3] = { gr, gg, gb };
    addFlash(rgb, s, led == 0 ? DRUM_KICK : DRUM_SNARE, c.now);
    addFlash(rgb, s, led == 0 ? DRUM_TOM : DRUM_HAT, c.now);
    for (uint8_t k = 0; k < 3; k++) c.leds.set(led * 3 + k, (uint8_t)(rgb[k] > 255 ? 255 : rgb[k]));
  }
}

void drumsStart(Ctx &c)
{
  DrumState &s = g_progState.drums;
  s.edit = 0;
  s.pattern = cfg::kDrumDefaultPattern;
  s.gain = cfg::kDrumDefaultGain;
  s.armed = false;                       // the default pattern plays until the pot is moved
  settleReset(s.pick, s.pattern, c.now);
  s.step = 0;
  s.nextStep = c.now + cfg::kDrumStartDelayMs;
  for (uint8_t d = 0; d < kDrumCount; d++) s.lastHit[d] = c.now - 1000;
  if (c.audio) c.audio->prepare(c.now);
  applyGains(c);
  show(c);
}

void drumsUpdate(Ctx &c)
{
  DrumState &s = g_progState.drums;
  if (c.potMoved) s.armed = true;

  if (c.shortPress) {
    s.edit ^= 1;                         // pattern <-> loudness
    s.armed = false;                     // the knob takes over only when it is moved
    settleReset(s.pick, s.pattern, c.now);
  }
  if (s.armed) {
    if (s.edit == 0) {
      uint8_t zone = c.pot.zone(cfg::kDrumPatterns, s.pick.pending);
      s.pattern = settleUpdate(s.pick, zone, s.pattern, c.now, cfg::kPickSettleMs);
    }
    else s.gain = volumeGain(c.pot.value());
  }
  applyGains(c);

  // The step clock advances by exactly one step each time, so it never drifts.
  // A new pattern (and its tempo) takes effect at the next step.
  if ((long)(c.now - s.nextStep) >= 0) {
    uint8_t step = s.step;
    s.step = (uint8_t)((s.step + 1) % cfg::kDrumSteps);
    s.nextStep += drumStepMs(s.pattern);
    if (c.audio) c.audio->prepare(c.now);   // keeps the output awake, so no hit is late
    for (uint8_t d = 0; d < kDrumCount; d++) {
      if (!((drumMask(s.pattern, d) >> step) & 1U)) continue;
      s.lastHit[d] = c.now;
      if (c.audio) c.audio->play(d, kDrumSounds[d]->steps, kDrumSounds[d]->count, c.now);
    }
  }
  show(c);
}
