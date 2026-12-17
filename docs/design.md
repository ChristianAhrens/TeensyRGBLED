# Design: program-selection concept (draft)

Status: concept from the owner, programs not yet defined. Nothing here is implemented.

## Idea

The box gets a **potentiometer** and a **speaker**. The button's long press becomes the global way into a **program-selection mode**. Each of up to **six programs** can use the LEDs, speaker, pot and button in its own way.

## Interaction model

| Situation | Input | Result |
|-----------|-------|--------|
| In any program | **Long press** | Enter program-selection mode. Reserved globally. Programs may not use it. |
| In any program | Short press, pot | Free for the program to use |
| Selection mode | Turn pot | Cycle through the six programs |
| Selection mode | **Short or long press** | Select the highlighted program and start it |

### Selection feedback

- The six LED colour channels (2 LEDs x R, G, B) stand for the six programs, one channel each. The channel of the program under the pot flashes.
- Each program also has a **distinct, pleasant sound** (variations of beeps, sweeps, ticks and so on), played when the pot moves onto it, so it can be told apart by ear.

Proposed mapping, to be confirmed:

| Program | LED channel | Pin (after rewiring) |
|---------|-------------|----------------------|
| 1 | LED 1 red | 4 |
| 2 | LED 1 green | 5 |
| 3 | LED 1 blue | 15 |
| 4 | LED 2 red | 10 |
| 5 | LED 2 green | 12 |
| 6 | LED 2 blue | 14 |

## Hardware used

LED 1 blue moves from pin 9 to pin 15, which frees Timer 3 for `tone()`. Pot on pin 21 (`A0`). Speaker on a free digital pin. See [hardware.md](hardware.md).

## Firmware architecture implications

These follow from the concept and from [firmware.md](firmware.md). They are proposals.

1. **No blocking `delay()`.** Every program must be a non-blocking state machine that is called from `loop()` with the current time, so that the button, pot and sound are always serviced. The current shows are all blocking and must be rewritten.
2. **Button handling in the main loop.** Debounce and detect short and long press in software with `unsigned long` timestamps, not in the ISR. The 3 s hold in the current code is the starting point for the long-press threshold, which is still to be chosen.
3. **Swallow the release.** After a long press has entered selection mode, its button release must not count as "select".
4. **Pot reading.** Smooth the ADC value and apply hysteresis at the six zone boundaries so the selection doesn't flutter between neighbours.
5. **One sound voice.** `tone()` plays one tone at a time on the AVR. Sounds are sequences of (frequency, duration) steps, played by a small non-blocking player. Selecting a new program stops the previous sound.
6. **Program interface.** For example a `Program` struct with `enter()`, `update(now)` and `leave()` function pointers, and a table of six. Keep RAM small (2.5 KB total).
7. **Existing behaviour.** Party mode currently uses the long press. That conflicts with the reserved long press, so party mode and the current shows must be dropped or turned into programs (open decision in the [roadmap](roadmap.md)).

## Open questions

- What does each of the six programs do?
- Long-press threshold, and whether a sound or flash confirms entering selection mode.
- Does the box start in a default program or in selection mode after power-up?
- Is there an idle behaviour (the old 10 s attention blinker) in any program?
