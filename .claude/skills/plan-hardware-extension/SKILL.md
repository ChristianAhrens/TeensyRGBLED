---
name: plan-hardware-extension
description: Plan adding a new peripheral (potentiometer on an ADC pin, speaker, sensor) to the Teensy 2.0 box. Produces a verified pin/timer choice, wiring, and firmware impact. Use before wiring or coding any new input or output.
---

# Plan a hardware extension

1. Capture the owner's goal: what the new part should do, and what it should control or react to.
2. Delegate the fact-finding to the `hardware-advisor` agent: candidate pins, ADC channels, timers, conflicts with pins 4, 5, 6, 9, 10, 12, 14 and the LED PWM timers.
3. Write the plan as a section in `docs/roadmap.md`, containing:
   - chosen pin(s), with the verified source for each claim
   - wiring (for a potentiometer: ends to supply and GND, wiper to the ADC pin; for a speaker: series resistor, driver and capacitor, with the reasoning)
   - firmware impact: which modes change, whether `delay()`-based animations need to become non-blocking first, and the RAM and timer cost
   - risks and open questions for the owner to check physically
   - a manual test checklist, since nothing can be tested without the hardware
4. Do not edit the firmware until the owner approves the plan.
5. Keep `docs/hardware.md` and `CLAUDE.md` pin lists in step once the plan is approved.
