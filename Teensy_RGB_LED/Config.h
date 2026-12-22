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
// LED colour balance, used by every program: the green and blue dies look much
// brighter than red in this box, so they are scaled down (percent), tuned by eye.
static const uint8_t kLedGreenPct = 30;
static const uint8_t kLedBluePct = 35;

// A chord or pattern picked with the pot counts after the knob has rested on it this long.
static const unsigned long kPickSettleMs = 80;

// Volume of the Synth and the Drums: the pot sets a voice gain between these (0..255).
static const uint8_t kVolumeMinGain = 25;              // never fully silent, so the box never seems dead

// Synth: three voices play a chord (docs/design.md)
static const uint8_t kSynthChords = 5;
static const uint8_t kSynthVoices = 3;
static const uint8_t kSynthDefaultChord = 0;
static const uint8_t kSynthDefaultGain = 190;
static const unsigned long kSynthBreathMs = 4000;      // one LED breath (up and down)
static const uint8_t kSynthBreathFloor = 70;           // the dimmest point of a breath, of the loudness level (0..255)
static const uint16_t kSynthHueStepsPerSec = 1800;     // how fast the LED colour glides to the next chord's colour
static const uint16_t kSynthHueOffset = 160;           // LED 2 is this far round the colour wheel from LED 1

// Drums: kick, snare, hi-hat and tom on four voices (docs/design.md)
static const uint8_t kDrumPatterns = 5;
static const uint8_t kDrumSteps = 16;
static const unsigned long kDrumStartDelayMs = 400;    // before the first step, so the audio output is awake
static const uint8_t kDrumDefaultPattern = 1;
static const uint8_t kDrumDefaultGain = 200;
static const uint8_t kDrumGlow = 110;                  // steady glow in the pattern's colour while a pattern is chosen (0..255, before gamma)

}  // namespace cfg

#endif
