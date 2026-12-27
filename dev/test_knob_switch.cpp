// Checks how the steps of the knob are counted, with signals like those of a real JC3636F318.
//
//   g++ -std=c++20 -o /tmp/test_knob_switch dev/test_knob_switch.cpp && /tmp/test_knob_switch

#include <cstdio>
#include <vector>

#include "../components/knob_remote/knob_switch.h"

using esphome::knob_remote::KnobSwitch;

struct Knob {
  std::vector<bool> right, left;  // true: low, one entry for each 0.1 ms

  void both(int tenths, bool right_low, bool left_low) {
    right.insert(right.end(), tenths, right_low);
    left.insert(left.end(), tenths, left_low);
  }
  /// One step: the line of the direction bounces, stays low, then the lever springs back over the other line
  void step(int direction, int low_ms) {
    auto line = [&](int tenths, bool own, bool other) {
      direction > 0 ? both(tenths, own, other) : both(tenths, other, own);
    };
    line(1, true, false);
    line(1, false, false);
    line(low_ms * 10, true, false);
    line(2, false, false);
    line(3, false, true);  // the echo that used to count as a step back
    line(1, false, false);
    line(1, false, true);
  }
  /// Tries every moment at which the 1 ms timer can start
  bool check(const char *name, int want_right, int want_left) const {
    for (size_t start = 0; start < 10; start++) {
      KnobSwitch knob;
      int got_right = 0, got_left = 0;
      for (size_t i = start; i < right.size(); i += 10) {
        const int step = knob.sample(right[i], left[i]);
        got_right += step > 0;
        got_left += step < 0;
      }
      if (got_right != want_right || got_left != want_left) {
        printf("FAIL %s: right %d, left %d, want %d and %d\n", name, got_right, got_left, want_right, want_left);
        return false;
      }
    }
    printf("ok   %s\n", name);
    return true;
  }
};

int main() {
  bool ok = true;
  for (const int direction : {1, -1}) {
    for (const int low_ms : {147, 20, 4}) {
      Knob knob;
      knob.both(100, false, false);
      for (int i = 0; i < 10; i++) {
        knob.step(direction, low_ms);
        knob.both(low_ms < 10 ? 50 : 200, false, false);
      }
      char name[60];
      snprintf(name, sizeof(name), "10 steps to the %s, %d ms each", direction > 0 ? "right" : "left", low_ms);
      ok &= knob.check(name, direction > 0 ? 10 : 0, direction > 0 ? 0 : 10);
    }
  }
  Knob back;
  back.both(100, false, false);
  back.step(1, 30);
  back.both(300, false, false);
  back.step(-1, 30);
  back.both(300, false, false);
  ok &= back.check("one step to the right and one back", 1, 1);
  Knob start;
  start.both(500, true, false);
  start.both(100, false, false);
  ok &= start.check("a line that is low at the start", 0, 0);
  return ok ? 0 : 1;
}
