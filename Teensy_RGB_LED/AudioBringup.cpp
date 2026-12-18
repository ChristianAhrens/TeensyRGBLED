#include "AudioBringup.h"

#ifdef AUDIO_BRINGUP

#include "Button.h"
#include "Pot.h"
#include "Hal.h"
#include "Sounds.h"
#include "Debug.h"

// A steady test tone for measuring the DC level on pin 9 and the battery current.
static const SoundStep kTestTone[] PROGMEM = {
  { 440, 440, 10000, 200, 200, WAVE_SQUARE },
};

static ButtonLogic g_button;
static PotLogic g_pot;
static unsigned long g_lastPot = 0;
static unsigned long g_lastReport = 0;
static unsigned long g_loops = 0;
static uint8_t g_next = 0;   // 0..kAllSoundsCount-1 are the sounds, then the test tone

void bringupBegin(unsigned long now)
{
  g_pot.update(hal_pot_read());
  g_lastPot = now;
  g_lastReport = now;
}

void bringupUpdate(unsigned long now, Audio &audio)
{
  if (now - g_lastPot >= 5) {
    g_pot.update(hal_pot_read());
    g_lastPot = now;
    uint8_t gain = (uint8_t)(g_pot.value() >> 2);
    audio.setGain(0, gain);
    audio.setGain(1, gain);
  }

  ButtonEvents ev = g_button.update(now, hal_button_down());
  if (ev.pressDown) audio.prepare(now);
  if (ev.shortPress) {
    if (g_next < kAllSoundsCount) {
      const SoundRef &s = *kAllSounds[g_next];
      audio.play(0, s.steps, s.count, now);
      DEBUG_PRINTLN(g_next);
    } else {
      audio.play(0, kTestTone, 1, now);
      DEBUG_PRINTLN(F("test tone"));
    }
    g_next = (uint8_t)((g_next + 1) % (kAllSoundsCount + 1));
  }

  g_loops++;
  if (now - g_lastReport >= 1000) {
    DEBUG_PRINTLN(g_loops);   // loop passes per second
    g_loops = 0;
    g_lastReport = now;
  }
}

#endif  // AUDIO_BRINGUP
