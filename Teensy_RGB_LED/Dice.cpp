#include "Dice.h"
#include "ProgState.h"
#include "Config.h"
#include "Audio.h"
#include "Sounds.h"

static const uint8_t kPreview = 0, kRolling = 1, kResult = 2;
static const uint8_t kZones = 5;    // 2..6 sides

uint8_t diceHops(uint8_t sides, uint8_t winner)
{
  // The light starts on channel 0 and moves one channel per hop, so after
  // 'hops' hops it stands on hops % sides. Pick the first count that is the winner.
  uint8_t base = cfg::kDiceBaseHops;
  uint8_t extra = (uint8_t)((winner + sides - (base % sides)) % sides);
  return (uint8_t)(base + extra);
}

unsigned long diceHopMs(uint8_t hop, uint8_t hops)
{
  // Quadratic slow-down, like a roulette ball.
  unsigned long last = hops > 1 ? hops - 1 : 1;
  return cfg::kDiceHopFirstMs + cfg::kDiceHopSpreadMs * hop * hop / (last * last);
}

static void tick(Ctx &c)
{
  if (c.audio) c.audio->play(0, kSoundTick.steps, kSoundTick.count, c.now);
}

static void showChannel(Ctx &c, uint8_t channel, uint8_t value)
{
  c.leds.set(channel, value);
}

static void show(Ctx &c)
{
  const DiceState &s = g_progState.dice;
  c.leds.clear();
  if (s.phase == kPreview) {
    for (uint8_t i = 0; i < s.sides; i++) showChannel(c, i, cfg::kDicePreviewLevel);
  } else if (s.phase == kRolling) {
    showChannel(c, s.hop % s.sides, 255);
  } else {
    showChannel(c, s.winner, 255);
  }
}

// The pot picks the number of sides. A change shows the new preview and ticks.
static void readSides(Ctx &c, bool tickOnChange)
{
  DiceState &s = g_progState.dice;
  uint8_t zone = c.pot.zone(kZones, s.zone);
  if (zone == s.zone) return;
  s.zone = zone;
  s.sides = (uint8_t)(zone + cfg::kDiceMinSides);
  s.phase = kPreview;
  if (tickOnChange) tick(c);
}

void diceStart(Ctx &c)
{
  DiceState &s = g_progState.dice;
  s.phase = kPreview;
  s.zone = PotLogic::kNoZone;
  s.armed = true;
  s.hops = 0;
  s.hop = 0;
  s.winner = 0;
  s.nextHop = 0;
  s.pausedAt = c.now;
  readSides(c, false);
  show(c);
}

void dicePause(Ctx &c)
{
  g_progState.dice.pausedAt = c.now;
}

void diceResume(Ctx &c)
{
  // The pot was used for the selection: it must not change the number of
  // sides until it is moved again. A roll in progress carries on.
  DiceState &s = g_progState.dice;
  s.armed = false;
  s.nextHop += c.now - s.pausedAt;
  show(c);
}

void diceUpdate(Ctx &c)
{
  DiceState &s = g_progState.dice;
  if (c.potMoved) s.armed = true;

  if (s.phase == kRolling) {
    // Presses and the pot are ignored until the roll is over.
    if ((long)(c.now - s.nextHop) >= 0) {
      s.hop++;
      if (s.hop >= s.hops) {
        s.phase = kResult;
        s.armed = false;     // pot turns during the roll must not replace the result
        if (c.audio) {
          const SoundRef &j = kDiceJingles[s.winner];
          c.audio->play(1, j.steps, j.count, c.now);
        }
      } else {
        s.nextHop += diceHopMs(s.hop, s.hops);
        tick(c);
      }
    }
  } else {
    if (s.armed) readSides(c, true);
    if (c.shortPress) {
      s.winner = c.rng.below(s.sides);
      s.hops = diceHops(s.sides, s.winner);
      s.hop = 0;
      s.phase = kRolling;
      s.nextHop = c.now + cfg::kDiceWindupMs + diceHopMs(0, s.hops);
      if (c.audio) c.audio->prepare(c.now);
      tick(c);
    }
  }
  show(c);
}
