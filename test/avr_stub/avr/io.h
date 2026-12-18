// Host stub of <avr/io.h> for testing Audio_avr.cpp on a computer. The
// registers are plain variables, and the bit positions are the real ones from
// avr-libc's iom32u4.h (and the ATmega32U4 datasheet). Not used by the firmware build.
#ifndef AVR_STUB_IO_H
#define AVR_STUB_IO_H

#include <stdint.h>

extern volatile uint8_t TCCR3A, TCCR3B, TIMSK3, TIFR3, DDRC, PORTC, SREG;
extern volatile uint16_t OCR3A;

#define COM3A1 7
#define WGM31 1
#define WGM32 3
#define CS30 0
#define TOIE3 0
#define TOV3 0

#endif
