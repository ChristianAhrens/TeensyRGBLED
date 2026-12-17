#include "Button.h"
#include "test_helpers.h"

// Runs the button for 'ms' milliseconds with a fixed raw state and collects events.
struct Seen { int down, shortP, longP; };

static Seen run(ButtonLogic &b, unsigned long &t, unsigned long ms, bool raw)
{
  Seen s = { 0, 0, 0 };
  for (unsigned long i = 0; i < ms; i++) {
    ButtonEvents e = b.update(t++, raw);
    s.down += e.pressDown;
    s.shortP += e.shortPress;
    s.longP += e.longPress;
  }
  return s;
}

void test_button()
{
  // Short press: press-down after the debounce time, short press on release.
  {
    ButtonLogic b;
    unsigned long t = 0;
    Seen a = run(b, t, 10, false);
    CHECK_EQ(a.down + a.shortP + a.longP, 0);
    a = run(b, t, 15, true);                 // 15 ms: still debouncing
    CHECK_EQ(a.down, 0);
    a = run(b, t, 200, true);
    CHECK_EQ(a.down, 1);
    CHECK_EQ(a.shortP, 0);
    a = run(b, t, 100, false);
    CHECK_EQ(a.shortP, 1);
    CHECK_EQ(a.longP, 0);
  }
  // Bounce shorter than the debounce time produces nothing.
  {
    ButtonLogic b;
    unsigned long t = 0;
    Seen total = { 0, 0, 0 };
    for (int i = 0; i < 20; i++) {
      Seen a = run(b, t, 3, true);
      Seen c = run(b, t, 3, false);
      total.down += a.down + c.down;
      total.shortP += a.shortP + c.shortP;
    }
    CHECK_EQ(total.down, 0);
    CHECK_EQ(total.shortP, 0);
  }
  // Long press: fires once at 2 s while held, and the release is swallowed.
  {
    ButtonLogic b;
    unsigned long t = 0;
    run(b, t, 50, false);
    Seen a = run(b, t, 1900, true);
    CHECK_EQ(a.down, 1);
    CHECK_EQ(a.longP, 0);                    // 1.9 s: not yet
    a = run(b, t, 300, true);
    CHECK_EQ(a.longP, 1);
    a = run(b, t, 1000, true);
    CHECK_EQ(a.longP, 0);                    // only once
    a = run(b, t, 100, false);
    CHECK_EQ(a.shortP, 0);                   // release swallowed
    a = run(b, t, 100, true);                // the next press works again
    CHECK_EQ(a.down, 1);
    a = run(b, t, 100, false);
    CHECK_EQ(a.shortP, 1);
  }
  // swallowRelease after press-down: no short press, and no long press either.
  {
    ButtonLogic b;
    unsigned long t = 0;
    Seen a = run(b, t, 100, true);
    CHECK_EQ(a.down, 1);
    b.swallowRelease();
    a = run(b, t, 3000, true);
    CHECK_EQ(a.longP, 0);
    a = run(b, t, 100, false);
    CHECK_EQ(a.shortP, 0);
  }
  // A late loop pass cannot turn a long press into a short press.
  {
    ButtonLogic b;
    unsigned long t = 0;
    run(b, t, 100, true);
    t += 2500;                               // the loop stalled for 2.5 s
    ButtonEvents e = b.update(t, true);
    CHECK(e.longPress);
  }
}
