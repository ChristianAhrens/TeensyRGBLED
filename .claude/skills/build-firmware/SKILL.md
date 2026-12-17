---
name: build-firmware
description: Compile-check the Teensy 2.0 sketch and report errors and memory use. Use after editing Teensy_RGB_LED.ino or when asked whether the firmware builds.
---

# Build firmware

0. Always run the host tests first: `make -C test`. They cover the pure logic and need only a C++ compiler. They do **not** compile the AVR-specific code, so say that explicitly when reporting.

1. Check what toolchain exists: `which arduino-cli arduino teensy_post_compile`, and look for `/Applications/Arduino.app` or `~/Library/Arduino15`.
2. If `arduino-cli` has a Teensy AVR core that offers Teensy 2.0 (check `arduino-cli board listall | grep -i teensy`), compile with the matching FQBN, for example:
   `arduino-cli compile --fqbn <fqbn-for-teensy2> Teensy_RGB_LED --build-path build`
   Do not guess the FQBN. Take it from `board listall`.
3. If no toolchain is installed, **say so**. Don't claim the sketch compiles. Offer the manual Arduino IDE steps from `docs/building.md`.
4. Report: success or failure, errors with line numbers, and flash/RAM usage (the ATmega32U4 has 2.5 KB of RAM, which is tight).
5. Never flash. There is no board on this machine. Build output goes in `build/`, which is git-ignored.
6. If you found a working command line, record it in `docs/building.md` and tick the roadmap item.
