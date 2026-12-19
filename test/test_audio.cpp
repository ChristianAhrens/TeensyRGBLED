#include <stdlib.h>
#include "Audio.h"
#include "AudioDriver.h"
#include "Sounds.h"
#include "test_helpers.h"

// Renders 'samples' samples with the control-rate tick called every millisecond
// of simulated time, like the real timer interrupt plus main loop would.
struct Render {
  int minMix, maxMix;
  long sum;
  int crossings;       // negative to non-negative transitions
  int nonZero;
};

static Render renderFor(AudioCore &c, unsigned long start, long samples)
{
  Render r = { 1000, -1000, 0, 0, 0 };
  int prev = 0;
  unsigned long lastMs = start;
  for (long n = 0; n < samples; n++) {
    unsigned long ms = start + (unsigned long)(n * 1000L / kAudioSampleRate);
    if (ms != lastMs) { c.tick(ms); lastMs = ms; }
    int m = c.renderSample();
    if (m < r.minMix) r.minMix = m;
    if (m > r.maxMix) r.maxMix = m;
    r.sum += m;
    if (m != 0) r.nonZero++;
    if (prev < 0 && m >= 0) r.crossings++;
    prev = m;
  }
  return r;
}

static const SoundStep kSq440[] = { { 440, 440, 5000, 255, 255, WAVE_SQUARE } };
static const SoundStep kTri440[] = { { 440, 440, 5000, 255, 255, WAVE_TRIANGLE } };
static const SoundStep kPulse440[] = { { 440, 440, 5000, 255, 255, WAVE_PULSE } };
static const SoundStep kSq1000[] = { { 1000, 1000, 5000, 255, 255, WAVE_SQUARE } };
static const SoundStep kSq3000[] = { { 3000, 3000, 5000, 255, 255, WAVE_SQUARE } };
static const SoundStep kNoise[] = { { 3000, 3000, 5000, 255, 255, WAVE_NOISE } };
static const SoundStep kSq880[] = { { 880, 880, 5000, 255, 255, WAVE_SQUARE } };

static const SoundStep kThree[] = {
  { 440, 440, 100, 255, 255, WAVE_SQUARE },
  { 0, 0, 50, 255, 255, WAVE_SQUARE },
  { 880, 880, 100, 255, 255, WAVE_SQUARE },
};
static const SoundStep kSlide[] = { { 440, 880, 1000, 200, 200, WAVE_SQUARE } };
static const SoundStep kRamp[] = { { 440, 440, 1000, 200, 0, WAVE_SQUARE } };
static const SoundStep kFlat200[] = { { 440, 440, 1000, 200, 200, WAVE_SQUARE } };
static const SoundStep k33x3[] = {
  { 440, 440, 33, 255, 255, WAVE_SQUARE },
  { 440, 440, 33, 255, 255, WAVE_SQUARE },
  { 440, 440, 33, 255, 255, WAVE_SQUARE },
};
static const SoundStep kShort[] = { { 440, 440, 20, 255, 255, WAVE_SQUARE } };

static void test_core()
{
  // Frequency accuracy over one second (15625 samples).
  {
    AudioCore c; c.play(0, kSq440, 1, 0);
    Render r = renderFor(c, 0, 15625);
    CHECK(abs(r.crossings - 440) <= 2);
  }
  {
    AudioCore c; c.play(0, kTri440, 1, 0);
    Render r = renderFor(c, 0, 15625);
    CHECK(abs(r.crossings - 440) <= 2);
    CHECK(r.maxMix - r.minMix > 200);           // full swing
  }
  {
    AudioCore c; c.play(0, kPulse440, 1, 0);
    Render r = renderFor(c, 0, 15625);
    CHECK(abs(r.crossings - 440) <= 2);
  }
  {
    AudioCore c; c.play(0, kSq1000, 1, 0);
    CHECK(abs(renderFor(c, 0, 15625).crossings - 1000) <= 3);
  }
  {
    AudioCore c; c.play(0, kSq3000, 1, 0);
    CHECK(abs(renderFor(c, 0, 15625).crossings - 3000) <= 8);
  }
  // Duty cycle: the square wave is high half of the time, the pulse a quarter.
  {
    AudioCore c; c.play(0, kSq440, 1, 0);
    long high = 0;
    for (int i = 0; i < 15625; i++) if (c.renderSample() > 0) high++;
    CHECK(abs((int)(high * 100 / 15625) - 50) <= 2);
    AudioCore d; d.play(0, kPulse440, 1, 0);
    high = 0;
    for (int i = 0; i < 15625; i++) if (d.renderSample() > 0) high++;
    CHECK(abs((int)(high * 100 / 15625) - 25) <= 2);
  }
  // Noise: both signs, roughly zero mean.
  {
    AudioCore c; c.play(0, kNoise, 1, 0);
    Render r = renderFor(c, 0, 15625);
    CHECK(r.minMix < -50 && r.maxMix > 50);
    CHECK(abs((int)(r.sum / 15625)) < 20);
  }
  // Output range: two voices at full volume never leave the 9-bit duty range.
  {
    const SoundStep *waves[4] = { kSq440, kTri440, kPulse440, kNoise };
    for (int a = 0; a < 4; a++) {
      for (int b = 0; b < 4; b++) {
        AudioCore c; c.play(0, waves[a], 1, 0); c.play(1, waves[b], 1, 0);
        Render r = renderFor(c, 0, 15625);
        CHECK(256 + r.minMix >= 0);
        CHECK(256 + r.maxMix <= 511);
      }
    }
  }
  // Four voices at full volume: the sum is clipped to the 9-bit duty range, and the
  // clipping really happens (the unclipped sum of four squares would be about +-512).
  {
    AudioCore c;
    for (uint8_t v = 0; v < 4; v++) c.play(v, kSq440, 1, 0);
    Render r = renderFor(c, 0, 15625);
    CHECK_EQ(256 + r.minMix, 0);
    CHECK_EQ(256 + r.maxMix, 511);
    // One voice alone is not touched by the limit: about -128..+127.
    AudioCore d; d.play(3, kSq440, 1, 0);
    Render q = renderFor(d, 0, 15625);
    CHECK(q.minMix <= -127 && q.minMix >= -128);
    CHECK(q.maxMix >= 126 && q.maxMix <= 127);
  }
  // Step timing: 100 ms, 50 ms rest, 100 ms. Ends exactly at 250 ms after the start.
  {
    AudioCore c; c.play(0, kThree, 3, 1000);
    bool endedLate = false;
    for (unsigned long t = 1000; t < 1250; t++) { c.tick(t); if (!c.busy(0)) endedLate = true; }
    CHECK(!endedLate);                           // busy through 1249
    CHECK_EQ(c.inc(0), AudioCore::freqToInc(880)); // 1249 is in the third step
    c.tick(1250);
    CHECK(!c.busy(0));
    CHECK_EQ(c.amp(0), 0);
  }
  {
    AudioCore c; c.play(0, kThree, 3, 1000);
    c.tick(1050); CHECK_EQ(c.inc(0), AudioCore::freqToInc(440));
    c.tick(1120); CHECK_EQ(c.amp(0), 0);         // in the rest
    c.tick(1160); CHECK_EQ(c.inc(0), AudioCore::freqToInc(880));
    CHECK(c.amp(0) > 0);
  }
  // Frequency slide and volume ramp are linear.
  {
    AudioCore c; c.play(0, kSlide, 1, 0);
    c.tick(500);
    int mid = (AudioCore::freqToInc(440) + AudioCore::freqToInc(880)) / 2;
    CHECK(abs((int)c.inc(0) - mid) <= 2);
  }
  {
    AudioCore c; c.play(0, kRamp, 1, 0);
    CHECK_EQ(c.amp(0), 200);
    c.tick(500); CHECK(abs((int)c.amp(0) - 100) <= 2);
    c.tick(999); CHECK(c.amp(0) <= 2);
  }
  // Gain scales the amplitude.
  {
    AudioCore c; c.setGain(0, 128); c.play(0, kFlat200, 1, 0);
    CHECK(abs((int)c.amp(0) - 100) <= 1);
    c.setGain(0, 0); c.tick(10); CHECK_EQ(c.amp(0), 0);
    c.setGain(0, 255); c.tick(20); CHECK_EQ(c.amp(0), 200);
  }
  // After the end the voice is silent, and the render output is exactly 0.
  {
    AudioCore c; c.play(0, kShort, 1, 0);
    c.tick(25);
    CHECK(!c.busy(0));
    bool allZero = true;
    for (int i = 0; i < 200; i++) if (c.renderSample() != 0) allZero = false;
    CHECK(allZero);
  }
  // No drift: three 33 ms steps end at exactly 99 ms, even with a coarse tick.
  {
    AudioCore c; c.play(0, k33x3, 3, 0);
    for (unsigned long t = 0; t <= 98; t++) { c.tick(t); CHECK(c.busy(0)); }
    c.tick(99); CHECK(!c.busy(0));
  }
  {
    AudioCore c; c.play(0, k33x3, 3, 0);
    for (unsigned long t = 0; t <= 98; t += 7) c.tick(t);
    CHECK(c.busy(0));
    c.tick(105); CHECK(!c.busy(0));
  }
  {
    AudioCore c; c.play(0, k33x3, 3, 0);          // a stalled loop that wakes up much later
    c.tick(5000);
    CHECK(!c.busy(0));
  }
  // Rests are silent whatever the volume fields say.
  {
    static const SoundStep rest[] = { { 0, 0, 100, 255, 255, WAVE_SQUARE } };
    AudioCore c; c.play(0, rest, 1, 0);
    CHECK_EQ(c.amp(0), 0);
  }
  // Misuse is harmless.
  {
    AudioCore c;
    c.play(0, 0, 3, 0); CHECK(!c.busy(0));
    c.play(0, kSq440, 0, 0); CHECK(!c.busy(0));
    c.play(7, kSq440, 1, 0); CHECK(!c.busy(7));
    c.play(0, kSq440, 1, 0); c.stop(0); CHECK(!c.busy(0)); CHECK_EQ(c.amp(0), 0);
  }
  // Two voices are independent and add up.
  {
    AudioCore c; c.play(0, kSq440, 1, 0); c.play(1, kSq880, 1, 0);
    CHECK(c.busy(0) && c.busy(1));
    CHECK_EQ(c.inc(0), AudioCore::freqToInc(440));
    CHECK_EQ(c.inc(1), AudioCore::freqToInc(880));
    c.stop(0);
    CHECK(!c.busy(0) && c.busy(1));
  }
  // All four voices are independent and play on their own.
  {
    AudioCore c;
    const SoundStep *sounds[4] = { kSq440, kSq880, kSq1000, kSq3000 };
    uint16_t hz[4] = { 440, 880, 1000, 3000 };
    for (uint8_t v = 0; v < 4; v++) c.play(v, sounds[v], 1, 0);
    for (uint8_t v = 0; v < 4; v++) {
      CHECK(c.busy(v));
      CHECK_EQ(c.inc(v), AudioCore::freqToInc(hz[v]));
    }
    c.stop(2);
    CHECK(c.busy(0) && c.busy(1) && !c.busy(2) && c.busy(3));
    CHECK(c.anyBusy());
    c.setGain(3, 0);
    c.tick(1);
    CHECK_EQ(c.amp(3), 0);
    CHECK(c.amp(1) > 0);
    c.play(4, kSq440, 1, 0);                 // only four voices exist
    CHECK(!c.busy(4));
  }
  // The frequency is clamped to the maximum.
  CHECK_EQ(AudioCore::freqToInc(60000), AudioCore::freqToInc(kAudioMaxFreq));
  CHECK(AudioCore::freqToInc(kAudioMaxFreq) < 65536 / 2);
}

static void test_sounds()
{
  // Every defined sound plays through, ends on time, stays in range and is audible.
  for (uint8_t i = 0; i < kAllSoundsCount; i++) {
    const SoundRef &s = *kAllSounds[i];
    unsigned long total = 0;
    for (uint8_t k = 0; k < s.count; k++) total += s.steps[k].durationMs;
    CHECK(total > 0 && total < 1500);
    // The steps must not need a voice limit beyond the tiny speaker's range.
    for (uint8_t k = 0; k < s.count; k++) {
      CHECK(s.steps[k].freqStart <= kAudioMaxFreq && s.steps[k].freqEnd <= kAudioMaxFreq);
    }
    AudioCore c; c.play(0, s.steps, s.count, 0);
    Render r = renderFor(c, 0, (long)(total + 20) * kAudioSampleRate / 1000);
    CHECK(!c.busy(0));
    CHECK(r.nonZero > 0);
    CHECK(256 + r.minMix >= 0 && 256 + r.maxMix <= 511);
  }
}

static void test_power()
{
  // Power-up: the first request needs a soft start, the output is not ready at once.
  {
    AudioPower p;
    AudioPower::Out o = p.update(0, false);
    CHECK(!o.carrier);
    p.request(100, 0);
    CHECK(!p.ready());
    o = p.update(100, true);
    CHECK(o.carrier && !o.sampleMode && o.duty == 0);     // discharging
    o = p.update(100 + kAudioDischargeMs - 1, true);
    CHECK(o.carrier && !o.sampleMode && o.duty == 0);
    uint16_t last = 0;
    bool monotone = true;
    for (unsigned long t = kAudioDischargeMs; t < kAudioDischargeMs + kAudioRampMs; t++) {
      o = p.update(100 + t, true);
      if (o.sampleMode || o.duty < last) monotone = false;
      last = o.duty;
    }
    CHECK(monotone);
    CHECK(last > 200 && last <= 256);                     // nearly at 50 %
    o = p.update(100 + kAudioDischargeMs + kAudioRampMs, true);
    CHECK(o.carrier && o.sampleMode);
    CHECK(p.ready());
  }
  // After the sound ends the output lingers, then switches off.
  {
    AudioPower p;
    p.request(0, 0);
    unsigned long t = 0;
    for (; t < 200; t++) p.update(t, true);               // soft start, then running
    CHECK(p.ready());
    // The last active pass was at t = 199, so the linger time counts from there.
    AudioPower::Out o = p.update(200, false);
    CHECK(o.carrier);                                      // lingering
    o = p.update(199 + kAudioLingerMs - 1, false);
    CHECK(o.carrier);
    o = p.update(199 + kAudioLingerMs, false);
    CHECK(!o.carrier);
  }
  // A new request after a short pause starts at once, with no soft start.
  {
    AudioPower p;
    p.request(0, 0);
    for (unsigned long t = 0; t < 200; t++) p.update(t, true);
    for (unsigned long t = 200; t < 400; t++) p.update(t, false);   // off now
    CHECK(!p.update(400, false).carrier);
    p.request(1000, 0);
    CHECK(p.ready());
    AudioPower::Out o = p.update(1000, true);
    CHECK(o.carrier && o.sampleMode);
  }
  // After a long pause the soft start is back.
  {
    AudioPower p;
    p.request(0, 0);
    for (unsigned long t = 0; t < 200; t++) p.update(t, true);
    for (unsigned long t = 200; t < 400; t++) p.update(t, false);
    p.request(400 + kAudioLongPauseMs, 0);
    CHECK(!p.ready());
  }
  // prepare() keeps the output on for the hold time even without a sound.
  {
    AudioPower p;
    p.request(0, kAudioPrepareHoldMs);
    bool onThroughHold = true;
    for (unsigned long t = 0; t < kAudioPrepareHoldMs; t++) {
      if (!p.update(t, false).carrier) onThroughHold = false;
    }
    CHECK(onThroughHold);
    CHECK(p.update(kAudioPrepareHoldMs + kAudioLingerMs + 10, false).carrier == false);
  }
  // A longer hold is not shortened by a later short request.
  {
    AudioPower p;
    p.request(0, 3000);
    for (unsigned long t = 0; t < 1000; t++) p.update(t, false);
    p.request(1000, 0);                                    // a shorter request must not cut the hold
    for (unsigned long t = 1000; t < 2900; t++) p.update(t, false);
    CHECK(p.update(2900, false).carrier);
    CHECK(!p.update(3000 + kAudioLingerMs + 10, false).carrier);
  }
}

static void test_audio_facade()
{
  // Playing on a cold output is deferred until the soft start is done, then starts.
  {
    Audio a;
    a.play(0, kSq440, 1, 0);
    CHECK(a.busy(0));                                      // pending
    CHECK(!a.core().busy(0));
    unsigned long t = 0;
    for (; t < 50; t++) a.update(t);
    CHECK(!a.core().busy(0));                              // still starting up
    for (; t < kAudioDischargeMs + kAudioRampMs + 10; t++) a.update(t);
    CHECK(a.core().busy(0));
    CHECK(a.core().amp(0) > 0);
  }
  // On a warm output the sound starts immediately.
  {
    Audio a;
    a.prepare(0);
    for (unsigned long t = 0; t < 200; t++) a.update(t);
    a.play(0, kSq440, 1, 200);
    CHECK(a.core().busy(0));
  }
  // stop() cancels a pending sound.
  {
    Audio a;
    a.play(0, kSq440, 1, 0);
    a.stop(0);
    CHECK(!a.busy(0));
    for (unsigned long t = 0; t < 300; t++) a.update(t);
    CHECK(!a.core().busy(0));
  }
  // The output goes off again after a short sound has finished.
  {
    Audio a;
    a.play(0, kShort, 1, 0);
    AudioPower::Out o = a.update(0);
    unsigned long t = 0;
    for (; t < 1000; t++) o = a.update(t);
    CHECK(!o.carrier);
    CHECK(!a.busy(0));
  }
  // prepare() before the sound means no wait for the sound.
  {
    Audio a;
    a.prepare(0);
    for (unsigned long t = 0; t < 500; t++) a.update(t);
    a.play(1, kSq880, 1, 500);
    CHECK(a.core().busy(1));
  }
}

static void test_driver()
{
  // begin() attaches the core and switches the output off.
  {
    hwReset();
    Audio a; AudioDriver d(a);
    d.begin();
    CHECK_EQ(g_hw.len, 2);
    CHECK_EQ(g_hw.op[0], HW_ATTACH);
    CHECK(g_hw.attached == &a.core());
    CHECK_EQ(g_hw.op[1], HW_OFF);
    CHECK(!d.isOn());
    // Idle updates do not call the hardware again.
    for (unsigned long t = 0; t < 500; t++) d.update(t);
    CHECK_EQ(g_hw.len, 2);
  }
  // A cold sound: low, a rising duty ramp, then sample mode, and off at the end.
  {
    hwReset();
    Audio a; AudioDriver d(a);
    d.begin();
    a.play(0, kShort, 1, 0);
    unsigned long t = 0;
    bool onDuringSound = false;
    for (; t < 1000; t++) {
      d.update(t);
      if (a.core().busy(0) && d.isOn()) onDuringSound = true;
    }
    CHECK(onDuringSound);
    CHECK(!d.isOn());
    CHECK_EQ(hwCount(HW_LOW), 1);
    CHECK_EQ(hwCount(HW_SAMPLE), 1);
    CHECK_EQ(hwCount(HW_OFF), 2);                    // begin() and the end of the sound
    CHECK(hwCount(HW_FIXED) > 10);
    // The order is: attach, off, low, fixed..., sample, off.
    CHECK_EQ(g_hw.op[2], HW_LOW);
    CHECK_EQ(g_hw.op[3], HW_FIXED);
    CHECK_EQ(g_hw.op[g_hw.len - 1], HW_OFF);
    CHECK_EQ(g_hw.op[g_hw.len - 2], HW_SAMPLE);
    // The fixed duties rise, and stay within 1..256.
    bool rising = true; int last = 0;
    for (int i = 0; i < g_hw.len; i++) {
      if (g_hw.op[i] != HW_FIXED) continue;
      if (g_hw.arg[i] < last || g_hw.arg[i] < 1 || g_hw.arg[i] > 256) rising = false;
      last = g_hw.arg[i];
    }
    CHECK(rising);
  }
  // A warm restart after a short pause goes straight to sample mode.
  {
    hwReset();
    Audio a; AudioDriver d(a);
    d.begin();
    a.play(0, kShort, 1, 0);
    unsigned long t = 0;
    for (; t < 1000; t++) d.update(t);
    int lowBefore = hwCount(HW_LOW), fixedBefore = hwCount(HW_FIXED);
    a.play(0, kShort, 1, t);
    for (; t < 1500; t++) d.update(t);
    CHECK_EQ(hwCount(HW_LOW), lowBefore);
    CHECK_EQ(hwCount(HW_FIXED), fixedBefore);
    CHECK_EQ(hwCount(HW_SAMPLE), 2);
    CHECK(!d.isOn());
  }
}

static void test_base_note()
{
  // Per-mille steps: 1000 is the note itself, 1500 a fifth above, and slides follow.
  static const SoundStep ratio[] = {
    { 1000, 1000, 100, 255, 255, WAVE_SQUARE },
    { 1500, 1500, 100, 255, 255, WAVE_SQUARE },
    { 1000, 2000, 100, 255, 255, WAVE_SQUARE },
  };
  {
    AudioCore c;
    c.play(0, ratio, 3, 0, 440);
    CHECK_EQ(c.inc(0), AudioCore::freqToInc(440));
    c.tick(150);
    CHECK_EQ(c.inc(0), AudioCore::freqToInc(660));
    c.tick(250);                                      // halfway through the slide 440 -> 880
    CHECK(abs((int)c.inc(0) - (int)AudioCore::freqToInc(660)) <= 2);
    c.tick(299);
    CHECK(c.inc(0) > AudioCore::freqToInc(860));
  }
  // Absolute sounds are unchanged, and a base does not leak into the next sound.
  {
    AudioCore c;
    c.play(0, ratio, 3, 0, 440);
    c.play(0, kShort, 1, 0);
    CHECK_EQ(c.inc(0), AudioCore::freqToInc(440));
    c.play(0, kShort, 1, 0, 880);                     // 440 per-mille of 880 Hz = 387 Hz
    CHECK_EQ(c.inc(0), AudioCore::freqToInc(387));
  }
  // The base survives the wait for a cold output.
  {
    Audio a;
    a.play(0, ratio, 3, 0, 440);
    CHECK(a.core().inc(0) == 0);                      // not started yet
    unsigned long t = 0;
    while (!a.core().busy(0) && t < 1000) a.update(t++);
    CHECK(a.core().busy(0));
    CHECK_EQ(a.core().inc(0), AudioCore::freqToInc(440));
  }
}

void test_audio()
{
  test_base_note();
  test_core();
  test_sounds();
  test_power();
  test_audio_facade();
  test_driver();
}
