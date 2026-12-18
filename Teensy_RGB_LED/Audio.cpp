#include "Audio.h"

Audio::Audio()
{
  for (uint8_t i = 0; i < kAudioVoices; i++) {
    pending_[i].steps = 0;
    pending_[i].count = 0;
  }
}

void Audio::prepare(unsigned long now)
{
  power_.request(now, kAudioPrepareHoldMs);
}

void Audio::play(uint8_t voice, const SoundStep *steps, uint8_t count, unsigned long now)
{
  if (voice >= kAudioVoices) return;
  power_.request(now, 0);
  if (power_.ready()) {
    pending_[voice].steps = 0;
    core_.play(voice, steps, count, now);
  } else {
    core_.stop(voice);
    pending_[voice].steps = steps;
    pending_[voice].count = count;
  }
}

void Audio::stop(uint8_t voice)
{
  if (voice >= kAudioVoices) return;
  pending_[voice].steps = 0;
  core_.stop(voice);
}

bool Audio::busy(uint8_t voice) const
{
  if (voice >= kAudioVoices) return false;
  return pending_[voice].steps != 0 || core_.busy(voice);
}

const SoundStep *Audio::playing(uint8_t voice) const
{
  if (voice >= kAudioVoices) return 0;
  if (pending_[voice].steps) return pending_[voice].steps;
  return core_.busy(voice) ? core_.steps(voice) : 0;
}

AudioPower::Out Audio::update(unsigned long now)
{
  bool active = core_.anyBusy();
  for (uint8_t i = 0; i < kAudioVoices; i++) if (pending_[i].steps) active = true;

  AudioPower::Out out = power_.update(now, active);

  if (power_.ready()) {
    for (uint8_t i = 0; i < kAudioVoices; i++) {
      if (pending_[i].steps) {
        const SoundStep *steps = pending_[i].steps;
        uint8_t count = pending_[i].count;
        pending_[i].steps = 0;
        core_.play(i, steps, count, now);
      }
    }
  }
  core_.tick(now);
  return out;
}
