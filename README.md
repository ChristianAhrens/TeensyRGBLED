# TeensyRGBLED

A rugged, battery-powered light toy built around a **Teensy 2.0**: one pushbutton, two RGB LEDs, a metal case and a power switch. Press the button and the LEDs play one of several colour sequences.

It started in 2017 as a toy for a toddler. It turned out to be so sturdy and so little like a toy that it never got handed over. It is now a platform for hardware tinkering, with a potentiometer and a speaker planned next (see the [roadmap](docs/roadmap.md)).

![Platform](https://img.shields.io/badge/board-Teensy%202.0-orange)
![MCU](https://img.shields.io/badge/MCU-ATmega32U4-blue)
![Framework](https://img.shields.io/badge/framework-Arduino%20%2F%20Teensyduino-00979D)
![License](https://img.shields.io/badge/license-MIT-green)

## Features

- Two independent RGB LEDs driven with PWM, giving 24-bit colour per LED.
- One button starts a randomly chosen light show:

  | Mode | What you see |
  |------|--------------|
  | `PLAY_RGB` | Both LEDs show red, green, then blue, 1 s each |
  | `PLAY_YMC` | Both LEDs show yellow, magenta, then cyan, 1 s each |
  | `SWEEP_RGB` | Both LEDs fade red up and down, then green, then blue |
  | `PLAY_RAND` | Random colours on each LED every 0.4 s, until the next press |
  | `SWEEP_MOON_SUN` | LED 1 breathes in moonlight white, then LED 2 in sunlight orange |

- **Party mode:** hold the button for more than 3 seconds and it plays endless random fades. Hold again to leave it.
- **Attention blinker:** after 10 s without input, one LED fades in a random primary colour so the box doesn't look dead.
- **Start-up animation:** each LED fades in turn through R, G, B, Y, M, C.

## Quick start

1. Install [Arduino IDE 1.8.x](https://www.arduino.cc/en/software) and [Teensyduino](https://www.pjrc.com/teensy/td_download.html).
2. Open `Teensy_RGB_LED/Teensy_RGB_LED.ino`.
3. Choose **Tools → Board → Teensy 2.0** and **Tools → USB Type → Serial**.
4. Press **Upload**, then press the physical button on the Teensy when the Teensy Loader asks.

See [docs/building.md](docs/building.md) for details, a command-line workflow and troubleshooting.

## Hardware

| Part | Notes |
|------|-------|
| Teensy 2.0 | ATmega32U4, 16 MHz, 5 V |
| 2 × RGB LED | One PWM pin per colour channel, with current-limiting resistors |
| Pushbutton | Pin 6, to GND, internal pull-up |
| Battery pack and power switch | The switch cuts the Teensy off from the batteries |
| Metal case | Very sturdy |

Pin assignments:

| Function | Pin |
|----------|-----|
| LED 1 R / G / B | 4 / 5 / 9 |
| LED 2 R / G / B | 10 / 12 / 14 |
| Button | 6 |

Full wiring notes, free pins and the analogue/audio extension plans are in [docs/hardware.md](docs/hardware.md).

## Using the box

1. Flip the power switch. You'll see the start-up animation.
2. **Press and release** the button to start a random light show. A show runs to its end before the next press is handled.
3. **Hold for more than 3 s** to toggle party mode.
4. Leave it alone for 10 s and it will blink to get your attention.

## Repository layout

```
Teensy_RGB_LED/          Arduino sketch (folder name must match the .ino name)
  Teensy_RGB_LED.ino
docs/
  building.md            Toolchain, upload, troubleshooting
  hardware.md            Pinout, wiring, free pins, extension notes
  firmware.md            How the firmware works, plus known quirks
  roadmap.md             Planned work: potentiometer (ADC) and speaker
.claude/
  agents/                Claude Code subagent definitions
  skills/                Claude Code skills (repeatable workflows)
CLAUDE.md                Project context for AI coding agents
CHANGELOG.md  CONTRIBUTING.md  LICENSE
```

## Working with Claude Code

The repo ships project context and helpers for [Claude Code](https://claude.com/claude-code):

- [`CLAUDE.md`](CLAUDE.md) holds the hardware facts, conventions and safety rules.
- Agents in [`.claude/agents/`](.claude/agents): `firmware-engineer`, `hardware-advisor`, `docs-maintainer`.
- Skills in [`.claude/skills/`](.claude/skills): `build-firmware`, `review-firmware`, `document-hardware`, `plan-hardware-extension`.

## Status

The firmware is a 2017 hand-written sketch. It works but is clumsy, and [docs/firmware.md](docs/firmware.md) lists its known quirks honestly. It is kept behaviour-compatible until the hardware extension work begins.

## License

[MIT](LICENSE). The file header of the sketch credits the Arduino *Fading* example by David A. Mellis and Tom Igoe, which is public domain.
