// Checks how the steps of the knob are counted, with signals like those of a real JC3636F318.
//
//   g++ -std=c++20 -o /tmp/test_knob_switch dev/test_knob_switch.cpp && /tmp/test_knob_switch

#include <cstdio>
#include <vector>

#include "../components/knob_remote/knob_switch.h"

using esphome::knob_remote::KnobSwitch;

struct Knob {
  std::vector<bool> right, left;  // true: low, one entry for each 0.01 ms

  void both(double ms, bool right_low, bool left_low) {
    const int count = static_cast<int>(ms * 100 + 0.5);
    right.insert(right.end(), count, right_low);
    left.insert(left.end(), count, left_low);
  }
  /// The line of the direction bounces, then stays low. A whole step ends with short pulses on the other line.
  void move(int direction, double low_ms, bool whole_step) {
    auto line = [&](double ms, bool own, bool other) { direction > 0 ? both(ms, own, other) : both(ms, other, own); };
    line(0.06, true, false);
    line(0.03, false, false);
    line(low_ms, true, false);
    line(0.01, false, false);
    line(0.01, true, false);
    if (!whole_step) {
      line(0.5, false, false);
      line(0.02, true, false);  // it can also bounce later
      return;
    }
    line(0.16, false, false);
    line(0.03, false, true);
    line(0.01, false, false);
    line(0.04, false, true);
  }
  void rest(double ms) { both(ms, false, false); }

  /// Tries different moments at which the 1 ms timer can start
  bool check(const char *name, int want_right, int want_left) const {
    for (size_t start = 0; start < 100; start++) {
      KnobSwitch knob;
      int got_right = 0, got_left = 0;
      bool right_pulsed = false, left_pulsed = false;
      for (size_t i = 1; i < right.size(); i++) {
        right_pulsed |= right[i] && !right[i - 1];
        left_pulsed |= left[i] && !left[i - 1];
        if (i % 100 != start)
          continue;
        const int step = knob.sample(right[i], left[i], right_pulsed, left_pulsed);
        right_pulsed = left_pulsed = false;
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
    const char *side = direction > 0 ? "right" : "left";
    char name[60];
    for (const int low_ms : {147, 20, 4}) {
      Knob knob;
      knob.rest(10);
      for (int i = 0; i < 10; i++) {
        knob.move(direction, low_ms, true);
        knob.rest(low_ms < 10 ? 5 : 20);
      }
      snprintf(name, sizeof(name), "10 steps to the %s, %d ms each", side, low_ms);
      ok &= knob.check(name, direction > 0 ? 10 : 0, direction > 0 ? 0 : 10);
    }
    Knob shake;
    shake.rest(10);
    for (int i = 0; i < 10; i++) {
      shake.move(direction, 40 + 30 * i, false);
      shake.rest(20);
    }
    snprintf(name, sizeof(name), "10 shakes to the %s", side);
    ok &= shake.check(name, 0, 0);
    shake.move(direction, 60, true);
    shake.rest(20);
    snprintf(name, sizeof(name), "one step to the %s after the shakes", side);
    ok &= shake.check(name, direction > 0, direction < 0);
  }
  Knob both;
  both.rest(10);
  both.move(1, 60, false);
  both.rest(6);
  both.move(-1, 60, false);
  both.rest(20);
  ok &= both.check("a shake to both sides", 0, 0);
  Knob back;
  back.rest(10);
  back.move(1, 30, true);
  back.rest(30);
  back.move(-1, 30, true);
  back.rest(30);
  ok &= back.check("one step to the right and one back", 1, 1);
  Knob start;
  start.both(50, true, false);
  start.rest(10);
  ok &= start.check("a line that is low at the start", 0, 0);
  return ok ? 0 : 1;
}
