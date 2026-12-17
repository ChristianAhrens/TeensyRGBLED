// Thin hardware access layer. The only code that touches Arduino functions.
// Implemented by Hal_arduino.cpp on the box, and by a mock in test/ on the host.
#ifndef HAL_H
#define HAL_H

#include <stdint.h>

void hal_init();
unsigned long hal_millis();
bool hal_button_down();              // true while the button is pressed
uint16_t hal_pot_read();             // 0..1023
void hal_pwm_write(uint8_t channel, uint8_t value);  // channel 0..5, value 0..255

#endif
