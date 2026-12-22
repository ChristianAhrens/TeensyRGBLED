# Design

## Current plan: three programs (supersedes everything below)

Status: **implemented and host-tested, not run on the box.** The six-program concept below, with its selection mode, was cut down after the first bring-up, and the two-program version that followed (Night light and a combined Groove of synth and drums) was split again: the combination sounded rough on the small speaker, and two things playing at once made it hard to hear what each did. The six-program firmware is kept at the git tag `six-programs`. **Everything below this section is the old concept, kept for history**, except that the Night light spec (program 6) still holds.

The box has **three programs**. A **long press (2 s)** switches to the next one (Night light, Synth, Drums, and round again), with a short flash of all six LED channels and a sound that tells which program starts. It always powers up in the Night light. Nothing is stored.

| # | Program | What you do with it |
|---|---------|---------------------|
| 1 | **Night light** | As specified under "Program 6: Night light" below, silent. A short press toggles moon and sun, the pot is the brightness. The 20 minute idle clock simply restarts with the program. Unchanged. |
| 2 | **Synth** | A chord holds on and on. The pot picks one of five chords; a short press switches the pot to the loudness, and another press back. |
| 3 | **Drums** | A drum machine that loops a pattern. The pot picks one of five patterns; a short press switches the pot to the loudness, and another press back. |

### Controls shared by Synth and Drums

- **Two jobs for the pot:** *choose* (chord or pattern) and *loudness*. A short press toggles between them. It starts on *choose*.
- **The knob takes over only when it is moved.** After the program starts, and after every press, the pot is ignored until it really moves, and then the chosen job follows it. So a press never changes the sound by itself, and the loudness never jumps to wherever the knob happens to rest. (The old Groove jumped to the knob position on a press; with the loudness as a job that would be a nasty surprise.)
- **A choice counts once the knob has rested on it for 80 ms** (`kPickSettleMs`). Turning the knob quickly from the first chord to the last does not start the ones in between.
- **Loudness** is the voice gain, from a minimum of 25 (never fully silent, so the box never seems dead) to 255, on a squared curve so that the lower half of the knob is not nearly as loud as the upper half. The loudness is kept when switching between the two jobs, and reset when the program starts.
- **LEDs:** colours go through the box's green and blue balance (`kLedGreenPct`, `kLedBluePct`), like the Night light.

### Synth

- **Voices:** voices 1 to 3 hold the three notes of the chord. Voice 0 is left alone because the switching sound is still playing on it when the program starts.
- **Chords (5):** the I, vi, IV, V and iii chords of C major, in close voicings, so that from one chord to the next at most two voices move and by a step or two (all three move only from F to G, by a step each). The pot visits them in this order: **C** (G4 C5 E5), **Am** (A4 C5 E5), **F** (A4 C5 F5), **G** (B4 D5 G5), **Em** (G4 B4 E5). Em shares two notes with C and one with Am. Any order of switching sounds smooth, because no voice ever jumps by more than a fourth. The tests check that.
- **Switching:** a voice whose note does not change keeps sounding; only the voices that move are started again, and they swell in from a quiet start (volume 40 up to 85 over 0.5 s), so a chord change is a soft swell and not a gap. A pitch glide between the notes would be smoother still, but needs a change in the sound engine, and is open.
- **Tone:** a soft triangle at a low volume (85, so that three voices at full loudness stay inside the output range). The three voices are detuned by a few tenths of a percent (0, +0.3, -0.3 %) so that they beat slowly (about 2 Hz) and shimmer instead of sounding as three locked tones. The sound lasts eight minutes; a voice that has run out is started again.
- **Start:** chord C at loudness 190, with the first notes swelling in from the first moment.
- **LEDs:** both LEDs take the chord's colour (C warm orange, Am magenta, F green, G blue, Em yellow-green); LED 2 sits 160 steps (about 31 degrees) further round the colour wheel. While you choose the chord the two LEDs **breathe against each other** (one swells while the other dims, a 4 s cycle), at a brightness that follows the loudness. While you set the loudness they **hold steady** at the loudness, so the level can be read. When the chord changes the colour **glides** to the new one the short way round the wheel (about 0.3 s) instead of jumping.

### Drums

- **Voices:** one per drum: 0 kick, 1 snare, 2 hi-hat, 3 tom.
- **Clock:** 16 steps per loop; each pattern has its own tempo (the length of one sixteenth). Every hit starts on a step. A new pattern, and its tempo, takes effect at the next step.
- **Patterns (5),** chosen to be clearly different in tempo, density and drums:

  | # | Name | Tempo | Kick | Snare | Hat | Tom |
  |---|------|-------|------|-------|-----|-----|
  | 0 | **House** | 125 BPM (120 ms) | four on the floor | 2 and 4 | off-beats | none |
  | 1 | **Rock** | 100 BPM (150 ms) | 1, 3 and the "and" of 3 | 2 and 4 | steady eighths | none |
  | 2 | **Breakbeat** | 88 BPM (170 ms) | broken (steps 0, 3, 10) | 2, 4 and a ghost note | all sixteenths | a fill at the end |
  | 3 | **Slow** | 65 BPM (230 ms) | steps 0 and 6 | step 8 only | light, every 4th | one at the end |
  | 4 | **Tribal** | 150 BPM (100 ms) | steps 0 and 8 | steps 6 and 14 | none | six toms carry the groove |

  The data is in `DrumPatterns.cpp` (bit i = step i); the tests pin it.
- **Sounds:** the kick (falling triangle sweep 600 to 250 Hz), the snare (a short body, then noise), a hi-hat (a short high burst of noise) and a tom (a slower, lower triangle sweep). Balance at full loudness: kick 255, snare 200, hat 120, tom 220 (of 255), scaled by the loudness.
- **Start:** pattern 1 (Rock) at loudness 200, after 400 ms of silence so that the audio output is awake.
- **LEDs:** both LEDs glow in the pattern's colour (house blue, rock green, breakbeat magenta, slow yellow, tribal cyan), dimly while you choose, and as bright as the loudness while you set it. Over the glow the drums flash: **kick red and tom orange on LED 1, snare yellow and hat white on LED 2**, each fading in 55 to 160 ms.

### Sounds when switching

Night light: one soft low note. Synth: a soft rising chord (C E G). Drums: three quick tom hits.

**Cut from the old line-up:** Colour studio, Dice, Safe cracker, the combined Groove with its 8 synth presets and 8 beats, the selection mode, the selection sounds and the shared random generator. The git history and the tag `six-programs` have the first ones; the Groove is in the commit before this split (`d89a61b`).

**Open:** all timings, colours, notes and gains are untuned starting values, to be adjusted by ear and eye on the box. Whether the CPU copes with four voices is unmeasured (the audio bring-up mode counts loop passes for that); the Synth uses three, the Drums up to four. The tones and drums need to be heard on the real speaker.

---

# Design: the six-program concept (old, superseded)

Status: concept from the owner. **Implemented once** (tag `six-programs`) and then reduced to the two programs above.

## Idea

The box gets a **potentiometer** and a **speaker**. The button's long press becomes the global way into a **program-selection mode**. Each of up to **six programs** can use the LEDs, speaker, pot and button in its own way.

## Interaction model

| Situation | Input | Result |
|-----------|-------|--------|
| In any program | **Long press** | Enter program-selection mode. Reserved globally. Programs may not use it. |
| In any program | Short press, pot | Free for the program to use |
| Selection mode | Turn pot | Cycle through the six programs |
| Selection mode | **Short or long press** | Select the highlighted program and start it |

### Selection feedback

- The six LED colour channels (2 LEDs x R, G, B) stand for the six programs, one channel each. The channel of the program under the pot flashes.
- Each program also has a **distinct, pleasant sound** (variations of beeps, sweeps, ticks and so on), played when the pot moves onto it, so it can be told apart by ear.

Proposed mapping, to be confirmed:

| Program | LED channel | Pin (after rewiring) |
|---------|-------------|----------------------|
| 1 | LED 1 red | 4 |
| 2 | LED 1 green | 5 |
| 3 | LED 1 blue | 15 |
| 4 | LED 2 red | 10 |
| 5 | LED 2 green | 12 |
| 6 | LED 2 blue | 14 |

## Program line-up (draft)

| Slot | Program | Status |
|------|---------|--------|
| 1 | **Colour studio** (default at power-up): pot sets colour or brightness of one LED at a time, short press steps through the editing states | Accepted, see spec |
| 2 | **Rhythm machine**: two overlaid patterns with a volume each, edited with the pot | Accepted, see spec |
| 3 | **Synth**: the pot is a live keyboard, pot steps trigger notes, short press = switch instrument, colour follows the note | Accepted, see spec |
| 4 | **Safe cracker**: find a hidden 3-number combination with the dial, hot/cold hints, press to try each number, fanfare when the safe opens | Accepted, see spec |
| 5 | **Dice**: pot = number of options (2 to 6), press to roll, a light hops over the colour channels and slows down with ticks, lands with a jingle | Accepted, see spec |
| 6 | **Night light**: pot = brightness, press toggles moon and sun colours, 20 min timer then slow fade-out, silent | Accepted, see spec |

Candidates for slots 1 and 2: Simon memory game, metronome/heartbeat, reaction game.

The old light shows (RGB, YMC, sweeps, random, moon/sun) are no longer a program. Their colour sweep code can be reused inside the new programs.

## Selection mode (draft)

### Entering

- **Trigger:** the button is held for 2 s in any program. The cue plays the moment the 2 s threshold is reached, while the button is still held: a short rising chirp, and a quick sweep of light through the six channels like a menu opening (about 300 ms).
- **The release is swallowed:** letting go of the button after that hold does not count as a press anywhere.
- **The running program is paused**, not left. Its state stays intact.

### While selecting

- **Zones:** the pot range is split into six equal zones, one per program, in the channel order of the table above. Each border has hysteresis (starting idea: a band of about 16 of the 1024 ADC counts) so noise does not flip the selection.
- **Start (decided):** the zone under the pot is highlighted immediately, with no extra step.
- **Highlight:** only the channel of the highlighted program lights. It pulses softly at about 2 Hz (decided). All other channels are dark.
- **Sound (decided):** entering a zone stops the previous sound and starts that program's selection sound. It repeats every ~2 s while the pot rests on the zone, and the pulse keeps in time with it.
- **Timeout (decided):** after 30 s without a button press or a real pot movement, the box returns to the program it came from, state intact, with a short cue.

### Selecting

- **Select on press-down (decided in this draft):** a short or a long press both select the highlighted program the moment the button goes down, so the distinction does not matter. The following release is swallowed, so it is not counted as the new program's first press.
- **Confirmation:** the selected channel lights fully with a short blip, about 150 ms, then the program starts.
- **A different program** starts clean from its own start state.
- **The same program as the running one** resumes where it was. This doubles as a way to cancel.

### Selection sounds (proposal)

Six clearly different sounds, each about half a second to a second long, themed after its program. Pitches and timings are tuned by ear on the real speaker.

| # | Program | Sound |
|---|---------|-------|
| 1 | Colour studio | Gentle rising two-note "bloop" (up a third), warm |
| 2 | Rhythm machine | Short beat: a low thump and two ticks ("boom, ta-ta") |
| 3 | Synth | Quick four-note pentatonic arpeggio, going up |
| 4 | Safe cracker | A few accelerating ticks ending in a soft chime |
| 5 | Dice | A rattle of short noise clicks, ending in a low drop |
| 6 | Night light | One soft, low, long note with a slow decay, quiet |

### Implementation notes

- The long-press detector runs in the main loop of every program. No program may block, or the 2 s threshold would be late.
- Programs expose pause and resume hooks, as well as start. Programs with timers (Night light's 20 minutes) freeze their clocks during a pause.
- Power-up starts program 1 directly, with no start-up animation and no selection step (decided).

## Program specs (draft)

### Program 1: Colour studio

The pot paints the two LEDs. A short press steps through five states, then wraps around.

| State | Pot controls | Flashing LED |
|-------|--------------|--------------|
| A | Colour of LED 1 | LED 1 |
| B | Brightness of LED 1 | LED 1 |
| C | Colour of LED 2 | LED 2 |
| D | Brightness of LED 2 | LED 2 |
| E | Nothing (no-modification mode) | none, both LEDs steady |

- **Edit flash (decided):** the LED being edited flashes at about 1.5 Hz, on for roughly 75 % of each cycle and dipped to about 20 % of its brightness for the rest. The colour stays readable at all times, and the dip shows that it is in edit mode.
- **Colour sweep:** the pot's one dimension maps linearly onto a path through the RGB spectrum (a hue sweep at full saturation). Decided: a plain hue wheel (red, yellow, green, cyan, blue, magenta) at full saturation, with no white or off end.
- **Brightness:** scales the colour. Use a gamma curve so the pot feels even to the eye, and keep in mind that 8-bit PWM loses colour accuracy at low brightness.
- **Pot behaviour on state change (decided):** the value jumps to the pot position immediately, with no pickup logic. The pot always feels live.
- **Defaults (decided):** LED 1 is orange (hue about 30 degrees on the wheel, roughly RGB 255, 128, 0) and LED 2 is cyan (hue 180 degrees, RGB 0, 255, 255), both at about 50 % brightness. "50 %" means the middle of the brightness scale as the pot would give it, through the same gamma curve, not 50 % PWM duty. Both colours are on the pot's hue wheel, so the first edit does not change the character of the colour. The orange and cyan match the rhythm machine's LED colours.
- Starts in state E (steady) after power-up or entering the program. Settings are **not** saved, so every power-up begins from the same default colours (decided, see the global decisions).
- No sound is required. A tiny tick on each state change is an option.
- **Implementation notes:** `ColourStudio.cpp`. Silent for now (no tick). The brightness range has no dim floor: the bottom of the pot is fully dark, and in the edit state the dip of a dark LED is invisible, so judge on the box whether a floor is wanted. The hue is `pot * 1536 / 1024`, so the pot's top end lands just before red, not on it. After the selection mode, the pot does not repaint the edited value until it is moved again, so choosing the same program never changes the colour by accident. The edit flash is anchored to the press.

### Program 2: Rhythm machine

Two rhythm patterns play together, so layering them makes the interest.

| State | Pot controls |
|-------|--------------|
| 1 | Pattern A |
| 2 | Pattern B |
| 3 | Volume of pattern A |
| 4 | Volume of pattern B |

A short press steps through the four states and wraps around.

- **Patterns:** one pot dimension cannot edit steps individually, so each pattern is chosen from a bank of simple presets (for example 16-step patterns), ordered sparse to busy so the pot sweep feels like "more and more". Fixed tempo, no tempo control, for now.
- **Voices:** the two patterns use clearly different sounds (for example low thump and high tick) so the overlay is audible.
- **LEDs:** each pattern flashes its own colour on the LEDs on every hit, so the picture and the sound match. The pattern being edited is shown by an LED brightness hint (its LED is brighter or holds longer), and the volume states use a different flash shape (decided, details to tune on the box).
- **Pot behaviour on state change:** jumps immediately, same as program 1.

### Program 3: Synth

The pot acts as an always-live keyboard.

- **Scale (decided):** major pentatonic over 3 octaves, which makes 15 notes. Any sweep sounds good. Proposed start: C4 (C D E G A, repeated up to A6). The absolute range is to be tuned on the real speaker. A 0.7 inch speaker is weak at low pitches, so the range will probably start an octave higher (about C5).
- **Triggering (decided):** each time the pot crosses into a new scale step, a note plays and decays. Sweeping plays a run. Holding the pot still lets the sound fade to silence. The button is not needed to play, so the reserved long press does not clash.
- **Step detection:** the pot range is split into 15 zones with hysteresis at each boundary, so noise on the ADC does not retrigger a note while the pot rests near an edge. The same note is not retriggered.
- **Short press (decided):** switches to the next instrument, wrapping around, and plays that instrument's demo note so you hear what you got.
- **Instruments (decided, four):**

  | # | Instrument | Character | Voices used |
  |---|------------|-----------|-------------|
  | 1 | Beep | Clean square, short decay | 1 |
  | 2 | Pluck | Fast attack, quick decay | 1 |
  | 3 | Bell | Two detuned voices with a long decay | 2 |
  | 4 | Pad | Slow attack, sustained, with vibrato | 1 |

  Exact waveforms, envelopes and detune amounts are to be tuned by ear on the box.
- **Polyphony:** there are two voices. Beep, Pluck and Pad are one voice, so a new note can overlap the tail of the previous one. A new note takes the older voice. Bell uses both voices, so it is effectively one note at a time.
- **LEDs (decided):** both LEDs show the hue of the current note, mapped across the 15 notes around the hue wheel, and their brightness follows the note's envelope (loud = bright, fading out with the sound). At rest the LEDs are dark.
- **Start state:** instrument 1 (Beep).
- **Not used:** the button's long press (reserved), pot hold for anything else.
- **Implementation notes:** `Synth.cpp`, all values untuned starting points.
  - **Notes:** C5 D5 E5 G5 A5, then the same one and two octaves higher (523 Hz to 3520 Hz), so the range starts an octave above the proposal because of the small speaker. The pot is 15 zones with the usual hysteresis.
  - **Base-note sounds:** an instrument is a few steps in flash whose frequencies are per-mille of the note (`AudioCore::play(..., baseHz)`), so four instruments serve all 15 notes without tables of 60 sounds.
  - **Instruments:** Beep (square, 40 ms plus a 200 ms decay), Pluck (6 ms attack, 250 ms decay, 25 % pulse), Bell (two triangle voices, the second 0.7 % higher, 1 s decay), Pad (140 ms attack, about 0.7 s of +-0.8 % vibrato, 400 ms release).
  - **Voices:** single-voice instruments alternate between the two voices, so a new note takes the older one and the tail of the previous one keeps sounding. The Bell takes both.
  - **LEDs:** both show the hue of the note (15 steps round the wheel, C5 red) at the brightness of the loudest voice's envelope, through gamma. At rest they are dark.
  - **Power:** every note keeps the audio output awake for 3 s, so a run of notes has no wake-up delay. This costs the carrier current (estimated 7 to 10 mA) while playing and for 3 s after.
  - **Audition:** `make -C tools sounds` renders every instrument as a single note (`synth_<name>_note`, the C6 demo note) and as a run up and down the scale (`synth_<name>_run`), using the same data as the firmware (`SynthSounds.cpp`).
  - **Selection mode:** after choosing the program again, the pot plays nothing until it is moved.

### Program 4: Safe cracker

The box hides a combination of **3 numbers**, each a position of the pot. Find them in order, like a real safe.

- **Round:** number 1, then 2, then 3. After number 3 the safe opens with a fanfare, and a new random combination is drawn.
- **Combination:** three random positions, kept apart by a minimum separation (starting idea: at least 15 % of the pot range between any two) so they are not trivially adjacent. The positions stay hidden until found.
- **Seed (new):** the random numbers must not repeat on every power-up. Seed `randomSeed()` from the ADC noise combined with the timing of the first button press. This also removes the old "unseeded rand()" quirk for this program. (Implemented as the shared `Random` class, see Dice below.)
- **Hint (decided: smooth everywhere):** the distance from the pot to the current target drives two cues across the whole pot range:
  - **LED 1** runs along the hue wheel from cold blue (far) through cyan, green and yellow to hot red (near).
  - **Ticks** from the audio engine's click voice speed up as the distance shrinks. Starting idea: about one tick per second far away and around twenty per second right at the target. To be tuned by ear.
- **Inside the hit window:** a small zone around the target (starting idea: about 4 % of the pot range, to be tuned for a child) where the cue is at its maximum (full red, a steady fast tick).
- **Short press = try the current position:**
  - **Inside the window:** a right-sounding click or chime, and the next number becomes the target.
  - **Outside the window (decided: soft 'nope', no penalty):** a short low buzz and a brief flash. Nothing is lost, so a child can mash the button.
- **LED 2 = progress (decided):** dark at the start, then one visible step per found number (starting idea: dim, medium, full, or a colour per number). The exact look is to be tuned on the box.
- **Opening the safe:** a rising fanfare of notes, and both LEDs run a short celebration sweep. Then a new combination is drawn and play continues.
- **Long press:** reserved, enters program selection. The current combination is forgotten when leaving.
- **Implementation notes:** `SafeCracker.cpp`, all values untuned starting points in `Config.h`.
  - **Combination:** three positions drawn from 30 to 993 of the pot's 0 to 1023 counts, at least 154 counts (15 %) apart, by redrawing until the rule holds. The hit window is 20 counts either side (about 4 % in total). The hint uses the smoothed pot value.
  - **Hint:** LED 1 hue is linear in the distance beyond the window, from red (inside) to blue (512 counts or more away), through yellow, green and cyan, at one fixed brightness. Ticks (voice 0) come every 50 ms inside the window and every 1000 ms from 512 counts away, linear in between, and the interval follows the pot at once.
  - **Wrong try:** a low buzz (voice 1) and LED 1 flashing white for 150 ms. Nothing is lost, and the hint continues.
  - **Found:** a two-note chime (voice 1), and LED 2 (gold) steps up in three levels, 50, 130 and 255 of 255. Only the current number counts, so the previous position no longer opens.
  - **Opening:** a four-note fanfare, and for 1.2 s both LEDs run three turns round the hue wheel, half a turn apart. Ticks and presses wait. Then a new combination is drawn and LED 2 goes dark.
  - **Selection mode:** timers stand still, and choosing the same program keeps the combination and progress. Choosing another program and coming back draws a new combination.

### Program 5: Dice

A die with 2 to 6 sides, shown as a roulette over the box's six colour channels.

- **Channels as options (decided):** option 1 to 6 are the six colour channels in the order LED 1 R, LED 1 G, LED 1 B, LED 2 R, LED 2 G, LED 2 B. A die with N sides uses the first N channels.
- **Choosing N (decided):** the pot selects N from 2 to 6 (five zones, with hysteresis at the borders so noise does not flip N). While idle, the first N channels glow dimly as a preview, and a tick plays on each change, so turning the pot visibly adds and removes lights.
- **Short press = roll.**
  1. The winner is drawn first, uniformly from the N options with the seeded random generator (the same seeding as Safe cracker, see program 4). A plain modulo is acceptable because its bias is negligible for N up to 6.
  2. A single bright light hops from channel to channel over the N channels, with a tick on each hop. The hop interval starts short (starting idea: about 40 ms) and grows to about 400 ms, so the wheel slows down like a roulette ball. The number of hops is chosen so that the last hop lands exactly on the winner, and the whole roll lasts about 3 seconds.
  3. The winner stays lit, and a jingle plays whose last note depends on the winner: a rising pentatonic step per option (decided), so the result can be told by ear as well.
- **During a roll:** short presses are ignored until it finishes (decided). A long press still leaves the program, because it is reserved.
- **After the roll (decided):** the winner stays lit until the next press. Turning the pot returns to the dim preview for the new N, and the next press rolls again.
- **Voices:** ticks use the audio engine's click voice and the jingle uses a note voice.
- **Start state:** the dim preview for the N under the pot's current position.
- **Implementation notes:** `Dice.cpp`, `Random.cpp`.
  - **Random numbers:** the shared `Random` generator (xorshift32) is mixed at the first button press, from the press time and the raw ADC value, and handed to programs in `Ctx`. Safe cracker will use the same one. Host tests are deterministic.
  - **Roll length:** 15 to 20 hops (the count that lands on the winner), each light staying `40 + 360 * (i / (hops - 1))^2` ms, so 40 ms for the first and 400 ms for the last. Together with a 150 ms wind-up on the first light the roll takes about 2.6 to 3.4 s. The wind-up gives a cold audio output time to wake (about 120 ms), so no tick is lost.
  - **Sounds:** a tick per light (voice 0) and the six result jingles (voice 1): a lead-in note and then C5, D5, E5, G5, A5 or C6 for options 1 to 6. All untuned, audition with `make -C tools sounds-speaker`.
  - **Pot during a roll:** ignored, including turns made during the roll (the result is not replaced when the roll ends). After the selection mode, the pot does not change N until it is moved again.
  - **Preview brightness:** PWM value 30 of 255 (`cfg::kDicePreviewLevel`), to be judged on the box.

### Program 6: Night light

A calm bedside lamp. It is silent.

- **Pot = brightness.** The lowest end of the pot is a very dim glow, not fully off, so the box can still be found in the dark. Apply a gamma curve so the pot feels even to the eye. At low brightness the 8-bit PWM loses colour accuracy, which matters for the pastel `MOONLIGHT` mix, so check the dimmest setting by eye on the box.
- **Short press = toggle mood (decided):** moon, sun, moon, sun, ... Moon is `MOONLIGHT` (0x867E73), sun is `SUNLIGHT` (0xFFB54C), both from the original sketch.
- **LEDs (decided):** both LEDs show the same colour, for the most light.
- **Sound (decided):** none, not even on a mood change. The audio engine's output stays idle in this program, so there is no hiss or whine from the speaker.
- **Fade-out (decided):** after 20 minutes without input, the brightness fades to off over about one minute. The 20 minutes are a constant in the code. Any short press or a real pot movement restores the light at the pot's brightness. Small ADC noise must not count as a pot movement, so use a movement threshold. Timing uses `unsigned long` milliseconds (20 minutes is 1,200,000 ms, which does not fit in the old 16-bit `int`).
- **Start state:** moon, at the brightness of the pot's current position.
- **Long press:** reserved, enters program selection.
- **Implementation notes:** `NightLight.cpp`. Brightness is the pot value through the gamma table, never below level 4 of 255 (`cfg::kNightMinLevel`), and each colour channel is scaled by it. The idle clock freezes while the selection mode is open. Choosing another program and coming back starts clean (moon, new timer). At the dimmest setting the colour is only roughly right (the smallest channel is 1 of 255), so the glow's tint has to be judged on the real box.

### Program 2: pattern bank (draft, to tune by ear)

Each pattern is **16 steps** (one bar of 16th notes), as a 16-bit mask. The pot selects from a bank of **8 presets**, so each bank has 8 pot zones (with hysteresis, like the selection mode). Zone 0 is empty (silent), so a pattern can be muted by the pot. Zones are ordered from sparse to busy, so a sweep reads as "more and more".

**Bank A, low "thump" voice** (starting set):

| Zone | Steps (step 1 first) | Hits | Bit mask (bit 0 = step 1) |
|------|----------------------|------|------|
| 0 | `................` | 0 | `0x0000` |
| 1 | `x...............` | 1 | `0x0001` |
| 2 | `x.......x.......` | 2 | `0x0101` |
| 3 | `x...x...x...x...` | 4 | `0x1111` |
| 4 | `x..x..x...x.x...` | 5 | `0x1449` |
| 5 | `x.x...x.x.x...x.` | 6 | `0x4545` |
| 6 | `x.xx..x.x.xx..x.` | 8 | `0x4D4D` |
| 7 | `x.xx.x.xx.x.xx.x` | 10 | `0xB5AD` |

**Bank B, high "tick" voice** (starting set):

| Zone | Steps (step 1 first) | Hits | Bit mask (bit 0 = step 1) |
|------|----------------------|------|------|
| 0 | `................` | 0 | `0x0000` |
| 1 | `....x.......x...` | 2 | `0x1010` |
| 2 | `..x...x...x...x.` | 4 | `0x4444` |
| 3 | `x.x.x.x.x.x.x.x.` | 8 | `0x5555` |
| 4 | `x.xxx.x.x.x.x.x.` | 9 | `0x555D` |
| 5 | `x.x.xxx.x.x.xxx.` | 10 | `0x7575` |
| 6 | `x.xx.xxx.xx.xxx.` | 11 | `0x76ED` |
| 7 | `xxxxxxxxxxxxxxxx` | 16 | `0xFFFF` |

Both banks are starting ideas, written with the aim that overlaid pairs work musically. They have not been heard yet, so expect to rewrite entries after listening on the box.

**Decided for the pattern bank:**

- **Tempo:** fixed 100 BPM. A 16th-note step lasts 150 ms (60000 / 100 / 4).
- **Length:** both patterns are 16 steps, so they stay locked together.
- **Banks:** separate bank per voice (A low thump, B high tick), 8 presets each.
- **LEDs:** pattern A flashes LED 1 and pattern B flashes LED 2, each in its own colour. Starting idea: warm orange for A, cool cyan for B, to be tuned on the box. The editing-state hints (brightness, flash shape) from the program 2 spec above apply on top of this.
- **Timing:** the step clock must not drift. Use `unsigned long` timestamps and advance the next-step time by exactly one step each time (`next += 150`), not "now + 150".
- **Start state:** both zones at a mid-density preset, for example bank A zone 3 and bank B zone 2, with both volumes at a middle value, so the first listen sounds like a rhythm.
- **Implementation notes:** `Rhythm.cpp`, all values untuned starting points in `Config.h`.
  - **Start:** state 1 (pattern A), the presets above, volume level 180 of 255. The pot edits nothing until it is moved, so the first listen is the default rhythm. The first step comes 200 ms after the start so the audio output is awake.
  - **Audition:** `rhythm_default` (the start state), `rhythm_sparse` and `rhythm_busy` render two bars of the overlay with the firmware's tables (`RhythmPatterns.cpp`).
  - **Drums:** pattern A is the existing kick sound (falling triangle sweep) on voice 0, pattern B the existing noise tick on voice 1. Both are untuned, and the tick is very short.
  - **Volume:** the pot gives a level of 0 to 255, squared into the voice gain (`level * level / 255`), so the lower half is not nearly as loud as the upper half. Volume A is the gain of voice 0 and volume B of voice 1. The gains go back to full while the selection mode is open (its sounds use the same voices) and are restored on return.
  - **Step clock:** a 16th note is 150 ms and the next step time advances by exactly 150 ms, which a test checks over 8 minutes with a slow loop. While the selection mode is open the beat stands still.
  - **LEDs:** pattern A flashes LED 1 orange, pattern B LED 2 cyan, each flash decaying linearly. An ordinary flash peaks at 110 of 255 and lasts 110 ms. **The edited pattern** flashes at 255 and lasts 220 ms. **In a volume state** the edited LED keeps a steady glow of 20 and its flash peak follows the volume (60 to 255).
  - **Power:** every hit keeps the audio output awake for 3 s, so no hit is late. With both patterns on preset 0 the output goes quiet.
  - **After the selection mode:** the pot edits nothing until it is moved again. Choosing another program and coming back starts from the defaults.

## Sound engine finding: volume and two voices

Two requirements of the rhythm machine are a problem for `tone()`:

- `tone()` produces a fixed-loudness square wave, so there is **no volume**.
- `tone()` plays **one** tone at a time, so two overlaid patterns can't both sound.

Decided: do not use `tone()`. After LED 1 blue leaves pin 9, Timer 3 is free, and its output OC3A is on pin 9 (checked on the PJRC C pin card: PC6 = OC3A). Run Timer 3 as a fast PWM "DAC" (8 bit) and compute the audio in a small timer interrupt:

- two voices mixed in software, each with its own amplitude, which gives real volume control and layering;
- noise and pitch sweeps for drum-like sounds, useful for the dice, safe cracker and synth too;
- cost: custom code that has to be tuned on the real hardware, and a CPU load from the interrupt (probably fine at about 8 to 16 kHz sample rate, but not measured).

This puts the **speaker on pin 9** (decided), not pin 7 or 8. The speaker is an 8 ohm micro speaker (0.7 inch) driven directly through a series resistor and a DC-blocking capacitor, see [hardware.md](hardware.md#speaker-circuit-decided-direct-drive).

**Consequences of a tiny, directly driven speaker for the sound design:**

- **Quiet by design.** Only a few milliwatts. The engine should use the full 8-bit range for the loudest sound and scale the others down, so the loud state is as loud as the hardware allows.
- **Little bass.** A 0.7 inch speaker is weak below a few hundred hertz (part-dependent, not verified). The "low thump" of the rhythm machine should therefore be a short falling sweep that starts higher (a few hundred hertz) rather than a true low note, so it still reads as a kick. The Synth range, which starts around C4 (262 Hz), should probably start an octave higher. Both are to be tuned by ear.
- **No pops.** Start and end each sound with a duty-cycle ramp from and to 50 %, and put pin 9 in high impedance when the audio is idle.

## Hardware used

LED 1 blue moves from pin 9 to pin 15, which frees Timer 3 for `tone()`. Pot on pin 21 (`A0`). Speaker on a free digital pin. See [hardware.md](hardware.md).

## Firmware architecture implications

These follow from the concept and from [firmware.md](firmware.md). They are proposals.

1. **No blocking `delay()`.** Every program must be a non-blocking state machine that is called from `loop()` with the current time, so that the button, pot and sound are always serviced. The current shows are all blocking and must be rewritten.
2. **Button handling in the main loop.** Debounce and detect short and long press in software with `unsigned long` timestamps, not in the ISR. The 3 s hold in the current code is the starting point for the long-press threshold, which is still to be chosen.
3. **Swallow the release.** After a long press has entered selection mode, its button release must not count as "select".
4. **Pot reading.** Smooth the ADC value and apply hysteresis at the six zone boundaries so the selection doesn't flutter between neighbours.
5. **One sound voice.** `tone()` plays one tone at a time on the AVR. Sounds are sequences of (frequency, duration) steps, played by a small non-blocking player. Selecting a new program stops the previous sound.
6. **Program interface.** For example a `Program` struct with `enter()`, `update(now)` and `leave()` function pointers, and a table of six. Keep RAM small (2.5 KB total).
7. **Existing behaviour.** Party mode currently uses the long press. That conflicts with the reserved long press, so party mode and the current shows must be dropped or turned into programs (open decision in the [roadmap](roadmap.md)).

## Decisions

- **Long press:** 2 s, with a cue (chirp and flash) confirming entry into selection mode.
- **Old party mode and 10 s idle blinker:** dropped.
- **Power-up:** the box starts in program 1 (Colour studio).
- **No start-up animation** (the old R, G, B, Y, M, C fade is dropped).
- **No settings persistence:** nothing is stored in EEPROM, so every power-up starts from defaults. This keeps the firmware simpler and avoids EEPROM wear.

## Open questions

- Program 2: the pattern entries and the LED colours are untested starting values.
- Program 1: whether the pot's brightness range has a dim floor (so an edited LED can never go fully dark) or goes down to off.
- Where the speaker sits in the metal case, and the sound hole.
- The actual resistor value (about 120 ohm to start), found on a breadboard.
- Selection sounds: the actual notes and timings, to be tuned by ear.
