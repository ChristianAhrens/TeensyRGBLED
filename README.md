# TeensyRGBLED

![Platform](https://img.shields.io/badge/board-Teensy%202.0-orange)
![MCU](https://img.shields.io/badge/MCU-ATmega32U4-blue)
![Framework](https://img.shields.io/badge/framework-Arduino%20%2F%20Teensyduino-00979D)
![Status](https://img.shields.io/badge/status-under%20construction-yellow)
![License](https://img.shields.io/badge/license-MIT-green)

A sturdy, battery-powered box of light and sound: two RGB LEDs, one button, one knob and a tiny speaker, all driven by a **Teensy 2.0** inside a metal case.

It began in 2017 as a toy for a toddler, but it turned out far too rugged to hand over. Now it is getting a second life as a pocket-sized playground for colours, rhythms and tones.

## What it does

The box has three little programs. **Hold the button for two seconds** to switch to the next one. The LEDs flash and a short sound tells you which one has started. It always wakes up in the Night light.

| # | Program | What you do with it |
|---|---------|---------------------|
| 1 | **Night light** | A calm, silent bedside lamp in moonlight or sunlight colours. The knob sets the brightness, a short press changes the colour, and the light slowly fades itself out after 20 minutes. Green and blue are dimmed (`kLedGreenPct`, `kLedBluePct`) to compensate for the bright green and blue LEDs. |
| 2 | **Synth** | A soft chord that holds on and on. The knob picks one of five chords that flow into each other (C, Am, F, G, Em). A short press switches the knob to the loudness, and another press back. The LEDs show the chord's colour and breathe slowly. |
| 3 | **Drums** | A drum machine that loops one of five patterns (house, rock, breakbeat, slow, tribal). The knob picks the pattern. A short press switches the knob to the loudness, and another press back. The LEDs glow in the pattern's colour and flash with the kick, snare, hi-hat and tom. |

The box was meant to have six programs and a menu, and it did for a while (see the git tag `six-programs`), but it is now deliberately smaller. Nothing is stored when the box is switched off. The details are in the [design document](docs/design.md).

## Status: under construction

There is a single line of development, `master`, and it is a construction site. Here is where things stand:

| Area | State |
|------|-------|
| Concept and program design | **Done** in [docs/design.md](docs/design.md): three programs, Night light, Synth and Drums. Timings, tones and colours are starting values that need tuning on the real box. |
| Firmware architecture | **Planned** in [docs/architecture.md](docs/architecture.md), partly out of date since the cut to fewer programs. |
| Firmware | **Written and unit-tested on the host:** button, knob, LEDs, the program switch, Night light, Synth and Drums. The first version (six programs) was uploaded to the box and compiled in the Arduino IDE. The current one has only been syntax-checked against stubs. |
| Sound engine | **Four voices, written and unit-tested on the host** (voices, sound player, power state). You can listen to the sounds, chords and drum patterns on a computer, see [docs/building.md](docs/building.md). The timer and interrupt code for pin 9 is tested against stub registers. Nothing has been heard on the real speaker, and the CPU load of four voices has not been measured. |
| Hardware changes | **Done** (owner's report): LED 1 blue moved to pin 15, potentiometer on pin 21 and speaker on pin 9 added, see below. |

The firmware has been uploaded to the box, but it is still being brought up: the first run showed that `LED1_BLUE_PIN` had to be changed to 15, which is now the default. Nothing is verified on the box yet beyond that.

The 2017 firmware (a handful of random light shows and a party mode) is gone from the code, but it is described in [docs/firmware.md](docs/firmware.md) and remains in the git history.

For the open questions and the work packages see the [roadmap](docs/roadmap.md).

## Documentation

| Document | What is in it |
|----------|---------------|
| [docs/design.md](docs/design.md) | The three programs (current plan), and the old six-program concept for history |
| [docs/architecture.md](docs/architecture.md) | How the firmware is structured, the audio engine plan, tests and milestones |
| [docs/audio-engine.md](docs/audio-engine.md) | The sound engine: timer setup, voices, sound format, power policy and bring-up plan |
| [docs/hardware.md](docs/hardware.md) | Pin map, planned rewiring, the speaker circuit and its power estimates |
| [docs/roadmap.md](docs/roadmap.md) | Work packages and open decisions |
| [docs/building.md](docs/building.md) | Toolchain, flashing, host tests, troubleshooting |
| [docs/firmware.md](docs/firmware.md) | The 2017 firmware and its known quirks (history) |
| [CHANGELOG.md](CHANGELOG.md) | What changed, and when |

## Hardware

| Part | Notes |
|------|-------|
| Teensy 2.0 | ATmega32U4, 16 MHz, 5 V |
| 2 × RGB LED | One PWM pin per colour channel, with current-limiting resistors |
| Pushbutton | Pin 6, to GND, internal pull-up |
| Battery pack and power switch | The switch cuts the Teensy off from the batteries |
| Metal case | Very sturdy |
| Potentiometer | Linear 250 kOhm, wiper on pin 21 (`A0`), no capacitor on the wiper, see [docs/hardware.md](docs/hardware.md) |
| **Planned:** 8 Ω micro speaker | 0.7 inch, on pin 9, driven directly through a resistor and a DC-blocking capacitor |

Pins in the box today: LED 1 R / G / B on 4 / 5 / 15, LED 2 R / G / B on 10 / 12 / 14, button on 6, potentiometer on 21, speaker on 9.

**Planned rewiring:** LED 1 blue moves from pin 9 to pin 15, so that Timer 3 and pin 9 are free for the sound engine. After the resolder, the one line `LED1_BLUE_PIN` in [`Teensy_RGB_LED/pins.h`](Teensy_RGB_LED/pins.h) changes from 9 to 15, which also switches the sound engine on. Wiring, power estimates and open points are in [docs/hardware.md](docs/hardware.md).

## Build and flash

1. Install [Arduino IDE 1.8.x](https://www.arduino.cc/en/software) and [Teensyduino](https://www.pjrc.com/teensy/td_download.html).
2. Open `Teensy_RGB_LED/Teensy_RGB_LED.ino`.
3. Choose **Tools → Board → Teensy 2.0** and **Tools → USB Type → Serial**.
4. Press **Upload**, then press the physical button on the Teensy when the Teensy Loader asks.

The skeleton expects the **potentiometer on pin 21**. Without it the pin floats, and the selection menu jumps around at random. More details and troubleshooting are in [docs/building.md](docs/building.md).

**Host tests.** The logic is tested without a board, on any machine with a C++ compiler:

```
make -C test
```

These tests do not compile the Arduino-specific code, so a green run does not prove the sketch builds in the IDE.

## Repository layout

```
Teensy_RGB_LED/          Arduino sketch (folder name must match the .ino name)
  Teensy_RGB_LED.ino     setup() and loop() only
  App, Button, Pot,      Program switch, input handling, LEDs,
  Leds, Program(s),      the three programs (NightLight, Synth, Drums)
  Audio*, Sounds
  Hal*, pins.h, Config.h Hardware access, pins and tunable constants
test/                    Host-side tests of the logic (make -C test)
tools/                   Host tools: renders the sounds to WAV files (make -C tools sounds)
docs/                    Design, architecture, hardware, roadmap, building
.claude/                 Claude Code agents and skills
CLAUDE.md                Project context for AI coding agents
CHANGELOG.md  CONTRIBUTING.md  LICENSE
```

## Working with Claude Code

The repo ships project context and helpers for [Claude Code](https://claude.com/claude-code):

- [`CLAUDE.md`](CLAUDE.md) holds the hardware facts, conventions and safety rules.
- Agents in [`.claude/agents/`](.claude/agents): `firmware-engineer`, `hardware-advisor`, `docs-maintainer`.
- Skills in [`.claude/skills/`](.claude/skills): `build-firmware`, `review-firmware`, `document-hardware`, `plan-hardware-extension`.

## Contributing

This is a personal hobby project, so please open an issue before anything larger. See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

[MIT](LICENSE).
