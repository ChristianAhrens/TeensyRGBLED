# Firmware

> **This page describes the 2017 firmware**, which the new skeleton replaced. The current structure is in [architecture.md](architecture.md), and the target behaviour in [design.md](design.md). The quirks below were the reasons for the rewrite: the new code uses `unsigned long` timestamps, has no `delay()` and polls the button instead of using an interrupt.

Single sketch: `Teensy_RGB_LED/Teensy_RGB_LED.ino` (about 400 lines, Arduino C++).

## Structure

| Piece | Purpose |
|-------|---------|
| Colour macros (`RED`, `GREEN`, ..., `MOONLIGHT`, `SUNLIGHT`) | 24-bit `0xRRGGBB` colours |
| `extractR/G/B` | Split a 24-bit colour into 8-bit channels |
| `setColor_LED1/2` | Write a colour to one LED with `analogWrite`, and cache it in `g_ledPinNx_val` |
| `playRGB`, `playYMC`, `playRand` | Hard colour sequences |
| `sweepRGB` | Linear fades per channel on both LEDs |
| `sweepColor(colour, steps, stepTime, ledMask)` | Fade up to a colour and back down, on LED 1 (`0x1`), LED 2 (`0x2`) or both (`0x3`) |
| `sweepMoonSun`, `randSweep` | Composed sweeps |
| `handle_interrupt` | Button ISR on pin 6 (CHANGE) |
| `setup` / `loop` | Start-up animation, and mode dispatch |

## Control flow

1. **setup:** configure pin 6 as `INPUT_PULLUP`, attach the interrupt, play the start-up fades.
2. **Button ISR:**
   - Release (pin HIGH): pick `g_Mode = rand() % 5` and set `g_bAction`.
   - Press (pin LOW): remember the time in `g_iLastFallingInterrupt`.
3. **loop:**
   - If the button has been held down more than 3 s, toggle party mode (`g_bExcessiveAction`).
   - In party mode, call `randSweep()` continuously.
   - Otherwise, if `g_bAction` is set, run the selected mode once. `PLAY_RAND` re-arms itself, so it repeats until the next button release picks a new mode.
   - If nothing has happened for 10 s, run `randSweep()` as an attention blinker.

All animations use blocking `delay()` calls. Button events are only noticed between animations, and the hold detection can lag by up to the length of the running animation.

## Known quirks (deliberately not fixed yet)

These are documented so that a later refactor knows what to look for. Behaviour is kept as it is until the hardware extension work starts.

1. **`int` timestamps from `millis()`.** On AVR, `int` is 16 bits, so `g_iLastActionTime`, `g_iLastFallingInterrupt` and the local `iTime` wrap after about 32.8 s. A guard in `loop()` (`g_iLastActionTime > iTime`) papers over part of it. Use `unsigned long`.
2. **Unseeded `rand()`.** Every power-up plays the same "random" sequence. A floating analogue pin read through `analogRead` would make a cheap seed, and the planned ADC input could provide one. **Gone in the new firmware:** the three remaining programs (Night light, Synth and Drums) play fixed data and need no random numbers, so there is no generator at all. (The six-program version, git tag `six-programs`, had a seeded xorshift `Random`.)
3. **`sweepRGB` overshoots.** The loops run to `<= 255` and then to `>= 0`, leaving the cached values at 256 and -1 afterwards. `analogWrite` clamps, but the cache is wrong, and the next `setColor` call fixes it.
4. **`sweepColor` rounding.** Step width is integer division, so a colour like `MOONLIGHT` doesn't land exactly on its target. The loop conditions are written to still terminate.
5. **Dead code.** The `default` branch of `randSweep` is unreachable (`i % 6` covers 0–5). `setColor_*` range checks can never fail because the channels are masked bytes.
6. **Duplicate code.** `setColor_LED1` and `setColor_LED2` differ only in pins and could be a single function that takes an LED index.
7. **Mixed language.** Comments are partly German (`Tasterzustand pruefen`, `hinweisblinker`).
8. **ISR reads `digitalRead` and `rand()`.** Calling `rand()` inside an ISR is legal on AVR but not good practice. No debouncing is done, so contact bounce can retrigger the ISR.
9. **Header comment** is the stock Arduino *Fading* example text and does not describe this project.

## Ideas for a cleaner design

- Replace blocking `delay()` with a small non-blocking animation scheduler, so the button, potentiometer and speaker can all be serviced while a show runs. This is the main prerequisite for the planned extensions.
- Table-drive the LED pins and colours (`struct Led { uint8_t r, g, b; }`).
- Add button debouncing and hold detection in the main loop, not in the ISR.
