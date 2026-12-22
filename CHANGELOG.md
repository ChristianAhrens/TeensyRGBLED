# Changelog

Format based on [Keep a Changelog](https://keepachangelog.com/).

## [Unreleased]

### Changed
- **Three programs instead of two:** the combined Groove (a beat with two synth lines) sounded rough on the small speaker and was hard to follow, so it is split. **Synth:** three voices hold one of five chords (C, Am, F, G, Em, in close voicings so any order of switching sounds smooth), the pot picks the chord, a short press switches the pot to the loudness and back, the LEDs show the chord's colour, breathe against each other and glide to the next colour. **Drums:** a drum machine with kick, snare, hi-hat and tom, five clearly different patterns (house, rock, breakbeat, slow, tribal, each with its own tempo), the pot picks the pattern or the loudness, the LEDs glow in the pattern's colour and flash with each drum. The Night light is unchanged. Host-tested (9882 checks) and rendered to WAV; not heard on the box.
- The pot takes over a job (chord, pattern, loudness) only once it is moved after the program starts or after a press, so a press never changes the sound by itself. A chord or pattern counts once the knob has rested on it for 80 ms, so a fast sweep does not start the ones in between.
- The LED colour balance (`kLedGreenPct`, `kLedBluePct`, renamed from `kNightGreenPct` and `kNightBluePct`) now applies to all programs, through `ledColour()` in `Color.cpp`.
- The old Groove (`Groove.*`, `GroovePatterns.*`, `SynthSounds.*`) is removed; it is in the git history (last in commit `d89a61b`).

### Fixed
- **A 16-bit `int` overflow in the sound player** (`AudioCore::apply`): the volume step times the progress through the step overflowed on the AVR whenever a step changed the volume by more than 128 (the kick, snare and tom decays, 255 to 0, from the middle of the step on), so the second half of every such decay had the wrong volume. It was hidden from the host tests, which use a 32-bit `int`. The product is now 32-bit. This may have contributed to the rough sound; it is not proven that it did, and it is untested on the box.

### Changed
- Groove synth: it was far too percussive. The four instruments are now sustained and soft (Pad, Drone, Organ, Shimmer, each lasting longer than the 2.4 s loop and swelling in) instead of Beep, Pluck, Bell, Pad, and the eight presets are slow two-tone chord progressions with 1 to 4 changes per loop instead of melodies. Synth voice gain 150 -> 210 to compensate for the lower instrument volumes. Host-tested and rendered, not heard on the box.

### Fixed
- Night light looked far too green on the box: the green die is much brighter than red and blue. Green is now scaled to 30 % (`kNightGreenPct` in `Config.h`, blue to 35 % via `kNightBluePct`, after 100 % and 60 % looked too blue). Tuned by eye on the real box; the values are a first guess. Groove colours are not corrected yet.

### Added
- README, docs (building, hardware, firmware, roadmap), LICENSE (MIT), `.gitignore`, `.editorconfig`, `.gitattributes`.
- `CLAUDE.md`, Claude Code agents and skills.
- Issue templates and `CONTRIBUTING.md`.

- Verified Teensy 2.0 pin map and extension feasibility (potentiometer, speaker) in `docs/hardware.md` and `docs/roadmap.md`.
- Concept draft for the program-selection mode (`docs/design.md`) and recorded decisions: LED 1 blue moves to pin 15.
- Firmware architecture plan (`docs/architecture.md`) and speaker circuit decision.
- Sound engine design (`docs/audio-engine.md`), including the finding that a running PWM carrier draws an estimated 7 to 10 mA even in silence.
- Sound engine core with host tests (`AudioCore`, `AudioPower`, `Audio`, `Sounds`), and a host tool that renders the sounds to WAV files (`tools/`).
- AVR glue for the sound engine (`Audio_avr.cpp`, `AudioDriver`), enabled only once LED 1 blue is off pin 9, tested against stub registers, plus an optional audio bring-up mode.
- Selection sounds, entry chirp and confirm blip are wired into the app. The audio output is woken after a press is held for 1 s.
- Night light (program 6): pot brightness with a dim floor, moon and sun colours on both LEDs, 20 minute idle timer with a one minute fade-out. Host-tested, not yet run on the box.
- Colour studio (program 1): pot paints both LEDs through five steps, orange and cyan defaults, edit flash. Host-tested, not yet run on the box. `App::begin()` takes an optional start program so tests can run on a placeholder.
- Dice (program 5): pot picks 2 to 6 sides, a short press rolls a slowing light over the colour channels, with ticks and a jingle for the winner. New shared `Random` generator, seeded at the first press. Six dice jingles added to the sound list. Host-tested, not yet run on the box.
- Safe cracker (program 4): hidden combination of three pot positions, hot-cold hint LED, speeding ticks, soft "nope", progress LED and an opening celebration. Three sounds added (found, nope, fanfare), and `Random::below16`. Host-tested, not yet run on the box.
- Synth (program 3): the pot is a 15-note pentatonic keyboard, a short press changes between four instruments (Beep, Pluck, Bell, Pad), and both LEDs follow the note's hue and envelope. The sound engine can play steps as per-mille of a base note. Host-tested, not yet run on the box.
- Rhythm machine (program 2): two 16-step patterns from preset banks at 100 BPM, per-pattern volume, orange and cyan hit flashes with edit hints. All six programs are now real; the placeholder programs and their constants are removed. `AudioCore::gain()` getter for tests. Host-tested, not yet run on the box.
- The WAV renderer also plays the four Synth instruments (a note and a run) and three Rhythm machine loops, with the firmware's own tables. The Synth's notes and instruments moved into `SynthSounds.cpp` and the Rhythm presets into `RhythmPatterns.cpp`, so tools and firmware share them. Files that would clip at the preview gain are scaled down.
- Hardware notes: the potentiometer must be linear (B taper), the 250 kOhm linear one is good enough, with a 100 nF capacitor from the wiper to GND to try first against ADC noise, and checks after soldering. A short guide to reading capacitor markings for the pot and speaker capacitors.
- Hardware notes: power and programming (3 x 1.5 V pack, 4.5 to 5.5 V needed for 16 MHz, never USB and batteries together, PJRC's diode option, upload routine), the speaker parts built so far (2 x 240 ohm in parallel, 20 uF) and how small the capacitor can be.
- `LED1_BLUE_PIN` now defaults to 15 in `pins.h`, matching the resoldered box (it was 9, which made the speaker sweep with the pot and left the blue LED dark). This also switches the audio engine on. Wiring tables in `docs/hardware.md`, `README.md` and `CLAUDE.md` updated.
- Pot test mode (`#define POT_TEST` in `Config.h`): the six LED channels show the raw pot reading as a bar graph and USB Serial prints the raw value with its minimum and maximum, to debug the pot wiring. `docs/hardware.md` no longer claims that `DEBUG_SERIAL` prints the pot value (it never did).
- Hardware notes: the pot reads best without the 100 nF wiper capacitor on the owner's box (with it the reading approached the top very slowly); it is left out and documented as optional.
- **Scope cut to two programs.** The box now has the Night light and a new **Groove** program, switched by a long press (2 s) with a flash of all six channels and a short sound. The selection mode, the selection sounds, Colour studio, Dice, Safe cracker, the separate Synth and Rhythm machine and the shared `Random` are removed; the six-program firmware is the git tag `six-programs`. `Program` has only `start` and `update` now.
- **Groove:** two synth lines and a kick and a snare play constantly on a 16-step, 100 BPM grid. A short press toggles between editing the synth and the beat, and the pot picks one of eight presets of the part being edited (preset 0 is silent). The LEDs show the colours of the two synth lines and flash with the kick (LED 1) and the snare (LED 2). New sound: the snare. The WAV renderer plays the default Groove, every synth preset and every beat.
- **Sound engine: four voices** (was two). The mix is clipped to the 9-bit PWM range. The CPU load of four voices is unmeasured.


### Changed
- **Firmware rewritten as a skeleton** (button, pot, LEDs, mode manager, selection mode, placeholder programs), replacing the 2017 sketch. Host tests in `test/`.
- Sketch kept at `Teensy_RGB_LED/Teensy_RGB_LED.ino`. The Arduino IDE needs the folder name to match the sketch name.

## 2017-04-23

- Initial commit of the hand-written firmware.
