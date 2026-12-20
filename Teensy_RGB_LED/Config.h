// Tunable constants. Values are starting points from docs/design.md and
// docs/architecture.md, to be tuned on the real box.
#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

namespace cfg {

// Button
static const unsigned long kDebounceMs = 20;
static const unsigned long kLongPressMs = 2000;

// Pot
static const unsigned long kPotPeriodMs = 5;     // how often the ADC is read
static const uint16_t kPotHysteresis = 16;       // ADC counts at zone borders
static const uint16_t kPotMoveThreshold = 8;     // ADC counts for "really moved"

// Program switching (a long press)
static const unsigned long kSwitchFlashMs = 150;     // all LEDs flash and fade while the next program starts
static const unsigned long kPrepareHoldMs = 1000;    // a press held this long wakes the audio output

// Audio bring-up mode (see docs/audio-engine.md). Uncomment to replace the
// normal firmware by a test program: a short press plays the next sound, the
// pot sets the volume. Needs the speaker circuit on pin 9 and LED1_BLUE_PIN = 15.
// #define AUDIO_BRINGUP

// Pot test mode (see docs/hardware.md). Uncomment to replace the normal firmware
// by a wiring test: the six LED channels show the raw pot reading as a bar graph,
// and with USB Type "Serial" the Serial Monitor (115200) shows the raw value with
// its minimum and maximum. The audio engine stays off in this mode.
// #define POT_TEST

// Night light (docs/design.md, program 6)
static const unsigned long kNightIdleMs = 20UL * 60UL * 1000UL;   // light stays on this long without input
static const unsigned long kNightFadeMs = 60UL * 1000UL;          // then it fades out over this long
static const uint8_t kNightMinLevel = 4;       // dimmest glow (0..255 after gamma), never fully off while lit
static const uint32_t kNightMoon = 0x867E73;   // MOONLIGHT from the 2017 sketch
static const uint32_t kNightSun = 0xFFB54C;    // SUNLIGHT from the 2017 sketch
static const uint8_t kNightGreenPct = 30;      // the green die is much brighter than red and blue in this box: scale it down (percent), tune by eye
static const uint8_t kNightBluePct = 35;       // blue was too strong after the green fix: scale it down too (percent), tune by eye

// Synth notes (docs/design.md, Groove)
static const uint8_t kSynthNotes = 15;              // major pentatonic over three octaves

// Groove: synth lines plus drums on four voices (docs/design.md)
static const unsigned long kGrooveStepMs = 150;        // a 16th note at 100 BPM
static const uint8_t kGrooveSteps = 16;
static const unsigned long kGrooveStartDelayMs = 400;  // before the first step, so the audio output is awake
static const uint8_t kGroovePresets = 8;               // synth presets, and beats (zone 0 = silent)
static const uint8_t kGrooveDefaultSynth = 2;
static const uint8_t kGrooveDefaultBeat = 3;
static const uint8_t kGrooveGainSynth = 210;           // voice gains (0..255), the sum of four voices is clipped
static const uint8_t kGrooveGainKick = 255;
static const uint8_t kGrooveGainSnare = 200;
static const uint8_t kGrooveGlowSynth = 120;           // steady glow of both LEDs while the synth is edited (pot scale, before gamma)
static const uint8_t kGrooveGlowBeat = 60;             // ... and while the beat is edited
static const uint8_t kGrooveFlashPeak = 160;           // an ordinary drum flash
static const unsigned long kGrooveFlashMs = 110;
static const uint8_t kGrooveEditPeak = 255;            // the drums flash brighter while the beat is edited ...
static const unsigned long kGrooveEditMs = 220;        // ... and for longer

}  // namespace cfg

#endif
