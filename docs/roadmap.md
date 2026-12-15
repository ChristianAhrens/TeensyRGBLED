# Roadmap

## Next: hardware extension

Details about intent will follow from the owner. Questions to settle first:

### Potentiometer (analogue input)

- [ ] Confirm which ADC-capable pin of the Teensy 2.0 is free and reachable inside the case (candidates: pins 16–21, see [hardware.md](hardware.md)).
- [ ] Wire a pot as a voltage divider: ends to 3.3/5 V and GND, wiper to the ADC pin. Keep ADC reference in mind (`analogReference`).
- [ ] Decide what it controls: brightness, animation speed, hue, or volume.
- [ ] Add smoothing/hysteresis so ADC noise doesn't flicker the LEDs.

### Speaker (sound)

- [ ] Choose a speaker pin without a timer conflict with the six LED PWM pins (see the timer note in [hardware.md](hardware.md)).
- [ ] Decide on a driver: series resistor, transistor, or a small amplifier module.
- [ ] Decide on sound design: simple `tone()` beeps tied to each light mode, or a melody player.

### Firmware prerequisites

- [ ] Make animations non-blocking (see [firmware.md](firmware.md)), so the ADC and speaker can run alongside the shows.
- [ ] Fix the `int`/`millis()` quirks.

## Later

- [ ] Command-line build recipe that has actually been tested (`arduino-cli`, or `make` with Teensyduino).
- [ ] CI that compiles the sketch.
- [ ] Photos and a wiring diagram in `docs/`.
- [ ] Wiring schematic (KiCad or a hand sketch).
