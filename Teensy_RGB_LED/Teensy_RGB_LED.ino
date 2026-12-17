/*
  TeensyRGBLED firmware

  Teensy 2.0 light and sound toy: two RGB LEDs, one button, and (planned)
  a potentiometer and a speaker. Six programs, chosen with a long press.

  This file only wires setup() and loop() to the App. Everything else lives in
  the other files of this folder. See docs/architecture.md.

  License: MIT, see LICENSE.
*/
#include "Hal.h"
#include "App.h"
#include "Debug.h"

static App g_app;

void setup()
{
  DEBUG_BEGIN();
  hal_init();
  g_app.begin(hal_millis());
}

void loop()
{
  g_app.update(hal_millis());
}
