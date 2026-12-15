---
name: document-hardware
description: Record physical hardware facts (pins, LED type, resistors, battery, wiring changes, photos) in docs/hardware.md and keep the docs consistent. Use when the owner reports what is inside the box or changes the wiring.
---

# Document hardware

1. Read `docs/hardware.md` and the open "to be verified" list in it.
2. Take the facts the owner gave you, and **only** those. Don't fill gaps with typical values.
3. Update the pin table, and any list of used pins in `CLAUDE.md`, so they match.
4. Move resolved items out of "to be verified". Add new open questions for anything the owner mentioned but couldn't specify.
5. If a photo or diagram is supplied, store it under `docs/images/` and link it.
6. Add a `CHANGELOG.md` entry for wiring changes.
7. If the change affects firmware pin definitions, tell the user which constants in the sketch need to change. Don't edit the sketch from this skill.
