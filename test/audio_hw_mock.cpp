// Mock of the audiohw_* functions: records every call so tests can check the sequence.
#include "AudioDriver.h"
#include "test_helpers.h"

HwLog g_hw;

static void log(int op, int arg)
{
  if (g_hw.len < 4096) {
    g_hw.op[g_hw.len] = op;
    g_hw.arg[g_hw.len] = arg;
    g_hw.len++;
  }
}

void hwReset() { g_hw.len = 0; g_hw.attached = 0; }

void audiohw_attach(AudioCore *core) { g_hw.attached = core; log(HW_ATTACH, 0); }
void audiohw_off() { log(HW_OFF, 0); }
void audiohw_low() { log(HW_LOW, 0); }
void audiohw_fixed(uint16_t duty) { log(HW_FIXED, duty); }
void audiohw_sample() { log(HW_SAMPLE, 0); }

int hwCount(int op)
{
  int n = 0;
  for (int i = 0; i < g_hw.len; i++) if (g_hw.op[i] == op) n++;
  return n;
}
