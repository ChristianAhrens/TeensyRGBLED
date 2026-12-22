#include "AudioCore.h"

#ifdef __AVR__
#include <avr/io.h>
#include <avr/interrupt.h>
#define AUDIO_ATOMIC_BEGIN() uint8_t audioSreg = SREG; cli()
#define AUDIO_ATOMIC_END() SREG = audioSreg
#else
#define AUDIO_ATOMIC_BEGIN()
#define AUDIO_ATOMIC_END()
#endif

AudioCore::AudioCore()
{
  for (uint8_t i = 0; i < kAudioVoices; i++) {
    Voice &v = v_[i];
    v.inc = 0;
    v.amp = 0;
    v.wave = WAVE_SQUARE;
    v.phase = 0;
    v.lfsr = 0xACE1;
    v.steps = 0;
    v.count = 0;
    v.idx = 0;
    v.gain = 255;
    v.base = 0;
    v.active = false;
    v.vol0 = v.vol1 = 0;
    v.inc0 = v.inc1 = 0;
    v.dur = 0;
    v.stepStart = 0;
  }
}

// inc = f * 65536 / 15625, which is f * 4.194304. 4295 / 1024 = 4.19434.
uint16_t AudioCore::freqToInc(uint16_t hz)
{
  if (hz > kAudioMaxFreq) hz = kAudioMaxFreq;
  return (uint16_t)(((uint32_t)hz * 4295UL) >> 10);
}

void AudioCore::loadStep(Voice &v)
{
  const SoundStep *s = &v.steps[v.idx];
  uint16_t f0 = pgm_read_word(&s->freqStart);
  uint16_t f1 = pgm_read_word(&s->freqEnd);
  if (v.base) {
    f0 = (uint16_t)((uint32_t)v.base * f0 / 1000UL);
    f1 = (uint16_t)((uint32_t)v.base * f1 / 1000UL);
  }
  v.dur = pgm_read_word(&s->durationMs);
  v.vol0 = pgm_read_byte(&s->volStart);
  v.vol1 = pgm_read_byte(&s->volEnd);
  v.inc0 = freqToInc(f0);
  v.inc1 = freqToInc(f1);
  if (f0 == 0 && f1 == 0) {          // a rest
    v.vol0 = 0;
    v.vol1 = 0;
  }
  uint8_t wave = pgm_read_byte(&s->wave);
  AUDIO_ATOMIC_BEGIN();
  v.wave = wave;
  AUDIO_ATOMIC_END();
}

void AudioCore::apply(Voice &v, uint32_t elapsed)
{
  // Progress through the step in 1/256. elapsed < dur here, so frac <= 255.
  uint8_t frac = v.dur ? (uint8_t)((elapsed << 8) / v.dur) : 0;
  uint16_t inc = (uint16_t)((int32_t)v.inc0 + (((int32_t)v.inc1 - (int32_t)v.inc0) * frac >> 8));
  // 32-bit product: on the AVR an int has 16 bits, and a fade like 255 -> 0 times frac up to 255 would overflow it.
  int16_t vol = (int16_t)((int32_t)v.vol0 + ((((int32_t)v.vol1 - (int32_t)v.vol0) * frac) >> 8));
  uint8_t amp = (uint8_t)(((uint16_t)vol * ((uint16_t)v.gain + 1)) >> 8);
  AUDIO_ATOMIC_BEGIN();
  v.inc = inc;
  v.amp = amp;
  AUDIO_ATOMIC_END();
}

void AudioCore::finish(Voice &v)
{
  v.active = false;
  AUDIO_ATOMIC_BEGIN();
  v.amp = 0;
  v.inc = 0;
  AUDIO_ATOMIC_END();
}

void AudioCore::play(uint8_t voice, const SoundStep *steps, uint8_t count, unsigned long now,
                     uint16_t baseHz)
{
  if (voice >= kAudioVoices) return;
  Voice &v = v_[voice];
  if (!steps || count == 0) {
    finish(v);
    return;
  }
  v.steps = steps;
  v.count = count;
  v.base = baseHz;
  v.idx = 0;
  v.stepStart = now;
  {
    // phase and lfsr belong to the interrupt, so reset them with interrupts off.
    AUDIO_ATOMIC_BEGIN();
    v.phase = 0;
    v.lfsr = 0xACE1;
    AUDIO_ATOMIC_END();
  }
  v.active = true;
  loadStep(v);
  tick(now);   // handles zero-length first steps, and sets the start values
}

void AudioCore::stop(uint8_t voice)
{
  if (voice < kAudioVoices) finish(v_[voice]);
}

bool AudioCore::busy(uint8_t voice) const
{
  return voice < kAudioVoices && v_[voice].active;
}

bool AudioCore::anyBusy() const
{
  for (uint8_t i = 0; i < kAudioVoices; i++) if (v_[i].active) return true;
  return false;
}

void AudioCore::setGain(uint8_t voice, uint8_t gain)
{
  if (voice < kAudioVoices) v_[voice].gain = gain;
}

void AudioCore::tick(unsigned long now)
{
  for (uint8_t i = 0; i < kAudioVoices; i++) {
    Voice &v = v_[i];
    if (!v.active) continue;

    // Advance over finished steps. The leftover time is carried into the next
    // step (stepStart += dur), so the timing never drifts.
    while (now - v.stepStart >= v.dur) {
      v.stepStart += v.dur;
      v.idx++;
      if (v.idx >= v.count) {
        finish(v);
        break;
      }
      loadStep(v);
    }
    if (v.active) apply(v, now - v.stepStart);
  }
}

int16_t AudioCore::renderSample()
{
  int16_t mix = 0;
  for (uint8_t i = 0; i < kAudioVoices; i++) {
    Voice &v = v_[i];
    uint8_t a = v.amp;
    if (a == 0) continue;

    uint16_t before = v.phase;
    uint16_t phase = (uint16_t)(before + v.inc);
    v.phase = phase;

    int16_t s;
    switch (v.wave) {
      case WAVE_SQUARE:
        s = (phase & 0x8000) ? 127 : -128;
        break;
      case WAVE_PULSE:
        s = (phase < 0x4000) ? 127 : -128;
        break;
      case WAVE_TRIANGLE: {
        uint8_t p = (uint8_t)(phase >> 8);
        uint8_t t = (p < 128) ? p : (uint8_t)(255 - p);   // 0..127
        s = (int16_t)(t << 1) - 128;                      // -128..126
        break;
      }
      default: {  // WAVE_NOISE
        if (phase < before) {                             // the phase wrapped
          uint16_t lsb = v.lfsr & 1;
          v.lfsr >>= 1;
          if (lsb) v.lfsr ^= 0xB400;
        }
        s = (int16_t)(v.lfsr & 0xFF) - 128;
        break;
      }
    }
    // Relies on an arithmetic right shift of negative numbers, true for avr-gcc and clang.
    mix += (int16_t)((s * (int16_t)a) >> 8);
  }
  // Four voices at full volume add up to more than the 9-bit duty range.
  if (mix > 255) mix = 255;
  if (mix < -256) mix = -256;
  return mix;
}
