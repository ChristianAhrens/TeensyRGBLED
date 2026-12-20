// Groove (program 2), driven through the real App on the mock hardware.
#include "App.h"
#include "Audio.h"
#include "Config.h"
#include "Color.h"
#include "Groove.h"
#include "GroovePatterns.h"
#include "ProgState.h"
#include "Sounds.h"
#include "SynthSounds.h"
#include "test_helpers.h"

namespace {

static int popcount(uint16_t v)
{
  int n = 0;
  for (; v; v >>= 1) n += v & 1;
  return n;
}

struct GSim {
  Audio audio;
  App app;
  GSim() : app(&audio) { mockReset(); g_hal.pot = 600; app.begin(g_hal.millis, 1); }
  void run(unsigned long ms) {
    for (unsigned long i = 0; i < ms; i++) {
      g_hal.millis++;
      app.update(g_hal.millis);
      audio.update(g_hal.millis);
    }
  }
  // Runs until the clock plays a step, and returns that step 0..15 (-1 if none within maxMs).
  int nextStep(unsigned long maxMs = 400) {
    uint8_t before = g_progState.groove.step;
    for (unsigned long i = 0; i < maxMs; i++) {
      run(1);
      if (g_progState.groove.step != before) return (before) & 15;
    }
    return -1;
  }
  void press() { g_hal.button = true; run(60); g_hal.button = false; run(60); }
  // Moves the pot to the middle of preset zone z (0..7) and lets it settle.
  void potZone(int z) { g_hal.pot = (uint16_t)(z * 128 + 64); run(120); }
};

}  // namespace

void test_groove()
{
  // ---- The data ----
  CHECK_EQ(cfg::kGroovePresets, 8);
  for (uint8_t line = 0; line < 2; line++) {
    for (uint8_t st = 0; st < 16; st++) CHECK_EQ(grooveNote(0, line, st), kGrooveRest);   // preset 0 is silent
  }
  for (uint8_t p = 0; p < cfg::kGroovePresets; p++) {
    for (uint8_t line = 0; line < 2; line++) {
      CHECK(grooveInstrument(p, line) < kSynthInstrumentCount);
      int notes = 0;
      for (uint8_t st = 0; st < 16; st++) {
        uint8_t n = grooveNote(p, line, st);
        CHECK(n == kGrooveRest || n < cfg::kSynthNotes);
        if (n != kGrooveRest) notes++;
      }
      if (p > 0) CHECK(notes >= 1 && notes <= 4);         // chord changes, not melodies: both lines, few notes
      if (p > 0) CHECK(grooveNote(p, line, 0) != kGrooveRest);   // a chord sounds from the first step on
    }
  }
  CHECK_EQ(grooveKick(0), 0);
  CHECK_EQ(grooveSnare(0), 0);
  for (uint8_t b = 1; b < cfg::kGroovePresets; b++) {
    CHECK(grooveKick(b) != 0);
    CHECK(grooveSnare(b) != 0);
    CHECK(popcount(grooveKick(b)) + popcount(grooveSnare(b)) <= popcount(grooveKick(7)) + popcount(grooveSnare(7)));
    CHECK(grooveKick(b) & 1);                             // every beat has a kick on the downbeat
  }
  // The beats are all different from each other.
  for (uint8_t a = 0; a < cfg::kGroovePresets; a++)
    for (uint8_t b = (uint8_t)(a + 1); b < cfg::kGroovePresets; b++)
      CHECK(grooveKick(a) != grooveKick(b) || grooveSnare(a) != grooveSnare(b));
  // A few values are pinned to the design (docs/design.md), so that a typo in the tables shows.
  CHECK_EQ(cfg::kGrooveDefaultSynth, 2);
  CHECK_EQ(cfg::kGrooveDefaultBeat, 3);
  CHECK_EQ(grooveKick(3), 0x1111);                        // four on the floor
  CHECK_EQ(grooveSnare(3), 0x1010);                       // snare on 2 and 4
  CHECK_EQ(grooveSnare(4), 0x4444);                       // the off-beat snare
  CHECK_EQ(grooveNote(2, 0, 0), 5);                       // drift: C6 over E5 ...
  CHECK_EQ(grooveNote(2, 1, 0), 2);
  CHECK_EQ(grooveNote(2, 0, 4), 4);                       // ... then A5 over C5
  CHECK_EQ(grooveNote(2, 1, 4), 0);
  CHECK_EQ(grooveNote(2, 0, 3), kGrooveRest);             // nothing in between: the chord is held
  CHECK_EQ(grooveInstrument(2, 0), 0);                    // drift: pad over organ
  CHECK_EQ(grooveInstrument(2, 1), 2);
  CHECK_EQ(cfg::kGrooveStepMs, 150UL);                    // 100 BPM sixteenths
  CHECK_EQ(cfg::kGrooveSteps, 16);
  // The instruments: sustained tones, one voice, per-mille steps around the note.
  {
    static const uint8_t waves[4] = { WAVE_TRIANGLE, WAVE_TRIANGLE, WAVE_PULSE, WAVE_TRIANGLE };
    static const uint8_t counts[4] = { 8, 3, 3, 12 };
    for (uint8_t i = 0; i < kSynthInstrumentCount; i++) {
      uint8_t count = 0;
      const SoundStep *st = synthSteps(i, count);
      CHECK_EQ(count, counts[i]);
      CHECK_EQ(st[0].wave, waves[i]);
      CHECK_EQ(st[0].freqStart, 1000);                    // starts exactly on the note
      CHECK(st[0].volStart > 0);                          // a soft start, no gap between two chords
      CHECK(st[0].volStart < st[0].volEnd);               // a swell, not a hit
      unsigned long total = 0;
      unsigned long peakVol = 0;
      for (uint8_t k = 0; k < count; k++) {
        total += st[k].durationMs;
        CHECK(st[k].freqStart >= 990 && st[k].freqStart <= 1010);
        CHECK(st[k].freqEnd >= 990 && st[k].freqEnd <= 1010);
        CHECK(st[k].durationMs >= 250);                   // nothing percussive: no step under 250 ms
        if (st[k].volEnd > peakVol) peakVol = st[k].volEnd;
      }
      // It lasts longer than the whole 16-step loop, so a held chord never drops out.
      CHECK(total > cfg::kGrooveStepMs * cfg::kGrooveSteps + 400);
      CHECK(st[0].durationMs >= 300);                     // and the swell takes its time
      CHECK(peakVol <= 130);                              // quiet enough to leave room for the drums
      CHECK_EQ(st[count - 1].volEnd, 0);                  // the fade at the end, only reached without a next chord
    }
    // The drums: a kick sweeps down, a snare is a short body and then noise.
    CHECK(kSoundKick.steps[0].freqStart > kSoundKick.steps[0].freqEnd);
    CHECK_EQ(kSoundKick.steps[0].wave, WAVE_TRIANGLE);
    CHECK_EQ(kSoundSnare.count, 2);
    CHECK_EQ(kSoundSnare.steps[1].wave, WAVE_NOISE);
    CHECK(kSoundSnare.steps[0].durationMs < 30);
    CHECK_EQ(kSoundSnare.steps[1].volEnd, 0);
  }
  // Out-of-range presets are clamped.
  CHECK_EQ(grooveKick(200), grooveKick(7));
  CHECK_EQ(grooveNote(200, 0, 3), grooveNote(7, 0, 3));
  CHECK_EQ(grooveInstrument(200, 1), grooveInstrument(7, 1));

  // ---- The program ----
  // Starts silent for 400 ms, then plays step 0 of the defaults exactly on time.
  {
    GSim s;
    CHECK(s.app.currentProgram() == 1);
    s.run(5);
    CHECK_EQ(g_hal.pwm[1], gamma8(cfg::kGrooveGlowSynth));   // only the glow before the first hit, no stale flash
    CHECK_EQ(g_hal.pwm[3], gamma8(cfg::kGrooveGlowSynth));   // LED 2 shows the red note, equally dim
    CHECK(g_hal.pwm[0] == 0 && g_hal.pwm[4] == 0);
    s.run(cfg::kGrooveStartDelayMs - 7);
    CHECK(!s.audio.core().anyBusy());
    CHECK_EQ(g_progState.groove.step, 0);
    s.run(1);
    CHECK_EQ(g_progState.groove.step, 0);
    s.run(2);
    CHECK_EQ(g_progState.groove.step, 1);                 // step 0 was played at 400 ms
    CHECK_EQ(g_progState.groove.zone[0], cfg::kGrooveDefaultSynth);
    CHECK_EQ(g_progState.groove.zone[1], cfg::kGrooveDefaultBeat);
  }

  // One full bar of the defaults: the right notes on the right voices, the right drums, 150 ms apart.
  {
    GSim s;
    s.run(cfg::kGrooveStartDelayMs - 5);
    unsigned long last = 0;
    for (int n = 0; n < 34; n++) {                        // two bars and a bit
      int step = s.nextStep();
      CHECK_EQ(step, n % 16);
      if (n > 0) CHECK_EQ(g_hal.millis - last, cfg::kGrooveStepMs);
      last = g_hal.millis;
      for (uint8_t line = 0; line < 2; line++) {
        uint8_t note = grooveNote(cfg::kGrooveDefaultSynth, line, (uint8_t)step);
        if (note != kGrooveRest) {
          CHECK_EQ(s.audio.core().inc(line), AudioCore::freqToInc(synthNoteHz(note)));
          uint8_t count;
          CHECK(s.audio.playing(line) == synthSteps(grooveInstrument(cfg::kGrooveDefaultSynth, line), count));
        }
      }
      bool kick = (grooveKick(cfg::kGrooveDefaultBeat) >> step) & 1;
      bool snare = (grooveSnare(cfg::kGrooveDefaultBeat) >> step) & 1;
      CHECK((s.audio.playing(2) == kSoundKick.steps) == kick);
      CHECK((s.audio.playing(3) == kSoundSnare.steps) == snare);
      CHECK(kick || s.audio.playing(2) == 0);
      CHECK(snare || s.audio.playing(3) == 0);
    }
  }

  // The voice gains are set, so the four voices stay in range.
  {
    GSim s;
    s.run(cfg::kGrooveStartDelayMs + 5);
    CHECK_EQ(s.audio.core().gain(0), cfg::kGrooveGainSynth);
    CHECK_EQ(s.audio.core().gain(1), cfg::kGrooveGainSynth);
    CHECK_EQ(s.audio.core().gain(2), cfg::kGrooveGainKick);
    CHECK_EQ(s.audio.core().gain(3), cfg::kGrooveGainSnare);
  }

  // The defaults keep playing until the pot is moved, even if it rests in another zone.
  {
    GSim s;                                               // the pot rests at 600, zone 4
    s.run(2000);
    CHECK_EQ(g_progState.groove.zone[0], cfg::kGrooveDefaultSynth);
    CHECK_EQ(g_progState.groove.zone[1], cfg::kGrooveDefaultBeat);
  }

  // The pot picks the synth preset first, and the beat stays.
  {
    GSim s;
    s.run(1000);
    s.potZone(6);
    CHECK_EQ(g_progState.groove.zone[0], 6);
    CHECK_EQ(g_progState.groove.zone[1], cfg::kGrooveDefaultBeat);
    // The next step already uses preset 6 (snapped to the grid, never mid-step).
    int step = s.nextStep();
    step = s.nextStep();
    uint8_t note = grooveNote(6, 0, (uint8_t)step);
    if (note != kGrooveRest) CHECK_EQ(s.audio.core().inc(0), AudioCore::freqToInc(synthNoteHz(note)));
    CHECK(s.audio.playing(0) != 0 || note == kGrooveRest);
  }

  // The pot has not been touched: a short press still makes the beat follow the pot position.
  {
    GSim s;                                               // the pot rests at 600, zone 4
    s.run(1000);
    CHECK_EQ(g_progState.groove.zone[1], cfg::kGrooveDefaultBeat);
    s.press();
    CHECK_EQ(g_progState.groove.edit, 1);
    CHECK_EQ(g_progState.groove.zone[1], 4);
    CHECK_EQ(g_progState.groove.zone[0], cfg::kGrooveDefaultSynth);
  }

  // A short press switches to editing the beat. The beat jumps to the pot position, the synth stays.
  {
    GSim s;
    s.run(1000);
    s.potZone(5);
    CHECK_EQ(g_progState.groove.zone[0], 5);
    CHECK_EQ(g_progState.groove.edit, 0);
    s.press();
    CHECK_EQ(g_progState.groove.edit, 1);
    CHECK_EQ(g_progState.groove.zone[0], 5);
    CHECK_EQ(g_progState.groove.zone[1], 5);              // jumped to the pot position
    s.potZone(2);
    CHECK_EQ(g_progState.groove.zone[0], 5);              // the synth is not touched any more
    CHECK_EQ(g_progState.groove.zone[1], 2);
    s.press();
    CHECK_EQ(g_progState.groove.edit, 0);
    CHECK_EQ(g_progState.groove.zone[0], 2);              // back on the synth, it follows the pot again
    CHECK_EQ(g_progState.groove.zone[1], 2);
    s.potZone(7);
    CHECK_EQ(g_progState.groove.zone[0], 7);
    CHECK_EQ(g_progState.groove.zone[1], 2);
  }

  // Preset 0 is silent: no new notes on the synth, no drums on the beat.
  {
    GSim s;
    s.run(1000);
    s.potZone(0);
    CHECK_EQ(g_progState.groove.zone[0], 0);
    s.press();
    s.potZone(0);
    CHECK_EQ(g_progState.groove.zone[1], 0);
    s.run(3000);                                          // the last notes have died away
    CHECK(!s.audio.core().anyBusy());
    CHECK_EQ(g_progState.groove.edit, 1);
    s.run(1000);
    CHECK(!s.audio.core().anyBusy());
  }

  // The LEDs: each one has its line's note colour, glows, and its drum flashes it.
  {
    GSim s;
    g_progState.groove.zone[1] = 4;                       // kick on 0, 4, 8, 12 and snare on 2, 6, 10, 14
    s.run(cfg::kGrooveStartDelayMs - 5);
    CHECK_EQ(s.nextStep(), 0);                            // kick, the upper chord tone C6 (green), the lower E5 (orange)
    // LED 1 = line 0 = note 5 = hue 512: green. LED 2 = line 1 = note 2 = hue 204: red with some green.
    CHECK(g_hal.pwm[1] > 0);
    CHECK_EQ(g_hal.pwm[0], 0);
    CHECK_EQ(g_hal.pwm[2], 0);
    CHECK(g_hal.pwm[3] > 0);
    CHECK(g_hal.pwm[4] > 0 && g_hal.pwm[4] < g_hal.pwm[3]);
    CHECK_EQ(g_hal.pwm[5], 0);
    uint8_t glow = gamma8(cfg::kGrooveGlowSynth);
    uint8_t flashed = gamma8(cfg::kGrooveFlashPeak);
    CHECK_EQ(g_hal.pwm[1], flashed);                      // the kick flashes LED 1
    CHECK_EQ(g_hal.pwm[3], glow);                         // not LED 2
    CHECK(flashed > glow);
    s.run(cfg::kGrooveFlashMs + 5);
    CHECK_EQ(g_hal.pwm[1], glow);                         // back to the glow
    // Two steps later the snare sounds and flashes LED 2 only.
    CHECK_EQ(s.nextStep(), 1);
    CHECK_EQ(s.nextStep(), 2);
    CHECK_EQ(g_hal.pwm[3] > glow, true);
    CHECK(g_hal.pwm[1] <= flashed);
  }

  // While the beat is edited the glow is dimmer and the drum flashes are brighter and longer.
  {
    GSim s;
    g_progState.groove.zone[0] = 0;                       // silent synth: only the drums and the glow show
    g_progState.groove.zone[1] = 3;
    s.run(cfg::kGrooveStartDelayMs + 5);                  // in the kick of step 0
    s.run(cfg::kGrooveFlashMs + 20);
    CHECK_EQ(g_hal.pwm[1], gamma8(cfg::kGrooveGlowSynth));
    s.press();                                            // edit the beat
    CHECK_EQ(g_progState.groove.edit, 1);
    s.run(100);
    s.nextStep();
    // find a kick step in the beat-edit state
    for (int i = 0; i < 16 && !((grooveKick(g_progState.groove.zone[1]) >> ((g_progState.groove.step + 15) & 15)) & 1); i++) s.nextStep();
    CHECK_EQ(g_hal.pwm[1], gamma8(cfg::kGrooveEditPeak));
    s.run(cfg::kGrooveFlashMs + 20);
    CHECK(g_hal.pwm[1] > gamma8(cfg::kGrooveGlowBeat));   // still flashing after the ordinary flash time
    s.run(cfg::kGrooveEditMs);
    CHECK_EQ(g_hal.pwm[1], gamma8(cfg::kGrooveGlowBeat));
    CHECK(gamma8(cfg::kGrooveGlowBeat) < gamma8(cfg::kGrooveGlowSynth));
  }

  // A fresh start resets everything, whatever the shared state held before.
  {
    Leds leds; leds.begin();
    PotLogic pot; pot.update(600);
    g_progState.groove.zone[0] = 7;
    g_progState.groove.zone[1] = 7;
    g_progState.groove.edit = 1;
    g_progState.groove.armed = true;
    g_progState.groove.step = 9;
    Ctx c = { 1000000UL, leds, pot, false, false, 0 };
    grooveStart(c);
    CHECK_EQ(g_progState.groove.zone[0], cfg::kGrooveDefaultSynth);
    CHECK_EQ(g_progState.groove.zone[1], cfg::kGrooveDefaultBeat);
    CHECK_EQ(g_progState.groove.edit, 0);
    CHECK(!g_progState.groove.armed);
    CHECK_EQ(g_progState.groove.step, 0);
    CHECK_EQ(g_progState.groove.nextStep, 1000000UL + cfg::kGrooveStartDelayMs);
  }

  // The step clock does not drift: after a minute, step k is exactly start + delay + k * 150 ms.
  {
    GSim s;
    unsigned long start = g_hal.millis;
    s.run(60000);
    unsigned long elapsed = g_hal.millis - start;
    unsigned long steps = (elapsed - cfg::kGrooveStartDelayMs) / cfg::kGrooveStepMs + 1;
    CHECK_EQ(g_progState.groove.nextStep, start + cfg::kGrooveStartDelayMs + steps * cfg::kGrooveStepMs);
    CHECK_EQ(g_progState.groove.step, steps % 16);
  }
  // The same with a slow loop (7 ms per pass): the steps still average 150 ms.
  {
    mockReset(); g_hal.pot = 600;
    Audio audio; App app(&audio);
    app.begin(0, 1);
    for (unsigned long t = 7; t <= 30002; t += 7) { g_hal.millis = t; app.update(t); audio.update(t); }
    unsigned long steps = (g_hal.millis - cfg::kGrooveStartDelayMs) / cfg::kGrooveStepMs + 1;
    CHECK_EQ(g_progState.groove.step, steps % 16);
  }
  // The clock survives the 32-bit millis() wrap.
  {
    mockReset(); g_hal.pot = 600;
    Audio audio; App app(&audio);
    g_hal.millis = 0xFFFFFFFFUL - 2000;
    app.begin(g_hal.millis, 1);
    unsigned long start = g_hal.millis;
    for (unsigned long i = 0; i < 6000; i++) { g_hal.millis++; app.update(g_hal.millis); audio.update(g_hal.millis); }
    unsigned long steps = (6000UL - cfg::kGrooveStartDelayMs) / cfg::kGrooveStepMs + 1;
    CHECK_EQ(g_progState.groove.step, steps % 16);
    CHECK_EQ(g_progState.groove.nextStep, start + cfg::kGrooveStartDelayMs + steps * cfg::kGrooveStepMs);
  }

  // Without audio the program still runs and shows its lights.
  {
    mockReset(); g_hal.pot = 600;
    App app(0);
    app.begin(0, 1);
    bool lit = false;
    for (unsigned long t = 1; t < 3000; t++) { g_hal.millis = t; app.update(t); if (g_hal.pwm[1] || g_hal.pwm[3]) lit = true; }
    CHECK(lit);
    CHECK(g_progState.groove.step != 0 || g_progState.groove.nextStep > 0);
  }

  // The four voices together stay inside the duty range, over a full run of every preset pair.
  {
    for (uint8_t p = 1; p < cfg::kGroovePresets; p++) {
      for (uint8_t b = 1; b < cfg::kGroovePresets; b++) {
        GSim s;
        g_progState.groove.zone[0] = p;
        g_progState.groove.zone[1] = b;
        s.run(cfg::kGrooveStartDelayMs + 16 * cfg::kGrooveStepMs);
        int minMix = 0, maxMix = 0;
        for (int i = 0; i < 4000; i++) {
          int m = s.audio.core().renderSample();
          if (m < minMix) minMix = m;
          if (m > maxMix) maxMix = m;
        }
        CHECK(256 + minMix >= 0 && 256 + maxMix <= 511);
      }
    }
  }
}
