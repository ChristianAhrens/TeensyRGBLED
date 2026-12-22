# Sound engine (design)

Status: **implemented and host-tested** (`AudioCore`, `AudioPower`, the `Audio` facade, `AudioDriver`, `Sounds`, the WAV renderer), **and the AVR glue is written** (`Audio_avr.cpp`: Timer 3, pin 9, the interrupt) together with a bring-up mode. The glue has been compiled and run **only against stub registers on a computer**, never with a real AVR compiler and never on the box. It details the "Audio engine (Timer 3)" section of [architecture.md](architecture.md). Facts read in a datasheet or in the Teensy core source are marked *(verified)*. Everything about CPU load, battery current, pops and loudness is an **estimate until measured on the box**.

## What the programs need

From [design.md](design.md):

- **Four voices at once** (Drums: kick, snare, hat and tom; Synth: three chord voices). The engine had two voices for the old Synth and Rhythm machine.
- **Real volume control** per voice (rhythm machine volume states).
- **Sweeps** (kick as a falling sweep, selection sounds), **very short ticks**, **noise** (hi-hat, dice rattle) and **notes** with different envelopes (beep, pluck, pad with vibrato).
- **Never blocking**, **click-free**, and **silent with near-zero battery drain** in Night light and between sounds.
- Output through a tiny 8 ohm speaker driven directly from pin 9 ([hardware.md](hardware.md)).

## Hardware facts

| Fact | Source |
|------|--------|
| Pin 9 is OC3A (Timer 3 output A) | PJRC pin card *(verified)* |
| Timer 3 has *Fast PWM, 9-bit*: WGM3 = 0110, TOP = 0x01FF, OCR3A is double-buffered and updated at TOP, TOV3 is set at TOP | ATmega32U4 datasheet, Table 14-4 *(verified)* |
| Non-inverting output: COM3A1:0 = 10, "clear on compare match, set at TOP" | datasheet, Table 14-2 *(verified)* |
| Overflow interrupt: `TIMSK3` bit `TOIE3`, vector `TIMER3_OVF` | datasheet *(verified)* |
| The Teensy core sets Timer 3 to 8-bit phase-correct, prescaler 8, at start-up, and never uses its interrupts | `pins_teensy.c` in the PJRC core *(verified)* |
| `millis()` runs on Timer 0 through a hand-optimised ("naked") overflow handler | `pins_teensy.c` *(verified)* |

Consequences: the engine reprograms `TCCR3A`, `TCCR3B` and `TIMSK3` itself after the core's init, and nothing else may use Timer 3. That rules out `analogWrite(9)` and `tone()`, as already decided.

## Timer setup

- `TCCR3A = (1<<COM3A1) | (1<<WGM31)` and `TCCR3B = (1<<WGM32) | (1<<CS30)`: Fast PWM 9-bit, no prescaler, non-inverting. *(register bits per the verified tables; confirm in the bring-up sketch that the output really is 31.25 kHz.)*
- **Carrier:** 16 MHz / 512 = **31.25 kHz**, above hearing, including a child's.
- **Overflow interrupt** at the carrier rate. The handler renders a new sample only on every second call (**sample rate 15.625 kHz**, decided), and writes `OCR3A` for the next period. The sample is held for two carrier periods.
- **Output value** `OCR3A = 256 + mix`, with `mix` limited to -256 to +255, so silence sits at 50 % duty and the value always fits 0 to 510.

## Voices and waveforms

Four voices (`kAudioVoices`), each with:

- a 16-bit phase accumulator and a 16-bit phase increment (`inc = round(f * 65536 / 15625)`, about `f * 4.194`),
- an amplitude `amp` 0 to 255 (envelope, volume and gain, combined at control rate),
- a waveform: **square (50 %)**, **pulse (25 %)**, **triangle**, **noise** (16-bit LFSR, clocked when the phase wraps, so noise has a pitch/brightness).

Per sample, per voice: add the increment, form a signed 8-bit sample `s` (-128 to 127) from the waveform, then `(s * amp) >> 8`. The voices are added, and the sum is **limited to -256..+255** so that four voices at full volume cannot leave the 9-bit duty range (a hard clip, which only matters when all voices peak together; the default Groove reaches the limit in about 0.04 % of its samples in the WAV renderer). There is no wavetable and no division in the interrupt.

- Maximum frequency: limit to about 6 kHz, since Nyquist is 7.8 kHz. The square, pulse and triangle waves are not band-limited, so high notes **alias** and sound "chiptune-like". That is accepted.
- Memory per voice: a few bytes of phase, increment, amplitude, waveform, LFSR, plus the player state below.

## Sounds and the player

A **sound** is a list of **steps** stored in flash (`PROGMEM`):

```cpp
struct SoundStep {          // 9 bytes
  uint16_t freqStart;       // Hz, 0 = rest
  uint16_t freqEnd;         // Hz, linear slide across the step
  uint16_t durationMs;
  uint8_t  volStart;        // 0..255
  uint8_t  volEnd;          // amplitude ramps linearly from volStart to volEnd
  uint8_t  wave;
};
```

This covers a beep (flat volume), a pluck (volume falls to 0), a kick (falling sweep), a tick (a few milliseconds of noise), a swell (volume rises), and a rest. A sound is played on **one voice**. Two-voice sounds (bell) start two sounds together. Illustrative examples, **not tuned**:

| Sound | Steps (freq Hz, duration ms, volume, wave) |
|-------|--------------------------------------------|
| Tick | noise, 8 ms, 200 down to 0 |
| Kick | triangle, 90 ms, 600 Hz sliding to 250 Hz, volume 255 down to 0 |
| Beep | square, 120 ms, 880 Hz, volume 200 flat, then 20 ms down to 0 |
| Selection "bloop" | 523 Hz for 90 ms, then 659 Hz for 140 ms, each fading out |

Control-rate player, in `AudioCore::tick(now)` called every loop pass:

- Steps advance by **elapsed milliseconds** with the leftover carried over (`stepStart += duration`), so timing does not drift.
- Each ms it computes the progress through the step, interpolates the increment and the amplitude, applies the voice gain, and writes both under a short `noInterrupts()` section (16-bit values must not be read half-updated by the interrupt).
- Vibrato (pad) is a small slow modulation of the increment, applied here.
- A finished sound leaves the voice at amplitude 0.

API sketch: `Audio::prepare()`, `Audio::play(voice, steps, count)`, `Audio::stop(voice)`, `Audio::busy(voice)`, `Audio::setGain(voice, gain)`, `Audio::update(now)`.

## Power state: off when silent (decided)

**Problem found:** while the carrier runs, even in silence at 50 % duty, a 31.25 kHz square wave of about +/-2.5 V is applied across the series resistor and speaker. Estimate: 2.5 V / (120 ohm + 8 ohm + pin resistance) is about 15 to 20 mA peak, flowing during the high half of each cycle, so **roughly 7 to 10 mA average from the battery** with no sound at all. This also corrects an earlier note in [hardware.md](hardware.md). Not measured.

**Policy (decided): switch the output off when silent.**

| State | Timer 3 / pin 9 | Notes |
|-------|-----------------|-------|
| `OFF` | carrier stopped, pin 9 an input (high impedance) | Near-zero current. With one side of the capacitor floating, the capacitor keeps its charge, which only leaks away slowly |
| `PREPARING` | ramp the duty up to 50 % | Only needed after a long `OFF` (starting idea: more than 10 s, or after power-up), so the capacitor is charged without a thump. First drive low for about 60 ms to discharge it, then ramp over about 60 ms |
| `ON` | carrier running at the current sample | Playing |
| `LINGER` | carrier running, silent | About 50 ms after the last sound ended, so fast hit sequences do not restart the output each time |

- A sound requested while `OFF` after a **short** pause starts at once, with no ramp.
- A sound requested after a **long** pause waits until `PREPARING` is done (at most about 120 ms), instead of popping. Programs and the App therefore call `Audio::prepare()` early: when a sound-making program starts, and **at button press-down**, since the long press gives a 2 s window before the entry chirp.
- The state machine is plain logic with time as an input, so it is **host-tested**. The AVR glue only applies its output (timer registers, the pin direction).
- **Assumptions to check on the bench:** how fast the capacitor leaks (electrolytics vary a lot), whether the 10 s threshold and the 60 ms ramp times are right, and whether the discharge-then-ramp sequence is audible.

## Module split (so that most of it can be tested on the host)

| File | Contents | Testable on the host |
|------|----------|----------------------|
| `AudioCore.h/.cpp` | Voices, waveform rendering (`renderSample()`), the player (`tick(now)`), sound data types | Yes |
| `AudioPower.h/.cpp` | The `OFF/PREPARING/ON/LINGER` state machine | Yes |
| `AudioDriver.h/.cpp` | Turns the `AudioPower` output into five hardware operations (`audiohw_attach/off/low/fixed/sample`) and only calls them when the state changes | Yes, with a mock of the five operations |
| `Audio_avr.cpp` | The five operations on Timer 3 and pin 9, and the overflow interrupt that calls `renderSample()`. Uses only avr-libc registers, no Arduino functions | Against stub registers (`test/avr_stub/`), see below |
| `AudioBringup.h/.cpp` | Bring-up mode, only compiled with `AUDIO_BRINGUP` defined in `Config.h` | Syntax only |
| `Audio.h/.cpp` | Facade: `play`, `stop`, `prepare`, `update`. Defers a sound until the soft start is done, and combines `AudioCore` with `AudioPower` | Yes |
| `Sounds.h/.cpp` | The sound definitions (six selection sounds, entry chirp, confirm, tick, kick) in flash, **untuned starting values** | Data |

The interrupt handler itself only counts overflows, calls `AudioCore::renderSample()` on every second one, and writes `OCR3A`.

## Resources (estimates, not measured)

- **CPU:** a skipped interrupt call costs roughly 25 cycles, and a rendering call roughly 200 to 250. Per two carrier periods (1024 cycles) that is about 250 cycles, so **roughly a quarter of the CPU** with two voices sounding (my estimate for the first design; with four voices sounding at once it could approach half, which is **unmeasured**, and the Groove has up to four voices sounding together) while the output is on, and none when it is off. Plus about 500 cycles per millisecond for the control-rate player (a few percent). If measurement shows this is too much, the options are: an assembly "skip" path, dropping noise or the second voice in some sounds, or a 7.8 kHz sample rate.
- **Timer 0 / `millis()`:** the longest interrupt body delays Timer 0's handler by about 10 to 15 microseconds, which cannot make it miss a tick.
- **RAM:** a few dozen bytes. **Flash:** the sounds are small tables.
- **USB:** with the board attached by USB, the USB interrupts may add jitter to the sample timing, which would be audible as noise. Unknown, to be checked.
- **ADC:** the pot is read with `analogRead`, whose conversion runs in hardware, so it keeps working while the interrupt runs. Whether the PWM current disturbs the reading is to be measured.

## Host tools and tests

- **Unit tests** (`make -C test`): frequency accuracy of each waveform (count zero crossings at 15.625 kHz), the output range for two voices at full volume (never outside 0 to 510), step timing and slides, end of a sound leaving silence, the volume gain, and the whole `AudioPower` state machine including the soft-start timing.
- **WAV renderer (decided, done):** `make -C tools sounds` (or `sounds-speaker` for the small-speaker preview), then for example `afplay tools/build/sounds/all.wav`. It is a small host program that renders sounds with the same `AudioCore` code into a 16-bit WAV file at 15.625 kHz, so they can be auditioned on the Mac (for example with `afplay`). Optionally it applies a **rough small-speaker imitation**, a high-pass filter around a few hundred Hz, because a 0.7 inch speaker loses the bass. It does **not** model the carrier, the resistor and capacitor, or the actual speaker's response, so it is a design aid, not a replacement for listening on the real speaker.

## Base-note sounds

`AudioCore::play()` and `Audio::play()` take an optional `baseHz`. With 0 (the default) the step frequencies are in Hz. With a base note they are per-mille of it (1000 = the note, 1007 = 0.7 % higher), so one set of steps in flash serves every note of an instrument. The Synth uses this for its four instruments, and it is host-tested (`test_audio.cpp`). The base is kept while a sound waits for a cold output to wake.

## Wiring into the app

- **Entry:** a press held for 1 s calls `Audio::prepare()` (`cfg::kPrepareHoldMs`), so the output is warm when the entry chirp starts at 2 s. Short presses never wake the output, which keeps the silent Night light silent. On the long press the programs' sounds are stopped and the chirp plays.
- **Selection mode:** the zone's selection sound plays when the pot enters the zone and repeats every 2 s (`cfg::kSelectRepeatMs`). The LED pulse restarts with each sound.
- **Choosing:** the confirm blip plays and the selection sound stops. Leaving by the 30 s timeout plays the same blip once.
- **Tested** on the host with the real `App` and `Audio` (`test_app.cpp`). Without an audio object (`App(0)`) the app behaves silently as before.

## The AVR glue

- **Enabled only after the rewiring.** `pins.h` defines `AUDIO_ENABLED` as 0 while `LED1_BLUE_PIN` is 9, because pin 9 is then still an LED on Timer 3. In that case every `audiohw_*` function is an empty stub and no Timer 3 register is touched, so flashing the firmware leaves the box as it is today. Change `LED1_BLUE_PIN` to 15 after the resolder and the engine is live.
- **The five operations** (`Audio_avr.cpp`): `off` (timer stopped, pin 9 an input), `low` (timer stopped, pin 9 driven low), `fixed(duty)` (carrier at a fixed duty, no interrupt), `sample` (carrier at 50 %, overflow interrupt on).
- **Duty 0 is not used for the PWM.** In Fast PWM mode an `OCR3A` of 0 still gives a narrow spike each period (datasheet), so the discharge phase drives the pin low as a port output instead.
- **The interrupt** counts overflows and renders on every second one, writing `OCR3A = 256 + sample`.
- **How it is tested:** `make -C test` compiles the real `Audio_avr.cpp` against fake registers (`test/avr_stub/`, with the real bit positions from avr-libc's `iom32u4.h`) in two builds, enabled and disabled. It checks the register values for each operation, that the interrupt renders every second call and produces a clean 440 Hz square wave around 50 % duty, and that the disabled build touches nothing. Register and bit names were also checked against avr-libc's header for the ATmega32U4.
- **What is still not tested:** a real AVR compile, the real interrupt timing, the CPU load, and everything electrical.

## Bring-up on a breadboard (before any soldering)

Switch on the bring-up mode: uncomment `#define AUDIO_BRINGUP` in `Config.h` (and optionally `DEBUG_SERIAL` in `Debug.h`), after the resolder and with the speaker circuit built. A short press plays the next sound (the ten sounds, then a steady 440 Hz test tone), the pot sets the volume, and with `DEBUG_SERIAL` the loop passes per second are printed over USB Serial. Compare that number with and without sound as a CPU load estimate.

A small standalone sketch (kept outside the main sketch folder) and a checklist:

1. Timer 3 output: measure the DC level on pin 9 (about half of the supply at 50 % duty) and confirm a 440 Hz test tone is the right pitch.
2. Resistor trials (100, 120, 150, 220 ohm) and capacitor trials (100 and 220 uF): loudness, distortion, pops at start and end.
3. Battery current: in `OFF`, in silent `ON`, and while playing. This confirms or corrects the 7 to 10 mA estimate.
4. Soft-start: after 1 s, 10 s and 60 s of `OFF`, is a thump audible, and how does it depend on the ramp times?
5. CPU load: compare the loop rate with and without sound, as a simple proxy.
6. Pot noise with the sound running.
7. With USB connected and not connected.

## Risks

CPU load too high, the carrier current larger than estimated, pops from the capacitor, too quiet or too thin a sound from the tiny speaker, aliasing that is unpleasant, USB jitter, and ADC noise. Each has a fallback above, and all of them are only settled by measuring on the box.
