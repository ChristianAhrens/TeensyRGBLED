// Sound engine core: four voices, waveform rendering and the step player.
// Pure logic, no hardware access. The timer interrupt (Audio_avr.cpp, later)
// calls renderSample() at the sample rate, and the main loop calls tick().
// Design: docs/audio-engine.md
#ifndef AUDIO_CORE_H
#define AUDIO_CORE_H

#include <stdint.h>
#include "Compat.h"

static const uint16_t kAudioSampleRate = 15625;  // Hz, half of the 31.25 kHz PWM carrier
static const uint8_t kAudioVoices = 4;
static const uint16_t kAudioMaxFreq = 6000;      // Hz, Nyquist is 7812

enum AudioWave {
  WAVE_SQUARE = 0,    // 50 % duty
  WAVE_PULSE = 1,     // 25 % duty
  WAVE_TRIANGLE = 2,
  WAVE_NOISE = 3      // 16-bit LFSR, clocked when the phase wraps
};

// One step of a sound. Sounds are arrays of steps stored in flash (PROGMEM).
// Frequency slides linearly and the volume ramps linearly across the step.
struct SoundStep {
  uint16_t freqStart;    // Hz, 0 together with freqEnd = 0 is a rest
  uint16_t freqEnd;      // Hz
  uint16_t durationMs;
  uint8_t volStart;      // 0..255
  uint8_t volEnd;        // 0..255
  uint8_t wave;          // AudioWave
};

class AudioCore {
 public:
  AudioCore();

  // Start a sound on a voice (replacing what it was playing). With baseHz = 0
  // the step frequencies are in Hz. With a base note they are per-mille of it
  // (1000 = the note itself, 1006 = 0.6 % higher), so one set of steps serves
  // every note of an instrument.
  void play(uint8_t voice, const SoundStep *steps, uint8_t count, unsigned long now,
            uint16_t baseHz = 0);
  void stop(uint8_t voice);
  bool busy(uint8_t voice) const;
  bool anyBusy() const;
  void setGain(uint8_t voice, uint8_t gain);   // 255 = full, 0 = silent

  // Control rate, called every loop pass. Advances steps by elapsed time.
  void tick(unsigned long now);

  // Sample rate, called from the timer interrupt. Returns the mix of all
  // voices, limited to -256..+255 (four voices at full volume would leave the
  // 9-bit duty range, so the sum is clipped). The caller adds 256 to get the
  // PWM duty value.
  int16_t renderSample();

  // For tests and debugging.
  uint8_t amp(uint8_t voice) const { return v_[voice].amp; }
  uint16_t inc(uint8_t voice) const { return v_[voice].inc; }
  const SoundStep *steps(uint8_t voice) const { return v_[voice].steps; }
  uint8_t gain(uint8_t voice) const { return v_[voice].gain; }

  static uint16_t freqToInc(uint16_t hz);

 private:
  struct Voice {
    // Read by the interrupt, written by tick() inside a short critical section.
    volatile uint16_t inc;
    volatile uint8_t amp;
    volatile uint8_t wave;
    // Used by the interrupt only.
    uint16_t phase;
    uint16_t lfsr;
    // Used by the control rate player only.
    const SoundStep *steps;
    uint8_t count;
    uint8_t idx;
    uint8_t gain;
    uint16_t base;         // Hz, 0 = step frequencies are absolute
    bool active;
    uint8_t vol0, vol1;
    uint16_t inc0, inc1;
    uint16_t dur;
    unsigned long stepStart;
  };

  void loadStep(Voice &v);
  void apply(Voice &v, uint32_t elapsed);
  void finish(Voice &v);

  Voice v_[kAudioVoices];
};

#endif
