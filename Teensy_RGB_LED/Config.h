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

// Selection mode
static const unsigned long kEntryCueMs = 300;    // light sweep on entry
static const unsigned long kPulsePeriodMs = 500; // about 2 Hz soft pulse
static const unsigned long kConfirmMs = 150;     // bright flash on selection
static const unsigned long kSelectTimeoutMs = 30000;
static const unsigned long kSelectRepeatMs = 2000;   // a selection sound repeats this often
static const unsigned long kPrepareHoldMs = 1000;    // a press held this long wakes the audio output

// Audio bring-up mode (see docs/audio-engine.md). Uncomment to replace the
// normal firmware by a test program: a short press plays the next sound, the
// pot sets the volume. Needs the speaker circuit on pin 9 and LED1_BLUE_PIN = 15.
// #define AUDIO_BRINGUP

// Night light (docs/design.md, program 6)
static const unsigned long kNightIdleMs = 20UL * 60UL * 1000UL;   // light stays on this long without input
static const unsigned long kNightFadeMs = 60UL * 1000UL;          // then it fades out over this long
static const uint8_t kNightMinLevel = 4;       // dimmest glow (0..255 after gamma), never fully off while lit
static const uint32_t kNightMoon = 0x867E73;   // MOONLIGHT from the 2017 sketch
static const uint32_t kNightSun = 0xFFB54C;    // SUNLIGHT from the 2017 sketch

// Stub programs (skeleton only)
static const uint8_t kStubDim = 40;
static const uint8_t kStubBright = 255;

}  // namespace cfg

#endif
