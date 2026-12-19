// Pin assignments. Source of truth for the wiring: docs/hardware.md
#ifndef PINS_H
#define PINS_H

#include <stdint.h>

// LED 1 blue is on pin 15 (resoldered from pin 9), so that Timer 3 (pin 9 =
// OC3A) is free for the audio engine and the speaker, see docs/hardware.md.
// On a box that still has LED 1 blue on pin 9, set this to 9: the audio engine
// then stays off. Pin 9 must not drive the LED while the audio engine runs.
#ifndef LED1_BLUE_PIN
#define LED1_BLUE_PIN 15
#endif

// The audio engine owns Timer 3 and pin 9 (OC3A). It is only enabled once LED 1
// blue has been moved off pin 9, otherwise it would fight with the LED.
#if LED1_BLUE_PIN == 9
#define AUDIO_ENABLED 0
#else
#define AUDIO_ENABLED 1
#endif

static const uint8_t kButtonPin = 6;   // INPUT_PULLUP, switches to GND
// The pot is on pin 21 (A0 in the Teensy core). The HAL uses the A0 macro.

// Channel numbers: 0..2 = LED 1 R, G, B and 3..5 = LED 2 R, G, B.
static const uint8_t kChannelCount = 6;
static const uint8_t kChannelPins[kChannelCount] = {
  4, 5, LED1_BLUE_PIN,   // LED 1 R, G, B
  10, 12, 14             // LED 2 R, G, B
};

#endif
