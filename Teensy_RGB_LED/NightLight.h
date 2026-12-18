// Program 6: Night light. Silent bedside lamp, see docs/design.md.
#ifndef NIGHT_LIGHT_H
#define NIGHT_LIGHT_H

#include "Program.h"

void nightStart(Ctx &c);
void nightPause(Ctx &c);
void nightResume(Ctx &c);
void nightUpdate(Ctx &c);

// Brightness 0..255 of the lit lamp for a pot value (0..1023): gamma-corrected,
// with a dim floor. Exposed for the tests.
uint8_t nightLevel(uint16_t potValue);

#endif
