// Drums (program 3), driven through the real App on the mock hardware.
#include "App.h"
#include "Audio.h"
#include "Config.h"
#include "Color.h"
#include "Drums.h"
#include "DrumPatterns.h"
#include "ProgState.h"
#include "Sounds.h"
#include "test_helpers.h"

namespace {

static int popcount(uint16_t v)
{
  int n = 0;
  for (; v; v >>= 1) n += v & 1;
  return n;
}

static const SoundRef *soundOf(uint8_t drum)
{
  switch (drum) {
    case DRUM_KICK: return &kSoundKick;
    case DRUM_SNARE: return &kSoundSnare;
    case DRUM_HAT: return &kSoundHat;
    default: return &kSoundTom;
  }
}

struct DSim {
  Audio audio;
  App app;
  DSim() : app(&audio) { mockReset(); g_hal.pot = 600; app.begin(g_hal.millis, 2); }
  void run(unsigned long ms) {
    for (unsigned long i = 0; i < ms; i++) {
      g_hal.millis++;
      app.update(g_hal.millis);
      audio.update(g_hal.millis);
    }
  }
  // Runs until the clock plays a step, and returns that step 0..15 (-1 if none within maxMs).
  int nextStep(unsigned long maxMs = 500) {
    uint8_t before = g_progState.drums.step;
    for (unsigned long i = 0; i < maxMs; i++) {
      run(1);
      if (g_progState.drums.step != before) return before & 15;
    }
    return -1;
  }
  void press() { g_hal.button = true; run(60); g_hal.button = false; run(60); }
  // Moves the pot to the middle of zone z (0..3) and lets it settle.
  static uint16_t zonePot(int z) { return (uint16_t)((z * 1024 + 512) / cfg::kDrumPatterns); }   // the middle of zone z
  void potZone(int z) { g_hal.pot = zonePot(z); run(300); }
  // Runs until the clock has just played step k-1 (the next step to play is k).
  void runToNext(uint8_t k) {
    for (int i = 0; i < 4000 && g_progState.drums.step != k; i++) run(1);
  }
};

}  // namespace

void test_drums()
{
  // ---- The data ----
  CHECK_EQ(cfg::kDrumPatterns, 5);
  CHECK_EQ(kDrumCount, 4);
  // Pinned to the design (docs/design.md).
  CHECK_EQ(drumStepMs(0), 120UL);
  CHECK_EQ(drumStepMs(1), 150UL);
  CHECK_EQ(drumStepMs(2), 170UL);
  CHECK_EQ(drumStepMs(3), 230UL);
  CHECK_EQ(drumMask(0, DRUM_KICK), 0x1111);                // house: four on the floor
  CHECK_EQ(drumMask(0, DRUM_SNARE), 0x1010);
  CHECK_EQ(drumMask(1, DRUM_KICK), 0x0501);                // rock
  CHECK_EQ(drumMask(1, DRUM_HAT), 0x5555);
  CHECK_EQ(drumMask(2, DRUM_HAT), 0xFFFF);                 // breakbeat: sixteenth hats and a tom fill
  CHECK(drumMask(2, DRUM_TOM) != 0);
  CHECK_EQ(drumMask(3, DRUM_SNARE), 0x0100);               // slow: one snare
  CHECK_EQ(drumHue(0), 1000);
  CHECK_EQ(drumHue(1), 560);
  CHECK_EQ(drumHue(2), 1300);
  CHECK_EQ(drumHue(3), 300);
  CHECK_EQ(drumHue(4), 780);
  CHECK_EQ(drumStepMs(4), 100UL);                          // tribal: the fastest
  CHECK_EQ(drumMask(4, DRUM_HAT), 0);                      // no hat, toms instead
  CHECK_EQ(drumMask(4, DRUM_TOM), 0x2A2A);
  // Every pattern has a kick on the downbeat and a snare, and they are clearly different from each other.
  for (uint8_t p = 0; p < cfg::kDrumPatterns; p++) {
    CHECK(drumMask(p, DRUM_KICK) & 1);
    CHECK(drumMask(p, DRUM_SNARE) != 0);
    for (uint8_t q = (uint8_t)(p + 1); q < cfg::kDrumPatterns; q++) {
      long dt = (long)drumStepMs(p) - (long)drumStepMs(q);
      CHECK(dt >= 20 || dt <= -20);                        // a different tempo ...
      int differing = 0;
      for (uint8_t d = 0; d < kDrumCount; d++) if (drumMask(p, d) != drumMask(q, d)) differing++;
      CHECK(differing >= 2);                               // ... and different drums
      int dh = (int)drumHue(p) - (int)drumHue(q);
      if (dh < 0) dh = -dh;
      if (dh > kHueSteps / 2) dh = kHueSteps - dh;
      CHECK(dh >= 200);                                    // ... and a different colour
    }
  }
  // The patterns get busier with the hat; the slow one is the sparsest.
  int total[5];
  for (uint8_t p = 0; p < 5; p++) {
    total[p] = 0;
    for (uint8_t d = 0; d < kDrumCount; d++) total[p] += popcount(drumMask(p, d));
  }
  CHECK(total[3] < total[0] && total[3] < total[1] && total[3] < total[2] && total[3] < total[4]);
  CHECK(total[2] > total[1] && total[2] > total[0] && total[2] > total[4]);
  // Out-of-range arguments are clamped.
  CHECK_EQ(drumStepMs(200), drumStepMs(4));
  CHECK_EQ(drumMask(200, DRUM_KICK), drumMask(4, DRUM_KICK));
  CHECK_EQ(drumMask(0, 9), 0);
  // The drum sounds: short and distinct from each other.
  CHECK_EQ(kSoundHat.steps[0].wave, WAVE_NOISE);
  CHECK(kSoundHat.steps[0].durationMs < kSoundSnare.steps[1].durationMs);
  CHECK(kSoundTom.steps[0].freqStart > kSoundTom.steps[0].freqEnd);
  CHECK(kSoundTom.steps[0].freqStart < kSoundKick.steps[0].freqStart);
  CHECK(kSoundTom.steps[0].durationMs > kSoundKick.steps[0].durationMs);

  // ---- The program ----
  // Silent for 400 ms, then step 0 of the default pattern on time, every 150 ms, with the right drums.
  {
    DSim s;
    CHECK_EQ(g_progState.drums.pattern, cfg::kDrumDefaultPattern);
    s.run(cfg::kDrumStartDelayMs - 5);
    unsigned long last = 0;
    for (int n = 0; n < 34; n++) {
      int step = s.nextStep();
      CHECK_EQ(step, n % 16);
      if (n > 0) CHECK_EQ(g_hal.millis - last, drumStepMs(cfg::kDrumDefaultPattern));
      last = g_hal.millis;
      for (uint8_t d = 0; d < kDrumCount; d++) {
        bool hit = (drumMask(cfg::kDrumDefaultPattern, d) >> step) & 1;
        CHECK((s.audio.playing(d) == soundOf(d)->steps) == hit);
      }
    }
  }
  // The pot is ignored until it moves, then it picks the pattern (and the tempo with it) at the next step.
  {
    DSim s;
    s.run(2000);
    CHECK_EQ(g_progState.drums.pattern, cfg::kDrumDefaultPattern);   // the pot rests in zone 2
    s.potZone(0);
    CHECK_EQ(g_progState.drums.pattern, 0);
    s.nextStep();
    unsigned long t0 = g_hal.millis;
    int step = s.nextStep();
    CHECK_EQ(g_hal.millis - t0, drumStepMs(0));            // house tempo now
    for (uint8_t d = 0; d < kDrumCount; d++) {
      bool hit = (drumMask(0, d) >> ((step + 1) & 15)) & 1;
      (void)hit;
    }
    s.potZone(3);
    CHECK_EQ(g_progState.drums.pattern, 3);
    s.nextStep();
    t0 = g_hal.millis;
    s.nextStep();
    CHECK_EQ(g_hal.millis - t0, drumStepMs(3));
    s.potZone(2);
    CHECK_EQ(g_progState.drums.pattern, 2);
  }
  // A fast sweep across the zones does not pass through the patterns in between.
  {
    DSim s;
    s.run(300);
    s.potZone(0);
    bool visited[5] = { false, false, false, false, false };
    for (int p = 0; p <= 819; p += 8) {
      g_hal.pot = (uint16_t)(102 + p);
      s.run(1);
      visited[g_progState.drums.pattern] = true;
    }
    s.run(300);
    visited[g_progState.drums.pattern] = true;
    CHECK(visited[0] && !visited[1] && !visited[2] && !visited[3] && visited[4]);
    CHECK_EQ(g_progState.drums.pattern, 4);
  }
  // Each drum plays on its own voice, with the balance and loudness as the gain.
  {
    DSim s;
    s.run(cfg::kDrumStartDelayMs + 20);
    static const uint8_t balance[4] = { 255, 200, 120, 220 };
    for (uint8_t d = 0; d < kDrumCount; d++) CHECK_EQ(s.audio.core().gain(d), balance[d] * cfg::kDrumDefaultGain / 255);
  }
  // A press switches to the loudness and changes nothing by itself; the knob takes over when it moves.
  {
    DSim s;
    s.run(300);
    s.potZone(3);                                          // the slow pattern
    s.press();
    CHECK_EQ(g_progState.drums.edit, 1);
    CHECK_EQ(g_progState.drums.pattern, 3);
    s.run(500);
    CHECK_EQ(g_progState.drums.gain, cfg::kDrumDefaultGain);
    g_hal.pot = 1023; s.run(200);
    CHECK_EQ(g_progState.drums.gain, 255);
    CHECK_EQ(s.audio.core().gain(DRUM_KICK), 255);
    CHECK_EQ(s.audio.core().gain(DRUM_HAT), 120);
    g_hal.pot = 0; s.run(300);
    CHECK_EQ(g_progState.drums.gain, cfg::kVolumeMinGain);
    CHECK_EQ(g_progState.drums.pattern, 3);
    CHECK(s.audio.core().gain(DRUM_HAT) > 0);              // quiet, never silent
    s.press();
    CHECK_EQ(g_progState.drums.edit, 0);
    s.run(400);
    CHECK_EQ(g_progState.drums.pattern, 3);                // nothing changed by the press
    s.potZone(0);
    CHECK_EQ(g_progState.drums.pattern, 0);
    CHECK_EQ(g_progState.drums.gain, cfg::kVolumeMinGain);
  }

  // ---- The LEDs ----
  // The pattern's colour glows on both; the kick flashes LED 1 red, the snare LED 2 yellow, the hat LED 2 white.
  {
    DSim s;                                                // rock (green glow)
    s.runToNext(1);                                        // step 0 has just played: kick and hat
    CHECK(g_hal.pwm[0] > 100);                             // LED 1 flashes red: the glow has none
    CHECK(g_hal.pwm[3] > 0);                               // LED 2 flashes the hat
    CHECK(g_hal.pwm[1] > 0 && g_hal.pwm[4] > 0);           // the green glow on both
    s.run(140);                                            // the flashes have faded (the next step is not due yet)
    CHECK_EQ(g_hal.pwm[0], 0);
    CHECK_EQ(g_hal.pwm[3], 0);
    CHECK(g_hal.pwm[1] > 0 && g_hal.pwm[4] > 0);           // the glow stays
    int glowGreen = g_hal.pwm[1];
    s.runToNext(3);                                        // step 2 has just played: the hat alone
    int hatOnly = g_hal.pwm[3];
    CHECK(hatOnly > 0);
    CHECK_EQ(g_hal.pwm[0], 0);                             // no kick on LED 1
    s.runToNext(5);                                        // step 4: snare and hat
    CHECK(g_hal.pwm[3] > hatOnly);                         // the snare is brighter red than the hat alone
    CHECK(g_hal.pwm[4] > glowGreen);                       // yellow adds green
    CHECK_EQ(g_hal.pwm[0], 0);
  }
  // The tom flashes LED 1 orange (the breakbeat has one on step 13).
  {
    DSim s;
    s.potZone(2);
    CHECK_EQ(g_progState.drums.pattern, 2);
    s.runToNext(14);                                       // step 13 has just played
    CHECK(g_hal.pwm[0] > 100);
    CHECK(g_hal.pwm[1] > 0);                               // orange, not red: the glow (magenta) has no green
    uint8_t gr, gg, gb;
    ledColour(drumHue(2), (uint8_t)(8 + (unsigned)gamma8(cfg::kDrumGlow) * 247 / 255), gr, gg, gb);
    s.run(100);
    CHECK(g_hal.pwm[0] > gr);                              // still fading after 100 ms ...
    s.run(80);
    CHECK_EQ(g_hal.pwm[0], gr);                            // ... and back to the glow after 180 ms
  }
  // While the loudness is set the glow shows it: bright when loud, dim but alive when quiet.
  {
    DSim s;
    s.run(300);
    s.press();
    g_hal.pot = 1023; s.run(300);
    int bright = g_hal.pwm[1];                             // green glow, no drum flashes green on LED 1
    g_hal.pot = 0; s.run(300);
    int dim = g_hal.pwm[1];
    CHECK(dim > 0);
    CHECK(bright > dim * 3);
  }
  // Every pattern has its own glow colour.
  {
    for (uint8_t p = 0; p < cfg::kDrumPatterns; p++) {
      DSim s;
      s.run(300);
      s.potZone(p);
      s.run(1000);
      uint8_t r, g, b;
      uint8_t level = (uint8_t)(8 + (unsigned)gamma8(cfg::kDrumGlow) * 247 / 255);
      ledColour(drumHue(p), level, r, g, b);
      CHECK_EQ(g_progState.drums.pattern, p);
      // Between the hits the glow is exactly the pattern's colour on the channels the drums do not flash.
      bool ok = false;
      for (int i = 0; i < 400 && !ok; i++) {
        s.run(1);
        ok = g_hal.pwm[1] == g && g_hal.pwm[2] == b;
      }
      CHECK(ok || (g == 0 && b == 0));
    }
  }

  // A fresh start resets everything, whatever the shared state held before.
  {
    Leds leds; leds.begin();
    PotLogic pot; pot.update(600);
    g_progState.drums.edit = 1;
    g_progState.drums.pattern = 3;
    g_progState.drums.gain = 40;
    g_progState.drums.armed = true;
    g_progState.drums.step = 9;
    Ctx c = { 1000000UL, leds, pot, false, false, 0 };
    drumsStart(c);
    CHECK_EQ(g_progState.drums.edit, 0);
    CHECK_EQ(g_progState.drums.pattern, cfg::kDrumDefaultPattern);
    CHECK_EQ(g_progState.drums.gain, cfg::kDrumDefaultGain);
    CHECK(!g_progState.drums.armed);
    CHECK_EQ(g_progState.drums.step, 0);
    CHECK_EQ(g_progState.drums.nextStep, 1000000UL + cfg::kDrumStartDelayMs);
  }

  // The step clock does not drift: after a minute, step k is exactly start + delay + k * tempo.
  {
    DSim s;
    unsigned long start = g_hal.millis;
    s.run(60000);
    unsigned long steps = (g_hal.millis - start - cfg::kDrumStartDelayMs) / drumStepMs(cfg::kDrumDefaultPattern) + 1;
    CHECK_EQ(g_progState.drums.nextStep, start + cfg::kDrumStartDelayMs + steps * drumStepMs(cfg::kDrumDefaultPattern));
    CHECK_EQ(g_progState.drums.step, steps % 16);
  }
  // The same with a slow loop (7 ms per pass).
  {
    mockReset(); g_hal.pot = 600;
    Audio audio; App app(&audio);
    app.begin(0, 2);
    for (unsigned long t = 7; t <= 30002; t += 7) { g_hal.millis = t; app.update(t); audio.update(t); }
    unsigned long steps = (g_hal.millis - cfg::kDrumStartDelayMs) / drumStepMs(cfg::kDrumDefaultPattern) + 1;
    CHECK_EQ(g_progState.drums.step, steps % 16);
  }
  // The clock survives the 32-bit millis() wrap.
  {
    mockReset(); g_hal.pot = 600;
    Audio audio; App app(&audio);
    g_hal.millis = 0xFFFFFFFFUL - 2000;
    app.begin(g_hal.millis, 2);
    unsigned long start = g_hal.millis;
    for (unsigned long i = 0; i < 6000; i++) { g_hal.millis++; app.update(g_hal.millis); audio.update(g_hal.millis); }
    unsigned long steps = (6000UL - cfg::kDrumStartDelayMs) / drumStepMs(cfg::kDrumDefaultPattern) + 1;
    CHECK_EQ(g_progState.drums.step, steps % 16);
    CHECK_EQ(g_progState.drums.nextStep, start + cfg::kDrumStartDelayMs + steps * drumStepMs(cfg::kDrumDefaultPattern));
  }

  // Without audio the program still runs and shows its lights.
  {
    mockReset(); g_hal.pot = 600;
    App app(0);
    app.begin(0, 2);
    bool flashed = false;
    for (unsigned long t = 1; t < 3000; t++) { g_hal.millis = t; app.update(t); if (g_hal.pwm[0] > 100) flashed = true; }
    CHECK(flashed);
  }

  // The drums together stay inside the duty range at full loudness, for every pattern.
  {
    for (uint8_t p = 0; p < cfg::kDrumPatterns; p++) {
      DSim s;
      s.run(300);
      s.press();
      g_hal.pot = 1023; s.run(200);
      s.press();
      s.potZone(p);
      int minMix = 0, maxMix = 0;
      for (int block = 0; block < 40; block++) {            // 5 seconds, every block of samples after 125 ms
        s.run(125);
        for (int i = 0; i < 300; i++) {
          int m = s.audio.core().renderSample();
          if (m < minMix) minMix = m;
          if (m > maxMix) maxMix = m;
        }
      }
      CHECK(maxMix > 40);                                    // it really sounds
      CHECK(minMix > -256 && maxMix < 255);                  // never clipped
    }
  }
}
