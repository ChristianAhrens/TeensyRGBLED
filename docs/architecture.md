# Firmware architecture (plan)

> **Scope cut.** The box now has three programs (Night light, Synth and Drums) and **no selection mode**: a long press switches to the other program, see [design.md](design.md). The program interface is just `start` and `update` (no `pause` and `resume`), there is no `Random`, and the sound engine has four voices. The text below still describes the six-program plan (git tag `six-programs`) in places.

Status: **proposal**, nothing is implemented. It turns [design.md](design.md) into software structure. Items marked *to verify* must be checked before coding, and everything about timing and CPU load is an estimate until measured on the box.

## Goals and constraints

- Three programs (Night light, Synth, Drums) and a long-press switch, from [design.md](design.md). (Originally six programs plus a selection mode.)
- **Never block.** No `delay()` anywhere. The long press is detected at 2 s, and sound, LEDs and pot must stay live in every program.
- ATmega32U4: 16 MHz, 2.5 KB RAM, about 28 to 32 KB of flash for the program (*to verify* the exact figure with the Teensy 2.0 bootloader). Flash is plentiful, RAM is the scarce resource.
- No board is attached to the development machine, so as much logic as possible must be testable on the host (see [Testing](#testing)).

## Module overview

All files live in the sketch folder `Teensy_RGB_LED/`, since the Arduino IDE compiles every `.ino`, `.cpp` and `.h` file there.

| Module | Responsibility | Depends on |
|--------|----------------|------------|
| `pins.h` | Pin numbers and constants in one place (replaces the scattered `g_ledPin...`) | none |
| `Button` | Debounce pin 6, produce `PRESS_DOWN`, `SHORT_PRESS`, `LONG_PRESS` events | `millis()` |
| `Pot` | Read pin 21, smooth, map to zones with hysteresis, detect real movement | ADC |
| `Leds` | Six channels, gamma, `setRgb`, `setHue`, only writes hardware when a value changed | `analogWrite` on pins 4, 5, 15, 10, 12, 14 |
| `Audio` | Timer 3 PWM audio engine: two voices, envelopes, a non-blocking sound player | Timer 3, pin 9 |
| `Program` | The program interface and the table of six programs | all of the above |
| `App` | Mode manager: running a program or selecting one, entry cue, timeout | all |
| `Teensy_RGB_LED.ino` | `setup()` and `loop()`, nothing else | `App` |

Rule: programs never touch hardware registers or pins directly. They use `Leds`, `Audio`, `Pot` and the events they are given.

## Main loop

```
loop():
  now = millis()                 // unsigned long, always
  Button::update(now)  -> events
  Pot::update(now)
  App::update(now, events)       // runs the current program or the selection mode
  Audio::update(now)             // advances the sound player (not the sample generation)
  Leds::flush()                  // pushes changed channels to the PWM pins
```

- Target loop time under 1 ms, so the button is sampled often enough for a 20 ms debounce.
- All time arithmetic is `unsigned long` with subtraction (`now - start >= limit`), which fixes the old 16-bit `int` bug in [firmware.md](firmware.md). Step clocks advance by exactly one period (`next += period`) so they cannot drift.
- Pins 6 is **polled**, not interrupt-driven. The old ISR and its `rand()` call go away.

## Button

- `INPUT_PULLUP`, active low, debounce 20 ms (starting value).
- Events:
  - `PRESS_DOWN` at the debounced falling edge. Used by the selection mode only.
  - `SHORT_PRESS` at the release, if the press was shorter than 2000 ms. This is what programs receive. It cannot fire at press-down, because the press may still become a long press.
  - `LONG_PRESS` fired once when 2000 ms is reached while the button is still held.
- **Swallow flag:** after `LONG_PRESS`, and after a selection made at `PRESS_DOWN`, the following release produces no event.

## Pot

- ADC reads on pin 21 (`A0`) every few milliseconds. `analogRead` blocks for about 100 µs (*to verify*), which is acceptable.
- Smoothing: an exponential average, for example `ema += (raw - ema) >> 2`. The ADC reference is the supply rail, so audio and LED current can add noise.
- `Pot::zone(n)` splits the range into `n` equal zones with hysteresis at each border (starting idea: 16 of 1024 counts).
- `Pot::moved()` reports a real movement, above a threshold of a few counts since the last reference. This feeds the 30 s timeout in the selection mode and the 20 minute fade-out in Night light.

## Leds

- Six channels: LED 1 R, G, B on pins 4, 5, **15**, LED 2 R, G, B on pins 10, 12, 14. Pin 15 replaces pin 9 once the hardware is rewired.
- 8-bit gamma table in flash (`PROGMEM`), so the pot feels even and dim colours look right.
- `setHue(led, hue, brightness)` with integer maths over six segments of the colour wheel, as specified in program 1.
- Timers 0, 1 and 4 drive the LEDs. Timer 3 belongs to `Audio`. **Never call `analogWrite(9)` or `tone()`** after the move.

## Audio engine (Timer 3)

> The detailed design, including the power policy, the sound format and the test plan, is in [audio-engine.md](audio-engine.md). The summary below is kept for orientation.

Hardware facts (read in the ATmega32U4 datasheet, Table 14-4 and the interrupt vector table): Timer 3 has a *Fast PWM, 9-bit* mode (mode 6, TOP = 0x01FF, compare value updated at TOP) and an overflow interrupt vector. OC3A is pin 9.

Proposed setup, *to verify against the register descriptions before coding*:

- Timer 3 in Fast PWM 9-bit, no prescaler, non-inverting output on OC3A. Carrier = 16 MHz / 512 = **31.25 kHz**, above hearing.
- The overflow interrupt runs at the carrier rate. It renders a new sample only every second overflow, so the **sample rate is 15.625 kHz** (a starting value to tune by ear and by measuring CPU load).
- Output value = 256 + mixed signed sample, which keeps the PWM centred on 50 %.

Voices and sounds:

- **Two voices**, each with a 16-bit phase accumulator, a phase increment (frequency), a waveform (square, triangle, noise from an LFSR), a volume and an envelope state. A 256-byte wavetable lives in flash.
- A **sound** is a short list of steps in flash. Each step has a start frequency, an end frequency (for sweeps), a duration, a volume and an envelope shape. That covers beeps, plucks, falling-sweep kicks, ticks, rattle and the selection sounds.
- `Audio::update(now)` advances the player, which writes only voice parameters. The ISR never reads flash tables except the wavetable and never allocates.
- API sketch: `Audio::play(const Sound*)`, `Audio::noteOn(voice, freq, instrument)`, `Audio::stop()`, `Audio::setMasterVolume(v)`.
- **Idle (decided):** the output is switched off whenever nothing plays, because the running carrier alone is estimated to draw 7 to 10 mA. Timer 3 stops and pin 9 becomes a high-impedance input. A soft-start ramp is used only after a long pause. See [audio-engine.md](audio-engine.md).
- **Estimated load:** the ISR overhead at 31.25 kHz plus a sample render every other call is estimated at roughly a quarter of the CPU, from cycle counting by hand. **Not measured.** Measure it on the box early, with a timing counter inside the ISR.
- `millis()` runs from Timer 0 and is not affected, except for tens of microseconds of delay while the Timer 3 ISR runs.

## Program interface

```cpp
struct Program {
  void (*start)();               // fresh start from defaults
  void (*pause)();               // the selection mode opens
  void (*resume)();              // back from the selection mode, state intact
  void (*update)(unsigned long now, const Input &in);
};
```

- `Input` carries the events (`shortPress`) and gives access to `Pot`.
- Programs keep **state in a single shared `union`**. Only one program's state exists at a time, because a different program always starts clean. This saves RAM, so the sum of six states is not needed, only the largest.
- Programs with fixed data (rhythm pattern banks, selection sounds, pentatonic frequencies, the gamma table) keep it in flash (`PROGMEM`).

## App (mode manager)

States: `RUN(program)` and `SELECT`. Transitions follow [design.md](design.md):

- `RUN` + `LONG_PRESS` -> call `pause()`, play the entry cue, enter `SELECT`.
- `SELECT`: highlight from `Pot::zone(6)`, pulse the channel, loop the zone's sound every 2 s. `PRESS_DOWN` selects. If it is the running program, call `resume()`, otherwise `start()` of the new one. 30 s without a press or `Pot::moved()` returns to the previous program with `resume()`.
- Power-up: `start()` of program 1, no animation, nothing loaded from EEPROM.

## Memory plan

| Item | Where |
|------|-------|
| Gamma table, wavetable, pattern banks, sounds, notes | flash (`PROGMEM`) |
| Program state | one `union`, sized by the largest program |
| Voices, button, pot, LED state | a few dozen bytes each |
| Strings | none, apart from optional debug prints |

Avoid `String` and heap use. Measure free RAM after each milestone, because the ATmega32U4 has 2.5 KB.

## Testing

No board is attached to this machine and no AVR toolchain is installed, so the plan separates logic from hardware:

- **Host tests (proposed):** pure logic compiled with the host's C++ compiler, with the clock passed in as a parameter. Targets: button debounce and press classification, pot smoothing and zone hysteresis, hue to RGB and gamma, rhythm step clock and patterns, Safe cracker distance maths, Dice hop schedule, the sound player's step timing, and the fixed-point phase maths.
- **Compile check:** the real sketch needs the Teensyduino AVR core for Teensy 2.0. The PJRC core is public (`PaulStoffregen/cores`), so an `avr-gcc` Makefile build is possible. This is an open decision, see below.
- **Hardware bring-up sketches** (*proposed*, small standalone sketches kept out of the main sketch folder): speaker and resistor tuning, pot noise, ISR load, LED gamma. Each has a manual checklist.
- **Debug output:** the USB Serial port, enabled behind a compile-time macro, for the bring-up and tuning.

## Milestones

**Status:** milestone 2 (skeleton) is written, with host tests. The pure part of milestone 3 (sound engine core, power state, facade, sound definitions, WAV renderer) is written and host-tested too; the AVR glue is written too, but has only been run against stub registers on a computer. It has not been compiled for the AVR or run on the box. Milestone 1 is partly done (host tests, old sketch replaced), and the build path was decided.

1. **Tooling:** decide the build path, add host tests for the pure logic, tag the old sketch in git as `legacy-2017`.
2. **Skeleton:** `pins.h`, `Button`, `Pot`, `Leds`, `App`, empty programs. Selection mode with LED feedback only. Hardware: LED 1 blue moved to pin 15, pot on pin 21.
3. **Audio engine** on a breadboard first: speaker circuit, resistor value, pops, ISR load.
4. **Selection sounds** and the entry cue.
5. **Programs**, from simplest to most complex: Night light, Colour studio, Dice, Safe cracker, Synth, Rhythm machine.
6. **Tuning** of all timings, tones and colours on the real box, then update the docs and `README.md`.

Each milestone ends with a manual test checklist, because nothing can be tested without the hardware, and a `CHANGELOG.md` entry.

## Decisions

- **Build path (decided):** the Arduino IDE builds and flashes the box, as today. Pure logic gets host-side tests that run on the development machine with the installed C++ compiler. No AVR toolchain or Makefile for the real sketch. Consequence: the AVR-specific code (the Timer 3 audio engine, `analogRead`, pins) cannot be compile-checked here, so keep it small and isolated, and expect compile errors to show up first in your IDE.
- **Old sketch (decided):** simply overwritten. Git history keeps the 2017 version, so no tag and no `legacy/` folder.
- **Implementation order (decided):** Night light, Colour studio, Dice, Safe cracker, Synth, Rhythm machine.
- **Debug output (decided):** USB Serial debug prints behind a compile-time macro, off by default.

## Open

- The exact host-test layout (a `test/` folder with a small Makefile is the proposal).
- Sample rate and PWM carrier, to be confirmed on the box by listening and by measuring ISR load.
