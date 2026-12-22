#include "App.h"
#include "Audio.h"
#include "Sounds.h"
#include "Config.h"
#include "test_helpers.h"

// Drives the App in 1 ms steps against the mock hardware.
struct Sim {
  Audio audio;
  App app;
  explicit Sim(uint8_t program = 0) : app(&audio) { mockReset(); g_hal.pot = 600; app.begin(g_hal.millis, program); }
  void run(unsigned long ms) {
    for (unsigned long i = 0; i < ms; i++) {
      g_hal.millis++;
      app.update(g_hal.millis);
      audio.update(g_hal.millis);       // the audio driver does this in the real loop
    }
  }
  void press(unsigned long holdMs) { g_hal.button = true; run(holdMs); g_hal.button = false; run(60); }
  // Night light shows moonlight (green about 94 % of red) or sunlight (about 71 %), both with green scaled by kLedGreenPct.
  bool isSun() { return g_hal.pwm[1] * 100 < g_hal.pwm[0] * (37 * cfg::kLedGreenPct / 45); }
  int litChannels() {
    int n = 0;
    for (int i = 0; i < 6; i++) if (g_hal.pwm[i]) n++;
    return n;
  }
};

void test_app()
{
  CHECK_EQ(kProgramCount, 3);
  // The box starts on the Night light: both LEDs show moonlight.
  {
    Sim s;
    CHECK(s.app.mode() == App::RUN);
    CHECK_EQ(s.app.currentProgram(), 0);
    CHECK_EQ(s.litChannels(), 6);
    CHECK(!s.isSun());
  }
  // A short press reaches the program: moon <-> sun.
  {
    Sim s;
    s.press(100);
    CHECK(s.isSun());
    s.press(100);
    CHECK(!s.isSun());
  }
  // A long press switches: all six channels flash first, then the Synth starts clean.
  {
    Sim s;
    s.press(100);                                // sunlight now, state that must not survive
    g_hal.button = true;
    s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5);
    CHECK(s.app.mode() == App::SWITCH);
    CHECK_EQ(s.app.currentProgram(), 1);
    CHECK_EQ(s.litChannels(), 6);
    CHECK(g_hal.pwm[0] > 150);                   // the flash starts bright ...
    s.run(cfg::kSwitchFlashMs / 2);
    CHECK(g_hal.pwm[0] > 0 && g_hal.pwm[0] < 150);   // ... and fades
    s.run(cfg::kSwitchFlashMs / 2 - 8);
    CHECK(s.app.mode() == App::SWITCH);            // still flashing just before the end
    s.run(10);
    CHECK(s.app.mode() == App::RUN);               // and started on time
    // Holding on must not switch again, and the release does nothing.
    s.run(3000);
    CHECK(s.app.mode() == App::RUN);
    CHECK_EQ(s.app.currentProgram(), 1);
    g_hal.button = false;
    s.run(200);
    CHECK_EQ(s.app.currentProgram(), 1);
    CHECK(s.app.mode() == App::RUN);
  }
  // The switch goes round: Night light, Synth, Drums, Night light, which starts clean (moonlight).
  {
    Sim s;
    s.press(100);                                // sunlight
    for (int i = 0; i < 3; i++) {
      g_hal.button = true;
      s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5);
      g_hal.button = false;
      s.run(cfg::kSwitchFlashMs + 100);
    }
    CHECK_EQ(s.app.currentProgram(), 0);
    CHECK(s.app.mode() == App::RUN);
    CHECK_EQ(s.litChannels(), 6);
    CHECK(!s.isSun());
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
  // Audio: a held press wakes the output after 1 s, so the switching sound can start at once at 2 s.
  {
    Sim s;
    g_hal.button = true;
    s.run(cfg::kPrepareHoldMs - 300);
    CHECK(!s.audio.ready());
    s.run(300 + 400);                              // 400 ms after the 1 s mark
    CHECK(s.audio.ready());
    s.run(700);                                    // 2.1 s in: just past the long press
    CHECK(s.app.mode() == App::SWITCH || s.app.mode() == App::RUN);
    CHECK_EQ(s.app.currentProgram(), 1);
    CHECK(s.audio.playing(0) == kSwitchSounds[1].steps || s.audio.core().busy(0));
    CHECK(s.audio.core().busy(0));                 // it really plays, no soft start wait
    g_hal.button = false;
    s.run(100);
  }
  // Audio: switching plays the new program's sound, and silences the old program's voices.
  {
    Sim s;
    static const SoundStep longTone[] = { { 440, 440, 5000, 200, 200, WAVE_SQUARE } };
    s.audio.prepare(g_hal.millis);
    s.run(200);
    for (uint8_t v = 1; v < kAudioVoices; v++) s.audio.play(v, longTone, 1, g_hal.millis);
    s.audio.setGain(2, 40);
    for (uint8_t v = 1; v < kAudioVoices; v++) CHECK(s.audio.playing(v) == longTone);
    g_hal.button = true;
    s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5);
    CHECK(s.app.mode() == App::SWITCH);
    for (uint8_t v = 1; v < kAudioVoices; v++) CHECK(s.audio.playing(v) == 0);
    CHECK(s.audio.playing(0) == kSwitchSounds[1].steps);
    CHECK_EQ(s.audio.core().gain(2), 255);          // the switching sound gets the full gain
    g_hal.button = false;
    s.run(100);
  }
  // Audio: going back to the Night light plays its own sound.
  {
    Sim s(2);
    g_hal.button = true;
    s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5);
    CHECK_EQ(s.app.currentProgram(), 0);
    CHECK(s.audio.playing(0) == kSwitchSounds[0].steps);
    g_hal.button = false;
    s.run(100);
  }
  // Without audio the app behaves as before.
  {
    mockReset(); g_hal.pot = 600;
    App app(0);
    app.begin(0);
    g_hal.button = true;
    for (unsigned long t = 1; t < 2500; t++) { g_hal.millis = t; app.update(t); }
    g_hal.button = false;
    for (unsigned long t = 2500; t < 3200; t++) { g_hal.millis = t; app.update(t); }
    CHECK_EQ(app.currentProgram(), 1);
    CHECK(app.mode() == App::RUN);
  }
}
