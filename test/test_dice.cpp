// Dice (program 5), driven through the real App on the mock hardware.
#include <stdlib.h>
#include "App.h"
#include "Audio.h"
#include "Config.h"
#include "Dice.h"
#include "ProgState.h"
#include "Random.h"
#include "Sounds.h"
#include "test_helpers.h"

namespace {

// The pot value that lands in the zone of 'sides' (2..6) of the five zones.
uint16_t potFor(int sides) { return (uint16_t)((sides - 2) * 205 + 100); }

struct DiceSim {
  Audio audio;
  App app;
  explicit DiceSim(uint16_t pot = 0, unsigned long startMs = 0) : app(&audio) {
    mockReset();
    g_hal.millis = startMs;
    g_hal.pot = pot;
    app.begin(g_hal.millis, 4);                       // program 5 = index 4
  }
  void run(unsigned long ms) {
    for (unsigned long i = 0; i < ms; i++) {
      g_hal.millis++;
      app.update(g_hal.millis);
      audio.update(g_hal.millis);
    }
  }
  void press() { g_hal.button = true; run(60); g_hal.button = false; run(60); }
  void pot(uint16_t v) { g_hal.pot = v; run(300); }
  int lit(int threshold = 0) {
    int n = 0;
    for (int i = 0; i < 6; i++) if (g_hal.pwm[i] > threshold) n++;
    return n;
  }
  int brightChannel() {                               // the single full-brightness channel, or -1
    int ch = -1;
    for (int i = 0; i < 6; i++) if (g_hal.pwm[i] == 255) { if (ch != -1) return -2; ch = i; }
    return ch;
  }
  bool rolling() { return g_progState.dice.phase == 1; }
};

}  // namespace

void test_dice()
{
  // Hop counts always land on the winner, within the planned range.
  for (uint8_t n = 2; n <= 6; n++) {
    for (uint8_t w = 0; w < n; w++) {
      uint8_t h = diceHops(n, w);
      CHECK_EQ(h % n, w);
      CHECK(h >= 15 && h < 15 + n);
    }
  }
  // The wheel slows down: from 40 ms to 400 ms, never faster than before, about 3 s in total.
  for (uint8_t h = 15; h <= 20; h++) {
    CHECK_EQ(diceHopMs(0, h), 40UL);
    CHECK_EQ(diceHopMs(h - 1, h), 400UL);
    unsigned long total = cfg::kDiceWindupMs;
    bool slower = true;
    for (uint8_t i = 0; i < h; i++) {
      total += diceHopMs(i, h);
      if (i > 0 && diceHopMs(i, h) < diceHopMs(i - 1, h)) slower = false;
    }
    CHECK(slower);
    CHECK(total >= 2400 && total <= 3600);
  }

  // The random generator: in range, roughly uniform for 2..6, and the mixing changes it.
  {
    Random r;
    for (uint8_t n = 2; n <= 6; n++) {
      int count[6] = {0, 0, 0, 0, 0, 0};
      for (int i = 0; i < 6000; i++) { uint8_t v = r.below(n); CHECK(v < n); count[v]++; }
      for (uint8_t k = 0; k < n; k++) CHECK(abs(count[k] - 6000 / n) < 6000 / n / 5);   // within 20 %
    }
    Random a, b;
    a.mix(1234); b.mix(1235);
    CHECK(a.next() != b.next());
    Random z; z.seed(0);
    CHECK(z.next() != 0);                             // a zero seed does not lock it up
  }

  // Start: a dim preview of the first N channels, for the N under the pot. Silent.
  for (int n = 2; n <= 6; n++) {
    DiceSim s(potFor(n));
    CHECK_EQ(s.lit(), n);
    CHECK(cfg::kDicePreviewLevel >= 10 && cfg::kDicePreviewLevel <= 80);   // a dim glow, clearly below the roll's 255
    for (int i = 0; i < 6; i++) CHECK_EQ(g_hal.pwm[i], i < n ? cfg::kDicePreviewLevel : 0);
    CHECK(s.audio.playing(0) == 0);
  }

  // Turning the pot changes the preview and ticks once per change.
  {
    DiceSim s(potFor(3));
    CHECK_EQ(s.lit(), 3);
    g_hal.pot = potFor(5); s.run(1);
    bool ticked = false;
    for (int i = 0; i < 400; i++) { s.run(1); if (s.audio.playing(0) == kSoundTick.steps) ticked = true; }
    CHECK(ticked);
    CHECK_EQ(s.lit(), 5);
    g_hal.pot = potFor(2); s.run(400);
    CHECK_EQ(s.lit(), 2);
  }

  // Pot noise at a zone border does not flip the number of sides.
  {
    DiceSim s(205);                                   // exactly on the border between 2 and 3 sides
    int flips = 0, last = s.lit();
    for (int i = 0; i < 600; i++) {
      g_hal.pot = (i % 2) ? 195 : 215;                // the smoothed value wobbles across the border
      s.run(5);
      if (s.lit() != last) { flips++; last = s.lit(); }
    }
    CHECK(flips <= 1);
  }

  // A roll: one bright light hops around the N channels, slows down, and ends on the winner.
  for (int n = 2; n <= 6; n++) {
    DiceSim s(potFor(n));
    s.run(100);
    int ticks = 0;
    bool prevTick = false;
    g_hal.button = true; s.run(40); g_hal.button = false;   // the press counts on release
    unsigned long t0 = g_hal.millis;
    bool started = false;
    int lastCh = -1, moves = 0;
    unsigned long lastMove = t0, prevGap = 0;
    bool slowing = true, onlyOne = true, inRange = true;
    for (int i = 0; i < 6000; i++) {
      s.run(1);
      bool tick = s.audio.playing(0) == kSoundTick.steps;
      if (tick && !prevTick) ticks++;
      prevTick = tick;
      if (s.rolling()) started = true;
      if (started && !s.rolling()) break;
      if (!started) continue;
      int ch = s.brightChannel();
      if (ch == -2 || s.lit() != 1) onlyOne = false;
      if (ch >= n) inRange = false;
      if (ch != lastCh) {
        if (lastCh != -1) {
          moves++;
          unsigned long gap = g_hal.millis - lastMove;
          if (moves > 2 && gap + 2 < prevGap) slowing = false;
          prevGap = gap;
          if (ch != (lastCh + 1) % n) inRange = false;   // hops go to the next channel
        }
        lastCh = ch;
        lastMove = g_hal.millis;
      }
    }
    unsigned long duration = g_hal.millis - t0;
    CHECK(onlyOne);
    CHECK(inRange);
    CHECK(slowing);
    CHECK(duration >= 2400 && duration <= 3600);
    CHECK_EQ(moves, g_progState.dice.hops - 1);       // the last hop is the one that ends the roll
    s.run(50);
    CHECK_EQ(g_progState.dice.phase, 2);
    CHECK_EQ(s.brightChannel(), g_progState.dice.winner);
    CHECK_EQ(s.lit(), 1);
    CHECK(g_progState.dice.winner < n);
    CHECK_EQ(ticks, g_progState.dice.hops);           // one tick per light, even from a cold start
    CHECK(s.audio.playing(1) == kDiceJingles[g_progState.dice.winner].steps || !s.audio.busy(1));
  }

  // The jingle for the winner plays at the end, and the winner stays lit until the next press.
  {
    DiceSim s(potFor(6));
    s.press();
    bool jingle = false;
    for (int i = 0; i < 5000; i++) {
      s.run(1);
      if (g_progState.dice.phase == 2 && s.audio.playing(1) == kDiceJingles[g_progState.dice.winner].steps) jingle = true;
    }
    CHECK(jingle);
    int w = g_progState.dice.winner;
    s.run(20000);
    CHECK_EQ(s.brightChannel(), w);
    CHECK_EQ(s.lit(), 1);
  }

  // Presses and pot turns during a roll are ignored.
  {
    DiceSim s(potFor(4));
    s.press();
    s.run(600);
    CHECK(s.rolling());
    unsigned char hops = g_progState.dice.hops;
    int winner = g_progState.dice.winner;
    uint8_t hopBefore = g_progState.dice.hop;
    s.press();                                        // ignored
    CHECK(g_progState.dice.hop >= hopBefore);         // the roll carried on, it did not restart
    g_hal.pot = potFor(6); s.run(300);                // ignored
    CHECK_EQ(g_progState.dice.hops, hops);
    CHECK_EQ(g_progState.dice.sides, 4);
    s.run(4000);
    CHECK_EQ(g_progState.dice.phase, 2);
    CHECK_EQ(g_progState.dice.winner, winner);
    CHECK_EQ(s.brightChannel(), winner);
    CHECK_EQ(g_progState.dice.sides, 4);              // still the die that was rolled
  }

  // After the result, turning the pot returns to the dim preview of the new N, and a press rolls again.
  {
    DiceSim s(potFor(5));
    s.press(); s.run(5000);
    CHECK_EQ(g_progState.dice.phase, 2);
    s.pot(potFor(3));
    CHECK_EQ(g_progState.dice.phase, 0);
    CHECK_EQ(s.lit(), 3);
    CHECK_EQ(g_hal.pwm[0], cfg::kDicePreviewLevel);
    s.press(); s.run(300);
    CHECK(s.rolling());
    s.run(5000);
    CHECK_EQ(g_progState.dice.phase, 2);
    CHECK(g_progState.dice.winner < 3);
  }

  // Every option comes up, roughly evenly, over many rolls (and never an option outside the die).
  {
    DiceSim s(potFor(6));
    int count[6] = {0, 0, 0, 0, 0, 0};
    for (int r = 0; r < 120; r++) {
      s.press();
      s.run(4000);
      int w = s.brightChannel();
      CHECK(w >= 0 && w < 6);
      if (w >= 0 && w < 6) count[w]++;
    }
    for (int k = 0; k < 6; k++) CHECK(count[k] >= 8 && count[k] <= 35);   // expected 20 each
  }

  // The random numbers are seeded from the timing of the first press: another power-up differs.
  {
    int first[2][8];
    unsigned long start[2] = { 0, 7777 };
    for (int v = 0; v < 2; v++) {
      DiceSim s(potFor(6), start[v]);
      for (int r = 0; r < 8; r++) { s.press(); s.run(4000); first[v][r] = g_progState.dice.winner; }
    }
    bool same = true;
    for (int r = 0; r < 8; r++) if (first[0][r] != first[1][r]) same = false;
    CHECK(!same);
    // The same power-up timing gives the same sequence (the generator is deterministic).
    int again[8];
    DiceSim s(potFor(6), start[0]);
    for (int r = 0; r < 8; r++) { s.press(); s.run(4000); again[r] = g_progState.dice.winner; }
    for (int r = 0; r < 8; r++) CHECK_EQ(again[r], first[0][r]);
  }

  // The selection mode: the pot does not change the number of sides until it is touched again,
  // and a roll in progress carries on.
  {
    DiceSim s(potFor(3));
    CHECK_EQ(s.lit(), 3);
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    g_hal.pot = 4 * 171 + 85; s.run(300);             // zone 5 (Dice itself) is highlighted
    s.press(); s.run(cfg::kConfirmMs + 60);
    CHECK(s.app.mode() == App::RUN);
    CHECK_EQ(s.lit(), 3);                             // still a three-sided die
    s.pot(potFor(2));
    CHECK_EQ(s.lit(), 2);                             // follows the pot again
  }
  {
    DiceSim s(potFor(4));
    s.press(); s.run(100);
    CHECK(s.rolling());
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    s.run(10000);                                     // the roll must not advance while paused
    g_hal.pot = 4 * 171 + 85; s.run(300);
    s.press(); s.run(cfg::kConfirmMs + 60);
    CHECK(s.rolling());
    s.run(5000);
    CHECK_EQ(g_progState.dice.phase, 2);
    CHECK_EQ(s.brightChannel(), g_progState.dice.winner);
  }

  // Starting the program again after another one is a clean preview.
  {
    DiceSim s(potFor(3));
    s.press(); s.run(5000);
    CHECK_EQ(g_progState.dice.phase, 2);
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    g_hal.pot = 2 * 171 + 85; s.run(300); s.press(); s.run(cfg::kConfirmMs + 60);   // another program (Synth)
    g_hal.button = true; s.run(cfg::kLongPressMs + cfg::kDebounceMs + 5); g_hal.button = false;
    s.run(cfg::kEntryCueMs + 60);
    g_hal.pot = 4 * 171 + 85; s.run(300); s.press(); s.run(cfg::kConfirmMs + 60);
    CHECK_EQ(s.app.currentProgram(), 4);
    CHECK_EQ(g_progState.dice.phase, 0);
    CHECK_EQ(s.lit(), g_progState.dice.sides);
  }
}
