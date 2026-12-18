// Audio bring-up mode, compiled only with AUDIO_BRINGUP defined in Config.h.
// A short press plays the next sound, then a steady 440 Hz test tone. The pot
// sets the volume. With DEBUG_SERIAL the loop passes per second are printed,
// which is a simple measure of how much CPU the sound interrupt takes.
#ifndef AUDIO_BRINGUP_H
#define AUDIO_BRINGUP_H

#include "Config.h"

#ifdef AUDIO_BRINGUP
#include "Audio.h"

void bringupBegin(unsigned long now);
void bringupUpdate(unsigned long now, Audio &audio);
#endif

#endif
