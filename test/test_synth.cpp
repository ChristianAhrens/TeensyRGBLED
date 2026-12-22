// Synth (program 2), driven through the real App on the mock hardware.
#include "App.h"
#include "Audio.h"
#include "Config.h"
#include "Color.h"
#include "Chords.h"
#include "Synth.h"
#include "ProgState.h"
#include "Sounds.h"
#include "Volume.h"
#include "test_helpers.h"

namespace {

struct SSim {
  Audio audio;
  App app;
  SSim() : app(&audio) { mockReset(); g_hal.pot = 600; app.begin(g_hal.millis, 1); }
  void run(unsigned long ms) {
    for (unsigned long i = 0; i < ms; i++) {
      g_hal.millis++;
      app.update(g_hal.millis);
      audio.update(g_hal.millis);
    }
  }
  void press() { g_hal.button = true; run(60); g_hal.button = false; run(60); }
  // Moves the pot to the middle of zone z (0..3) and lets it settle.
  static uint16_t zonePot(int z) { return (uint16_t)((z * 1024 + 512) / cfg::kSynthChords); }   // the middle of zone z
  void potZone(int z) { g_hal.pot = zonePot(z); run(300); }
  uint16_t incOf(uint8_t chordVoice) { return audio.core().inc(1 + chordVoice); }
  bool chordIs(uint8_t chord) {
    for (uint8_t v = 0; v < cfg::kSynthVoices; v++)
      if (incOf(v) == 0 || incOf(v) != AudioCore::freqToInc(chordHz(chord, v))) return false;
    return true;
  }
};

}  // namespace

void test_synth()
{
  // ---- The data ----
  CHECK_EQ(cfg::kSynthChords, 5);
  CHECK_EQ(cfg::kSynthVoices, 3);
  // Pinned values (docs/design.md): C = G4 C5 E5 with a tiny detune per voice.
  CHECK_EQ(chordHz(0, 0), 392);
  CHECK_EQ(chordHz(0, 1), 524);
  CHECK_EQ(chordHz(0, 2), 657);
  CHECK_EQ(chordHz(3, 0), 494);                           // G = B4 D5 G5
  CHECK_EQ(chordHz(3, 2), 781);
  {
    static const uint16_t all[5][3] = { { 392, 524, 657 }, { 440, 524, 657 }, { 440, 524, 695 }, { 494, 588, 781 }, { 392, 495, 657 } };   // with the detune
    for (uint8_t ch = 0; ch < 5; ch++) for (uint8_t v = 0; v < 3; v++) CHECK_EQ(chordHz(ch, v), all[ch][v]);
    CHECK_EQ(chordHue(0), 100);
    CHECK_EQ(chordHue(1), 1300);
    CHECK_EQ(chordHue(2), 600);
    CHECK_EQ(chordHue(3), 1000);
    CHECK_EQ(chordHue(4), 350);
  }
  // A chord is a real chord: the notes are in order and a third to a fifth apart or so.
  for (uint8_t ch = 0; ch < cfg::kSynthChords; ch++) {
    CHECK(chordHz(ch, 0) < chordHz(ch, 1));
    CHECK(chordHz(ch, 1) < chordHz(ch, 2));
    CHECK(chordHz(ch, 0) >= 350 && chordHz(ch, 2) <= 850);   // inside what the small speaker plays
  }
  // Switching between any two chords is smooth: no voice jumps by more than a fourth (about 1.34).
  for (uint8_t a = 0; a < cfg::kSynthChords; a++) {
    for (uint8_t b = 0; b < cfg::kSynthChords; b++) {
      for (uint8_t v = 0; v < cfg::kSynthVoices; v++) {
        unsigned long hi = chordHz(a, v) > chordHz(b, v) ? chordHz(a, v) : chordHz(b, v);
        unsigned long lo = chordHz(a, v) > chordHz(b, v) ? chordHz(b, v) : chordHz(a, v);
        CHECK(hi * 100 <= lo * 135);
      }
    }
  }
  // C to Am and Am to F keep the middle voice and one more voice where they are.
  CHECK_EQ(chordHz(0, 1), chordHz(1, 1));
  CHECK_EQ(chordHz(0, 2), chordHz(1, 2));
  CHECK_EQ(chordHz(1, 0), chordHz(2, 0));
  CHECK_EQ(chordHz(1, 1), chordHz(2, 1));
  // The four colours are clearly different from each other.
  for (uint8_t a = 0; a < cfg::kSynthChords; a++) {
    for (uint8_t b = (uint8_t)(a + 1); b < cfg::kSynthChords; b++) {
      int d = (int)chordHue(a) - (int)chordHue(b);
      if (d < 0) d = -d;
      if (d > kHueSteps / 2) d = kHueSteps - d;
      CHECK(d >= 250);
    }
  }
  // Out-of-range arguments are clamped.
  CHECK_EQ(chordHz(200, 0), chordHz(4, 0));
  CHECK_EQ(chordHz(0, 9), chordHz(0, 2));
  // The tone: a soft swell from a quiet start, then steady, longer than anyone listens, with a fade at the very end.
  {
    uint8_t count = 0;
    const SoundStep *st = chordSteps(count);
    CHECK(count >= 3);
    CHECK(st[0].volStart > 0 && st[0].volStart < st[0].volEnd);
    CHECK(st[0].durationMs >= 300);
    unsigned long total = 0;
    for (uint8_t k = 0; k < count; k++) {
      total += st[k].durationMs;
      CHECK_EQ(st[k].wave, WAVE_TRIANGLE);
      CHECK(st[k].freqStart == 1000 && st[k].freqEnd == 1000);   // steady pitch
      CHECK(st[k].volStart <= 90 && st[k].volEnd <= 90);         // three at full gain stay in range
    }
    CHECK(total >= 5UL * 60UL * 1000UL);
    CHECK_EQ(st[count - 1].volEnd, 0);
  }
  // Loudness knob: a squared curve from the minimum gain to full.
  CHECK_EQ(volumeGain(0), cfg::kVolumeMinGain);
  CHECK_EQ(volumeGain(1023), 255);
  CHECK(volumeGain(512) < 140 && volumeGain(512) > cfg::kVolumeMinGain);
  for (int p = 1; p < 1024; p++) CHECK(volumeGain((uint16_t)p) >= volumeGain((uint16_t)(p - 1)));

  // ---- The program ----
  // Starts on chord 0 at the default loudness, on voices 1 to 3 (voice 0 is the switching sound's).
  {
    SSim s;
    s.run(300);
    CHECK_EQ(g_progState.synth.chord, 0);
    CHECK_EQ(g_progState.synth.edit, 0);
    CHECK_EQ(g_progState.synth.gain, cfg::kSynthDefaultGain);
    CHECK(s.chordIs(0));
    for (uint8_t v = 1; v <= 3; v++) {
      CHECK(s.audio.core().busy(v));
      CHECK_EQ(s.audio.core().gain(v), cfg::kSynthDefaultGain);
    }
    CHECK(!s.audio.core().busy(0));
    // The pot rests in zone 2, but is ignored until it moves.
    s.run(2000);
    CHECK_EQ(g_progState.synth.chord, 0);
    CHECK(s.chordIs(0));
  }

  // The pot picks the chord, in any order.
  {
    SSim s;
    s.run(300);
    static const int order[] = { 3, 1, 4, 2, 0, 4, 2, 3, 0 };
    for (unsigned k = 0; k < sizeof(order) / sizeof(order[0]); k++) {
      s.potZone(order[k]);
      CHECK_EQ(g_progState.synth.chord, order[k]);
      CHECK(s.chordIs((uint8_t)order[k]));
    }
  }

  // A voice whose note does not change keeps sounding; the others swell in again from a quiet start.
  {
    SSim s;
    s.run(1500);                                          // the swell is over
    uint8_t steady = s.audio.core().amp(2);               // chord voice 1 (C5), the same in C and Am
    CHECK(steady > 0);
    g_hal.pot = SSim::zonePot(1);                         // Am
    for (int i = 0; i < 400 && g_progState.synth.chord != 1; i++) s.run(1);
    CHECK_EQ(g_progState.synth.chord, 1);
    CHECK_EQ(s.audio.core().amp(2), steady);              // not restarted
    CHECK_EQ(s.audio.core().amp(3), steady);              // chord voice 2 (E5) is the same too
    CHECK(s.audio.core().amp(1) < steady);                // chord voice 0 moved from G4 to A4: swelling in again
    s.run(800);
    CHECK_EQ(s.audio.core().amp(1), steady);              // and it arrives at the same level
  }

  // A press switches to the loudness and changes nothing by itself, wherever the pot rests.
  {
    SSim s;
    s.run(300);
    s.potZone(3);                                         // chord G, the pot rests in zone 3
    s.press();
    CHECK_EQ(g_progState.synth.edit, 1);
    CHECK_EQ(g_progState.synth.chord, 3);
    CHECK_EQ(g_progState.synth.gain, cfg::kSynthDefaultGain);
    s.run(500);
    CHECK_EQ(g_progState.synth.gain, cfg::kSynthDefaultGain);   // the knob takes over only when it is moved
    g_hal.pot = 1023; s.run(200);
    CHECK_EQ(g_progState.synth.gain, 255);
    for (uint8_t v = 1; v <= 3; v++) CHECK_EQ(s.audio.core().gain(v), 255);
    CHECK_EQ(g_progState.synth.chord, 3);                 // still the same chord
    CHECK(s.chordIs(3));
    g_hal.pot = 0; s.run(300);
    CHECK_EQ(g_progState.synth.gain, cfg::kVolumeMinGain);
    for (uint8_t v = 1; v <= 3; v++) CHECK(s.audio.core().amp(v) > 0);   // quiet, never silent
    // Another press: back to the chords; the pot (at 0, zone 0) changes nothing until it moves.
    s.press();
    CHECK_EQ(g_progState.synth.edit, 0);
    CHECK_EQ(g_progState.synth.chord, 3);
    s.run(300);
    CHECK_EQ(g_progState.synth.chord, 3);
    CHECK_EQ(g_progState.synth.gain, cfg::kVolumeMinGain);   // the loudness stays where it was set
    s.potZone(1);
    CHECK_EQ(g_progState.synth.chord, 1);
    CHECK_EQ(g_progState.synth.gain, cfg::kVolumeMinGain);   // and the chord knob does not touch it
  }

  // A fast sweep across the zones does not start the chords in between; the one the knob rests on does.
  {
    SSim s;
    s.run(300);
    s.potZone(0);
    bool visited[5] = { false, false, false, false, false };
    for (int p = 0; p <= 819; p += 8) {                    // about 100 steps of 1 ms: a quick turn, from zone 0 to zone 4
      g_hal.pot = (uint16_t)(102 + p);
      s.run(1);
      visited[g_progState.synth.chord] = true;
    }
    s.run(300);
    visited[g_progState.synth.chord] = true;
    CHECK(visited[0] && !visited[1] && !visited[2] && !visited[3] && visited[4]);
    CHECK_EQ(g_progState.synth.chord, 4);
    CHECK(s.chordIs(4));
  }

  // A voice that has run out is started again.
  {
    SSim s;
    s.run(500);
    s.audio.stop(2);
    CHECK(!s.audio.core().busy(2));
    s.run(20);
    CHECK(s.audio.core().busy(2));
    CHECK(s.chordIs(0));
  }

  // ---- The LEDs ----
  // Both are always lit, in the chord's colour (LED 2 a bit further round the wheel).
  {
    SSim s;
    s.run(500);
    CHECK(g_hal.pwm[0] > 0 && g_hal.pwm[1] > 0 && g_hal.pwm[2] == 0);   // orange: red and some green, no blue
    CHECK(g_hal.pwm[0] > g_hal.pwm[1]);
    CHECK(g_hal.pwm[3] > 0 && g_hal.pwm[4] > 0);                         // LED 2 further towards yellow
    CHECK(g_hal.pwm[4] * g_hal.pwm[0] > g_hal.pwm[1] * g_hal.pwm[3]);    // LED 2 has relatively more green than LED 1
  }
  // They breathe against each other while the chord is chosen.
  {
    SSim s;
    s.run(500);
    int lo1 = 999, hi1 = 0, lo2 = 999, hi2 = 0;
    int at1 = 0;                                          // the time of LED 1's peak
    for (int t = 0; t < 4000; t += 20) {
      s.run(20);
      int a = g_hal.pwm[0], b = g_hal.pwm[3];
      if (a < lo1) lo1 = a;
      if (a > hi1) { hi1 = a; at1 = t; }
      if (b < lo2) lo2 = b;
      if (b > hi2) hi2 = b;
    }
    (void)at1;
    CHECK(hi1 * 10 >= lo1 * 17 && hi2 * 10 >= lo2 * 15);  // a clear breath on both
    // When LED 1 is at its brightest, LED 2 is near its dimmest.
    for (int t = 0; t < 4000; t += 20) {
      s.run(20);
      if (g_hal.pwm[0] == hi1) { CHECK(g_hal.pwm[3] * 10 <= (lo2 + (hi2 - lo2) / 3) * 10); break; }
    }
  }
  // While the loudness is set they hold steady, and show the loudness.
  {
    SSim s;
    s.run(300);
    s.press();
    g_hal.pot = 1023; s.run(300);
    int bright = g_hal.pwm[0] + g_hal.pwm[1];
    for (int t = 0; t < 4000; t += 100) {
      s.run(100);
      CHECK_EQ(g_hal.pwm[0] + g_hal.pwm[1], bright);      // steady, no breathing
    }
    g_hal.pot = 0; s.run(300);
    int dim = g_hal.pwm[0] + g_hal.pwm[1];
    CHECK(dim > 0);                                       // never dark
    CHECK(bright > dim * 3);                              // but clearly dimmer
  }
  // The colour glides to the new chord's colour and does not jump.
  {
    SSim s;
    s.run(500);
    CHECK_EQ(g_progState.synth.hue, chordHue(0));
    g_hal.pot = SSim::zonePot(3);
    s.run(120);                                           // the pot is smoothed, the chord has changed by now
    CHECK_EQ(g_progState.synth.chord, 3);
    CHECK(g_progState.synth.hue != chordHue(0) && g_progState.synth.hue != chordHue(3));   // on the way
    s.run(800);
    CHECK_EQ(g_progState.synth.hue, chordHue(3));
    CHECK(g_hal.pwm[2] > 0);                              // blue now
  }

  // A fresh start resets everything, whatever the shared state held before.
  {
    Leds leds; leds.begin();
    PotLogic pot; pot.update(600);
    g_progState.synth.edit = 1;
    g_progState.synth.chord = 3;
    g_progState.synth.gain = 40;
    g_progState.synth.armed = true;
    g_progState.synth.hue = 900;
    g_progState.synth.voiceHz[1] = 4321;
    Ctx c = { 1000000UL, leds, pot, false, false, 0 };
    synthStart(c);
    CHECK_EQ(g_progState.synth.edit, 0);
    CHECK_EQ(g_progState.synth.chord, cfg::kSynthDefaultChord);
    CHECK_EQ(g_progState.synth.gain, cfg::kSynthDefaultGain);
    CHECK(!g_progState.synth.armed);
    CHECK_EQ(g_progState.synth.hue, chordHue(cfg::kSynthDefaultChord));
    CHECK_EQ(g_progState.synth.voiceHz[1], 0);
  }

  // Switching in from the Night light: the switching sound on voice 0 plays on, the chord comes in on voices 1 to 3.
  {
    SSim s;
    g_progState.synth.chord = 0;
    mockReset(); g_hal.pot = 600;
    Audio audio; App app(&audio);
    app.begin(0, 0);
    g_hal.button = true;
    for (unsigned long t = 1; t < 2100; t++) { g_hal.millis = t; app.update(t); audio.update(t); }
    g_hal.button = false;
    for (unsigned long t = 2100; t < 2100 + cfg::kSwitchFlashMs + 200; t++) { g_hal.millis = t; app.update(t); audio.update(t); }
    CHECK_EQ(app.currentProgram(), 1);
    CHECK(audio.playing(0) == kSwitchSounds[1].steps);    // still sounding, not cut by the program
    CHECK(audio.playing(1) != 0 && audio.playing(2) != 0 && audio.playing(3) != 0);
  }

  // Without audio the program still runs and shows its lights.
  {
    mockReset(); g_hal.pot = 600;
    App app(0);
    app.begin(0, 1);
    bool lit = false;
    for (unsigned long t = 1; t < 3000; t++) { g_hal.millis = t; app.update(t); if (g_hal.pwm[0]) lit = true; }
    CHECK(lit);
  }

  // Three voices at full loudness stay inside the duty range (not clipped) for every chord.
  {
    for (uint8_t ch = 0; ch < cfg::kSynthChords; ch++) {
      SSim s;
      s.run(300);
      s.press();
      g_hal.pot = 1023; s.run(200);
      s.press();
      s.potZone(ch);
      s.run(1500);
      int minMix = 0, maxMix = 0;
      for (int i = 0; i < 8000; i++) {
        int m = s.audio.core().renderSample();
        if (m < minMix) minMix = m;
        if (m > maxMix) maxMix = m;
      }
      CHECK(maxMix > 20);                                  // it really sounds
      CHECK(minMix > -200 && maxMix < 200);                // well inside -256..255
    }
  }
}
