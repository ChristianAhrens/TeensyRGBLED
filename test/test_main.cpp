#include <stdio.h>
#include "test_helpers.h"

int g_failures = 0;
int g_checks = 0;

int main()
{
  test_button();
  test_pot();
  test_color();
  test_app();
  test_audio();
  test_night();
  test_studio();
  test_dice();
  test_safe();
  test_synth();
  test_rhythm();
  test_pottest();
  printf("%d checks, %d failures\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
