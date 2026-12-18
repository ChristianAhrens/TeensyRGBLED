// Compatibility layer so that logic modules compile on the AVR and on the host.
#ifndef COMPAT_H
#define COMPAT_H

#include <stdint.h>

#ifdef ARDUINO
#include <avr/pgmspace.h>
#else
#define PROGMEM
#define pgm_read_byte(addr) (*(const uint8_t *)(addr))
#define pgm_read_word(addr) (*(const uint16_t *)(addr))
#endif

#endif
