// Runs the real Audio_avr.cpp against stub registers (see avr_stub/).
// Built twice: with LED 1 blue on pin 15 (audio enabled) and on pin 9 (disabled).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "pins.h"          // AUDIO_ENABLED: must be included before it is tested
#include "AudioDriver.h"
#include "test_helpers.h"

#ifndef AUDIO_ENABLED
#error AUDIO_ENABLED is not defined
#endif

volatile uint8_t TCCR3A, TCCR3B, TIMSK3, TIFR3, DDRC, PORTC, SREG;
volatile uint16_t OCR3A;
void timer3_ovf_vect(void);

int g_failures = 0;
int g_checks = 0;

#if AUDIO_ENABLED
static const uint8_t kMask = 1 << 6;   // PC6 = pin 9
#endif

static void reset()
{
  TCCR3A = TCCR3B = TIMSK3 = TIFR3 = DDRC = PORTC = SREG = 0;
  OCR3A = 0;
}

#if AUDIO_ENABLED
static const SoundStep kTone[] = { { 440, 440, 5000, 255, 255, WAVE_SQUARE } };
#endif

int main()
{
#if AUDIO_ENABLED
  AudioCore core;
  audiohw_attach(&core);

  // Off: timer stopped, interrupt off, pin 9 an input without pull-up.
  reset(); DDRC = kMask; PORTC = kMask; TCCR3B = 0x09; TIMSK3 = 1;
  audiohw_off();
  CHECK_EQ(TCCR3A, 0); CHECK_EQ(TCCR3B, 0); CHECK_EQ(TIMSK3 & 1, 0);
  CHECK_EQ(DDRC & kMask, 0); CHECK_EQ(PORTC & kMask, 0);

  // Low: timer stopped, pin 9 an output driven low.
  reset(); TCCR3B = 0x09; TIMSK3 = 1; PORTC = kMask;
  audiohw_low();
  CHECK_EQ(TCCR3A, 0); CHECK_EQ(TCCR3B, 0); CHECK_EQ(TIMSK3 & 1, 0);
  CHECK_EQ(DDRC & kMask, kMask); CHECK_EQ(PORTC & kMask, 0);

  // Fixed duty: Fast PWM 9-bit (WGM3 = 0110), non-inverting, no prescaler, no interrupt.
  reset(); TIMSK3 = 1;
  audiohw_fixed(100);
  CHECK_EQ(OCR3A, 100);
  CHECK_EQ(TCCR3A, 0x82);              // COM3A1 and WGM31
  CHECK_EQ(TCCR3B, 0x09);              // WGM32 and CS30
  CHECK_EQ(TIMSK3 & 1, 0);
  CHECK_EQ(DDRC & kMask, kMask);

  // Sample mode: 50 % duty, interrupt on, pending flag cleared by writing a one.
  reset();
  audiohw_sample();
  CHECK_EQ(OCR3A, 256);
  CHECK_EQ(TCCR3A, 0x82); CHECK_EQ(TCCR3B, 0x09);
  CHECK_EQ(TIMSK3 & 1, 1);
  CHECK_EQ(TIFR3 & 1, 1);
  CHECK_EQ(DDRC & kMask, kMask);

  // The interrupt renders every second call, and the result is a clean 440 Hz
  // square wave around the 50 % duty (one second = 31250 overflows).
  {
    AudioCore c;
    audiohw_attach(&c);
    c.play(0, kTone, 1, 0);
    reset(); OCR3A = 256;
    audiohw_sample();
    timer3_ovf_vect();                       // first call: skipped, OCR3A stays
    CHECK_EQ(OCR3A, 256);
    int crossings = 0, prev = 0, minV = 1000, maxV = -1000, changes = 0;
    uint16_t last = OCR3A;
    for (int i = 1; i < 31250; i++) {
      timer3_ovf_vect();
      if (OCR3A != last) changes++;
      last = OCR3A;
      int v = (int)OCR3A - 256;
      if (v < minV) minV = v;
      if (v > maxV) maxV = v;
      if (prev < 0 && v >= 0) crossings++;
      prev = v;
    }
    CHECK(abs(crossings - 440) <= 3);
    CHECK(256 + minV >= 0 && 256 + maxV <= 511);
    CHECK(minV < -100 && maxV > 100);
    CHECK(changes > 400);
  }

  // Without an attached core the interrupt does nothing.
  audiohw_attach(0);
  reset(); OCR3A = 123;
  timer3_ovf_vect(); timer3_ovf_vect();
  CHECK_EQ(OCR3A, 123);
#else
  // Pin 9 is still an LED: the glue must not touch any Timer 3 or port register.
  AudioCore core;
  reset(); DDRC = 0x55; PORTC = 0xAA;
  audiohw_attach(&core);
  audiohw_off(); audiohw_low(); audiohw_fixed(100); audiohw_sample();
  CHECK_EQ(TCCR3A, 0); CHECK_EQ(TCCR3B, 0); CHECK_EQ(TIMSK3, 0); CHECK_EQ(TIFR3, 0);
  CHECK_EQ(OCR3A, 0); CHECK_EQ(DDRC, 0x55); CHECK_EQ(PORTC, 0xAA);
#endif
  printf("glue (%s): %d checks, %d failures\n", AUDIO_ENABLED ? "enabled" : "disabled", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
