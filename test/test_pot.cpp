#include "Pot.h"
#include "Config.h"
#include "test_helpers.h"

static void feed(PotLogic &p, uint16_t raw, int n)
{
  for (int i = 0; i < n; i++) p.update(raw);
}

void test_pot()
{
  // The first sample is taken as is, and smoothing converges to a constant input.
  {
    PotLogic p;
    p.update(500);
    CHECK_EQ(p.value(), 500);
    feed(p, 900, 60);
    CHECK(p.value() >= 898 && p.value() <= 900);
  }
  // Out-of-range input is clamped.
  {
    PotLogic p;
    feed(p, 5000, 5);
    CHECK_EQ(p.value(), 1023);
  }
  // Zones: equal split without hysteresis.
  CHECK_EQ(PotLogic::zoneOf(0, 6, PotLogic::kNoZone, 16), 0);
  CHECK_EQ(PotLogic::zoneOf(1023, 6, PotLogic::kNoZone, 16), 5);
  CHECK_EQ(PotLogic::zoneOf(171, 6, PotLogic::kNoZone, 16), 1);   // border at 170.67
  CHECK_EQ(PotLogic::zoneOf(170, 6, PotLogic::kNoZone, 16), 0);
  // Every n from 2 to 15 maps the extremes into range.
  for (uint8_t n = 2; n <= 15; n++) {
    CHECK_EQ(PotLogic::zoneOf(0, n, PotLogic::kNoZone, 16), 0);
    CHECK_EQ(PotLogic::zoneOf(1023, n, PotLogic::kNoZone, 16), n - 1);
  }
  // Hysteresis: near the 0/1 border (170.67) the zone only changes after the band.
  CHECK_EQ(PotLogic::zoneOf(175, 6, 0, 16), 0);    // 4 past the border: stays
  CHECK_EQ(PotLogic::zoneOf(186, 6, 0, 16), 0);    // 15 past: stays
  CHECK_EQ(PotLogic::zoneOf(188, 6, 0, 16), 1);    // 17 past: switches
  CHECK_EQ(PotLogic::zoneOf(165, 6, 1, 16), 1);    // back below the border: stays
  CHECK_EQ(PotLogic::zoneOf(155, 6, 1, 16), 1);    // 15 below: stays
  CHECK_EQ(PotLogic::zoneOf(153, 6, 1, 16), 0);    // 17 below: switches
  // A large jump skips zones.
  CHECK_EQ(PotLogic::zoneOf(1000, 6, 0, 16), 5);
  CHECK_EQ(PotLogic::zoneOf(10, 6, 5, 16), 0);
  // Noise of plus or minus 6 counts around a border does not flip the zone.
  {
    uint8_t z = PotLogic::zoneOf(171, 6, PotLogic::kNoZone, 16);
    int flips = 0;
    for (int i = 0; i < 200; i++) {
      uint16_t v = 171 + ((i % 2) ? 6 : -6);
      uint8_t nz = PotLogic::zoneOf(v, 6, z, 16);
      if (nz != z) flips++;
      z = nz;
    }
    CHECK_EQ(flips, 0);
  }
  // Movement detection: small noise is not a movement, a real change is.
  {
    PotLogic p;
    feed(p, 400, 30);
    bool any = false;
    for (int i = 0; i < 50; i++) {
      p.update(i % 2 ? 403 : 397);
      any = any || p.moved();
    }
    CHECK(!any);
    bool moved = false;
    for (int i = 0; i < 30; i++) {
      p.update(600);
      moved = moved || p.moved();
    }
    CHECK(moved);
  }
}
