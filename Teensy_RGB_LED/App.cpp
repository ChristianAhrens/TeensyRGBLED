#include "App.h"
#include "Hal.h"
#include "Config.h"
#include "Color.h"

App::App()
  : mode_(RUN), current_(0), zone_(PotLogic::kNoZone), chosen_(0),
    modeSince_(0), lastActivity_(0), lastPotRead_(0)
{
}

Ctx App::makeCtx(unsigned long now, bool shortPress)
{
  Ctx c = { now, leds_, pot_, shortPress };
  return c;
}

void App::begin(unsigned long now)
{
  leds_.begin();
  pot_.update(hal_pot_read());
  lastPotRead_ = now;
  mode_ = RUN;
  current_ = 0;
  Ctx c = makeCtx(now, false);
  kPrograms[current_].start(c);
  leds_.flush();
}

void App::enterSelect(unsigned long now)
{
  zone_ = PotLogic::kNoZone;
  mode_ = SELECT;
  modeSince_ = now;
  lastActivity_ = now;
  leds_.clear();
}

void App::leaveSelect(unsigned long now, uint8_t program)
{
  Ctx c = makeCtx(now, false);
  leds_.clear();
  if (program == current_) {
    kPrograms[current_].resume(c);
  } else {
    current_ = program;
    kPrograms[current_].start(c);
  }
  mode_ = RUN;
}

void App::update(unsigned long now)
{
  bool potMoved = false;
  if (now - lastPotRead_ >= cfg::kPotPeriodMs) {
    pot_.update(hal_pot_read());
    lastPotRead_ = now;
    potMoved = pot_.moved();
  }
  ButtonEvents ev = button_.update(now, hal_button_down());

  switch (mode_) {
    case RUN: {
      if (ev.longPress) {
        Ctx c = makeCtx(now, false);
        kPrograms[current_].pause(c);
        mode_ = ENTRY;
        modeSince_ = now;
        leds_.clear();
      } else {
        Ctx c = makeCtx(now, ev.shortPress);
        kPrograms[current_].update(c);
      }
      break;
    }

    case ENTRY: {
      // A quick sweep through the six channels, like a menu opening.
      unsigned long idx = (now - modeSince_) * Leds::kChannels / cfg::kEntryCueMs;
      leds_.clear();
      if (idx >= Leds::kChannels) {
        enterSelect(now);
      } else {
        leds_.set((uint8_t)idx, 255);
      }
      break;
    }

    case SELECT: {
      zone_ = pot_.zone(kProgramCount, zone_);
      if (potMoved || ev.pressDown) lastActivity_ = now;

      if (ev.pressDown) {
        chosen_ = zone_;
        button_.swallowRelease();
        mode_ = CONFIRM;
        modeSince_ = now;
        leds_.clear();
        leds_.set(chosen_, 255);
      } else if (now - lastActivity_ >= cfg::kSelectTimeoutMs) {
        leaveSelect(now, current_);
      } else {
        // Soft pulse of the highlighted channel, about 2 Hz, triangle wave.
        unsigned long half = cfg::kPulsePeriodMs / 2;
        unsigned long phase = (now - modeSince_) % cfg::kPulsePeriodMs;
        unsigned long tri = phase < half ? phase : cfg::kPulsePeriodMs - phase;
        uint8_t level = (uint8_t)(tri * 255 / half);
        leds_.clear();
        leds_.set(zone_, gamma8(level));
      }
      break;
    }

    case CONFIRM: {
      if (now - modeSince_ >= cfg::kConfirmMs) leaveSelect(now, chosen_);
      break;
    }
  }

  leds_.flush();
}
