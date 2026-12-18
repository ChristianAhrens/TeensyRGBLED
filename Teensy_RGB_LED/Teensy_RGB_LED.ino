/*
  TeensyRGBLED firmware

  Teensy 2.0 light and sound toy: two RGB LEDs, one button, and (planned)
  a potentiometer and a speaker. Six programs, chosen with a long press.

  This file only wires setup() and loop() to the App and the audio driver.
  Everything else lives in the other files of this folder.
  See docs/architecture.md and docs/audio-engine.md.

  License: MIT, see LICENSE.
*/
#include "Hal.h"
#include "App.h"
#include "Audio.h"
#include "AudioDriver.h"
#include "AudioBringup.h"
#include "Debug.h"

static Audio g_audio;
static App g_app(&g_audio);
static AudioDriver g_audioDriver(g_audio);

void setup()
{
  DEBUG_BEGIN();
  hal_init();
  g_audioDriver.begin();
  unsigned long now = hal_millis();
#ifdef AUDIO_BRINGUP
  bringupBegin(now);
#else
  g_app.begin(now);
#endif
}

void loop()
{
  unsigned long now = hal_millis();
#ifdef AUDIO_BRINGUP
  bringupUpdate(now, g_audio);
#else
  g_app.update(now);
#endif
  g_audioDriver.update(now);
}
