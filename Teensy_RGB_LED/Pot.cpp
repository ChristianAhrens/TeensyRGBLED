#include "Pot.h"
#include "Config.h"

PotLogic::PotLogic() : first_(true), moved_(false), acc_(0), ref_(0)
{
}

void PotLogic::update(uint16_t raw)
{
  if (raw > 1023) raw = 1023;
  int16_t target = (int16_t)(raw << 4);
  if (first_) {
    acc_ = target;
    ref_ = raw;
    first_ = false;
    moved_ = false;
    return;
  }
  acc_ = (int16_t)(acc_ + (target - acc_) / 4);

  uint16_t v = value();
  uint16_t diff = v > ref_ ? v - ref_ : ref_ - v;
  if (diff >= cfg::kPotMoveThreshold) {
    moved_ = true;
    ref_ = v;
  } else {
    moved_ = false;
  }
}

uint16_t PotLogic::value() const
{
  return (uint16_t)(acc_ >> 4);
}

static uint8_t naiveZone(uint16_t value, uint8_t n)
{
  return (uint8_t)(((uint32_t)value * n) >> 10);  // 0..n-1 for value 0..1023
}

uint8_t PotLogic::zoneOf(uint16_t value, uint8_t n, uint8_t current, uint16_t hysteresis)
{
  if (value > 1023) value = 1023;
  if (current == kNoZone || current >= n) return naiveZone(value, n);

  uint16_t up = value > hysteresis ? value - hysteresis : 0;
  uint16_t down = value + hysteresis > 1023 ? 1023 : value + hysteresis;
  uint8_t zUp = naiveZone(up, n);
  uint8_t zDown = naiveZone(down, n);
  if (zUp > current) return zUp;
  if (zDown < current) return zDown;
  return current;
}

uint8_t PotLogic::zone(uint8_t n, uint8_t current) const
{
  return zoneOf(value(), n, current, cfg::kPotHysteresis);
}
