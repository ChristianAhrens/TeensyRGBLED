#include "ColourStudio.h"
#include "ProgState.h"
#include "Config.h"
#include "Color.h"

// Steps: 0 colour of LED 1, 1 brightness of LED 1, 2 colour of LED 2,
// 3 brightness of LED 2, 4 nothing (steady). A short press steps on and wraps.
static const uint8_t kSteady = 4;

static uint8_t scaled(uint8_t channel, uint8_t level)
{
  return (uint8_t)((channel * (uint16_t)level + 127) / 255);
}

static void show(Ctx &c)
{
  const StudioState &s = g_progState.studio;

  // The edited LED flashes: full brightness for most of the cycle, then a dip.
  bool dip = false;
  if (s.step < kSteady) {
    unsigned long phase = (c.now - s.flashStart) % cfg::kStudioFlashPeriodMs;
    dip = phase >= cfg::kStudioFlashOnMs;
  }

  for (uint8_t led = 0; led < 2; led++) {
    uint8_t r, g, b;
    hueToRgb(s.hue[led], r, g, b);
    uint8_t level = gamma8(s.level[led]);
    if (dip && (s.step >> 1) == led) level = (uint8_t)((level * cfg::kStudioDipPercent + 50) / 100);
    c.leds.set(led * 3 + 0, scaled(r, level));
    c.leds.set(led * 3 + 1, scaled(g, level));
    c.leds.set(led * 3 + 2, scaled(b, level));
  }
}

// The value being edited follows the pot, once the pot has moved (or a press
// has just entered the step, which makes the value jump to the pot position).
static void applyPot(Ctx &c)
{
  StudioState &s = g_progState.studio;
  if (s.step >= kSteady || !s.armed) return;
  uint16_t pot = c.pot.value();
  uint8_t led = s.step >> 1;
  if ((s.step & 1) == 0) {
    s.hue[led] = (uint16_t)(((uint32_t)pot * kHueSteps) >> 10);   // 0..1534, linear
  } else {
    s.level[led] = (uint8_t)(pot >> 2);
  }
}

void studioStart(Ctx &c)
{
  StudioState &s = g_progState.studio;
  s.hue[0] = cfg::kStudioHueOrange;
  s.hue[1] = cfg::kStudioHueCyan;
  s.level[0] = cfg::kStudioDefaultLevel;
  s.level[1] = cfg::kStudioDefaultLevel;
  s.step = kSteady;
  s.armed = false;
  s.flashStart = c.now;
  show(c);
}

void studioPause(Ctx &)
{
}

void studioResume(Ctx &c)
{
  // The pot has been used for the selection, so it must not repaint the LED
  // until the owner touches it again.
  StudioState &s = g_progState.studio;
  s.armed = false;
  s.flashStart = c.now;
  show(c);
}

void studioUpdate(Ctx &c)
{
  StudioState &s = g_progState.studio;
  if (c.shortPress) {
    s.step = (uint8_t)((s.step + 1) % 5);
    s.flashStart = c.now;
    s.armed = true;                 // the value jumps to the pot position
  } else if (c.potMoved) {
    s.armed = true;
  }
  applyPot(c);
  show(c);
}
