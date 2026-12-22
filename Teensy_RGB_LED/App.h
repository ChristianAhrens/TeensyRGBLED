// Mode manager: runs one of the three programs, and switches to the next on a
// long press. Follows docs/design.md and docs/architecture.md.
#ifndef APP_H
#define APP_H

#include <stdint.h>
#include "Button.h"
#include "Pot.h"
#include "Leds.h"
#include "Program.h"
#include "Audio.h"
#include "Sounds.h"

class App {
 public:
  enum Mode { RUN, SWITCH };   // SWITCH: the short flash while the next program starts

  // 'audio' may be 0 (no sound), for example in tests.
  explicit App(Audio *audio = 0);
  void begin(unsigned long now, uint8_t program = 0);   // 'program' is for tests, the box starts on 0
  void update(unsigned long now);    // call every loop pass

  // For tests and debugging.
  Mode mode() const { return mode_; }
  uint8_t currentProgram() const { return current_; }
  const Leds &leds() const { return leds_; }

 private:
  Ctx makeCtx(unsigned long now, bool shortPress, bool potMoved = false);

  Mode mode_;
  uint8_t current_;      // running program, or the one being started
  unsigned long modeSince_;
  unsigned long lastPotRead_;
  bool prepared_;        // the audio was woken by the current long hold
  Audio *audio_;
  ButtonLogic button_;
  PotLogic pot_;
  Leds leds_;
};

#endif
