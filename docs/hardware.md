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
- Battery type and voltage, and how it connects to the Teensy (VIN or USB 5 V).

Please measure or photograph these and fill them in.

## Free pins and extension planning

The Teensy 2.0 breaks out 25 I/O pins. The sketch uses 7 of them (4, 5, 6, 9, 10, 12, 14).

**Potentiometer (ADC).** The ATmega32U4 has 12 ADC channels, but a Teensy 2.0 only exposes some of them. Pins 16–21 (port F, `A0`–`A5` in the Teensy core) are the usual candidates. They aren't used by the firmware, so they're likely free. A few other pins also carry ADC channels, but this sketch already uses some of those for LEDs. **Verify against the PJRC pinout card before wiring.** [https://www.pjrc.com/teensy/pinout.html](https://www.pjrc.com/teensy/pinout.html)

**Speaker.** Any free pin can drive a small speaker through `tone()`, but note:

- `tone()` and `analogWrite()` compete for the AVR timers. The six LED PWM pins live on specific timers, so some pin choices for the speaker will break LED PWM or the other way round. Choose the speaker pin by checking which timer it and the LED pins use.
- Drive a speaker through a series resistor (and ideally a transistor or small amplifier module). Don't connect a bare speaker directly to a pin. The ATmega32U4 can source roughly 20 mA per pin.
- Add a DC blocking capacitor if you use a driven speaker without an amplifier.

Details and open questions are tracked in the [roadmap](roadmap.md).

## Safety notes

- Check polarity before connecting the batteries.
- Don't power the board from the batteries and USB at the same time unless you know that the Teensy 2.0 has the VUSB/VIN isolation you expect. Check the board pads.
- The case is metal. Make sure no bare wire can touch it.
