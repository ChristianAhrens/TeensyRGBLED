// Arduino/Teensy implementation of Hal.h. Compiles to nothing on the host.
#ifdef ARDUINO

#include <Arduino.h>
#include "Hal.h"
#include "pins.h"

void hal_init()
{
  pinMode(kButtonPin, INPUT_PULLUP);
  for (uint8_t i = 0; i < kChannelCount; i++) {
    pinMode(kChannelPins[i], OUTPUT);
    analogWrite(kChannelPins[i], 0);
  }
}

unsigned long hal_millis()
{
  return millis();
}

bool hal_button_down()
{
  return digitalRead(kButtonPin) == LOW;
}

uint16_t hal_pot_read()
{
  return (uint16_t)analogRead(A0);
}

void hal_pwm_write(uint8_t channel, uint8_t value)
{
  analogWrite(kChannelPins[channel], value);
}

#endif  // ARDUINO
