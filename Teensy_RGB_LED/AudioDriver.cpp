#include "AudioDriver.h"

AudioDriver::AudioDriver(Audio &audio) : audio_(audio), mode_(OFF), duty_(0)
{
}

void AudioDriver::begin()
{
  audiohw_attach(&audio_.core());
  audiohw_off();
  mode_ = OFF;
}

void AudioDriver::update(unsigned long now)
{
  AudioPower::Out out = audio_.update(now);

  if (!out.carrier) {
    if (mode_ != OFF) {
      audiohw_off();
      mode_ = OFF;
    }
  } else if (out.sampleMode) {
    if (mode_ != SAMPLE) {
      audiohw_sample();
      mode_ = SAMPLE;
    }
  } else if (out.duty == 0) {
    if (mode_ != LOW_LEVEL) {
      audiohw_low();
      mode_ = LOW_LEVEL;
    }
  } else if (mode_ != FIXED || out.duty != duty_) {
    audiohw_fixed(out.duty);
    duty_ = out.duty;
    mode_ = FIXED;
  }
}
