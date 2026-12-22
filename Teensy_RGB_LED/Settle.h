// A choice from the pot that only counts once the knob has rested on it for a
// moment, so a fast sweep across the zones in between does not start the chords
// or patterns it passes. Pure logic.
#ifndef SETTLE_H
#define SETTLE_H

#include <stdint.h>

struct Settle {
  uint8_t pending;           // the zone the knob is on now
  unsigned long since;       // since when
};

inline void settleReset(Settle &s, uint8_t committed, unsigned long now)
{
  s.pending = committed;
  s.since = now;
}

// 'zone' is where the knob is now. Returns the committed choice.
inline uint8_t settleUpdate(Settle &s, uint8_t zone, uint8_t committed, unsigned long now, unsigned long ms)
{
  if (zone != s.pending) {
    s.pending = zone;
    s.since = now;
  }
  if (s.pending != committed && now - s.since >= ms) return s.pending;
  return committed;
}

#endif
