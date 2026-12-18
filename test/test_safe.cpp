// Safe cracker (program 4), driven through the real App on the mock hardware.
#include <stdlib.h>
#include "App.h"
#include "Audio.h"
#include "Color.h"
#include "Config.h"
#include "ProgState.h"
#include "SafeCracker.h"
#include "Sounds.h"
#include "test_helpers.h"

namespace {

struct SafeSim {
  Audio audio;
  App app;
  explicit SafeSim(uint16_t pot = 500, unsigned long startMs = 0) : app(&audio) {
    mockReset();
    g_hal.millis = startMs;
    g_hal.pot = pot;
    app.begin(g_hal.millis, 3);                       // program 4 = index 3
  }
  void run(unsigned long ms) {
    for (unsigned long i = 0; i < ms; i++) {
      g_hal.millis++;
      app.update(g_hal.millis);
      audio.update(g_hal.millis);
    }
  }
  void press() { g_hal.button = true; run(60); g_hal.button = false; run(60); }
  void goTo(int v) { g_hal.pot = (uint16_t)v; run(300); }
  const SafeState &st() { return g_progState.safe; }
  int target(int i) { return st().target[i]; }
  // Ticks played over a time span (rising edges of the tick sound on voice 0).
  int ticksOver(unsigned long ms) {
    int n = 0; bool prev = false;
    for (unsigned long i = 0; i < ms; i++) {
      run(1);
      bool t = audio.playing(0) == kSoundTick.steps;
      if (t && !prev) n++;
      prev = t;
    }
    return n;
  }
  // The pot position that is 'extra' counts beyond the window edge from the target, on the side with room.
  int offset(int tgt, int extra) {
    int d = (int)cfg::kSafeWindowHalf + extra;
    return tgt + d <= 1023 ? tgt + d : tgt - d;
  }
};


}  // namespace

void test_safe()
{
  // The combination: inside the pot range, well apart, and different every time.
  {
    Random r;
    int minSeen = 2000, maxSeen = -1;
    bool apart = true, inRange = true;
    for (int i = 0; i < 2000; i++) {
      uint16_t t[3];
      safeDraw(r, t);
      for (int k = 0; k < 3; k++) {
        if (t[k] < 30 || t[k] > 993) inRange = false;       // away from the very ends of the pot
        if (t[k] < minSeen) minSeen = t[k];
        if (t[k] > maxSeen) maxSeen = t[k];
      }
      if (abs((int)t[0] - t[1]) < 154 || abs((int)t[0] - t[2]) < 154 || abs((int)t[1] - t[2]) < 154) apart = false;
    }
    CHECK(apart);
    CHECK(inRange);
    CHECK(minSeen < 100 && maxSeen > 920);            // the whole range is used
    CHECK_EQ(cfg::kSafeMinSeparation, 154);           // 15 % of 1023, written out on purpose
    CHECK_EQ(cfg::kSafeWindowHalf * 2, 40);           // about 4 % of the range
  }

  // The hint maths: red and fast inside the window, blue and slow when far, smooth in between.
  {
    CHECK_EQ(safeDistance(500, 500), 0);
    CHECK_EQ(safeDistance(520, 500), 0);              // the window edge counts as inside
    CHECK_EQ(safeDistance(521, 500), 1);
    CHECK_EQ(safeDistance(480, 500), 0);
    CHECK_EQ(safeDistance(479, 500), 1);
    CHECK_EQ(safeHue(0), 0);
    CHECK_EQ(safeHue(10000), 1024);
    CHECK_EQ(safeTickMs(0), 50UL);
    CHECK_EQ(safeTickMs(10000), 1000UL);
    bool smooth = true;
    for (uint16_t d = 1; d < 600; d++) {
      if (safeHue(d) < safeHue(d - 1) || safeTickMs(d) < safeTickMs(d - 1)) smooth = false;
      if (safeHue(d) - safeHue(d - 1) > 3 || safeTickMs(d) - safeTickMs(d - 1) > 3) smooth = false;
    }
    CHECK(smooth);
  }

  // Start: LED 2 dark, LED 1 shows the hint, nothing else. Red at the target, blue far away.
  {
    SafeSim s;
    int t = s.target(0);
    s.goTo(t);
    CHECK(g_hal.pwm[0] > 100 && g_hal.pwm[1] == 0 && g_hal.pwm[2] == 0);      // red
    CHECK_EQ(g_hal.pwm[3] + g_hal.pwm[4] + g_hal.pwm[5], 0);                 // LED 2 dark: no number found
    s.goTo(t < 512 ? 1023 : 0);
    CHECK(g_hal.pwm[0] == 0 && g_hal.pwm[1] == 0 && g_hal.pwm[2] > 100);      // blue
    s.goTo(s.offset(t, 256 - cfg::kSafeWindowHalf / 2 + 0 > 0 ? (cfg::kSafeFarCounts - cfg::kSafeWindowHalf) / 2 : 0));
    CHECK(g_hal.pwm[1] > 100 && g_hal.pwm[0] < 10 && g_hal.pwm[2] < 10);      // halfway: green
    s.goTo(s.offset(t, (cfg::kSafeFarCounts - cfg::kSafeWindowHalf) / 4));
    CHECK(g_hal.pwm[0] > 100 && g_hal.pwm[1] > 100 && g_hal.pwm[2] < 10);    // a quarter of the way: yellow
  }

  // Ticks speed up towards the target: about one a second far away, about twenty a second inside.
  {
    SafeSim s;
    int t = s.target(0);
    s.goTo(t < 512 ? 1023 : 0);
    int far = s.ticksOver(5000);
    CHECK(far >= 4 && far <= 6);
    s.goTo(s.offset(t, 120));
    int mid = s.ticksOver(2000);
    s.goTo(t);
    int near = s.ticksOver(2000);
    CHECK(near >= 36 && near <= 41);
    CHECK(mid > far * 2 / 5 + 2 && mid < near - 5);   // between the two
  }

  // A wrong try: soft buzz, brief flash, nothing lost. A child can mash the button.
  {
    SafeSim s;
    int t = s.target(0);
    s.goTo(s.offset(t, 80));
    g_hal.button = true; s.run(40); g_hal.button = false; s.run(35);   // just after the release
    CHECK(s.audio.playing(1) == kSoundSafeNope.steps);
    CHECK(g_hal.pwm[0] > 60 && g_hal.pwm[0] == g_hal.pwm[1] && g_hal.pwm[1] == g_hal.pwm[2]);   // white flash
    s.run(cfg::kSafeNopeFlashMs + 20);
    CHECK(!(g_hal.pwm[0] == g_hal.pwm[1] && g_hal.pwm[1] == g_hal.pwm[2]));                      // the hint is back
    for (int i = 0; i < 30; i++) s.press();
    CHECK_EQ(s.st().found, 0);
    CHECK_EQ(s.target(0), t);
    CHECK_EQ(g_hal.pwm[3] + g_hal.pwm[4] + g_hal.pwm[5], 0);
  }

  // The hit window: a few counts off still opens, clearly outside does not.
  {
    SafeSim s;
    int t = s.target(0);
    s.goTo(s.offset(t, 0));                           // exactly at the window edge
    s.press();
    CHECK_EQ(s.st().found, 1);
  }
  {
    SafeSim s;
    int t = s.target(0);
    s.goTo(s.offset(t, 15));
    s.press();
    CHECK_EQ(s.st().found, 0);
  }

  // A hit: chime, LED 2 steps up, the next number is the target. The old one no longer counts.
  {
    SafeSim s;
    int t0 = s.target(0), t1 = s.target(1);
    s.goTo(t0);
    s.press();
    CHECK_EQ(s.st().found, 1);
    CHECK(s.audio.playing(1) == kSoundSafeFound.steps || !s.audio.busy(1));
    int p1 = g_hal.pwm[3] + g_hal.pwm[4] + g_hal.pwm[5];
    CHECK(p1 > 0);                                    // LED 2 lit
    CHECK(g_hal.pwm[3] > g_hal.pwm[5]);               // gold: more red than blue
    s.press();                                        // still on number 1's position: wrong now
    CHECK_EQ(s.st().found, 1);
    s.goTo(t1);
    CHECK(g_hal.pwm[0] > 100 && g_hal.pwm[2] == 0);   // red again, for number 2
    s.press();
    CHECK_EQ(s.st().found, 2);
    int p2 = g_hal.pwm[3] + g_hal.pwm[4] + g_hal.pwm[5];
    CHECK(p2 > p1 * 2);                               // a visible step up
  }

  // Chime sound check on a warm output.
  {
    SafeSim s;
    s.goTo(s.target(0));
    s.run(500);
    g_hal.button = true; s.run(40); g_hal.button = false; s.run(30);
    CHECK(s.audio.playing(1) == kSoundSafeFound.steps);
  }

  // The whole round: three numbers open the safe, fanfare and sweep, then a new combination.
  {
    SafeSim s;
    int old[3] = { s.target(0), s.target(1), s.target(2) };
    for (int i = 0; i < 3; i++) { s.goTo(old[i]); if (i < 2) s.press(); }
    g_hal.button = true; s.run(40); g_hal.button = false; s.run(35);
    CHECK_EQ(s.st().found, 3);
    CHECK(s.audio.playing(1) == kSoundSafeFanfare.steps);
    // Both LEDs celebrate: they change colour all the time, and no hint ticks play.
    int changes = 0, last = -1, ticks = 0; bool prevTick = false;
    int lit0 = 0, lit1 = 0;
    for (int i = 0; i < 900; i++) {
      s.run(1);
      int sig = g_hal.pwm[0] * 3 + g_hal.pwm[1] * 5 + g_hal.pwm[2] * 7;
      if (sig != last) changes++;
      last = sig;
      if (g_hal.pwm[0] + g_hal.pwm[1] + g_hal.pwm[2] > 100) lit0++;
      if (g_hal.pwm[3] + g_hal.pwm[4] + g_hal.pwm[5] > 100) lit1++;
      bool t = s.audio.playing(0) == kSoundTick.steps;
      if (t && !prevTick) ticks++;
      prevTick = t;
    }
    CHECK(changes > 100);
    CHECK(lit0 > 800 && lit1 > 800);
    CHECK_EQ(ticks, 0);
    CHECK_EQ(s.st().found, 3);
    s.press();                                        // ignored during the celebration
    CHECK_EQ(s.st().found, 3);
    s.run(cfg::kSafeCelebrationMs);
    CHECK_EQ(s.st().found, 0);
    CHECK_EQ(g_hal.pwm[3] + g_hal.pwm[4] + g_hal.pwm[5], 0);                 // progress cleared
    bool changed = false;
    for (int i = 0; i < 3; i++) if (s.target(i) != old[i]) changed = true;
    CHECK(changed);                                   // a new combination
    CHECK(abs(s.target(0) - s.target(1)) >= 154 && abs(s.target(1) - s.target(2)) >= 154 && abs(s.target(0) - s.target(2)) >= 154);
    // And it plays on: the new first number opens.
    s.goTo(s.target(0)); s.press();
    CHECK_EQ(s.st().found, 1);
  }

  // The selection mode keeps the combination and the progress, and the timers stand still.
  {
    SafeSim s;
    s.goTo(s.target(0)); s.press();
    int t[3] = { s.target(0), s.target(1), s.target(2) };
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    g_hal.pot = 3 * 171 + 85; s.run(300);
    s.press(); s.run(cfg::kConfirmMs + 60);
    CHECK(s.app.mode() == App::RUN);
    CHECK_EQ(s.app.currentProgram(), 3);
    CHECK_EQ(s.st().found, 1);
    for (int i = 0; i < 3; i++) CHECK_EQ(s.target(i), t[i]);
  }

  // Choosing another program and coming back forgets the combination.
  {
    SafeSim s;
    int t[3] = { s.target(0), s.target(1), s.target(2) };
    s.goTo(s.target(0)); s.press();
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    g_hal.pot = 2 * 171 + 85; s.run(300); s.press(); s.run(cfg::kConfirmMs + 60);   // another program (Synth)
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    g_hal.pot = 3 * 171 + 85; s.run(300); s.press(); s.run(cfg::kConfirmMs + 60);
    CHECK_EQ(s.app.currentProgram(), 3);
    CHECK_EQ(s.st().found, 0);
    bool changed = false;
    for (int i = 0; i < 3; i++) if (s.target(i) != t[i]) changed = true;
    CHECK(changed);
  }

  // Different power-ups give different combinations (the first press seeds the generator).
  {
    int first[2];
    unsigned long start[2] = { 0, 4242 };
    for (int v = 0; v < 2; v++) {
      SafeSim s(500, start[v]);
      s.press();                                      // the seeding press
      first[v] = 0;
      // The combination was drawn at program start, before the first press. The second one,
      // drawn after opening the safe, depends on the seed.
      for (int i = 0; i < 3; i++) { s.goTo(s.target(i)); s.press(); }
      s.run(cfg::kSafeCelebrationMs + 100);
      first[v] = s.target(0);
    }
    CHECK(first[0] != first[1]);
  }
}
