// Rhythm machine (program 2), driven through the real App on the mock hardware.
#include <stdlib.h>
#include "App.h"
#include "Audio.h"
#include "Config.h"
#include "ProgState.h"
#include "Rhythm.h"
#include "Sounds.h"
#include "test_helpers.h"

namespace {

int popcount(unsigned v) { int n = 0; while (v) { n += v & 1; v >>= 1; } return n; }

struct RhythmSim {
  Audio audio;
  App app;
  unsigned long hits[2][400];
  int hitCount[2];
  explicit RhythmSim(uint16_t pot = 500) : app(&audio) {
    mockReset();
    g_hal.pot = pot;
    hitCount[0] = hitCount[1] = 0;
    app.begin(g_hal.millis, 1);                       // program 2 = index 1
  }
  void run(unsigned long ms) {
    for (unsigned long i = 0; i < ms; i++) {
      unsigned long before[2] = { st().lastHit[0], st().lastHit[1] };
      g_hal.millis++;
      app.update(g_hal.millis);
      audio.update(g_hal.millis);
      for (int p = 0; p < 2; p++) {
        if (st().lastHit[p] != before[p] && hitCount[p] < 400) hits[p][hitCount[p]++] = st().lastHit[p];
      }
    }
  }
  void press() { g_hal.button = true; run(60); g_hal.button = false; run(60); }
  void pot(uint16_t v) { g_hal.pot = v; run(300); }
  const RhythmState &st() { return g_progState.rhythm; }
  static uint16_t zonePot(int zone) { return (uint16_t)(zone * 128 + 64); }
  // Hits of a pattern over the next 'ms'.
  int count(int p, unsigned long ms) { int before = hitCount[p]; run(ms); return hitCount[p] - before; }
  int litSum(int led) { return g_hal.pwm[led * 3] + g_hal.pwm[led * 3 + 1] + g_hal.pwm[led * 3 + 2]; }
  // Highest brightness of one LED's red or green channel seen over 'ms'.
  int peak(int led, unsigned long ms) {
    int pk = 0;
    for (unsigned long i = 0; i < ms; i++) { run(1); int v = litSum(led); if (v > pk) pk = v; }
    return pk;
  }
};

}  // namespace

void test_rhythm()
{
  // The presets: the two banks from docs/design.md, silent first, sparse to busy.
  {
    static const uint16_t a[8] = { 0x0000, 0x0001, 0x0101, 0x1111, 0x1449, 0x4545, 0x4D4D, 0xB5AD };
    static const uint16_t b[8] = { 0x0000, 0x1010, 0x4444, 0x5555, 0x555D, 0x7575, 0x76ED, 0xFFFF };
    bool ok = true, sparseToBusy = true;
    for (int z = 0; z < 8; z++) {
      if (rhythmPattern(0, (uint8_t)z) != a[z] || rhythmPattern(1, (uint8_t)z) != b[z]) ok = false;
      if (z > 0 && (popcount(a[z]) < popcount(a[z - 1]) || popcount(b[z]) < popcount(b[z - 1]))) sparseToBusy = false;
    }
    CHECK(ok);
    CHECK(sparseToBusy);
    CHECK_EQ(rhythmPattern(0, 99), 0xB5AD);           // out of range is clamped
    // The volume curve: silent to full, never louder than the pot position says.
    CHECK_EQ(rhythmGain(0), 0);
    CHECK_EQ(rhythmGain(255), 255);
    CHECK_EQ(rhythmGain(180), 127);
    bool mono = true;
    for (int v = 1; v < 256; v++) if (rhythmGain((uint8_t)v) < rhythmGain((uint8_t)(v - 1))) mono = false;
    CHECK(mono);
  }

  // Start: mid-density presets, middle volumes, first beat after a short wind-up.
  {
    RhythmSim s;
    CHECK_EQ(s.st().state, 0);
    CHECK_EQ(s.st().zone[0], 3);
    CHECK_EQ(s.st().zone[1], 2);
    CHECK_EQ(s.st().level[0], 180);
    CHECK_EQ(s.st().level[1], 180);
    CHECK_EQ(s.audio.core().gain(0), 127);
    CHECK_EQ(s.audio.core().gain(1), 127);
    s.run(150);
    CHECK_EQ(s.hitCount[0] + s.hitCount[1], 0);       // still winding up
    s.run(100);
    CHECK_EQ(s.hitCount[0], 1);                       // the first step has a thump
    // The pot position at start edits nothing.
    CHECK_EQ(s.st().zone[0], 3);
  }

  // Timing: 100 BPM, a step every 150 ms, A on the 1st, 5th, 9th, 13th, B on the 3rd, 7th, ...
  {
    RhythmSim s;
    s.run(4800);
    CHECK_EQ(s.hitCount[0], 8);
    CHECK_EQ(s.hitCount[1], 8);
    bool exact = true;
    for (int i = 0; i < 8; i++) {
      if (s.hits[0][i] != 200 + 600UL * i) exact = false;       // 0x1111: every fourth step
      if (s.hits[1][i] != 500 + 600UL * i) exact = false;       // 0x4444: steps 3, 7, 11, 15
    }
    CHECK(exact);
  }

  // No drift: after 200 bars (8 minutes) the beat is still exactly on the grid.
  {
    RhythmSim s;
    s.run(200UL * 2400);
    unsigned long last = s.hits[0][s.hitCount[0] - 1];
    CHECK_EQ((last - 200) % 600, 0UL);
    CHECK(s.hitCount[0] >= 380 || last > 470000UL);
  }

  // A slower loop (a pass every 7 ms) still keeps the grid: the clock advances by whole steps.
  {
    mockReset(); g_hal.pot = 500;
    Audio audio;
    App app(&audio);
    app.begin(0, 1);
    int hitsA = 0;
    unsigned long last = g_progState.rhythm.lastHit[0];
    for (unsigned long t = 7; t <= 480000UL; t += 7) {
      g_hal.millis = t;
      app.update(t);
      audio.update(t);
      if (g_progState.rhythm.lastHit[0] != last) { hitsA++; last = g_progState.rhythm.lastHit[0]; }
    }
    // 480 s at 100 BPM: one thump every 600 ms from 200 ms on.
    CHECK(hitsA >= 799 && hitsA <= 800);
  }

  // The drums: thump on voice 0, tick on voice 1, played when the pattern says.
  {
    RhythmSim s;
    s.run(205);
    CHECK(s.audio.playing(0) == kSoundKick.steps);
    s.run(300);                                       // 505 ms: the first tick at step 3
    CHECK(s.audio.playing(1) == kSoundTick.steps || !s.audio.busy(1));
    bool tickSeen = false;
    RhythmSim t;
    for (int i = 0; i < 700; i++) { t.run(1); if (t.audio.playing(1) == kSoundTick.steps) tickSeen = true; }
    CHECK(tickSeen);
  }

  // The output stays awake between hits, so no hit is late; with silent patterns it goes quiet.
  {
    RhythmSim s;
    s.run(400);
    bool awake = true;
    for (int i = 0; i < 6000; i++) { s.run(1); if (!s.audio.ready()) awake = false; }
    CHECK(awake);
    s.pot(RhythmSim::zonePot(0));                     // pattern A: silent
    s.press();
    s.pot(RhythmSim::zonePot(0));                     // pattern B: silent
    s.run(5000);
    CHECK(!s.audio.ready());
    CHECK_EQ(s.litSum(0) + s.litSum(1), 0);
  }

  // State 1: the pot picks pattern A. Each preset plays exactly its hits per bar.
  for (int z = 0; z < 8; z++) {
    RhythmSim s(RhythmSim::zonePot(z == 0 ? 7 : 0));
    s.run(300);
    s.pot(RhythmSim::zonePot(z));
    s.run(2400);                                      // let the sweep across zones pass
    CHECK_EQ(s.st().zone[0], z);
    int a = s.count(0, 2400 * 2) / 2;                 // two bars
    CHECK_EQ(a, popcount(rhythmPattern(0, (uint8_t)z)));
    CHECK_EQ(s.st().zone[1], 2);                      // pattern B untouched
  }

  // Four states, in order, wrapping: A, B, volume A, volume B.
  {
    RhythmSim s;
    s.run(300);
    CHECK_EQ(s.st().state, 0);
    s.pot(RhythmSim::zonePot(6));
    CHECK_EQ(s.st().zone[0], 6);
    s.press();
    CHECK_EQ(s.st().state, 1);
    CHECK_EQ(s.st().zone[1], 6);                      // the value jumps to the pot position at once
    CHECK_EQ(s.st().zone[0], 6);
    s.pot(RhythmSim::zonePot(1));
    CHECK_EQ(s.st().zone[1], 1);
    CHECK_EQ(s.st().zone[0], 6);                      // pattern A stays
    s.press();
    CHECK_EQ(s.st().state, 2);
    s.pot(1023);
    CHECK_EQ(s.st().level[0], 255);
    CHECK_EQ(s.audio.core().gain(0), 255);
    CHECK_EQ(s.audio.core().gain(1), 127);            // B keeps its volume
    s.pot(0);
    CHECK_EQ(s.audio.core().gain(0), 0);
    s.press();
    CHECK_EQ(s.st().state, 3);
    CHECK_EQ(s.st().level[1], 0);                     // jumps to the pot (still at the bottom)
    s.pot(512);
    CHECK(abs(s.st().level[1] - 128) <= 1);          // the smoothed pot reads 511 or 512
    CHECK_EQ(s.audio.core().gain(1), rhythmGain(s.st().level[1]));
    CHECK_EQ(s.audio.core().gain(0), 0);              // A stays muted
    s.press();
    CHECK_EQ(s.st().state, 0);                        // wraps
    s.pot(RhythmSim::zonePot(2));
    CHECK_EQ(s.st().zone[0], 2);
    CHECK_EQ(s.audio.core().gain(1), rhythmGain(s.st().level[1]));
  }

  // LEDs: A flashes LED 1 orange, B flashes LED 2 cyan, dark between the hits.
  {
    RhythmSim s;
    s.run(195);
    bool orange = false, cyan = false;
    for (int i = 0; i < 4800; i++) {
      s.run(1);
      if (g_hal.pwm[0] > g_hal.pwm[1] && g_hal.pwm[1] > 0 && g_hal.pwm[2] == 0) orange = true;
      if (g_hal.pwm[3] == 0 && g_hal.pwm[4] > 0 && g_hal.pwm[4] == g_hal.pwm[5]) cyan = true;
    }
    CHECK(orange);
    CHECK(cyan);
    // Right after a hit LED 1 is lit, 260 ms later it is dark again (hits come every 600 ms).
    RhythmSim t;
    t.run(200 + 5);
    CHECK(t.litSum(0) > 0);
    CHECK_EQ(t.litSum(1), 0);
    t.run(255);                                       // 460 ms
    CHECK_EQ(t.litSum(0), 0);
    t.run(45);                                        // 505 ms: B's first hit was at 500
    CHECK(t.litSum(1) > 0);
    CHECK_EQ(t.litSum(0), 0);
  }

  // The edited pattern flashes brighter and longer.
  {
    RhythmSim s(RhythmSim::zonePot(7));               // 7 is far from the defaults, ignored until moved
    s.run(300);
    // State A: A is edited. Same decay of the two patterns is compared at the hits of step 0 and 2.
    int pa = 0, pb = 0;
    for (int i = 0; i < 2400; i++) {
      s.run(1);
      if (s.litSum(0) > pa) pa = s.litSum(0);
      if (s.litSum(1) > pb) pb = s.litSum(1);
    }
    CHECK(pa > pb);
    // And the other way round in state B.
    s.press();
    int pa2 = 0, pb2 = 0;
    for (int i = 0; i < 2400; i++) {
      s.run(1);
      if (s.litSum(0) > pa2) pa2 = s.litSum(0);
      if (s.litSum(1) > pb2) pb2 = s.litSum(1);
    }
    CHECK(pb2 > pa2);
    // It also holds longer: 150 ms after a hit the edited LED is still lit, the other is dark.
    RhythmSim t;
    t.run(200 + 150);
    CHECK(t.litSum(0) > 0);                           // A is edited in state A
    RhythmSim u;
    u.press();                                        // state B: A is no longer the edited one
    u.run(200 + 150);
    CHECK_EQ(u.litSum(0), 0);
  }

  // Volume states: the edited LED glows steadily and its flash shows the volume.
  {
    RhythmSim s;
    s.run(300);
    s.press(); s.press();                             // volume A
    CHECK_EQ(s.st().state, 2);
    s.pot(1023);
    int minA = 999;
    for (int i = 0; i < 1200; i++) { s.run(1); if (s.litSum(0) < minA) minA = s.litSum(0); }
    CHECK(minA > 0);                                  // never dark: the glow
    int loud = s.peak(0, 1200);
    s.pot(200);
    int quiet = s.peak(0, 1200);
    CHECK(loud > quiet);
    // LED 2 has no glow in this state.
    int minB = 999;
    for (int i = 0; i < 1200; i++) { s.run(1); if (s.litSum(1) < minB) minB = s.litSum(1); }
    CHECK_EQ(minB, 0);
  }

  // The selection mode: the beat stands still, the volume is restored, the pot edits nothing after.
  {
    RhythmSim s;
    s.run(300);
    s.pot(RhythmSim::zonePot(5));                     // pattern A zone 5
    s.run(137);                                       // somewhere between two steps
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    // (the program runs during the 2 s hold, so measure from the moment it is paused)
    s.run(cfg::kEntryCueMs + 60);
    CHECK(s.app.mode() == App::SELECT);
    CHECK_EQ(s.audio.core().gain(0), 255);            // the selection sounds are not muted
    CHECK_EQ(s.audio.core().gain(1), 255);
    unsigned long pausedStepDue = s.st().nextStep;
    s.run(12000);
    g_hal.pot = 1 * 171 + 85; s.run(300);             // zone 2 = this program
    int hitsBefore = s.hitCount[0] + s.hitCount[1];
    s.press(); s.run(cfg::kConfirmMs + 5);
    CHECK(s.app.mode() == App::RUN);
    // The step due at the pause is pushed back by the time spent in the selection mode.
    CHECK(s.st().nextStep >= pausedStepDue + 12000);
    CHECK(s.st().nextStep <= pausedStepDue + 12000 + 1200);   // plus the entry cue and the choosing
    CHECK_EQ(s.audio.core().gain(0), rhythmGain(180));
    CHECK_EQ(s.audio.core().gain(1), rhythmGain(180));
    CHECK_EQ(s.st().zone[0], 5);                      // the pot moved a lot, nothing was edited
    s.run(300);
    CHECK(s.hitCount[0] + s.hitCount[1] - hitsBefore <= 10);   // the beat carries on, no burst of catch-up hits
    CHECK_EQ(s.st().zone[0], 5);
    s.pot(RhythmSim::zonePot(1));                     // touched again: now it edits
    CHECK_EQ(s.st().zone[0], 1);
  }

  // Choosing another program and coming back starts again from the defaults.
  {
    RhythmSim s;
    s.run(300);
    s.pot(RhythmSim::zonePot(7));
    s.press(); s.pot(1023); s.press(); s.pot(900);
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    g_hal.pot = 5 * 171 + 85; s.run(300); s.press(); s.run(cfg::kConfirmMs + 60);
    CHECK_EQ(s.app.currentProgram(), 5);
    CHECK_EQ(s.audio.core().gain(0), 255);            // the gains were handed back
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    g_hal.pot = 1 * 171 + 85; s.run(300); s.press(); s.run(cfg::kConfirmMs + 60);
    CHECK_EQ(s.app.currentProgram(), 1);
    CHECK_EQ(s.st().state, 0);
    CHECK_EQ(s.st().zone[0], 3);
    CHECK_EQ(s.st().zone[1], 2);
    CHECK_EQ(s.st().level[0], 180);
    CHECK_EQ(s.audio.core().gain(0), rhythmGain(180));
  }

  // Without audio the program still runs and flashes.
  {
    mockReset(); g_hal.pot = 500;
    App app(0);
    app.begin(0, 1);
    int lit = 0;
    for (unsigned long t = 1; t < 1500; t++) {
      g_hal.millis = t; app.update(t);
      if (g_hal.pwm[0] + g_hal.pwm[1] + g_hal.pwm[2] > 0) lit++;
    }
    CHECK(lit > 50);
  }
}
