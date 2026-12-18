#include "App.h"
#include "Hal.h"
#include "Config.h"
#include "Color.h"
#include "Sounds.h"

App::App(Audio *audio)
  : mode_(RUN), current_(0), zone_(PotLogic::kNoZone), chosen_(0),
    modeSince_(0), lastActivity_(0), lastPotRead_(0), soundStart_(0),
    prepared_(false), audio_(audio), seeded_(false)
{
}

void App::playSound(const SoundRef &sound, unsigned long now)
{
  if (audio_) audio_->play(0, sound.steps, sound.count, now);
}

Ctx App::makeCtx(unsigned long now, bool shortPress, bool potMoved)
{
  Ctx c = { now, leds_, pot_, shortPress, potMoved, audio_, rng_ };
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

void App::enterSelect(unsigned long now)
{
  zone_ = PotLogic::kNoZone;
  mode_ = SELECT;
  modeSince_ = now;
  lastActivity_ = now;
  soundStart_ = now;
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

  // Seed the random numbers once, from the timing of the first press and the
  // ADC noise of the pot, so that they differ from one power-up to the next.
  if (ev.pressDown && !seeded_) {
    rng_.mix((uint32_t)now);
    rng_.mix((uint32_t)hal_pot_read());
    seeded_ = true;
  }

  switch (mode_) {
    case RUN: {
      // Wake the audio output while a press is held, so that the chirp at the
      // 2 s mark starts without delay. Short presses never wake it.
      if (!button_.isDown()) {
        prepared_ = false;
      } else if (audio_ && !prepared_ && button_.heldMs(now) >= cfg::kPrepareHoldMs) {
        audio_->prepare(now);
        prepared_ = true;
      }

      if (ev.longPress) {
        Ctx c = makeCtx(now, false);
        kPrograms[current_].pause(c);
        if (audio_) {
          audio_->stop(0);
          audio_->stop(1);
        }
        playSound(kSoundEntryChirp, now);
        mode_ = ENTRY;
        modeSince_ = now;
        leds_.clear();
      } else {
        Ctx c = makeCtx(now, ev.shortPress, potMoved);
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
      uint8_t zone = pot_.zone(kProgramCount, zone_);
      bool zoneChanged = zone != zone_;
      zone_ = zone;
      if (potMoved || ev.pressDown) lastActivity_ = now;

      if (ev.pressDown) {
        chosen_ = zone_;
        button_.swallowRelease();
        mode_ = CONFIRM;
        modeSince_ = now;
        leds_.clear();
        leds_.set(chosen_, 255);
        if (audio_) audio_->stop(0);
        playSound(kSoundConfirm, now);
      } else if (now - lastActivity_ >= cfg::kSelectTimeoutMs) {
        if (audio_) audio_->stop(0);
        playSound(kSoundConfirm, now);     // the short cue for leaving without a choice
        leaveSelect(now, current_);
      } else {
        // The zone's sound plays when the zone is entered and repeats every 2 s.
        // The pulse restarts with the sound, so that sight and hearing stay in time.
        if (zoneChanged || now - soundStart_ >= cfg::kSelectRepeatMs) {
          soundStart_ = now;
          playSound(kSelectionSounds[zone_], now);
        }
        // Soft pulse of the highlighted channel, about 2 Hz, triangle wave.
        unsigned long half = cfg::kPulsePeriodMs / 2;
        unsigned long phase = (now - soundStart_) % cfg::kPulsePeriodMs;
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
