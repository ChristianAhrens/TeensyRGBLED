// Mode manager: runs one program, or lets the user select one.
// Follows docs/design.md (selection mode) and docs/architecture.md.
#ifndef APP_H
#define APP_H

#include <stdint.h>
#include "Button.h"
#include "Pot.h"
#include "Leds.h"
#include "Program.h"
#include "Audio.h"
#include "Sounds.h"
#include "Random.h"

class App {
 public:
  enum Mode { RUN, ENTRY, SELECT, CONFIRM };

  // 'audio' may be 0 (no sound), for example in tests.
  explicit App(Audio *audio = 0);
  void begin(unsigned long now, uint8_t program = 0);   // 'program' is for tests, the box starts on 0     // starts program 1, reads nothing from storage
  void update(unsigned long now);    // call every loop pass

  // For tests and debugging.
  Mode mode() const { return mode_; }
  uint8_t currentProgram() const { return current_; }
  uint8_t highlighted() const { return zone_; }
  const Leds &leds() const { return leds_; }

 private:
  Ctx makeCtx(unsigned long now, bool shortPress, bool potMoved = false);
  void enterSelect(unsigned long now);
  void leaveSelect(unsigned long now, uint8_t program);
  void playSound(const SoundRef &sound, unsigned long now);

  Mode mode_;
  uint8_t current_;      // running (or paused) program
  uint8_t zone_;         // highlighted program in the selection mode
  uint8_t chosen_;       // program being confirmed
  unsigned long modeSince_;
  unsigned long lastActivity_;
  unsigned long lastPotRead_;
  unsigned long soundStart_;   // when the current selection sound (and pulse) started
  bool prepared_;              // the audio was woken by the current long hold
  Audio *audio_;
  Random rng_;
  bool seeded_;               // the random generator got its entropy from the first press
  ButtonLogic button_;
  PotLogic pot_;
  Leds leds_;
};

#endif
