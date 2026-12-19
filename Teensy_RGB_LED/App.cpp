#include "App.h"
#include "Hal.h"
#include "Config.h"
#include "Color.h"
#include "Sounds.h"

App::App(Audio *audio)
  : mode_(RUN), current_(0), modeSince_(0), lastPotRead_(0), prepared_(false), audio_(audio)
{
}

Ctx App::makeCtx(unsigned long now, bool shortPress, bool potMoved)
{
  Ctx c = { now, leds_, pot_, shortPress, potMoved, audio_ };
  return c;
}

void App::begin(unsigned long now, uint8_t program)
{
  leds_.begin();
  pot_.update(hal_pot_read());
  lastPotRead_ = now;
  mode_ = RUN;
  current_ = program < kProgramCount ? program : 0;
  Ctx c = makeCtx(now, false);
  kPrograms[current_].start(c);
  leds_.flush();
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
      // Wake the audio output while a press is held, so that the switching
      // sound at the 2 s mark starts without delay. Short presses never wake it.
      if (!button_.isDown()) {
        prepared_ = false;
      } else if (audio_ && !prepared_ && button_.heldMs(now) >= cfg::kPrepareHoldMs) {
        audio_->prepare(now);
        prepared_ = true;
      }

      if (ev.longPress) {
        current_ = (uint8_t)((current_ + 1) % kProgramCount);
        if (audio_) {
          for (uint8_t v = 0; v < kAudioVoices; v++) {
            audio_->stop(v);
            audio_->setGain(v, 255);
          }
          audio_->play(0, kSwitchSounds[current_].steps, kSwitchSounds[current_].count, now);
        }
        mode_ = SWITCH;
        modeSince_ = now;
      } else {
        Ctx c = makeCtx(now, ev.shortPress, potMoved);
        kPrograms[current_].update(c);
      }
      break;
    }

    case SWITCH: {
      // All six channels flash and fade, then the next program starts from its defaults.
      unsigned long age = now - modeSince_;
      if (age >= cfg::kSwitchFlashMs) {
        mode_ = RUN;
        Ctx c = makeCtx(now, false);
        leds_.clear();
        kPrograms[current_].start(c);
      } else {
        uint8_t level = gamma8((uint8_t)(255UL * (cfg::kSwitchFlashMs - age) / cfg::kSwitchFlashMs));
        for (uint8_t ch = 0; ch < Leds::kChannels; ch++) leds_.set(ch, level);
      }
      break;
    }
  }

  leds_.flush();
}
