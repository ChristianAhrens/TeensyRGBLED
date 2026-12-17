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
| **Add speaker** | 8 ohm micro speaker (0.7 inch, about 18 mm) on **pin 9** (OC3A, freed by moving LED 1 blue), driven by a custom Timer 3 PWM audio engine rather than `tone()`. **Direct drive** with a series resistor and a DC-blocking capacitor, no driver stage. See [Speaker circuit](#speaker-circuit-decided-direct-drive) and [design.md](design.md). |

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

## Speaker circuit (decided: direct drive)

Decision: drive the 8 ohm micro speaker directly from pin 9, with only passive parts, to keep the battery drain minimal and the box simple. No transistor and no amplifier module.

```
pin 9 --[ R ]--(+)||(-)-- speaker -- GND
               C
```

- **R:** about 120 ohm, to be tuned on a breadboard. It limits the pin current. Anything from about 100 to 150 ohm is the range to try.
- **C:** a DC-blocking electrolytic, about 100 to 220 uF, **positive side toward the resistor and the pin**. Without it, the PWM's average level (about 2.5 V at 50 % duty) would push a constant DC current through the voice coil, wasting battery and heating it.
- **Optional:** a small 100 nF ceramic across the speaker is not needed for sound and is left out until a test shows a need.

**Estimates** (my calculation, not measured):

| R | Peak pin current | Speaker power, full-scale square | Speaker power, full-scale sine |
|---|------------------|----------------------------------|--------------------------------|
| 100 ohm | about 23 mA | about 4.3 mW | about 2.1 mW |
| 120 ohm | about 19.5 mA | about 3.1 mW | about 1.5 mW |
| 150 ohm | about 16 mA | about 2.0 mW | about 1.0 mW |
| 220 ohm | about 11 mA | about 1.0 mW | about 0.5 mW |

These assume 5 V, a 2.5 V swing around the mean, the 8 ohm speaker resistance only, and the DC-blocking capacitor. They use a design ceiling of about 20 mA per pin. The ATmega32U4 datasheet (Atmel-7766I, as hosted by SparkFun) gives 40 mA per I/O pin and 200 mA for VCC and GND as **absolute maximums**. The 20 mA is the test condition mentioned for sourcing at 5 V, which I took from a search summary and have not checked in the datasheet text.

**What to expect:**

- A few milliwatts is **quiet**, which matches the goal (low battery drain, gentle for a toddler). It is not loud. How audible it is depends on the speaker's sensitivity, which I don't know for the actual part. Check its datasheet, and **test on a breadboard before cutting into the case**.
- A 0.7 inch speaker has little output below a few hundred hertz. The exact range depends on the part (check its resonance frequency and range). The sound design therefore avoids low pitches, see [design.md](design.md).
- Power draw: the speaker current is at most the ~20 mA pin current while sounding. **Correction:** it is *not* zero in silence while the PWM carrier runs. A 31.25 kHz square wave of about +/-2.5 V across the resistor and speaker draws an estimated **7 to 10 mA on average** (my calculation, not measured). The firmware therefore switches the output off (pin 9 high-impedance) whenever nothing plays, see [audio-engine.md](audio-engine.md). Measure the real current on the breadboard.
- The ADC reference is the supply rail. A pin current of up to 20 mA is a small load, so the pot reading should be little disturbed. Average the readings anyway.
- **Pops:** the capacitor charges and discharges when sound starts and stops. Ramp the duty cycle smoothly from and to 50 % at the start and end of each sound. When the output is idle for a long time (Night light), set pin 9 to an input (high impedance), so no current flows.
- **Upgrade path, only if it is too quiet:** a single NPN transistor stage or a small amplifier module. Not planned.
- The case is metal, so the speaker needs a hole or a grille in front of it, or the sound is muffled. Where it goes is still open.

## Safety notes

- Check polarity before connecting the batteries.
- Don't power the board from the batteries and USB at the same time unless you know that the Teensy 2.0 has the VUSB/VIN isolation you expect. Check the board pads.
- The case is metal. Make sure no bare wire can touch it.
