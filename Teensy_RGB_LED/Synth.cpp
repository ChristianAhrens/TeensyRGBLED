#include "Synth.h"
#include "ProgState.h"
#include "Config.h"
#include "Audio.h"
#include "Chords.h"
#include "Volume.h"
#include "Settle.h"
#include "Visual.h"
#include "Color.h"

// Moves the shown hue towards the chord's colour, round the shorter way.
static void glideHue(SynthState &s, unsigned long now)
{
  int32_t dt = (int32_t)(now - s.hueTime);
  s.hueTime = now;
  int32_t target = chordHue(s.chord);
  int32_t d = target - (int32_t)s.hue;
  if (d > (int32_t)kHueSteps / 2) d -= kHueSteps;
  if (d < -(int32_t)kHueSteps / 2) d += kHueSteps;
  int32_t maxMove = dt * (int32_t)cfg::kSynthHueStepsPerSec / 1000;
  if (d > maxMove) d = maxMove;
  if (d < -maxMove) d = -maxMove;
  int32_t h = ((int32_t)s.hue + d + kHueSteps) % kHueSteps;
  s.hue = (uint16_t)h;
}

// Both LEDs show the chord's colour (LED 2 a little way round the wheel). While
// the chord is chosen they breathe, the two against each other, as bright as the
// loudness; while the loudness is set they hold steady, so the level can be read.
static void show(Ctx &c)
{
  const SynthState &s = g_progState.synth;
  uint8_t breath1 = 255, breath2 = 255;
  if (s.edit == 0) {
    uint8_t t = triangleWave(c.now, cfg::kSynthBreathMs);
    breath1 = (uint8_t)(cfg::kSynthBreathFloor + (uint16_t)t * (255 - cfg::kSynthBreathFloor) / 255);
    breath2 = (uint8_t)(cfg::kSynthBreathFloor + (uint16_t)(255 - t) * (255 - cfg::kSynthBreathFloor) / 255);
  }
  uint8_t breaths[2] = { breath1, breath2 };
  for (uint8_t led = 0; led < 2; led++) {
    uint8_t level = ledLevel((uint8_t)((uint16_t)s.gain * breaths[led] / 255));
    uint8_t r, g, b;
    ledColour((uint16_t)(s.hue + led * cfg::kSynthHueOffset), level, r, g, b);
    c.leds.set(led * 3 + 0, r);
    c.leds.set(led * 3 + 1, g);
    c.leds.set(led * 3 + 2, b);
  }
}

// The chord uses voices 1 to 3. Voice 0 is left to the switching sound, which
// is still playing when the program starts.
static const uint8_t kFirstVoice = 1;

static void applyGain(Ctx &c)
{
  if (!c.audio) return;
  for (uint8_t v = 0; v < cfg::kSynthVoices; v++) c.audio->setGain(kFirstVoice + v, g_progState.synth.gain);
}

// Every voice plays the note of the current chord. A voice whose note did not
// change keeps sounding, so only the voices that move are started again, and
// they swell in from a quiet start. A voice that has run out is started again.
static void playChord(Ctx &c)
{
  if (!c.audio) return;
  SynthState &s = g_progState.synth;
  uint8_t count;
  const SoundStep *steps = chordSteps(count);
  for (uint8_t v = 0; v < cfg::kSynthVoices; v++) {
    uint16_t hz = chordHz(s.chord, v);
    if (s.voiceHz[v] != hz || !c.audio->busy(kFirstVoice + v)) {
      s.voiceHz[v] = hz;
      c.audio->play(kFirstVoice + v, steps, count, c.now, hz);
    }
  }
}

void synthStart(Ctx &c)
{
  SynthState &s = g_progState.synth;
  s.edit = 0;
  s.chord = cfg::kSynthDefaultChord;
  s.gain = cfg::kSynthDefaultGain;
  s.armed = false;                       // the defaults play until the pot is moved
  settleReset(s.pick, s.chord, c.now);
  s.hue = chordHue(s.chord);
  s.hueTime = c.now;
  for (uint8_t v = 0; v < 3; v++) s.voiceHz[v] = 0;
  if (c.audio) c.audio->prepare(c.now);
  applyGain(c);
  playChord(c);
  show(c);
}

void synthUpdate(Ctx &c)
{
  SynthState &s = g_progState.synth;
  if (c.potMoved) s.armed = true;

  if (c.shortPress) {
    s.edit ^= 1;                         // chord <-> loudness
    s.armed = false;                     // the knob takes over only when it is moved,
    settleReset(s.pick, s.chord, c.now);
  }                                      // so a press never changes anything by itself
  if (s.armed) {
    if (s.edit == 0) {
      uint8_t zone = c.pot.zone(cfg::kSynthChords, s.pick.pending);
      s.chord = settleUpdate(s.pick, zone, s.chord, c.now, cfg::kPickSettleMs);
    }
    else s.gain = volumeGain(c.pot.value());
  }

  applyGain(c);
  playChord(c);
  glideHue(s, c.now);
  show(c);
}
