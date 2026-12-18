// Minimal test framework and the mock hardware state.
#ifndef TEST_HELPERS_H
#define TEST_HELPERS_H

#include <stdio.h>
#include <stdint.h>

extern int g_failures;
extern int g_checks;

#define CHECK(cond)                                                       \
  do {                                                                    \
    g_checks++;                                                           \
    if (!(cond)) {                                                        \
      g_failures++;                                                       \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);              \
    }                                                                     \
  } while (0)

#define CHECK_EQ(a, b)                                                    \
  do {                                                                    \
    long _a = (long)(a), _b = (long)(b);                                  \
    g_checks++;                                                           \
    if (_a != _b) {                                                       \
      g_failures++;                                                       \
      printf("FAIL %s:%d: %s == %s (%ld vs %ld)\n", __FILE__, __LINE__,   \
             #a, #b, _a, _b);                                             \
    }                                                                     \
  } while (0)

// Mock hardware, see hal_mock.cpp.
struct MockHal {
  unsigned long millis;
  bool button;
  uint16_t pot;
  uint8_t pwm[6];
  int pwmWrites;
};
extern MockHal g_hal;
void mockReset();

void test_button();
void test_pot();
void test_color();
void test_app();
void test_audio();

#endif
