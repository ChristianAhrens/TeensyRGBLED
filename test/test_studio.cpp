// Colour studio (program 1), driven through the real App on the mock hardware.
#include <stdlib.h>
#include "App.h"
#include "Audio.h"
#include "Color.h"
#include "Config.h"
#include "ProgState.h"
#include "test_helpers.h"

namespace {

struct StudioSim {
  Audio audio;
  App app;
  explicit StudioSim(uint16_t pot = 512) : app(&audio) { mockReset(); g_hal.pot = pot; app.begin(g_hal.millis); }
  void run(unsigned long ms) {
    for (unsigned long i = 0; i < ms; i++) {
      g_hal.millis++;
      app.update(g_hal.millis);
      audio.update(g_hal.millis);
    }
  }
  void press() { g_hal.button = true; run(60); g_hal.button = false; run(60); }
  void pot(uint16_t v) { g_hal.pot = v; run(300); }
  // Long press into the selection mode, then choose zone 0 (this program again).
  void reselect() {
    g_hal.button = true;
    run(cfg::kLongPressMs + cfg::kDebounceMs + 5);
    g_hal.button = false;
    run(cfg::kEntryCueMs + 60);
    g_hal.pot = 85;
    run(300);
    press();
    run(cfg::kConfirmMs + 60);
  }
  // Brightest and dimmest value seen on a channel over a flash cycle or two.
  void range(int ch, int &lo, int &hi) {
    lo = 999; hi = -1;
    for (int i = 0; i < 1400; i++) {
      run(1);
      if (g_hal.pwm[ch] < lo) lo = g_hal.pwm[ch];
      if (g_hal.pwm[ch] > hi) hi = g_hal.pwm[ch];
    }
  }
};

bool near(int a, int b, int tol = 2) { return abs(a - b) <= tol; }

}  // namespace

void test_studio()
{
  // Power-up: orange and cyan at about half brightness through the gamma curve, steady.
  {
    StudioSim s;
    uint8_t lvl = gamma8(128);
    CHECK_EQ(lvl, 56);
    CHECK_EQ(g_hal.pwm[0], 56);                       // orange: red full
    CHECK(near(g_hal.pwm[1], 28, 1));                 // green about half
    CHECK_EQ(g_hal.pwm[2], 0);
    CHECK_EQ(g_hal.pwm[3], 0);                        // cyan: no red
    CHECK_EQ(g_hal.pwm[4], 56);
    CHECK_EQ(g_hal.pwm[5], 56);
    int before = g_hal.pwmWrites;
    s.run(3000);
    CHECK_EQ(g_hal.pwmWrites, before);                // steady, nothing flashes
    // Pot movement does nothing in the steady state.
    s.pot(1000);
    s.pot(10);
    CHECK_EQ(g_hal.pwm[0], 56);
    CHECK_EQ(g_hal.pwm[5], 56);
  }

  // Step 1: colour of LED 1. The value jumps to the pot position, LED 1 flashes, LED 2 stays.
  {
    StudioSim s(512);
    s.press();
    int lo, hi;
    s.range(2, lo, hi);                               // blue of LED 1: cyan at pot 512, so 56
    CHECK(near(hi, 56));
    CHECK(near(lo, (56 * 20 + 50) / 100, 1));         // dips to about 20 %
    CHECK_EQ(g_hal.pwm[3], 0);                        // LED 2 is steady cyan
    CHECK_EQ(g_hal.pwm[4], 56);
    CHECK_EQ(g_hal.pwm[5], 56);
    // The pot sweeps the hue wheel: pot 0 is red, a third of the way is green.
    s.pot(0);
    s.range(0, lo, hi);
    CHECK(near(hi, 56)); CHECK_EQ(g_hal.pwm[1], 0);
    s.pot(341);
    s.range(1, lo, hi);
    CHECK(near(hi, 56));
    s.pot(1023);                                      // almost back to red
    s.range(0, lo, hi);
    CHECK(near(hi, 56));
  }

  // Hue is linear in the pot: every red, green or blue channel changes monotonically per segment.
  {
    StudioSim s(0);
    s.press();
    int last = -1;
    bool mono = true;
    for (int p = 0; p <= 170; p += 10) {              // first segment: red to yellow, green rises
      s.pot((uint16_t)p);
      int hi = 0;
      for (int i = 0; i < 700; i++) { s.run(1); if (g_hal.pwm[1] > hi) hi = g_hal.pwm[1]; }
      if (hi < last) mono = false;
      last = hi;
    }
    CHECK(mono);
    CHECK(last > 20);
  }

  // Step 2: brightness of LED 1 through the gamma curve; colour stays.
  {
    StudioSim s(1023);
    s.press(); s.press();                             // brightness 1, jumps to full
    int lo, hi;
    s.range(0, lo, hi);
    CHECK(hi >= 250);                                 // orange red channel at full level
    CHECK(near(lo, (hi * 20 + 50) / 100, 3));
    CHECK(near(g_hal.pwm[4], 56, 0));                 // LED 2 unchanged
    s.pot(0);                                         // dark
    s.range(0, lo, hi);
    CHECK_EQ(hi, 0);
    s.pot(512);
    s.range(0, lo, hi);
    CHECK(near(hi, 56, 3));                           // middle of the pot is the default 50 %
  }

  // Steps 3 and 4 edit LED 2 only, step 5 is steady, and the sixth press wraps to step 1.
  {
    StudioSim s(512);
    s.press(); s.press();                             // brightness 1
    uint8_t led1[3] = { g_hal.pwm[0], g_hal.pwm[1], g_hal.pwm[2] };
    (void)led1;
    s.press();                                        // colour 2: jumps to pot (cyan at 512)
    s.pot(0);                                         // red
    int lo, hi;
    s.range(3, lo, hi);
    CHECK(near(hi, 56));
    CHECK(lo < hi);                                   // LED 2 flashes
    s.range(0, lo, hi);
    CHECK_EQ(lo, hi);                                 // LED 1 steady while LED 2 is edited
    s.press();                                        // brightness 2
    s.pot(1023);
    s.range(3, lo, hi);
    CHECK(hi >= 250);
    s.press();                                        // steady
    int b4 = g_hal.pwmWrites;
    s.run(2000);
    CHECK_EQ(g_hal.pwmWrites, b4);
    s.pot(100);
    CHECK_EQ(g_hal.pwmWrites, b4);                    // the pot is ignored
    s.press();                                        // wraps: colour 1 again, jumps to pot 100
    s.range(0, lo, hi);
    CHECK(lo < hi);
  }

  // Flash: 1.5 Hz, on for 75 % of the cycle.
  {
    StudioSim s(512);
    s.press();
    int on = 0, total = 0, edges = 0, prev = -1;
    for (int i = 0; i < 6670; i++) {
      s.run(1);
      bool lit = g_hal.pwm[2] > 30;
      if (lit) on++;
      total++;
      if (prev != -1 && lit != (prev != 0)) edges++;
      prev = lit;
    }
    CHECK(on * 100 / total >= 72 && on * 100 / total <= 78);
    CHECK(edges >= 19 && edges <= 21);                // 10 cycles: 20 edges
  }

  // The selection mode does not repaint the LED, until the pot is touched again.
  {
    StudioSim s(512);
    s.press();                                        // colour 1 at cyan
    int lo, hi;
    s.range(2, lo, hi);
    int blueBefore = hi;
    s.reselect();                                     // pot was moved to zone 0 for it
    CHECK(s.app.mode() == App::RUN);
    s.range(2, lo, hi);
    CHECK_EQ(hi, blueBefore);                         // colour unchanged although the pot moved
    CHECK(lo < hi);                                   // still in the edit step, still flashing
    s.pot(0);                                         // now it follows again
    s.range(2, lo, hi);
    CHECK_EQ(hi, 0);
  }

  // Choosing another program and coming back starts from the defaults again.
  {
    StudioSim s(512);
    s.press(); s.pot(0); s.press(); s.pot(1023);
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    g_hal.pot = 2 * 171 + 85; s.run(300); s.press(); s.run(cfg::kConfirmMs + 60);
    CHECK_EQ(s.app.currentProgram(), 2);
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    g_hal.pot = 85; s.run(300); s.press(); s.run(cfg::kConfirmMs + 60);
    CHECK_EQ(s.app.currentProgram(), 0);
    CHECK_EQ(g_hal.pwm[0], 56);
    CHECK(near(g_hal.pwm[1], 28, 1));
    CHECK_EQ(g_hal.pwm[4], 56);
    CHECK_EQ(g_progState.studio.step, 4);
  }

  // The program is silent.
  {
    StudioSim s;
    s.press(); s.pot(900); s.press(); s.pot(40);
    CHECK(s.audio.playing(0) == 0);
    CHECK(s.audio.playing(1) == 0);
  }
}
