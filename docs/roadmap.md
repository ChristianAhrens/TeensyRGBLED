# Roadmap

## Next: hardware extension (potentiometer and speaker)

**Feasibility: yes.** See the verified pin map in [hardware.md](hardware.md). `tone()` uses Timer 3, which also drives LED 1 blue on pin 9. This is resolved by moving that LED channel to pin 15.

### Proposed pin choice

| Part | Pin | Reason |
|------|-----|--------|
| Potentiometer wiper | 21 (`A0`, PF0) | Free ADC pin on the port F side. Any of 16–21 would do. |
| Speaker | 9 (PC6, OC3A) | Freed by moving LED 1 blue away. Timer 3 audio engine, decided in [design.md](design.md). |
| LED 1 blue (decided) | 15 (PB6, Timer 1) | The only free PWM pin, and `tone()` does not use Timer 1. |

### Wiring (to be confirmed by the owner)

- **Pot:** outer legs to Vcc and GND, wiper to pin 21. Use the same Vcc rail as the Teensy so the reading is ratiometric. A 10 kΩ linear pot is a good default (my suggestion, not a verified requirement).
- **Speaker (decided):** pin 9, series resistor (about 120 ohm), DC-blocking capacitor (100 to 220 uF), 8 ohm micro speaker, GND. Details and estimates in [hardware.md](hardware.md).

### Firmware impact

- All animations use blocking `delay()`. A sound that plays while an animation runs, and a pot that is read during one, both need non-blocking animations. `tone()` itself is interrupt-driven and returns immediately, so simple beeps can start before an animation. Sound shaped to follow the animation, and a pot that changes brightness live, need the rewrite.
- Read the pot in `loop()` with some smoothing (for example a running average) and a small dead band so ADC noise doesn't flicker the LEDs.
- Fix the `int`/`millis()` quirks while touching the timing code.

### Decisions made

- [x] **LED 1 blue conflict:** option 1. Resolder LED 1 blue from pin 9 to pin 15.
- [x] **Battery:** finished, fixed supply, no work needed.
- [x] **Pot and sound:** pot, LEDs, speaker and button are used per program. The concept is in [design.md](design.md). The six programs themselves are still to be defined.

### Open decisions for the owner

- [x] Define the six programs: all six are specified in [design.md](design.md). Values like timings and tick rates are still to be tuned on the box.
- [x] Existing light shows, party mode and idle blinker: dropped. Details in [design.md](design.md).
- [x] Speaker pin: 9 (Timer 3 audio engine instead of `tone()`).
- [x] Speaker: 8 ohm micro 0.7 inch, driven directly from pin 9 via a series resistor and a DC-blocking capacitor (see [hardware.md](hardware.md)).
- [ ] Breadboard test of the speaker circuit (loudness, resistor value, pops) before any soldering.
- [ ] Space in the case, and where the pot knob and speaker can go.

### Work packages

- [ ] Hardware: resolder LED 1 blue to pin 15, add the pot and the speaker.
- [x] **Scope cut to two programs** (Night light and Groove, a long press switches), after the first bring-up, **then split into three** (Night light, Synth, Drums) because the combined Groove sounded rough and was hard to follow. The six-program firmware is the git tag `six-programs`.
- [x] Non-blocking core: scheduler, debounced button with short/long press detection, smoothed pot reading, non-blocking sound player (host-tested).
  The plan is in [architecture.md](architecture.md), partly out of date.
  - [x] Night light (host-tested, not yet run on the box).
  - [x] Synth: three voices hold one of five chords, the pot picks the chord or the loudness (host-tested, not yet run on the box).
  - [x] Drums: five patterns with kick, snare, hat and tom, the pot picks the pattern or the loudness (host-tested, not yet run on the box).
- [x] Sound engine on Timer 3, now with **four voices**, volume, noise and sweeps. Design in [audio-engine.md](audio-engine.md).
  - [x] `AudioCore`, `AudioPower` and the `Audio` facade with host tests.
  - [x] The thin AVR glue (`Audio_avr.cpp`, `AudioDriver`) and a bring-up mode. Run against stub registers on a computer only. The six-program build, with the glue switched off, compiled in the Arduino IDE; the enabled glue has not been confirmed there yet.
  - [x] Host WAV renderer for auditioning sounds, chords and patterns on the Mac (`make -C tools sounds`).
  - [ ] Measure the CPU load of four voices with the bring-up mode (loop passes per second with and without sound). If it is too high: fewer simultaneous voices, or a lower sample rate.
  - [ ] Run the bring-up mode on the breadboard and fill in the checklist in [audio-engine.md](audio-engine.md) (current draw, pops, resistor and capacitor values).
- [ ] Tune the Synth, the Drums and the Night light by ear and eye on the box (chords, patterns, gains, LED colours and balance). Nothing of the Synth and the Drums has been heard on the speaker yet.
- [ ] Decide what to do about loudness (the speaker is quiet): a hole or grille in the case, a lower series resistor, or an amplifier stage.
- [ ] Update `docs/hardware.md` and `CLAUDE.md` pin lists, README usage, and add a manual test checklist.

## Later

- [ ] Command-line build recipe that has actually been tested (`arduino-cli`, or `make` with Teensyduino). Not planned for now, see [architecture.md](architecture.md); host tests cover the pure logic instead.
- [ ] CI that compiles the sketch.
- [ ] Photos and a wiring diagram in `docs/`.
- [ ] Wiring schematic (KiCad or a hand sketch).
