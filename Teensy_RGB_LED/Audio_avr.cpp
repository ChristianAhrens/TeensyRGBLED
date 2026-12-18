// AVR hardware glue for the audio engine: Timer 3, pin 9 and the interrupt.
// Deliberately tiny, and not exercised by the host tests, see docs/audio-engine.md.
//
// Pin 9 is PC6 = OC3A. Timer 3 runs in Fast PWM 9-bit mode (WGM3 = 0110,
// TOP = 0x01FF), non-inverting (COM3A1:0 = 10), no prescaler, so the carrier is
// 16 MHz / 512 = 31.25 kHz. Registers and bits checked in the ATmega32U4
// datasheet (Tables 14-2 and 14-4, TCCR3A/B, TIMSK3, TIFR3).
//
// Uses only avr-libc register names, no Arduino functions.
#ifdef __AVR__

#include <avr/io.h>
#include <avr/interrupt.h>
#include "AudioDriver.h"
#include "pins.h"

#if AUDIO_ENABLED

static const uint8_t kPin9Mask = (1 << 6);   // PC6

static AudioCore *g_core = 0;

static inline void timerStopped()
{
  TIMSK3 &= (uint8_t)~(1 << TOIE3);
  TCCR3B = 0;                                // clock stopped
  TCCR3A = 0;                                // OC3A disconnected
}

static inline void timerRunning()
{
  TCCR3A = (1 << COM3A1) | (1 << WGM31);                 // non-inverting, WGM3 bits 1..0 = 10
  TCCR3B = (1 << WGM32) | (1 << CS30);                   // WGM3 bits 3..2 = 01, no prescaler
}

void audiohw_attach(AudioCore *core)
{
  g_core = core;
}

void audiohw_off()
{
  uint8_t sreg = SREG;
  cli();
  timerStopped();
  PORTC &= (uint8_t)~kPin9Mask;              // no pull-up
  DDRC &= (uint8_t)~kPin9Mask;               // input: high impedance
  SREG = sreg;
}

void audiohw_low()
{
  uint8_t sreg = SREG;
  cli();
  timerStopped();
  PORTC &= (uint8_t)~kPin9Mask;              // low
  DDRC |= kPin9Mask;                         // output
  SREG = sreg;
}

void audiohw_fixed(uint16_t duty)
{
  uint8_t sreg = SREG;
  cli();
  TIMSK3 &= (uint8_t)~(1 << TOIE3);
  OCR3A = duty;
  timerRunning();
  DDRC |= kPin9Mask;
  SREG = sreg;
}

void audiohw_sample()
{
  uint8_t sreg = SREG;
  cli();
  OCR3A = 256;                               // 50 %, silence
  timerRunning();
  DDRC |= kPin9Mask;
  TIFR3 = (1 << TOV3);                       // clear a pending overflow flag (write one)
  TIMSK3 |= (1 << TOIE3);
  SREG = sreg;
}

// The overflow interrupt runs at the carrier rate (31.25 kHz). A new sample is
// rendered on every second call, which gives the 15.625 kHz sample rate. The
// duty value is double-buffered by the hardware and takes effect at TOP.
ISR(TIMER3_OVF_vect)
{
  static uint8_t skip = 0;
  skip ^= 1;
  if (skip) return;
  if (g_core) OCR3A = (uint16_t)(256 + g_core->renderSample());
}

#else  // AUDIO_ENABLED == 0: pin 9 is still an LED, so do not touch Timer 3.

void audiohw_attach(AudioCore *) {}
void audiohw_off() {}
void audiohw_low() {}
void audiohw_fixed(uint16_t) {}
void audiohw_sample() {}

#endif  // AUDIO_ENABLED

#endif  // __AVR__
