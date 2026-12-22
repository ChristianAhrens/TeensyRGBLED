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
| LED 1 blue | 15 | PWM (resoldered from pin 9, set `LED1_BLUE_PIN` in `pins.h`) |
| LED 2 red | 10 | PWM |
| LED 2 green | 12 | PWM |
| LED 2 blue | 14 | PWM |
| Button | 6 | `INPUT_PULLUP`, switches to GND, interrupt on CHANGE |
| Potentiometer wiper | 21 (`A0`) | ADC, with 100 nF to GND on the wiper |
| Speaker | 9 | Timer 3 audio engine, through 2 x 240 ohm in parallel and 20 uF |

**Not documented anywhere yet and to be verified by looking into the box:**

- LED type (common anode or common cathode). The firmware drives the pins as if a higher value means brighter, which suggests common cathode or active-high wiring.
- Resistor values per channel.

Please measure or photograph these and fill them in.

## Planned hardware changes (decided)

| Change | Detail |
|--------|--------|
| **Move LED 1 blue from pin 9 to pin 15** | Resolder one wire. Pin 15 is on Timer 1 and `tone()` uses Timer 3, so sound no longer disturbs the LEDs. Update `g_ledPin1B` in the sketch at the same time. |
| **Add potentiometer** | **Linear** taper, wiper to pin 21 (`A0`), outer legs to Vcc and GND. **No capacitor on the wiper** (the owner's box reads best without it). See [Potentiometer](#potentiometer-decided). |
| **Add speaker** | 8 ohm micro speaker (0.7 inch, about 18 mm) on **pin 9** (OC3A, freed by moving LED 1 blue), driven by a custom Timer 3 PWM audio engine rather than `tone()`. **Direct drive** with a series resistor and a DC-blocking capacitor, no driver stage. See [Speaker circuit](#speaker-circuit-decided-direct-drive) and [design.md](design.md). |

The battery supply is considered finished: it supplies fixed power and needs no further work.

**Status (owner's report):** the rewiring is done: LED 1 blue is on pin 15, the pot and the speaker circuit are connected, and the firmware has been uploaded. Before `LED1_BLUE_PIN` was changed from 9 to 15 in `pins.h`, the firmware still drove the blue channel on pin 9, so the speaker made a sweeping sound as the pot changed the colour and the blue LED stayed dark. The default is now 15. On a box that still has blue on pin 9, set it back to 9 and the audio engine stays off.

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

Not verified: the per-pin current limit of the ATmega32U4 (20 mA is the usual figure; check the datasheet) and the real battery voltage in the box (the pack is 3 x 1.5 V, see [Power](#power-and-programming)). Both matter for the speaker circuit and for the pot (see the roadmap).

## Speaker circuit (decided: direct drive)

Decision: drive the 8 ohm micro speaker directly from pin 9, with only passive parts, to keep the battery drain minimal and the box simple. No transistor and no amplifier module.

```
pin 9 --[ R ]--(+)||(-)-- speaker -- GND
               C
```

- **Built so far (owner):** R is **two 240 ohm resistors in parallel**, which is 120 ohm, and C is a **20 uF** electrolytic. Their effect is calculated below and not measured; compare against a 100 uF on the breadboard first.
- **R:** about 120 ohm, to be tuned on a breadboard. It limits the pin current. Anything from about 100 to 150 ohm is the range to try.
- **C:** a DC-blocking electrolytic, about 100 to 220 uF, **positive side toward the resistor and the pin**. Without it, the PWM's average level (about 2.5 V at 50 % duty) would push a constant DC current through the voice coil, wasting battery and heating it.
- **How small can C be?** The capacitor and the series resistance form a high-pass filter with a corner at 1 / (2 pi x (R + 8 ohm) x C), which is the point where the speaker gets half the power. With R = 120 ohm: 2.2 uF about 565 Hz, 6 uF about 210 Hz, 10 uF about 125 Hz, **20 uF about 62 Hz**, 100 uF about 12 Hz. The speaker has little output below a few hundred hertz anyway and the lowest firmware sounds are the kick (600 down to 250 Hz) and the Safe cracker's "nope" buzz (150 to 110 Hz), so about 10 uF and up should be fine, but this is a calculation, not a measurement. A very large capacitor (for example 2200 uF) is **wrong**: the soft start and discharge phases are timed for 100 to 220 uF, and 2200 uF through 128 ohm would take about a second to settle.
- **Without a capacitor:** do not. The pin would deliver about 39 mA peaks with 120 ohm, at the datasheet's absolute maximum of 40 mA per pin, and a constant DC current would flow through the voice coil whenever the carrier runs. With 240 ohm alone and no capacitor the peak is about 20 mA, which is acceptable only for a short bench test.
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

## Potentiometer (decided)

**Taper: linear.** Both programs assume the knob position maps evenly onto its value (five equal zones for the chords and the patterns, and a Night light brightness that follows the knob). A logarithmic (audio) taper puts the wiper at only about 10 to 20 % of the voltage at mid-rotation, so half the travel would be squeezed into a small part of the range. A linear pot is marked **B** (for example B250K), an audio taper **A**. If the marking is worn off, measure with a multimeter at mid-rotation: a linear pot reads about half the total on each side.

**Value: 250 kOhm linear** is the one on hand and good enough. It is above the usual advice, which is the main thing to watch:

- The ATmega32U4 datasheet (ADC section, Analog Input Circuitry) says the ADC is optimised for sources of about **10 kOhm or less**. The wiper of a 250 kOhm pot is up to about 62 kOhm at mid-rotation (a quarter of the total), so readings may be noisier or slower than with a 10 kOhm pot. This is a risk to measure, not a known problem, since only one channel is used.
- **Measured on the owner's box: the 250 kOhm linear pot reads cleanly without a capacitor, and with a 100 nF capacitor from the wiper to GND the reading was worse** (a slow, exponential approach towards the top of the range, fast and linear going down). A 100 nF capacitor with a 62 kOhm source should settle in about 6 ms, so the capacitor or its connection was faulty, or a different part was soldered in; the cause was not found. The capacitor is therefore left out. If the reading is ever noisy, try another 100 nF ceramic (marked `104`, see below) or 10 nF (`103`) before touching the software.
- The standing current through the pot is about 20 microamps at 5 V, which is negligible.
- A 10 kOhm to 50 kOhm linear pot would be better still, if one turns up. The 500 kOhm and 250 kOhm logarithmic ones on hand are not suitable.

**Wiring:** outer legs to the Teensy's Vcc and GND, wiper to **pin 21**. If clockwise turns the value down, swap the two outer legs. The ADC reference is the supply rail, so a pot wired between that same rail and GND reads the same fraction of full scale whatever the battery voltage. Not verified: that the Teensy 2.0 ties AVCC to Vcc on the board (the schematic from PJRC would show it).

**Checks after soldering** use the **pot test mode** (no sound needed):

1. In `Teensy_RGB_LED/Config.h`, remove the `//` in front of `#define POT_TEST`. In the Arduino IDE set **USB Type: Serial** and upload with the power switch **off** (USB powers the box).
2. **Without a computer:** the six LED channels (LED 1 red, green, blue, then LED 2 red, green, blue) form a bar graph. With the knob at one end all are dark, and turning to the other end lights them one after the other until all six are on.
3. **With the Serial Monitor:** after the upload, pick the Teensy's serial port under Tools > Port (it may appear only now), open the Serial Monitor at **115200** baud. Five times a second it prints `raw 512  min 510  max 514`: the current reading and the smallest and largest reading of the last 200 ms.
4. **What to look for:**
   - **Hand off the knob:** `min` and `max` within about 4 counts of each other. A value that wanders or jumps by tens or hundreds is a floating input, which means a loose joint, the wrong pad (F1 sits next to F0) or an outer lug not connected.
   - **Turning slowly end to end:** `raw` rises or falls smoothly from about 0 to about 1023, without jumps or dropouts. A jump means a bad contact in the pot or a joint.
   - **Stuck at 0 or 1023 whatever the knob does:** the wiper is not connected, or an outer lug is missing.
   - **Does touching the wires change it?** That is a floating input again.
5. If the reading flickers by more than about 4 counts at rest but is otherwise sane, shorten the wires, try a different 100 nF capacitor from the wiper to GND, and only then raise `kPotMoveThreshold` (now 8) and `kPotHysteresis` (now 16) in `Config.h`.
6. This mode switches the audio engine off. Repeat the check once with the normal firmware and a sound playing, because the audio interrupt and the PWM carrier can add noise to the reading.
7. Put the `//` back in front of `#define POT_TEST` before flashing the normal firmware.

The mode is host-tested for its bar graph and statistics only. The serial output and the ADC read are not exercised without the board, and the `.ino` was only syntax-checked against a stub `Serial`.

## Reading capacitor markings

Small capacitors are marked in a few standard ways. Work out which kind you have first.

| Look | Kind | How to read it |
|------|------|----------------|
| Yellow, orange or brown **drop** with two legs, no polarity mark | Ceramic (dipped multilayer) | A **three-digit code**, below |
| **Blue** drop, or a flat disc, small | Ceramic disc | The same three-digit code |
| Drop in yellow, orange or black with a **+ sign** and a value like `4.7  35V` | Tantalum | The value is printed in microfarads. **Polarised**, and does not like reversed voltage |
| **Metal can**, one leg marked by a stripe or a short leg | Aluminium electrolytic | The value is printed, for example `220 uF 16V`. The stripe marks the **negative** leg. Polarised |
| Small rectangular box in green, red or yellow | Film | Often a three-digit code or `0.1` / `100n` |

**Three-digit code** (picofarads): the first two digits, then that many zeros. Reading it:

| Marking | Value |
|---------|-------|
| `101` | 100 pF |
| `103` | 10 nF (0.01 uF) |
| `104` | **100 nF (0.1 uF)**, the one wanted for the pot |
| `224` | 220 nF |
| `473` | 47 nF |
| `474` | 470 nF |
| `105` | 1 uF |

Examples: `104` is 10 followed by four zeros, which is 100,000 pF = 100 nF. A full marking such as `104K X7R 50` reads: 100 nF, tolerance 10 % (`K`), dielectric type X7R (stable with temperature, a good choice), rated 50 V. The owner's blue ceramic carries exactly this marking and is the pot capacitor. A **letter after the code** is the tolerance (`J` 5 %, `K` 10 %, `M` 20 %) and a **number with V** is the voltage rating. Other ways to write the same value: `0.1` or `.1` (microfarads), `100n` or `n10` (nanofarads), `1u0` (microfarads, the letter takes the place of the decimal point).

**For this project:**

- **Pot capacitor:** not fitted (see [Potentiometer](#potentiometer-decided)). If one is tried: a ceramic `104` (100 nF), 10 V or more, polarity irrelevant.
- **Speaker capacitor:** a **polarised electrolytic**, 100 to 220 uF, 10 V or more, with the **+ side toward the resistor and pin 9**. On a can, the stripe is the negative leg and goes to the speaker side. Avoid a tantalum here.
- If a capacitor has no readable marking, a multimeter with a capacitance range (marked `F` or `-|(-`) will measure it, with the capacitor out of the circuit and, for electrolytics, discharged first.

## Power and programming

- **Battery pack:** 3 x 1.5 V cells in series, so about 4.5 V nominal and about 4.8 V when fresh (the owner's description, not measured). Measure it with a multimeter at the Teensy's Vcc pin, with and without the box running.
- **Voltage limits (PJRC, from the Atmel datasheet's worst cases):** 4.5 to 5.5 V for 16 MHz, 3.4 to 4.5 V for 8 MHz, and more than 6 V or reversed polarity can damage the board. The pack is therefore at the **lower edge** of the 16 MHz range when fresh and **below it** as the cells drain. The chip often keeps running a little below that, but it is not guaranteed, so expect odd behaviour late in the life of a set of batteries. The speaker estimates in this document assume 5 V, so with about 4.5 V the swing is about 2.25 V and the sound is a little quieter.
- **USB and batteries are never connected at the same time.** PJRC's page on [external power](https://www.pjrc.com/teensy/external_power.html) says the USB power "should be separated from the external power", by cutting the "5V" pads or by diodes, and the box has neither. The page does not describe the failure; the likely one is USB pushing current into the non-rechargeable cells. **Routine: switch off, plug in USB, upload; unplug USB, then switch on.** With the switch off, USB powers the whole box, including the LEDs, pot and speaker circuit.
- **If batteries and USB ever need to be connected together** (for example to measure battery current while watching serial output): cut the "5V" pads apart and fit a 1N5817 diode between them (stripe toward the centre pad), and put another 1N5817 in the battery lead with the stripe (cathode) toward the Teensy's Vcc pin. That is PJRC's option #3, and it costs about 0.3 V per diode, which is a lot with a 4.5 V pack. Not planned.
- **Programming:** Arduino IDE with the board set to Teensy 2.0, USB Type Serial, 16 MHz. A sketch that does not use USB serial cannot be rebooted automatically, so press the small program button on the Teensy when the Teensy Loader asks. It must be reachable through the case.
- **Measure before trusting** this section: the Vcc under load, and what the voltage does as the batteries age.

## Safety notes

- Check polarity before connecting the batteries. PJRC warns that reversed polarity can damage the board.
- Never connect the batteries and USB at the same time, see [Power and programming](#power-and-programming).
- The case is metal. Make sure no bare wire can touch it.

## LED colour balance

On the owner's box the green and blue LED dies look much brighter than red (the LED resistor values are unknown). Every program therefore scales green to `kLedGreenPct` (30 %, first guess) and blue to `kLedBluePct` (35 %; for the Night light's near-white colours, 100 % and 60 % for blue were too blue) in `Config.h`, through `ledColour()` and `ledBalance()` in `Color.cpp`. Tune these by eye. A side effect is that saturated greens and blues are dimmer than saturated reds.
