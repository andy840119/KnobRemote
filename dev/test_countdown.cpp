// Checks the timers of the pull-down shade: the times that the knob can choose, and changing one that runs.
//
//   g++ -std=c++20 -o /tmp/test_countdown dev/test_countdown.cpp && /tmp/test_countdown

#include <cstdio>
#include <vector>

#include "../components/knob_remote/countdown.h"

using namespace esphome::knob_remote;

static int failures = 0;

static void check(const char *name, long got, long want) {
  const bool ok = got == want;
  printf("%s %s", ok ? "ok  " : "FAIL", name);
  if (!ok)
    printf(": got %ld, want %ld", got, want);
  printf("\n");
  failures += !ok;
}

static long left(const Countdown &timer, uint32_t now) { return timer.left_ms(now) / 1000; }

int main() {
  const TimeSteps table;
  check("the usual steps are valid", table.is_valid(), true);

  // Every time that can be chosen, in both directions
  std::vector<int> times{table.parts.front().step};
  while (table.next(times.back()) != times.back())
    times.push_back(table.next(times.back()));
  check("ends at the last time", times.back(), 12 * 3600);
  check("counts them", table.count(), times.size());
  bool same = true;
  for (size_t i = 0; i < times.size(); i++) {
    same &= table.index(times[i]) == static_cast<int>(i);
    same &= table.previous(times[i]) == times[i > 0 ? i - 1 : 0];
  }
  check("the way back is the same", same, true);
  check("from between two steps up", table.next(47 * 60), 3600);
  check("from between two steps down", table.previous(47 * 60), 45 * 60);
  check("below the first one it stays", table.previous(7), 7);
  check("above the last one it goes back", table.previous(20 * 3600), 12 * 3600);

  TimeSteps uneven;
  uneven.parts = {{100, 30}, {200, 100}};
  check("a step that does not fit", uneven.next(90), 100);
  check("and back", uneven.previous(100), 90);
  check("counts 30, 60, 90, 100, 200", uneven.count(), 5);
  uneven.parts = {{100, 30}, {120, 60}};
  check("a step longer than its part is refused", uneven.is_valid(), false);
  uneven.parts = {{100, 30}, {100, 1}};
  check("a part without length is refused", uneven.is_valid(), false);
  uneven.parts = {};
  check("no part is refused", uneven.is_valid(), false);

  Countdown timer;
  timer.change(-6, table, 0);
  check("6 steps back from 5 min", left(timer, 0), 150);
  timer.reset();
  timer.change(10, table, 0);
  check("10 steps to one hour", left(timer, 0), 3600);
  check("one number exactly", timer.add(-60, 0) && left(timer, 0) == 59 * 60, true);

  timer.toggle(1000);
  check("it runs", left(timer, 61000), 58 * 60);
  check("nothing is changed", timer.before_level() * 100, 100);
  timer.change(2, table, 61000);
  check("a minute for each step", left(timer, 61000), 60 * 60);
  check("the ring is full", timer.level(61000) * 100, 100);
  check("the time before is a bit before", timer.before_level() * 1000, 983);
  timer.add(-55 * 60, 61000);
  timer.change(-1, table, 61000);
  check("15 seconds from 5 min down", left(timer, 61000), 285);
  timer.change(2, table, 61000);
  check("and a minute above", left(timer, 61000), 360);
  timer.toggle(71000);
  check("paused", left(timer, 999000), 350);
  timer.change(-1, table, 999000);
  check("also while paused", left(timer, 999000), 290);
  check("something is always left", timer.change(-19, table, 999000) && !timer.change(-1, table, 999000), true);
  check("until 5 seconds", left(timer, 999000), 5);
  timer.cancel();
  check("cancelled, it has the time it started with", left(timer, 0), 59 * 60);
  timer.reset();
  check("starts again from 5 min", left(timer, 0), 300);

  // The mark: from 1 to 2 minutes, then from 2 to 3
  timer.set_fixed(60);
  timer.toggle(0);
  timer.change(4, table, 0);
  check("half of the new time", timer.before_level() * 1000, 500);
  timer.settle();
  check("gone when it is set", timer.before_level() * 1000, 1000);
  timer.change(4, table, 0);
  check("two thirds of the next one", timer.before_level() * 1000, 666);
  timer.settle();
  timer.change(-8, table, 0);
  check("less has no mark", timer.before_level() * 1000, 1000);
  timer.settle();
  timer.change(4, table, 0);
  check("then it is where it was set", timer.before_level() * 1000, 333);
  timer.cancel();
  check("a fixed one goes back to its time", left(timer, 0), 60);
  timer.change(1, table, 0);
  check("which can be changed", left(timer, 0), 75);
  timer.reset();
  check("until it is closed", left(timer, 0), 60);

  printf(failures == 0 ? "All passed\n" : "%d failed\n", failures);
  return failures != 0;
}
