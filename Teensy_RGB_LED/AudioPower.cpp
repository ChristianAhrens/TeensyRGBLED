#include "AudioPower.h"

AudioPower::AudioPower()
  : phase_(OFF), capCharged_(false), phaseSince_(0), offSince_(0),
    lastActive_(0), holdStart_(0), holdMs_(0), duty_(0)
{
}

void AudioPower::wake(unsigned long now)
{
  if (phase_ != OFF) return;
  // Power-up (capacitor empty) and long pauses (the capacitor has leaked) need a soft start.
  bool soft = !capCharged_ || (now - offSince_ >= kAudioLongPauseMs);
  phase_ = soft ? DISCHARGE : RUN;
  phaseSince_ = now;
  lastActive_ = now;
  duty_ = 0;
}

void AudioPower::request(unsigned long now, unsigned long holdMs)
{
  wake(now);
  // Keep the longer of the existing and the new hold.
  unsigned long remaining = holdMs_ > now - holdStart_ ? holdMs_ - (now - holdStart_) : 0;
  if (holdMs >= remaining) {
    holdStart_ = now;
    holdMs_ = holdMs;
  }
}

AudioPower::Out AudioPower::update(unsigned long now, bool soundActive)
{
  switch (phase_) {
    case OFF:
      break;
    case DISCHARGE:
      duty_ = 0;
      if (now - phaseSince_ >= kAudioDischargeMs) {
        phase_ = RAMP;
        phaseSince_ = now;
      }
      break;
    case RAMP: {
      unsigned long t = now - phaseSince_;
      if (t >= kAudioRampMs) {
        duty_ = 256;
        phase_ = RUN;
        capCharged_ = true;
        lastActive_ = now;
      } else {
        duty_ = (uint16_t)(256UL * t / kAudioRampMs);
      }
      break;
    }
    case RUN: {
      bool held = (now - holdStart_) < holdMs_;
      if (soundActive) {
        lastActive_ = now;
      } else if (!held && now - lastActive_ >= kAudioLingerMs) {
        phase_ = OFF;
        offSince_ = now;
      }
      break;
    }
  }

  Out out;
  out.carrier = phase_ != OFF;
  out.sampleMode = phase_ == RUN;
  out.duty = phase_ == RUN ? 256 : duty_;
  return out;
}
