#include "App.h"
#include "Audio.h"
#include "Sounds.h"
#include "Config.h"
#include "test_helpers.h"

// Drives the App in 1 ms steps against the mock hardware.
struct Sim {
  Audio audio;
  App app;
  Sim() : app(&audio) { mockReset(); g_hal.pot = 85; app.begin(g_hal.millis, 1); }   // program 2 is still a placeholder: the tests use its dim/bright stub
  void run(unsigned long ms) {
    for (unsigned long i = 0; i < ms; i++) {
      g_hal.millis++;
      app.update(g_hal.millis);
      audio.update(g_hal.millis);       // the audio driver does this in the real loop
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
  // Start on a placeholder program: its channel glows dimly, nothing else is lit.
  {
    Sim s;
    CHECK(s.app.mode() == App::RUN);
    CHECK_EQ(s.app.currentProgram(), 1);
    CHECK_EQ(g_hal.pwm[1], cfg::kStubDim);
    CHECK_EQ(s.litChannels(), 1);
  }
  // A short press reaches the program: dim <-> bright.
  {
    Sim s;
    s.press(100);
    CHECK_EQ(g_hal.pwm[1], cfg::kStubBright);
    s.press(100);
    CHECK_EQ(g_hal.pwm[1], cfg::kStubDim);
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
    s.potZone(5);                                // Night light
    g_hal.button = true;
    s.run(cfg::kDebounceMs + 5);                 // press-down selects
    CHECK(s.app.mode() == App::CONFIRM);
    CHECK_EQ(g_hal.pwm[5], 255);
    s.run(cfg::kConfirmMs + 5);
    CHECK(s.app.mode() == App::RUN);
    CHECK_EQ(s.app.currentProgram(), 5);
    CHECK_EQ(s.litChannels(), 6);                // started clean: Night light lights both LEDs
    uint8_t lit = g_hal.pwm[0];
    CHECK(lit > cfg::kStubDim);
    // Holding on for 3 s must not re-enter the selection mode, and the release does nothing.
    s.run(3000);
    CHECK(s.app.mode() == App::RUN);
    g_hal.button = false;
    s.run(100);
    CHECK_EQ(g_hal.pwm[0], lit);
  }
  // Selecting the running program resumes it with its state intact.
  {
    Sim s;
    s.press(100);                                // bright
    CHECK_EQ(g_hal.pwm[1], cfg::kStubBright);
    s.enterSelection();
    s.potZone(1);
    g_hal.button = true;
    s.run(cfg::kDebounceMs + 5 + cfg::kConfirmMs + 5);
    g_hal.button = false;
    s.run(60);
    CHECK(s.app.mode() == App::RUN);
    CHECK_EQ(s.app.currentProgram(), 1);
    CHECK_EQ(g_hal.pwm[1], cfg::kStubBright);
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
    CHECK_EQ(s.app.currentProgram(), 1);
    CHECK_EQ(g_hal.pwm[1], cfg::kStubBright);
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

  // Audio: a short press never wakes the audio output.
  {
    Sim s;
    s.press(300);
    CHECK(!s.audio.ready());
    CHECK(s.audio.playing(0) == 0);
  }
  // Audio: a held press wakes the output after 1 s, so the chirp can start at once at 2 s.
  {
    Sim s;
    g_hal.button = true;
    s.run(cfg::kPrepareHoldMs - 300);
    CHECK(!s.audio.ready());
    s.run(300 + 400);                              // 400 ms after the 1 s mark
    CHECK(s.audio.ready());
    s.run(700);                                    // 2.1 s in: just past the long press
    CHECK(s.app.mode() == App::ENTRY);
    CHECK(s.audio.playing(0) == kSoundEntryChirp.steps);
    CHECK(s.audio.core().busy(0));                 // it really plays, no soft start wait
    g_hal.button = false;
    s.run(100);
  }
  // Audio: the zone's selection sound plays on entering the zone, and a new zone replaces it.
  {
    Sim s;
    s.enterSelection();
    s.potZone(3);
    CHECK_EQ(s.app.highlighted(), 3);
    CHECK(s.audio.playing(0) == kSelectionSounds[3].steps);
    s.run(10);
    s.potZone(1);
    CHECK_EQ(s.app.highlighted(), 1);
    CHECK(s.audio.playing(0) == kSelectionSounds[1].steps);
  }
  // Audio: the sound repeats every 2 s while the pot rests, and the pulse restarts with it.
  {
    Sim s;
    s.enterSelection();
    s.potZone(2);
    // Wait for the sound to end, then check that it is silent in between.
    s.run(1400);
    CHECK(s.audio.playing(0) == 0);
    // Run until the repeat, then it plays again.
    bool replayed = false;
    for (int i = 0; i < 1500 && !replayed; i++) {
      s.run(1);
      if (s.audio.playing(0) == kSelectionSounds[2].steps) replayed = true;
    }
    CHECK(replayed);
    // At the restart the pulse is at its dark end, and a quarter second later at its peak.
    CHECK(g_hal.pwm[2] < 20);
    s.run(250);
    CHECK(g_hal.pwm[2] > 230);
  }
  // Audio: selecting plays the confirm blip and stops the selection sound.
  {
    Sim s;
    s.enterSelection();
    s.potZone(4);
    g_hal.button = true;
    s.run(cfg::kDebounceMs + 5);
    CHECK(s.app.mode() == App::CONFIRM);
    CHECK(s.audio.playing(0) == kSoundConfirm.steps);
    g_hal.button = false;
    s.run(300);
  }
  // Audio: leaving by timeout plays the confirm blip once.
  {
    Sim s;
    s.enterSelection();
    s.potZone(4);
    s.run(cfg::kSelectTimeoutMs - 200);
    CHECK(s.app.mode() == App::SELECT);
    bool blip = false;
    for (int i = 0; i < 600; i++) {
      s.run(1);
      if (s.audio.playing(0) == kSoundConfirm.steps) blip = true;
    }
    CHECK(s.app.mode() == App::RUN);
    CHECK(blip);
  }
  // Audio: the programs' sounds are stopped when the selection mode opens.
  {
    Sim s;
    static const SoundStep longTone[] = { { 440, 440, 5000, 200, 200, WAVE_SQUARE } };
    s.audio.prepare(g_hal.millis);
    s.run(200);
    s.audio.play(1, longTone, 1, g_hal.millis);
    CHECK(s.audio.playing(1) == longTone);
    s.enterSelection();
    CHECK(s.audio.playing(1) == 0);
  }
  // Without audio the app behaves as before.
  {
    mockReset(); g_hal.pot = 85;
    App app(0);
    app.begin(0);
    g_hal.button = true;
    for (unsigned long t = 1; t < 2500; t++) { g_hal.millis = t; app.update(t); }
    g_hal.button = false;
    for (unsigned long t = 2500; t < 3200; t++) { g_hal.millis = t; app.update(t); }
    CHECK(app.mode() == App::SELECT);
  }
}
