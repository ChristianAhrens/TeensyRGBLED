// Six PWM colour channels: 0..2 = LED 1 R, G, B and 3..5 = LED 2 R, G, B.
// Values are stored and only pushed to the hardware by flush(), and only when changed.
#ifndef LEDS_H
#define LEDS_H

#include <stdint.h>

class Leds {
 public:
  static const uint8_t kChannels = 6;

  Leds();
  void begin();                         // force all channels to 0
  void set(uint8_t channel, uint8_t value);
  void clear();
  uint8_t get(uint8_t channel) const;
  void flush();

 private:
  uint8_t cur_[kChannels];
  uint8_t out_[kChannels];
};

#endif
