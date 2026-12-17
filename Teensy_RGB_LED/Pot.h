// Potentiometer smoothing, zones with hysteresis and movement detection.
// Pure logic: the raw ADC value is passed in.
#ifndef POT_H
#define POT_H

#include <stdint.h>

class PotLogic {
 public:
  static const uint8_t kNoZone = 0xFF;

  PotLogic();
  void update(uint16_t raw);           // raw 0..1023
  uint16_t value() const;              // smoothed 0..1023
  bool moved() const { return moved_; }  // a real movement happened at the last update

  // Zone of the smoothed value among n equal zones. 'current' is the zone
  // chosen last time (kNoZone for none), used for hysteresis at the borders.
  uint8_t zone(uint8_t n, uint8_t current) const;
  static uint8_t zoneOf(uint16_t value, uint8_t n, uint8_t current, uint16_t hysteresis);

 private:
  bool first_;
  bool moved_;
  int16_t acc_;      // smoothed value in 1/16 ADC counts
  uint16_t ref_;     // reference value for movement detection
};

#endif
