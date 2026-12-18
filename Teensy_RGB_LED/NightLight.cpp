#include "NightLight.h"
#include "ProgState.h"
#include "Config.h"
#include "Color.h"

uint8_t nightLevel(uint16_t potValue)
{
  uint8_t g = gamma8((uint8_t)(potValue >> 2));
  return g < cfg::kNightMinLevel ? cfg::kNightMinLevel : g;
}

// One colour channel at the given level: channel * level / 255, rounded.
static uint8_t scaled(uint8_t channel, uint16_t level)
{
  return (uint8_t)((channel * level + 127) / 255);
}

static void show(Ctx &c)
{
  const NightState &s = g_progState.night;
  uint32_t colour = s.sun ? cfg::kNightSun : cfg::kNightMoon;
  uint16_t level = nightLevel(c.pot.value());

  // After the idle time the light fades out linearly, then stays off.
  unsigned long idle = c.now - s.lastInput;
  if (idle >= cfg::kNightIdleMs) {
    unsigned long fade = idle - cfg::kNightIdleMs;
    if (fade >= cfg::kNightFadeMs) {
      level = 0;
    } else {
      level = (uint16_t)((level * (cfg::kNightFadeMs - fade)) / cfg::kNightFadeMs);
    }
  }

  uint8_t r = scaled((uint8_t)(colour >> 16), level);
  uint8_t g = scaled((uint8_t)(colour >> 8), level);
  uint8_t b = scaled((uint8_t)colour, level);
  c.leds.set(0, r); c.leds.set(1, g); c.leds.set(2, b);   // both LEDs show the same colour
  c.leds.set(3, r); c.leds.set(4, g); c.leds.set(5, b);
}

void nightStart(Ctx &c)
{
  NightState &s = g_progState.night;
  s.sun = false;
  s.lastInput = c.now;
  s.pausedAt = c.now;
  show(c);
}

void nightPause(Ctx &c)
{
  g_progState.night.pausedAt = c.now;
}

void nightResume(Ctx &c)
{
  // The idle clock stands still while the selection mode is open.
  NightState &s = g_progState.night;
  s.lastInput += c.now - s.pausedAt;
  show(c);
}

void nightUpdate(Ctx &c)
{
  NightState &s = g_progState.night;
  if (c.shortPress) {
    s.sun = !s.sun;
    s.lastInput = c.now;
  }
  if (c.potMoved) s.lastInput = c.now;
  show(c);
}
