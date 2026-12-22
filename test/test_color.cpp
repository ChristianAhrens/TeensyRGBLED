#include <stdlib.h>
#include "Color.h"
#include "Config.h"
#include "test_helpers.h"

static void rgb(uint16_t hue, int &r, int &g, int &b)
{
  uint8_t R, G, B;
  hueToRgb(hue, R, G, B);
  r = R; g = G; b = B;
}

void test_color()
{
  int r, g, b;
  rgb(0, r, g, b);    CHECK_EQ(r, 255); CHECK_EQ(g, 0);   CHECK_EQ(b, 0);     // red
  rgb(128, r, g, b);  CHECK_EQ(r, 255); CHECK_EQ(g, 128); CHECK_EQ(b, 0);     // orange, about 30 degrees
  rgb(256, r, g, b);  CHECK_EQ(r, 255); CHECK_EQ(g, 255); CHECK_EQ(b, 0);     // yellow
  rgb(512, r, g, b);  CHECK_EQ(r, 0);   CHECK_EQ(g, 255); CHECK_EQ(b, 0);     // green
  rgb(768, r, g, b);  CHECK_EQ(r, 0);   CHECK_EQ(g, 255); CHECK_EQ(b, 255);   // cyan, 180 degrees
  rgb(1024, r, g, b); CHECK_EQ(r, 0);   CHECK_EQ(g, 0);   CHECK_EQ(b, 255);   // blue
  rgb(1280, r, g, b); CHECK_EQ(r, 255); CHECK_EQ(g, 0);   CHECK_EQ(b, 255);   // magenta
  rgb(1536, r, g, b); CHECK_EQ(r, 255); CHECK_EQ(g, 0);   CHECK_EQ(b, 0);     // wraps to red
  rgb(1536 + 256, r, g, b); CHECK_EQ(g, 255);                                  // wraps to yellow

  // The wheel is continuous: neighbouring hues differ by at most one step per channel.
  for (uint16_t h = 0; h < kHueSteps; h++) {
    int r1, g1, b1, r2, g2, b2;
    rgb(h, r1, g1, b1);
    rgb(h + 1, r2, g2, b2);
    CHECK(abs(r1 - r2) <= 1 && abs(g1 - g2) <= 1 && abs(b1 - b2) <= 1);
  }

  // Gamma: endpoints, monotonic, and below the straight line in the middle.
  CHECK_EQ(gamma8(0), 0);
  CHECK_EQ(gamma8(255), 255);
  bool mono = true;
  for (int i = 0; i < 255; i++) if (gamma8(i) > gamma8(i + 1)) mono = false;
  CHECK(mono);
  CHECK(gamma8(128) < 128);

  // The LED balance: red is untouched, green and blue are scaled by the configured percentages.
  {
    uint8_t r = 200, g = 200, b = 200;
    ledBalance(r, g, b);
    CHECK_EQ(r, 200);
    CHECK_EQ(g, (200 * cfg::kLedGreenPct + 50) / 100);
    CHECK_EQ(b, (200 * cfg::kLedBluePct + 50) / 100);
    // A hue at a level: pure red at half level, and level 0 is dark.
    ledColour(0, 128, r, g, b);
    CHECK_EQ(r, 128);
    CHECK_EQ(g, 0);
    CHECK_EQ(b, 0);
    ledColour(512, 0, r, g, b);                          // green, dark
    CHECK(r == 0 && g == 0 && b == 0);
    ledColour(512, 255, r, g, b);                        // green at full level: balanced
    CHECK_EQ(g, (255 * cfg::kLedGreenPct + 50) / 100);
  }
}
