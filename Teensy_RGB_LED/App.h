// Mode manager: runs one program, or lets the user select one.
// Follows docs/design.md (selection mode) and docs/architecture.md.
#ifndef APP_H
#define APP_H

#include <stdint.h>
#include "Button.h"
#include "Pot.h"
#include "Leds.h"
#include "Program.h"

class App {
 public:
  enum Mode { RUN, ENTRY, SELECT, CONFIRM };

  App();
  void begin(unsigned long now);     // starts program 1, reads nothing from storage
  void update(unsigned long now);    // call every loop pass

  // For tests and debugging.
  Mode mode() const { return mode_; }
  uint8_t currentProgram() const { return current_; }
  uint8_t highlighted() const { return zone_; }
  const Leds &leds() const { return leds_; }

 private:
  Ctx makeCtx(unsigned long now, bool shortPress);
  void enterSelect(unsigned long now);
  void leaveSelect(unsigned long now, uint8_t program);

  Mode mode_;
  uint8_t current_;      // running (or paused) program
  uint8_t zone_;         // highlighted program in the selection mode
  uint8_t chosen_;       // program being confirmed
  unsigned long modeSince_;
  unsigned long lastActivity_;
  unsigned long lastPotRead_;
  ButtonLogic button_;
  PotLogic pot_;
  Leds leds_;
};

#endif
