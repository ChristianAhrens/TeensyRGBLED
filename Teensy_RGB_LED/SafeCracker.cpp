#include "SafeCracker.h"
#include "ProgState.h"
#include "Config.h"
#include "Audio.h"
#include "Sounds.h"
#include "Color.h"

static const uint16_t kSpan = cfg::kSafeFarCounts - cfg::kSafeWindowHalf;   // counts from the window edge to fully cold

static uint16_t absDiff(uint16_t a, uint16_t b)
{
  return a > b ? a - b : b - a;
}

uint16_t safeDistance(uint16_t pot, uint16_t target)
{
  uint16_t d = absDiff(pot, target);
  return d > cfg::kSafeWindowHalf ? d - cfg::kSafeWindowHalf : 0;
}

unsigned long safeTickMs(uint16_t distance)
{
  if (distance >= kSpan) return cfg::kSafeTickFarMs;
  return cfg::kSafeTickNearMs +
         (cfg::kSafeTickFarMs - cfg::kSafeTickNearMs) * distance / kSpan;
}

uint16_t safeHue(uint16_t distance)
{
  if (distance >= kSpan) return 1024;
  return (uint16_t)((uint32_t)distance * 1024 / kSpan);
}

void safeDraw(Random &rng, uint16_t target[3])
{
  const uint16_t lo = cfg::kSafeEdge, hi = 1023 - cfg::kSafeEdge;
  for (uint8_t attempt = 0; attempt < 100; attempt++) {
    for (uint8_t i = 0; i < 3; i++) target[i] = (uint16_t)(lo + rng.below16(hi - lo + 1));
    if (absDiff(target[0], target[1]) >= cfg::kSafeMinSeparation &&
        absDiff(target[0], target[2]) >= cfg::kSafeMinSeparation &&
        absDiff(target[1], target[2]) >= cfg::kSafeMinSeparation) return;
  }
  // Practically never reached: evenly spread numbers always satisfy the rule.
  target[0] = 200; target[1] = 512; target[2] = 824;
}

static void play(Ctx &c, uint8_t voice, const SoundRef &s)
{
  if (c.audio) c.audio->play(voice, s.steps, s.count, c.now);
}

static uint8_t scaled(uint8_t channel, uint8_t level)
{
  return (uint8_t)((channel * (uint16_t)level + 127) / 255);
}

static void setLed(Ctx &c, uint8_t led, uint8_t r, uint8_t g, uint8_t b)
{
  c.leds.set(led * 3 + 0, r);
  c.leds.set(led * 3 + 1, g);
  c.leds.set(led * 3 + 2, b);
}

static void showProgress(Ctx &c, uint8_t found)
{
  uint8_t level = cfg::kSafeProgressLevels[found > 3 ? 3 : found];
  uint32_t col = cfg::kSafeProgressColour;
  setLed(c, 1, scaled((uint8_t)(col >> 16), level), scaled((uint8_t)(col >> 8), level), scaled((uint8_t)col, level));
}

static void show(Ctx &c)
{
  const SafeState &s = g_progState.safe;

  if (s.found >= 3) {
    // The safe opens: both LEDs run round the hue wheel, offset by half a turn.
    unsigned long t = c.now - s.celebStart;
    uint16_t hue = (uint16_t)((t * 3 * kHueSteps / cfg::kSafeCelebrationMs) % kHueSteps);   // three turns
    uint8_t r, g, b;
    uint8_t level = gamma8(255);
    hueToRgb(hue, r, g, b);
    setLed(c, 0, scaled(r, level), scaled(g, level), scaled(b, level));
    hueToRgb((uint16_t)(hue + kHueSteps / 2), r, g, b);
    setLed(c, 1, scaled(r, level), scaled(g, level), scaled(b, level));
    return;
  }

  bool flash = s.flashStart != 0 && c.now - s.flashStart < cfg::kSafeNopeFlashMs;
  if (flash) {
    uint8_t w = gamma8(160);
    setLed(c, 0, w, w, w);
  } else {
    uint8_t r, g, b;
    hueToRgb(safeHue(safeDistance(c.pot.value(), s.target[s.found])), r, g, b);
    uint8_t level = gamma8(cfg::kSafeHintLevel);
    setLed(c, 0, scaled(r, level), scaled(g, level), scaled(b, level));
  }
  showProgress(c, s.found);
}

void safeStart(Ctx &c)
{
  SafeState &s = g_progState.safe;
  safeDraw(c.rng, s.target);
  s.found = 0;
  s.lastTick = c.now;
  s.flashStart = 0;
  s.celebStart = 0;
  s.pausedAt = c.now;
  if (c.audio) c.audio->prepare(c.now);
  show(c);
}

void safePause(Ctx &c)
{
  g_progState.safe.pausedAt = c.now;
}

void safeResume(Ctx &c)
{
  // Timers stand still while the selection mode is open; the combination is kept.
  SafeState &s = g_progState.safe;
  unsigned long gap = c.now - s.pausedAt;
  s.lastTick += gap;
  s.celebStart += gap;
  if (s.flashStart != 0) s.flashStart += gap;
  show(c);
}

void safeUpdate(Ctx &c)
{
  SafeState &s = g_progState.safe;

  if (s.found >= 3) {
    // The safe is opening: presses and ticks wait until the celebration is over.
    if (c.now - s.celebStart >= cfg::kSafeCelebrationMs) {
      safeDraw(c.rng, s.target);
      s.found = 0;
      s.lastTick = c.now;
      s.flashStart = 0;
    }
    show(c);
    return;
  }

  uint16_t d = safeDistance(c.pot.value(), s.target[s.found]);

  if (c.shortPress) {
    if (d == 0) {
      s.found++;
      if (s.found >= 3) {
        s.celebStart = c.now;
        if (c.audio) c.audio->stop(0);
        play(c, 1, kSoundSafeFanfare);
      } else {
        play(c, 1, kSoundSafeFound);
      }
      s.lastTick = c.now;
    } else {
      s.flashStart = c.now;
      play(c, 1, kSoundSafeNope);
    }
  } else if (c.now - s.lastTick >= safeTickMs(d)) {
    s.lastTick = c.now;
    play(c, 0, kSoundTick);
  }

  if (s.flashStart != 0 && c.now - s.flashStart >= cfg::kSafeNopeFlashMs) s.flashStart = 0;
  show(c);
}
