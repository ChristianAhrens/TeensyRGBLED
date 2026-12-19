# TeensyRGBLED: guidance for AI agents

Battery-powered light toy: Teensy 2.0 (ATmega32U4, 5 V, 16 MHz), 2 RGB LEDs, 1 pushbutton, in a metal case. Firmware is a single Arduino sketch. Two programs, Night light and Groove (a drum beat with two synth lines), switched with a long press; it uses a potentiometer (ADC) and a speaker. See `docs/design.md` and `docs/roadmap.md`.

## Layout

- `Teensy_RGB_LED/`: the firmware, split into modules (`App`, `Button`, `Pot`, `Leds`, `Program(s)`, the two programs `NightLight` and `Groove`, `Hal*`, `pins.h`, `Config.h`). **The folder name must equal the sketch name**, or the Arduino IDE refuses to open it. Only `Hal_arduino.cpp` and the `.ino` may use Arduino functions; everything else must compile on the host.
- `test/`: host tests. Run `make -C test` after every logic change. It does not compile the AVR-specific code.
- `tools/`: host tools. `make -C tools sounds` renders every sound, the four synth instruments and the Groove (default, each synth preset, each beat) to WAV for auditioning.
- Sound engine (four voices): pure logic in `AudioCore`, `AudioPower`, `Audio`, `Sounds`, `SynthSounds`, `GroovePatterns`; design in `docs/audio-engine.md`. The AVR glue (`Audio_avr.cpp`, `AudioDriver`) is written but only switches on when `LED1_BLUE_PIN` is not 9 (`AUDIO_ENABLED` in `pins.h`).
- `docs/`: `building.md`, `hardware.md`, `firmware.md` (including known quirks), `design.md` (the two programs; the old six-program concept is kept below it for history, git tag `six-programs`), `architecture.md` (firmware plan), `audio-engine.md` (sound engine), `roadmap.md`.
- `.claude/agents/`, `.claude/skills/`: project agents and skills.

## Hardware facts (source of truth: `docs/hardware.md`)

- LED 1 R/G/B = pins 4/5/15, LED 2 R/G/B = pins 10/12/14, all PWM via `analogWrite`.
- Button = pin 6, `INPUT_PULLUP`, interrupt on CHANGE.
- Used pins: 4, 5, 6, 9 (speaker), 10, 12, 14, 15, 21 (pot). Do not reuse them.
- Rewiring (done in the box according to the owner, see `docs/hardware.md`): LED 1 blue on pin 15, pot on pin 21, speaker on pin 9 (Timer 3 audio engine, not `tone()`).
- Verified pin map is in `docs/hardware.md`. Free ADC pins: 16-21. `tone()` uses Timer 3 on this chip, which also drives LED 1 blue on pin 9. The only free PWM pin is 15 (Timer 1).

## Rules

1. **Hardware is not visible to you.** Never claim a pin, ADC channel or timer is free or conflict-free without checking the PJRC Teensy 2.0 pinout and the ATmega32U4 datasheet, and say what you verified. When unsure, say so and ask the owner.
2. **No hardware, no flashing.** There is no board attached to this machine. Do not claim firmware "works". Say it compiles, or that it is untested on hardware.
3. **Preserve behaviour** unless asked. The documented behaviour is in `README.md`. Separate refactors from behaviour changes.
4. Known quirks (16-bit `int` for `millis()`, unseeded `rand()`, blocking `delay()`) are listed in `docs/firmware.md`. Update that list when you fix or add one.
5. Any pin, wiring or behaviour change must update `docs/hardware.md`, `README.md` and `CHANGELOG.md` in the same commit.
6. Memory is tiny (2.5 KB RAM on the ATmega32U4). Avoid `String`, dynamic allocation and large tables in RAM.
7. Keep comments in English, two-space indentation (`.editorconfig`).
8. Don't commit or push unless asked.
9. `#ifdef ARDUINO` code is not exercised by the host tests, and `Audio_avr.cpp` is only exercised against stub registers (`test/avr_stub/`), never compiled with a real AVR compiler. Keep those parts tiny, and say so when changing them.

## Building

Arduino IDE 1.8.x plus Teensyduino, board "Teensy 2.0". Teensy 2.0 support depends on the Teensyduino version. See `docs/building.md`. No AVR toolchain is installed on the development machine, so the real sketch can only be compiled by the owner in the Arduino IDE. Say so instead of claiming it builds.

## Agents and skills

- Agents: `firmware-engineer`, `hardware-advisor`, `docs-maintainer`.
- Skills: `build-firmware`, `review-firmware`, `document-hardware`, `plan-hardware-extension`.
