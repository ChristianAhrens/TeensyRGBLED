#include "Random.h"

uint32_t Random::next()
{
  uint32_t x = s_;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  s_ = x;
  return x;
}

void Random::mix(uint32_t v)
{
  s_ ^= v * 2654435761UL;      // Knuth's multiplicative constant spreads the bits
  if (s_ == 0) s_ = 1;
  next();
  next();
}
