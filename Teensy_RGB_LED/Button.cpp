#include "Button.h"
#include "Config.h"

ButtonLogic::ButtonLogic()
  : raw_(false), stable_(false), longFired_(false), swallow_(false),
    rawSince_(0), pressStart_(0)
{
}

ButtonEvents ButtonLogic::update(unsigned long now, bool rawDown)
{
  ButtonEvents ev = { false, false, false };

  // Long press is checked first, so that a late loop cannot turn it into a short press.
  if (stable_ && !longFired_ && now - pressStart_ >= cfg::kLongPressMs) {
    longFired_ = true;
    swallow_ = true;
    ev.longPress = true;
  }

  if (rawDown != raw_) {
    raw_ = rawDown;
    rawSince_ = now;
  }

  if (raw_ != stable_ && now - rawSince_ >= cfg::kDebounceMs) {
    stable_ = raw_;
    if (stable_) {
      pressStart_ = now;
      longFired_ = false;
      ev.pressDown = true;
    } else {
      if (swallow_) {
        swallow_ = false;
      } else if (!longFired_) {
        ev.shortPress = true;
      }
    }
  }
  return ev;
}

void ButtonLogic::swallowRelease()
{
  if (stable_) {
    swallow_ = true;
    longFired_ = true;  // no long press for the rest of this hold
  }
}
