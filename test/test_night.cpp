// Night light (program 1), driven through the real App on the mock hardware.
#include "App.h"
#include "Audio.h"
#include "Config.h"
#include "NightLight.h"
#include "ProgState.h"
#include "Leds.h"
#include "Pot.h"
#include "test_helpers.h"

namespace {

struct NightSim {
  Audio audio;
  App app;
  NightSim() : app(&audio) { mockReset(); g_hal.pot = 600; app.begin(g_hal.millis, 0); }
  void run(unsigned long ms) {
    for (unsigned long i = 0; i < ms; i++) {
      g_hal.millis++;
      app.update(g_hal.millis);
      audio.update(g_hal.millis);
    }
  }
  // Jump the clock in 1 s steps (the app only needs to see time pass).
  void runLong(unsigned long ms) {
    for (unsigned long i = 0; i < ms; i += 50) {
      g_hal.millis += 50;
      app.update(g_hal.millis);
    }
  }
  void press() { g_hal.button = true; run(60); g_hal.button = false; run(60); }
  // The box starts on the Night light: let the pot settle at its rest position.
  void startNight() { run(600); }
  // A long press: switch to the other program, and let it start.
  void longHold() {
    g_hal.button = true;
    run(cfg::kLongPressMs + cfg::kDebounceMs + 5);
    g_hal.button = false;
    run(cfg::kSwitchFlashMs + 60);
  }
  bool same() {
    return g_hal.pwm[0] == g_hal.pwm[3] && g_hal.pwm[1] == g_hal.pwm[4] && g_hal.pwm[2] == g_hal.pwm[5];
  }
};

// Expected channel value for a colour byte at a pot value, +-1 for the smoothed pot.
static bool near(int actual, int colour, int pot, int pct = 100)
{
  int lo = (colour * (nightLevel((uint16_t)(pot - 3)) * pct / 100) + 127) / 255;
  int hi = (colour * (nightLevel((uint16_t)(pot + 3)) * pct / 100) + 127) / 255;
  return actual >= lo && actual <= hi;
}

}  // namespace

void test_night()
{
  // Level curve: dim floor at the bottom, full at the top, monotonic.
  CHECK_EQ(nightLevel(0), cfg::kNightMinLevel);
  CHECK_EQ(nightLevel(1023), 255);
  bool mono = true;
  for (uint16_t v = 1; v < 1024; v++) if (nightLevel(v) < nightLevel(v - 1)) mono = false;
  CHECK(mono);

  // Starts as moonlight on both LEDs at the pot's brightness.
  {
    NightSim s;
    s.startNight();
    CHECK(s.app.mode() == App::RUN);
    CHECK(near(g_hal.pwm[0], 0x86, 600));
    CHECK(near(g_hal.pwm[1], 0x7E, 600, cfg::kLedGreenPct));
    CHECK(near(g_hal.pwm[2], 0x73, 600, cfg::kLedBluePct));
    CHECK(s.same());

    // Short press: sun, then moon again.
    s.press();
    CHECK(near(g_hal.pwm[0], 0xFF, 600));
    CHECK(near(g_hal.pwm[1], 0xB5, 600, cfg::kLedGreenPct));
    CHECK(near(g_hal.pwm[2], 0x4C, 600, cfg::kLedBluePct));
    CHECK(s.same());
    s.press();
    CHECK(near(g_hal.pwm[0], 0x86, 600));

    // The pot sets the brightness: brighter up, never dark at the bottom.
    g_hal.pot = 1023; s.run(200);
    CHECK_EQ(g_hal.pwm[0], 0x86);
    g_hal.pot = 0; s.run(400);
    CHECK(g_hal.pwm[0] >= 1 && g_hal.pwm[1] >= 1 && g_hal.pwm[2] >= 1);
    CHECK(g_hal.pwm[0] < 10);
  }

  // The dimmest glow keeps all three colour channels lit, for both moods.
  {
    uint8_t lvl = cfg::kNightMinLevel;
    CHECK(((0x73 * lvl + 127) / 255) >= 1);
    CHECK(((0x4C * lvl + 127) / 255) >= 1);
  }

  // Silent: the program never starts a sound.
  {
    NightSim s;
    s.startNight();
    s.press(); s.press();
    s.run(500);
    CHECK(s.audio.playing(0) == 0);
  }

  // Stays on for 20 minutes, then fades out over one minute, then stays off.
  {
    NightSim s;
    s.startNight();
    uint8_t full = g_hal.pwm[0];
    CHECK_EQ(cfg::kNightIdleMs, 1200000UL);          // 20 minutes, written out on purpose
    CHECK_EQ(cfg::kNightFadeMs, 60000UL);            // one minute
    s.runLong(1200000UL - 5000);
    CHECK_EQ(g_hal.pwm[0], full);
    s.runLong(5000 + 30000);
    CHECK(g_hal.pwm[0] > 0 && g_hal.pwm[0] < full);
    CHECK(g_hal.pwm[0] > full / 3 && g_hal.pwm[0] < full * 2 / 3 + 2);
    s.runLong(cfg::kNightFadeMs);
    CHECK_EQ(s.app.mode() == App::RUN, true);
    for (int i = 0; i < 6; i++) CHECK_EQ(g_hal.pwm[i], 0);
    // Pot noise (small changes) does not wake it.
    g_hal.pot = 601; s.run(100);
    g_hal.pot = 599; s.run(100);
    for (int i = 0; i < 6; i++) CHECK_EQ(g_hal.pwm[i], 0);
    // A short press wakes it, and the mood toggles.
    s.press();
    CHECK(g_hal.pwm[0] > 0);
    CHECK(near(g_hal.pwm[0], 0xFF, 600));
  }

  // A real pot movement restores the light and restarts the 20 minutes.
  {
    NightSim s;
    s.startNight();
    s.runLong(cfg::kNightIdleMs + cfg::kNightFadeMs + 1000);
    CHECK_EQ(g_hal.pwm[0], 0);
    g_hal.pot = 900; s.run(300);
    CHECK(near(g_hal.pwm[0], 0x86, 900));
    s.runLong(cfg::kNightIdleMs - 5000);
    CHECK(g_hal.pwm[0] > 0);
    s.runLong(5000 + cfg::kNightFadeMs + 1000);
    CHECK_EQ(g_hal.pwm[0], 0);
  }

  // Switching through the Synth and the Drums and back starts clean: moonlight, timer reset, whatever it was before.
  {
    NightSim s;
    s.startNight();
    s.press();                                        // sun
    s.runLong(cfg::kNightIdleMs + cfg::kNightFadeMs + 1000);
    CHECK_EQ(g_hal.pwm[0], 0);
    s.longHold();
    CHECK_EQ(s.app.currentProgram(), 1);
    s.longHold();
    CHECK_EQ(s.app.currentProgram(), 2);
    s.longHold();
    CHECK_EQ(s.app.currentProgram(), 0);
    s.run(300);
    CHECK(near(g_hal.pwm[0], 0x86, 600));             // moon again, lit
    CHECK(near(g_hal.pwm[1], 0x7E, 600, cfg::kLedGreenPct));
    s.runLong(cfg::kNightIdleMs - 5000);              // and a full 20 minutes again
    CHECK(g_hal.pwm[0] > 0);
  }

  // A fresh start is moonlight and a fresh timer, whatever the shared state held before.
  {
    Leds leds; leds.begin();
    PotLogic pot; pot.update(600);
    g_progState.night.sun = true;
    g_progState.night.lastInput = 12345;
    Ctx c = { 1000000UL, leds, pot, false, false, 0 };
    nightStart(c);
    CHECK(!g_progState.night.sun);
    CHECK_EQ(g_progState.night.lastInput, 1000000UL);
    CHECK_EQ(leds.get(0), (0x86 * nightLevel(600) + 127) / 255);
  }

  // The 20 minutes survive the 32-bit millis() wrap (about 49.7 days).
  {
    NightSim s;
    g_hal.millis = 0xFFFFFFFFUL - 5000;
    s.app.begin(g_hal.millis);
    s.startNight();
    s.runLong(cfg::kNightIdleMs - 10000);
    CHECK(g_hal.pwm[0] > 0);
    s.runLong(10000 + cfg::kNightFadeMs + 1000);
    CHECK_EQ(g_hal.pwm[0], 0);
  }
}
