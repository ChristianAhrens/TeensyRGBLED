# Building and flashing

## Requirements

- A Teensy 2.0 connected over USB (it uses a mini-USB connector).
- [Arduino IDE](https://www.arduino.cc/en/software) plus [Teensyduino](https://www.pjrc.com/teensy/td_download.html).

> **Version caveat.** Teensy 2.0 is an old board. Support for it depends on the Teensyduino and Arduino IDE versions. The sketch was written against Arduino IDE 1.8.x with Teensyduino of that era. If a current Teensyduino no longer lists "Teensy 2.0", install an older pair. The Arduino IDE 1.8.x line is the safest choice. Verify and update this page when you do.

## Host tests (no board needed)

The pure logic (button, pot, colours, the mode manager) has tests that run on the development machine with any C++11 compiler:

```
make -C test
```

To hear the sounds on the computer, without a board or speaker:

```
make -C tools sounds           # tools/build/sounds/*.wav, plus all.wav
make -C tools sounds-speaker   # the same with a rough imitation of a tiny speaker (no bass)
afplay tools/build/sounds/all.wav
```

Besides the plain sounds (the three switching sounds, kick, snare, hat and tom), it renders the five Synth chords held for 4 s (`synth_chord_C`, `synth_chord_Am`, `synth_chord_F`, `synth_chord_G`, `synth_chord_Em`), the progression in the order of the pot (`synth_progression`) and in a jumpy order (`synth_progression_jumps`), and the five Drums patterns for two loops (`drums_house`, `drums_rock`, `drums_breakbeat`, `drums_slow`, `drums_tribal`). They use the same chords and patterns as the firmware, with its voice gains. To list the names, or to render only some, run the tool directly:

```
./tools/build/render_sounds --list
./tools/build/render_sounds --out tools/build/sounds synth_progression drums_rock
```

A file that would clip at the preview gain is scaled down, and the tool says so.

The sounds are untuned starting values, and the preview does not model the real speaker.

`make -C test` also compiles the real AVR glue (`Audio_avr.cpp`) against fake registers on the computer, once with the audio enabled and once disabled. That checks the register values and the interrupt logic, but it is **not** a real AVR compile.

The tests do **not** compile the Arduino-specific code (`Hal_arduino.cpp`, the sketch file), so a green test run does not prove that the sketch builds in the Arduino IDE.

## Arduino IDE

1. Open `Teensy_RGB_LED/Teensy_RGB_LED.ino`. The sketch **must** stay in a folder with the same name. The IDE builds all files in that folder.
2. **Tools → Board → Teensy 2.0**
3. **Tools → USB Type → Serial** (any type works for the current firmware)
4. **Tools → CPU Speed → 16 MHz**
5. Click **Upload**. When the Teensy Loader window appears, press the small button on the Teensy board.
6. Power the device from the battery pack and check the start-up animation.

## Command line (arduino-cli)

Teensyduino's AVR core isn't distributed through the standard board index, so the command line is most reliably done with the Arduino IDE's bundled tooling or Teensyduino's own `teensy_post_compile`. A tested `arduino-cli` recipe is still open; see the [roadmap](roadmap.md).

## Power

- The power switch cuts the Teensy from the batteries. USB can still power it for programming.
- Remove the batteries or switch off before reflashing if you are unsure whether both supplies are connected to the board at the same time. Check [hardware.md](hardware.md) first.

## Troubleshooting

| Symptom | Likely cause |
|---------|--------------|
| "Teensy 2.0" missing from the Boards menu | Teensyduino not installed, or incompatible with this IDE version |
| Upload hangs on "Waiting for Teensy" | You must press the button on the Teensy board |
| `Teensy_RGB_LED.ino` is in the wrong folder | Folder and sketch names must match |
| LEDs don't light at all | Check the power switch, battery level and the resistors on each channel |
| Wrong colours | R/G/B pins swapped on that LED; compare with the pinout in [hardware.md](hardware.md) |
| Button seems to do nothing | A running show blocks input until it finishes (up to about 10 s) |
