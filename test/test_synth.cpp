// Synth (program 3), driven through the real App on the mock hardware.
#include <math.h>
#include <stdlib.h>
#include "App.h"
#include "Audio.h"
#include "Color.h"
#include "Config.h"
#include "ProgState.h"
#include "Synth.h"
#include "test_helpers.h"

namespace {

struct SynthSim {
  Audio audio;
  App app;
  explicit SynthSim(uint16_t pot = 500) : app(&audio) {
    mockReset();
    g_hal.pot = pot;
    app.begin(g_hal.millis, 2);                       // program 3 = index 2
  }
  void run(unsigned long ms) {
    for (unsigned long i = 0; i < ms; i++) {
      g_hal.millis++;
      app.update(g_hal.millis);
      audio.update(g_hal.millis);
    }
  }
  void press() { g_hal.button = true; run(60); g_hal.button = false; run(60); }
  const SynthState &st() { return g_progState.synth; }
  static uint16_t centre(int zone) { return (uint16_t)((zone * 1024 + 512) / 15); }
  int amp(int v) { return audio.core().amp(v); }
  int inc(int v) { return audio.core().inc(v); }
  bool busy(int v) { return audio.core().busy(v); }
  int loudest() { return amp(0) > amp(1) ? amp(0) : amp(1); }
  // Moves the pot to a zone and waits until the note has started (a voice is busy).
  void play(int zone) {
    g_hal.pot = centre(zone);
    for (int i = 0; i < 400; i++) { run(1); if (st().zone == zone && (busy(0) || busy(1))) return; }
  }
  void silence() { run(3000); }
  int litSum() { int n = 0; for (int i = 0; i < 6; i++) n += g_hal.pwm[i]; return n; }
};

}  // namespace

void test_synth()
{
  // The scale: major pentatonic, three octaves, inside the engine's range.
  {
    static const int semis[5] = { 0, 2, 4, 7, 9 };
    bool ok = true;
    for (int i = 0; i < 15; i++) {
      int hz = synthNoteHz((uint8_t)i);
      if (i > 0 && hz <= synthNoteHz((uint8_t)(i - 1))) ok = false;
      if (hz > 3600) ok = false;
      int octave = i / 5, degree = i % 5;
      double expect = 523.25 * pow(2.0, octave + semis[degree] / 12.0);
      if (fabs(hz - expect) > expect * 0.005) ok = false;       // within 0.5 %, a tenth of a semitone
    }
    CHECK(ok);
    CHECK_EQ(synthNoteHz(0), 523);
    CHECK_EQ(synthNoteHz(99), synthNoteHz(14));                   // out of range is clamped
  }

  // Start: silent and dark, whatever the pot says. Beep is the first instrument.
  {
    SynthSim s(700);
    s.run(1000);
    CHECK(!s.busy(0) && !s.busy(1));
    CHECK_EQ(s.litSum(), 0);
    CHECK_EQ(s.st().instrument, 0);
  }

  // Each zone plays its own note (and no other), across the whole pot.
  for (int z = 0; z < 15; z++) {
    SynthSim s(SynthSim::centre(z == 0 ? 1 : z - 1));   // next to the zone: one border to cross
    s.run(300);
    s.play(z);
    CHECK_EQ(s.st().zone, z);
    s.run(15);
    int f = s.inc(0) > s.inc(1) ? s.inc(0) : s.inc(1);
    CHECK_EQ(f, AudioCore::freqToInc(synthNoteHz((uint8_t)z)));
  }

  // A slow sweep plays a run: every one of the 15 notes, in order.
  {
    SynthSim s(0);
    s.run(300);
    int notes = 0, last = -1;
    bool ordered = true;
    for (int v = 0; v < 1024; v += 2) {
      g_hal.pot = (uint16_t)v;
      s.run(8);
      if (s.st().zone != last) { notes++; if (s.st().zone < last) ordered = false; last = s.st().zone; }
    }
    CHECK_EQ(notes, 15);
    CHECK(ordered);
  }

  // Holding the pot still: no retrigger, and the sound fades to silence with dark LEDs.
  {
    SynthSim s(0);
    s.run(300);
    s.play(7);
    s.run(100);
    CHECK(s.loudest() > 0);
    CHECK(s.litSum() > 0);
    s.silence();
    CHECK(!s.busy(0) && !s.busy(1));
    CHECK_EQ(s.litSum(), 0);
    CHECK_EQ(s.loudest(), 0);
  }

  // Noise at a zone border does not retrigger the note.
  {
    SynthSim s(0);
    s.run(300);
    s.play(3);
    int border = 3 * 1024 / 15;                      // lower border of zone 3
    s.silence();
    int changes = 0, last = s.st().zone;
    for (int i = 0; i < 40; i++) {
      g_hal.pot = (uint16_t)(border + ((i % 2) ? 7 : -7));    // wobbles across the border, inside the hysteresis
      s.run(40);
      if (s.st().zone != last) { changes++; last = s.st().zone; }
    }
    CHECK(changes <= 1);
    CHECK_EQ(s.litSum(), 0);                                   // and no new note was played
  }

  // The short press switches instrument, wraps, and plays the demo note (C6).
  {
    SynthSim s;
    s.run(300);
    for (int i = 1; i <= 5; i++) {
      s.press();
      CHECK_EQ(s.st().instrument, i % 4);
      int f = s.inc(0) > s.inc(1) ? s.inc(0) : s.inc(1);
      // The demo note is playing (or has just been, for the pad, whose vibrato shifts it by < 1 %).
      CHECK(abs(f - (int)AudioCore::freqToInc(synthNoteHz(cfg::kSynthDemoNote))) <= 45);
      s.silence();
    }
  }

  // The four instruments sound different: measure their envelopes on the demo note.
  {
    struct Probe { int peak, at30, at100, at600, endMs, maxInc, minInc, voices; };
    Probe p[4];
    for (int inst = 0; inst < 4; inst++) {
      SynthSim s(SynthSim::centre(4));
      s.run(300);
      for (int i = 0; i < inst; i++) { s.press(); s.silence(); }
      CHECK_EQ(s.st().instrument, inst);
      s.play(5);                                          // the demo note, started by the pot
      Probe q = { 0, 0, 0, 0, 0, 0, 99999, 0 };
      for (int ms = 0; ms < 1600; ms++) {
        int a = s.loudest();
        if (a > q.peak) q.peak = a;
        if (ms == 30) q.at30 = a;
        if (ms == 100) q.at100 = a;
        if (ms == 600) q.at600 = a;
        if (a > 0) q.endMs = ms;
        if (ms > 150 && ms < 900) {
          int f = s.inc(0) ? s.inc(0) : s.inc(1);
          if (s.busy(0) && f > q.maxInc) q.maxInc = f;
          if (s.busy(0) && f < q.minInc) q.minInc = f;
        }
        if (s.busy(0) && s.busy(1)) q.voices = 2;
        s.run(1);
      }
      p[inst] = q;
    }
    // Beep: loud at once, gone within about a quarter of a second.
    CHECK(p[0].at30 >= 190 && p[0].endMs < 300);
    // Pluck: starts from silence, peaks within a few ms, dies away quickly.
    CHECK(p[1].peak >= 240 && p[1].at100 < 140 && p[1].endMs < 320);
    // Bell: both voices, long decay.
    CHECK_EQ(p[2].voices, 2);
    CHECK(p[2].at600 > 50 && p[2].endMs > 900);
    CHECK_EQ(p[0].voices, 0);
    CHECK_EQ(p[1].voices, 0);
    CHECK_EQ(p[3].voices, 0);
    // Pad: slow attack, sustained, with vibrato, then a release.
    CHECK(p[3].at30 < 80 && p[3].at600 >= 190 && p[3].endMs > 1000);
    CHECK(p[3].maxInc - p[3].minInc > 10);              // the pitch moves: vibrato
    CHECK(p[0].maxInc == p[0].minInc || p[0].endMs < 150);   // the beep holds its pitch
  }

  // The bell's two voices are detuned from each other.
  {
    SynthSim s;
    s.run(300);
    s.press(); s.silence(); s.press(); s.silence();       // instrument 3 = Bell
    CHECK_EQ(s.st().instrument, 2);
    s.play(5);
    s.run(50);
    CHECK(s.busy(0) && s.busy(1));
    CHECK(s.inc(1) > s.inc(0));
    CHECK(s.inc(1) - s.inc(0) <= 2 + s.inc(0) / 100);      // under 1 %
  }

  // Polyphony: single-voice instruments overlap on two voices, the older voice is taken.
  {
    SynthSim s(SynthSim::centre(0));
    s.run(300);
    s.play(1);
    s.run(20);
    int firstVoice = s.busy(0) ? 0 : 1;
    s.play(2);
    s.run(5);
    CHECK(s.busy(0) && s.busy(1));                        // the first note's tail is still sounding
    int f0 = s.inc(firstVoice);
    s.play(3);
    s.run(5);
    CHECK(s.inc(firstVoice) != f0);                       // the third note took the older voice
  }

  // LEDs: both show the hue of the note, as bright as its envelope.
  {
    SynthSim s(SynthSim::centre(14));
    s.run(300);
    s.press(); s.silence();                               // Pluck: a clear envelope
    // Zone 5 is hue 512 = green, zone 0 is red, zone 10 is blue.
    struct { int zone; int ch; } cases[3] = { { 5, 1 }, { 0, 0 }, { 10, 2 } };
    for (int k = 0; k < 3; k++) {
      s.play(cases[k].zone);
      int peak = 0;
      bool onlyHue = true, same = true;
      int last = 9999; bool falling = true;
      for (int ms = 0; ms < 200; ms++) {
        s.run(1);
        for (int ch = 0; ch < 3; ch++) {
          if (ch != cases[k].ch && g_hal.pwm[ch] != 0) onlyHue = false;
          if (g_hal.pwm[ch] != g_hal.pwm[ch + 3]) same = false;
        }
        int v = g_hal.pwm[cases[k].ch];
        if (v > peak) peak = v;
        if (ms > 20) { if (v > last) falling = false; last = v; }
      }
      CHECK(peak > 150);
      CHECK(onlyHue);
      CHECK(same);
      CHECK(falling);                                     // the light follows the decay
      s.silence();
      CHECK_EQ(s.litSum(), 0);
    }
  }

  // The selection mode: the pot does not play a note after it, until moved again.
  {
    SynthSim s(SynthSim::centre(2));
    s.run(300);
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    g_hal.pot = 2 * 171 + 85; s.run(300);                 // zone 3 = this program
    s.press(); s.run(cfg::kConfirmMs + 60);
    CHECK(s.app.mode() == App::RUN);
    s.run(40);
    CHECK(!s.busy(0) && !s.busy(1));                      // nothing plays, although the pot moved a lot
    s.run(500);
    CHECK(!s.busy(0) && !s.busy(1));
    CHECK_EQ(s.litSum(), 0);
    g_hal.pot = SynthSim::centre(12); s.run(100);
    CHECK(s.busy(0) || s.busy(1));                        // now it plays again
  }

  // Choosing another program and coming back starts with the Beep again.
  {
    SynthSim s;
    s.run(300);
    s.press(); s.silence();
    CHECK_EQ(s.st().instrument, 1);
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    g_hal.pot = 5 * 171 + 85; s.run(300); s.press(); s.run(cfg::kConfirmMs + 60);
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    g_hal.pot = 2 * 171 + 85; s.run(300); s.press(); s.run(cfg::kConfirmMs + 60);
    CHECK_EQ(s.app.currentProgram(), 2);
    CHECK_EQ(s.st().instrument, 0);
  }

  // Without audio the program stays quiet and dark, and does not crash.
  {
    mockReset(); g_hal.pot = 500;
    App app(0);
    app.begin(0, 2);
    for (unsigned long t = 1; t < 300; t++) { g_hal.millis = t; app.update(t); }
    g_hal.pot = 900;
    for (unsigned long t = 300; t < 600; t++) { g_hal.millis = t; app.update(t); }
    CHECK_EQ(g_hal.pwm[0] + g_hal.pwm[1] + g_hal.pwm[2], 0);
  }
}
