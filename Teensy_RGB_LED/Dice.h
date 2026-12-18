// Program 5: Dice. A die with 2 to 6 sides shown as a roulette over the six
// colour channels, see docs/design.md.
#ifndef DICE_H
#define DICE_H

#include "Program.h"

void diceStart(Ctx &c);
void dicePause(Ctx &c);
void diceResume(Ctx &c);
void diceUpdate(Ctx &c);

// Number of hops of a roll that ends on 'winner' (0..sides-1) after starting on
// channel 0: between kDiceBaseHops and kDiceBaseHops + sides - 1. Exposed for tests.
uint8_t diceHops(uint8_t sides, uint8_t winner);
// How long the light stays on hop number 'hop' (0-based) of a roll with 'hops' hops.
unsigned long diceHopMs(uint8_t hop, uint8_t hops);

#endif
