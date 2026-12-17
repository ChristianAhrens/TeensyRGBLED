#include "App.h"
#include "Config.h"
#include "test_helpers.h"

// Drives the App in 1 ms steps against the mock hardware.
struct Sim {
  App app;
  Sim() { mockReset(); g_hal.pot = 85; app.begin(g_hal.millis); }
  void run(unsigned long ms) {
    for (unsigned long i = 0; i < ms; i++) {
      g_hal.millis++;
      app.update(g_hal.millis);
    }
  }
  void press(unsigned long holdMs) { g_hal.button = true; run(holdMs); g_hal.button = false; run(60); }
  void potZone(int zone) { g_hal.pot = (uint16_t)(zone * 171 + 85); run(80); }
  // Long press, then wait through the entry cue into the selection mode.
  void enterSelection() {
    g_hal.button = true;
    run(cfg::kLongPressMs + cfg::kDebounceMs + 5);
    g_hal.button = false;
    run(cfg::kEntryCueMs + 60);
  }
  int litChannels() {
    int n = 0;
    for (int i = 0; i < 6; i++) if (g_hal.pwm[i]) n++;
    return n;
  }
};

void test_app()
{
  // Power-up: program 1 runs directly, its channel glows dimly, nothing else is lit.
  {
    Sim s;
    CHECK(s.app.mode() == App::RUN);
    CHECK_EQ(s.app.currentProgram(), 0);
    CHECK_EQ(g_hal.pwm[0], cfg::kStubDim);
    CHECK_EQ(s.litChannels(), 1);
  }
  // A short press reaches the program: dim <-> bright.
  {
    Sim s;
    s.press(100);
    CHECK_EQ(g_hal.pwm[0], cfg::kStubBright);
    s.press(100);
    CHECK_EQ(g_hal.pwm[0], cfg::kStubDim);
  }
  // Long press: the entry sweep lights one channel at a time, then the selection mode starts.
  {
    Sim s;
    g_hal.button = true;
    s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5);
    CHECK(s.app.mode() == App::ENTRY);
    CHECK_EQ(s.litChannels(), 1);
    s.run(cfg::kEntryCueMs + 10);
    CHECK(s.app.mode() == App::SELECT);
    g_hal.button = false;
    s.run(100);
    CHECK(s.app.mode() == App::SELECT);          // the release did not select or toggle anything
  }
  // Selection: the pot highlights a zone, only that channel pulses.
  {
    Sim s;
    s.enterSelection();
    s.potZone(3);
    CHECK(s.app.mode() == App::SELECT);
    CHECK_EQ(s.app.highlighted(), 3);
    bool onlyZone = true;
    int maxLevel = 0;
    for (int i = 0; i < 600; i++) {
      s.run(1);
      for (int c = 0; c < 6; c++) if (c != 3 && g_hal.pwm[c]) onlyZone = false;
      if (g_hal.pwm[3] > maxLevel) maxLevel = g_hal.pwm[3];
    }
    CHECK(onlyZone);
    CHECK(maxLevel > 200);                       // the pulse reaches near full brightness
  }
  // Selecting a different program: flash, then a clean start of that program.
  {
    Sim s;
    s.press(100);                                // program 1 is bright now
    s.enterSelection();
    s.potZone(3);
    g_hal.button = true;
    s.run(cfg::kDebounceMs + 5);                 // press-down selects
    CHECK(s.app.mode() == App::CONFIRM);
    CHECK_EQ(g_hal.pwm[3], 255);
    s.run(cfg::kConfirmMs + 5);
    CHECK(s.app.mode() == App::RUN);
    CHECK_EQ(s.app.currentProgram(), 3);
    CHECK_EQ(g_hal.pwm[3], cfg::kStubDim);       // started clean
    CHECK_EQ(s.litChannels(), 1);
    // Holding on for 3 s must not re-enter the selection mode, and the release does nothing.
    s.run(3000);
    CHECK(s.app.mode() == App::RUN);
    g_hal.button = false;
    s.run(100);
    CHECK_EQ(g_hal.pwm[3], cfg::kStubDim);
  }
  // Selecting the running program resumes it with its state intact.
  {
    Sim s;
    s.press(100);                                // bright
    CHECK_EQ(g_hal.pwm[0], cfg::kStubBright);
    s.enterSelection();
    s.potZone(0);
    g_hal.button = true;
    s.run(cfg::kDebounceMs + 5 + cfg::kConfirmMs + 5);
    g_hal.button = false;
    s.run(60);
    CHECK(s.app.mode() == App::RUN);
    CHECK_EQ(s.app.currentProgram(), 0);
    CHECK_EQ(g_hal.pwm[0], cfg::kStubBright);
  }
  // Timeout: after 30 s without input the previous program resumes.
  {
    Sim s;
    s.press(100);
    s.enterSelection();
    s.potZone(4);
    s.run(cfg::kSelectTimeoutMs - 1000);
    CHECK(s.app.mode() == App::SELECT);
    s.run(2000);
    CHECK(s.app.mode() == App::RUN);
    CHECK_EQ(s.app.currentProgram(), 0);
    CHECK_EQ(g_hal.pwm[0], cfg::kStubBright);
    CHECK_EQ(s.litChannels(), 1);
  }
  // A real pot movement restarts the timeout, noise does not.
  {
    Sim s;
    s.enterSelection();
    s.potZone(2);
    s.run(20000);
    g_hal.pot = (uint16_t)(2 * 171 + 85 + 60);
    s.run(20000);
    CHECK(s.app.mode() == App::SELECT);
    s.run(11000);
    CHECK(s.app.mode() == App::RUN);
  }
  // The LED outputs are only written when a value changes.
  {
    Sim s;
    int before = g_hal.pwmWrites;
    s.run(1000);
    CHECK_EQ(g_hal.pwmWrites, before);
  }
}
