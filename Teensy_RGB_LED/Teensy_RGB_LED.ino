/*
  TeensyRGBLED firmware

  Teensy 2.0 light and sound toy: two RGB LEDs, one button, and (planned)
  a potentiometer and a speaker. Six programs, chosen with a long press.

  This file only wires setup() and loop() to the App and the audio driver.
  Everything else lives in the other files of this folder.
  See docs/architecture.md and docs/audio-engine.md.

  License: MIT, see LICENSE.
*/
#include "Config.h"
#include "Hal.h"
#include "App.h"
#include "Audio.h"
#include "AudioDriver.h"
#include "AudioBringup.h"
#include "Debug.h"
#include "PotTest.h"

static Audio g_audio;
static App g_app(&g_audio);
static AudioDriver g_audioDriver(g_audio);

#ifdef POT_TEST
static PotStats g_potStats;
static unsigned long g_potLastPrint = 0;

static void potTestUpdate(unsigned long now)
{
  uint16_t raw = hal_pot_read();
  g_potStats.add(raw);
  for (uint8_t ch = 0; ch < 6; ch++) hal_pwm_write(ch, potMeterLevel(raw, ch));
  if (now - g_potLastPrint >= 200) {
    g_potLastPrint = now;
    Serial.print("raw ");
    Serial.print(raw);
    Serial.print("  min ");
    Serial.print(g_potStats.min);
    Serial.print("  max ");
    Serial.println(g_potStats.max);
    g_potStats.reset();
  }
}
#endif

void setup()
{
  DEBUG_BEGIN();
  hal_init();
#ifdef POT_TEST
  Serial.begin(115200);   // no audio engine and no app: only the hardware layer is needed
#else
  g_audioDriver.begin();
  unsigned long now = hal_millis();
#ifdef AUDIO_BRINGUP
  bringupBegin(now);
#else
  g_app.begin(now);
#endif
#endif
}

void loop()
{
  unsigned long now = hal_millis();
#ifdef POT_TEST
  potTestUpdate(now);
#else
#ifdef AUDIO_BRINGUP
  bringupUpdate(now, g_audio);
#else
  g_app.update(now);
#endif
  g_audioDriver.update(now);
#endif
}
