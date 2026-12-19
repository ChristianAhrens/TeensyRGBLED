#include "PotTest.h"
#include "test_helpers.h"

void test_pottest()
{
  // At the ends: everything dark, everything lit.
  for (uint8_t c = 0; c < 6; c++) {
    CHECK_EQ(potMeterLevel(0, c), 0);
    CHECK_EQ(potMeterLevel(1023, c), 255);
  }
  // Out-of-range input is clamped.
  CHECK_EQ(potMeterLevel(5000, 5), 255);
  // The channels fill up in order: at a third of the range two are lit, the rest dark.
  CHECK_EQ(potMeterLevel(341, 0), 255);
  CHECK(potMeterLevel(341, 1) >= 250);
  CHECK_EQ(potMeterLevel(341, 2), 0);
  CHECK_EQ(potMeterLevel(341, 5), 0);
  // The front channel fades in, and the total is monotonic in the reading.
  CHECK(potMeterLevel(100, 0) > 0 && potMeterLevel(100, 0) < 255);
  CHECK_EQ(potMeterLevel(100, 1), 0);
  for (uint8_t c = 0; c < 6; c++) {
    uint8_t last = 0;
    for (uint16_t r = 0; r <= 1023; r++) {
      uint8_t v = potMeterLevel(r, c);
      CHECK(v >= last);
      last = v;
    }
  }
  // Statistics.
  PotStats s;
  CHECK_EQ(s.count, 0);
  s.add(500);
  s.add(480);
  s.add(530);
  CHECK_EQ(s.min, 480);
  CHECK_EQ(s.max, 530);
  CHECK_EQ(s.count, 3);
  s.add(4000);
  CHECK_EQ(s.max, 1023);
  s.reset();
  CHECK_EQ(s.count, 0);
  s.add(7);
  CHECK_EQ(s.min, 7);
  CHECK_EQ(s.max, 7);
}
