# TeensyRGBLED

![Platform](https://img.shields.io/badge/board-Teensy%202.0-orange)
![MCU](https://img.shields.io/badge/MCU-ATmega32U4-blue)
![Framework](https://img.shields.io/badge/framework-Arduino%20%2F%20Teensyduino-00979D)
![Status](https://img.shields.io/badge/status-under%20construction-yellow)
![License](https://img.shields.io/badge/license-MIT-green)

A sturdy, battery-powered box of light and sound: two RGB LEDs, one button, one knob and a tiny speaker, all driven by a **Teensy 2.0** inside a metal case.

It began in 2017 as a toy for a toddler, but it turned out far too rugged to hand over. Now it is getting a second life as a pocket-sized playground for colours, rhythms and tones.

## What it will do

Six little programs live in the box. You pick one by **holding the button for two seconds**: the box starts flashing one of its six LED colours and plays a matching sound while you **turn the knob** to browse. Press the button to choose. Holding the button again takes you back to the menu from any program.

| # | Program | What you do with it |
|---|---------|---------------------|
| 1 | **Colour studio** | Paint the two LEDs. The knob picks a colour or a brightness, and a press moves on to the next setting. |
| 2 | **Rhythm machine** | Two drum patterns play together. The knob picks the patterns and their volumes, and the LEDs flash in time. |
| 3 | **Synth** | The knob is a keyboard. Sweep it to play a pleasant scale, press for a different instrument, and watch the colours follow the notes. |
| 4 | **Safe cracker** | Find a hidden three-number combination. The LEDs run from cold blue to hot red and the ticks speed up as you get close. |
| 5 | **Dice** | Choose how many sides, press to roll, and watch a light spin round the colours and slow down to the winner. |
| 6 | **Night light** | A calm, silent bedside lamp in moonlight or sunlight colours, which slowly fades itself out after 20 minutes. |

Nothing is stored when the box is switched off. It always wakes up in the Colour studio, and the full details of every program are in the [design document](docs/design.md).

## Status: under construction

There is a single line of development, `master`, and it is a construction site. Here is where things stand:

| Area | State |
|------|-------|
| Concept and program design | **Done** in [docs/design.md](docs/design.md). Timings, tones and colours are starting values that need tuning on the real box. |
| Firmware architecture | **Planned** in [docs/architecture.md](docs/architecture.md). |
| Firmware skeleton | **Written and unit-tested on the host** (button, knob, LEDs, mode manager, selection mode). Not yet compiled for the Teensy in the Arduino IDE, and not yet run on the box. |
| The six real programs | **All 6 written:** Colour studio, Rhythm machine, Synth, Safe cracker, Dice and Night light (host-tested, not yet run on the box). All timings, sounds and colours are untuned starting values. |
| Sound engine | **Core written and unit-tested on the host** (voices, sound player, power state, six selection sounds as untuned starting values). You can already listen to the sounds on a computer, see [docs/building.md](docs/building.md). The timer and interrupt code for pin 9 is written and tested against stub registers, but not yet compiled for the Teensy, and it only switches on after the LED 1 blue rewiring. Nothing has been heard on the real speaker. |
| Hardware changes | **Not done yet.** Move LED 1 blue to pin 15, add the potentiometer and the speaker, see below. |

What the box does **today**, once this firmware is flashed, is limited by the hardware: the programs and the selection menu run, but without the potentiometer (pin 21) there is no input to speak of, and the sound engine stays switched off until LED 1 blue has moved to pin 15 and the speaker is connected. None of it has been run on the box yet.

The 2017 firmware (a handful of random light shows and a party mode) is gone from the code, but it is described in [docs/firmware.md](docs/firmware.md) and remains in the git history.

For the open questions and the work packages see the [roadmap](docs/roadmap.md).

## Documentation

| Document | What is in it |
|----------|---------------|
| [docs/design.md](docs/design.md) | The six programs, the selection mode, the sound design and the decisions behind them |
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
| **Planned:** potentiometer | Linear, wiper on pin 21 (`A0`), with 100 nF to GND on the wiper, see [docs/hardware.md](docs/hardware.md) |
| **Planned:** 8 Ω micro speaker | 0.7 inch, on pin 9, driven directly through a resistor and a DC-blocking capacitor |

Pins in the box today: LED 1 R / G / B on 4 / 5 / 9, LED 2 R / G / B on 10 / 12 / 14, button on 6.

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
  App, Button, Pot,      Mode manager, input handling, LEDs, programs
  Leds, Program(s)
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
