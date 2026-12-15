---
name: review-firmware
description: Review changes to the Teensy sketch for embedded-specific bugs, such as 16-bit int overflow, ISR misuse, blocking calls, pin and timer conflicts, and RAM use. Use before committing firmware changes.
---

# Review firmware

Review `git diff` (or the file named by the user) against this checklist:

1. **Types.** `millis()` stored in `int` or `short`? (16-bit `int` wraps at about 32 s.) Unsigned subtraction used for timeouts?
2. **ISRs.** Only flag-setting? No `delay`, `rand`, `Serial`, `analogRead`? Shared variables `volatile`? Multi-byte reads from the main loop guarded against torn reads (`noInterrupts()`/`interrupts()`)?
3. **Blocking.** New `delay()` calls that would starve the button, ADC or speaker?
4. **Pins.** Any pin used twice, or any pin outside `docs/hardware.md`? `tone()` vs `analogWrite()` timer conflicts?
5. **Colour maths.** Channel values clamped to 0–255? Overshoot in loops (`<= 255` then writing 256)?
6. **Memory.** `String`, heap, big RAM arrays? Prefer `const` data in flash (`PROGMEM`).
7. **Behaviour.** Does the diff change documented behaviour in `README.md` without saying so?
8. **Docs.** Are `docs/firmware.md`, `docs/hardware.md` and `CHANGELOG.md` updated?

Output: findings ordered by severity, each with file:line, the failure scenario, and a suggested fix. Say explicitly if nothing was found. Be clear about which findings come from reading only and which from compiling.
