#include "Leds.h"
#include "Hal.h"

Leds::Leds()
{
  for (uint8_t i = 0; i < kChannels; i++) {
    cur_[i] = 0;
    out_[i] = 0;
  }
}

void Leds::begin()
{
  for (uint8_t i = 0; i < kChannels; i++) {
    cur_[i] = 0;
    out_[i] = 0;
    hal_pwm_write(i, 0);
  }
}

void Leds::set(uint8_t channel, uint8_t value)
{
  if (channel < kChannels) cur_[channel] = value;
}

void Leds::clear()
{
  for (uint8_t i = 0; i < kChannels; i++) cur_[i] = 0;
}

uint8_t Leds::get(uint8_t channel) const
{
  return channel < kChannels ? cur_[channel] : 0;
}

void Leds::flush()
{
  for (uint8_t i = 0; i < kChannels; i++) {
    if (cur_[i] != out_[i]) {
      out_[i] = cur_[i];
      hal_pwm_write(i, out_[i]);
    }
  }
}
