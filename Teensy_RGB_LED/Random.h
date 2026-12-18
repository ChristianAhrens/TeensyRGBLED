// Small pseudo-random generator (xorshift32) with a seed that is mixed from
// the real world: the pot's ADC noise and the timing of the first press.
// Replaces the unseeded rand() of the 2017 sketch. Pure logic.
#ifndef RANDOM_H
#define RANDOM_H

#include <stdint.h>

class Random {
 public:
  Random() : s_(0x2545F491UL) {}
  void seed(uint32_t v) { s_ = v ? v : 1; }
  // Mixes new entropy into the state, so seeding from several sources adds up.
  void mix(uint32_t v);
  uint32_t next();
  // Uniform enough for n up to a few hundred: 16 random bits modulo n.
  uint8_t below(uint8_t n) { return (uint8_t)((next() >> 16) % n); }
  // Same for n up to a few thousand: 24 random bits modulo n.
  uint16_t below16(uint16_t n) { return (uint16_t)((next() >> 8) % n); }

 private:
  uint32_t s_;
};

#endif
