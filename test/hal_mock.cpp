#include "Hal.h"
#include "test_helpers.h"

MockHal g_hal;

void mockReset()
{
  g_hal.millis = 0;
  g_hal.button = false;
  g_hal.pot = 0;
  for (int i = 0; i < 6; i++) g_hal.pwm[i] = 0;
  g_hal.pwmWrites = 0;
}

void hal_init() {}
unsigned long hal_millis() { return g_hal.millis; }
bool hal_button_down() { return g_hal.button; }
uint16_t hal_pot_read() { return g_hal.pot; }
void hal_pwm_write(uint8_t channel, uint8_t value)
{
  g_hal.pwm[channel] = value;
  g_hal.pwmWrites++;
}
