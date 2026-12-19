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

// Pot test mode (see docs/hardware.md). Uncomment to replace the normal firmware
// by a wiring test: the six LED channels show the raw pot reading as a bar graph,
// and with USB Type "Serial" the Serial Monitor (115200) shows the raw value with
// its minimum and maximum. The audio engine stays off in this mode.
 #define POT_TEST

// Night light (docs/design.md, program 6)
static const unsigned long kNightIdleMs = 20UL * 60UL * 1000UL;   // light stays on this long without input
static const unsigned long kNightFadeMs = 60UL * 1000UL;          // then it fades out over this long
static const uint8_t kNightMinLevel = 4;       // dimmest glow (0..255 after gamma), never fully off while lit
static const uint32_t kNightMoon = 0x867E73;   // MOONLIGHT from the 2017 sketch
static const uint32_t kNightSun = 0xFFB54C;    // SUNLIGHT from the 2017 sketch

// Colour studio (docs/design.md, program 1)
static const unsigned long kStudioFlashPeriodMs = 667;   // about 1.5 Hz
static const unsigned long kStudioFlashOnMs = 500;       // 75 % of the cycle at full brightness
static const uint8_t kStudioDipPercent = 20;             // brightness during the dip
static const uint16_t kStudioHueOrange = 128;            // LED 1 default, hue wheel step (about 30 degrees)
static const uint16_t kStudioHueCyan = 768;              // LED 2 default (180 degrees)
static const uint8_t kStudioDefaultLevel = 128;          // middle of the pot's brightness scale, before gamma

// Dice (docs/design.md, program 5)
static const uint8_t kDiceMinSides = 2;
static const uint8_t kDiceMaxSides = 6;
static const uint8_t kDicePreviewLevel = 30;       // dim glow of the first N channels (PWM value)
static const unsigned long kDiceHopFirstMs = 40;   // the wheel starts fast ...
static const unsigned long kDiceHopSpreadMs = 360; // ... and the last hop takes 40 + 360 = 400 ms
static const unsigned long kDiceWindupMs = 150;    // extra wait on the first light, so a cold audio output is awake for the first ticks
static const uint8_t kDiceBaseHops = 15;           // a roll takes 15 to 20 hops, about 2.6 to 3.4 s

// Safe cracker (docs/design.md, program 4). Positions are pot counts 0..1023.
static const uint16_t kSafeMinSeparation = 154;       // 15 % of the range between any two numbers
static const uint16_t kSafeEdge = 30;                 // numbers keep this far from the ends of the pot
static const uint16_t kSafeWindowHalf = 20;           // the hit window is 2 * 20 = about 4 % of the range
static const uint16_t kSafeFarCounts = 512;           // from this distance on the hint is fully cold
static const unsigned long kSafeTickFarMs = 1000;     // one tick per second when far away
static const unsigned long kSafeTickNearMs = 50;      // twenty ticks per second in the window
static const uint8_t kSafeHintLevel = 200;            // brightness of the hot-cold LED (pot scale, before gamma)
static const unsigned long kSafeNopeFlashMs = 150;    // brief flash after a wrong try
static const unsigned long kSafeCelebrationMs = 1200; // sweep while the safe opens
static const uint8_t kSafeProgressLevels[4] = { 0, 50, 130, 255 };   // LED 2 after 0..3 numbers, gold
static const uint32_t kSafeProgressColour = 0xFFB000;

// Synth (docs/design.md, program 3)
static const uint8_t kSynthNotes = 15;              // major pentatonic over three octaves
static const uint8_t kSynthDemoNote = 5;            // played when the instrument changes (C6)

// Rhythm machine (docs/design.md, program 2)
static const unsigned long kRhythmStepMs = 150;        // a 16th note at 100 BPM
static const uint8_t kRhythmSteps = 16;
static const unsigned long kRhythmStartDelayMs = 200;  // before the first step, so the audio output is awake
static const uint8_t kRhythmZones = 8;                 // presets per bank
static const uint8_t kRhythmDefaultZoneA = 3;
static const uint8_t kRhythmDefaultZoneB = 2;
static const uint8_t kRhythmDefaultLevel = 180;        // volume on the pot's scale (0..255), squared into a gain
static const uint16_t kRhythmHueA = 128;               // orange on the hue wheel, as Colour studio's LED 1
static const uint16_t kRhythmHueB = 768;               // cyan
static const uint8_t kRhythmFlashPeak = 110;           // an ordinary hit flash (pot scale, before gamma)
static const unsigned long kRhythmFlashMs = 110;
static const uint8_t kRhythmEditPeak = 255;            // the edited pattern flashes brighter ...
static const unsigned long kRhythmEditMs = 220;        // ... and for longer
static const uint8_t kRhythmGlow = 20;                 // steady glow of an LED whose volume is being edited

}  // namespace cfg

#endif
