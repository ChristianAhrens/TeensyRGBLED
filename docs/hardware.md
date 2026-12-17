# Hardware

## Overview

- **MCU board:** Teensy 2.0 (ATmega32U4, 16 MHz, 5 V logic).
- **Outputs:** 2 RGB LEDs, 3 PWM channels each.
- **Input:** 1 pushbutton.
- **Power:** battery pack, with a switch that disconnects the Teensy from the batteries.
- **Case:** metal.

## Pin assignment (as used by the firmware)

Pin numbers are Arduino/Teensy 2.0 pin numbers.

| Function | Pin | Notes |
|----------|-----|-------|
| LED 1 red | 4 | `analogWrite` (PWM) |
| LED 1 green | 5 | PWM |
| LED 1 blue | 9 | PWM |
| LED 2 red | 10 | PWM |
| LED 2 green | 12 | PWM |
| LED 2 blue | 14 | PWM |
| Button | 6 | `INPUT_PULLUP`, switches to GND, interrupt on CHANGE |

**Not documented anywhere yet and to be verified by looking into the box:**

- LED type (common anode or common cathode). The firmware drives the pins as if a higher value means brighter, which suggests common cathode or active-high wiring.
- Resistor values per channel.

Please measure or photograph these and fill them in.

## Planned hardware changes (decided)

| Change | Detail |
|--------|--------|
| **Move LED 1 blue from pin 9 to pin 15** | Resolder one wire. Pin 15 is on Timer 1 and `tone()` uses Timer 3, so sound no longer disturbs the LEDs. Update `g_ledPin1B` in the sketch at the same time. |
| **Add potentiometer** | Wiper to pin 21 (`A0`), outer legs to Vcc and GND. |
| **Add speaker** | On **pin 9** (OC3A, freed by moving LED 1 blue), driven by a custom Timer 3 PWM audio engine rather than `tone()`. Needs a series resistor/capacitor or transistor driver. See [design.md](design.md). |

The battery supply is considered finished: it supplies fixed power and needs no further work.

Until the rewiring is done, the pin table above (LED 1 blue on pin 9) is the real state of the box.

## Teensy 2.0 pin map (verified)

Sources: PJRC pin cards for Teensy 2.0, [C language](https://www.pjrc.com/teensy/card2a_rev5_web.pdf) and [Arduino](https://www.pjrc.com/teensy/card2b_rev5_web.pdf), and the [PJRC PWM page](https://www.pjrc.com/teensy/td_pulse.html).

| Pin | AVR | Analog | PWM (timer) | Used by this project |
|-----|-----|--------|-------------|----------------------|
| 0 | PB0 | | | free |
| 1 | PB1 | | | free |
| 2 | PB2 | | | free |
| 3 | PB3 | | | free |
| 4 | PB7 | | T1 | **LED 1 R** |
| 5 | PD0 | | T0 | **LED 1 G** |
| 6 | PD1 | | | **Button** |
| 7 | PD2 | | | free |
| 8 | PD3 | | | free |
| 9 | PC6 | | T3 | **LED 1 B** |
| 10 | PC7 | | T4 | **LED 2 R** |
| 11 | PD6 | A10 (ADC9) | | free, but the on-board LED is here |
| 12 | PD7 | A9 (ADC10) | T4 | **LED 2 G** |
| 13 | PB4 | A8 (ADC11) | | free |
| 14 | PB5 | A7 (ADC12) | T1 | **LED 2 B** |
| 15 | PB6 | A6 (ADC13) | T1 | free (the only free PWM pin) |
| 16 | PF7 | A5 (ADC7) | | free |
| 17 | PF6 | A4 (ADC6) | | free |
| 18 | PF5 | A3 (ADC5) | | free |
| 19 | PF4 | A2 (ADC4) | | free |
| 20 | PF1 | A1 (ADC1) | | free |
| 21 | PF0 | A0 (ADC0) | | free |
| 22 | PD4 | ADC8 | | free |
| 23 | PD5 | | | free |
| 24 | PE6 | | | free |

PWM timers: T0 = pin 5, T1 = pins 4, 14, 15, T3 = pin 9, T4 = pins 10, 12. Pins on one timer share a PWM frequency.

## Extension feasibility (potentiometer and speaker)

**Yes, the remaining I/O is enough.**

- **Potentiometer:** pins 16–21 (`A5`–`A0`) are free ADC pins. Several more (13, 15, 22) are free too. Use one of 16–21, since they are on the port F side and have no other function in this design.
- **Speaker:** any free digital pin works for `tone()`. **But there is one conflict:** the Teensyduino core's `tone()` implementation on the ATmega32U4 uses **Timer 3** (`Tone.cpp`, [source](https://github.com/PaulStoffregen/cores/blob/master/teensy/Tone.cpp)). Pin 9 (LED 1 blue) is on Timer 3. While a tone plays, `tone()` resets Timer 3's control registers, which switches off PWM on pin 9. LED 1 blue will not work during sound.

Options for the conflict (**the owner chose option 1**, see [roadmap](roadmap.md)):

1. Move the LED 1 blue wire from pin 9 to pin 15 (Timer 1, free PWM pin) and change one constant in the sketch. `tone()` then no longer touches any LED.
2. Leave the wiring and accept that LED 1 blue goes dark during sounds.
3. Avoid `tone()` and generate sound some other way, such as toggling a pin from the main loop. This costs timing accuracy and fights with the animations.

Not verified: the per-pin current limit of the ATmega32U4 (20 mA is the usual figure; check the datasheet) and the battery voltage in the box. Both matter for the speaker circuit and for the pot (see the roadmap).

## Safety notes

- Check polarity before connecting the batteries.
- Don't power the board from the batteries and USB at the same time unless you know that the Teensy 2.0 has the VUSB/VIN isolation you expect. Check the board pads.
- The case is metal. Make sure no bare wire can touch it.
