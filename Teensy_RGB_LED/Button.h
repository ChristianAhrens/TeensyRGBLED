// Debounced button with short press, long press and press-down events.
// Pure logic: time and the raw pin state are passed in, so it runs on the host.
#ifndef BUTTON_H
#define BUTTON_H

struct ButtonEvents {
  bool pressDown;   // debounced press edge (used by the selection mode)
  bool shortPress;  // on release, if the press stayed shorter than the long press time
  bool longPress;   // once, when the long press time is reached while held
};

class ButtonLogic {
 public:
  ButtonLogic();
  ButtonEvents update(unsigned long now, bool rawDown);
  // Call after consuming pressDown: the release, and any further hold of this
  // press, produce no events.
  void swallowRelease();
  bool isDown() const { return stable_; }
  // How long the button has been held (debounced), 0 if it is not down.
  unsigned long heldMs(unsigned long now) const { return stable_ ? now - pressStart_ : 0; }

 private:
  bool raw_;
  bool stable_;
  bool longFired_;
  bool swallow_;
  unsigned long rawSince_;
  unsigned long pressStart_;
};

#endif
