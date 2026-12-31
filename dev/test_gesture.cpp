// Checks how taps, holds, swipes and drags are told apart.
//
//   g++ -std=c++20 -o /tmp/test_gesture dev/test_gesture.cpp && /tmp/test_gesture

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "../components/knob_remote/gesture.h"

using namespace esphome::knob_remote;

struct Listener : GestureListener {
  std::string seen;
  bool drags = true;
  bool follows = false;
  bool holds_on = false;
  int moved = 0;
  float speed = 0;
  void add(const std::string &what) { this->seen += (this->seen.empty() ? "" : " ") + what; }
  static std::string name(Direction direction) {
    static const char *const NAMES[] = {"left", "right", "up", "down"};
    return NAMES[static_cast<int>(direction)];
  }
  void on_tap(int x, int y) override { this->add("tap"); }
  void on_hold(int x, int y) override { this->add("hold"); }
  void on_hold_release() override { this->add("release"); }
  void on_swipe(Direction direction) override { this->add("swipe-" + name(direction)); }
  void on_press_swipe(Direction direction) override { this->add("drag-" + name(direction)); }
  bool can_press_swipe() override { return this->drags; }
  bool moves_in_hold() override { return this->holds_on; }
  bool on_drag_start(Direction direction) override {
    if (this->follows)
      this->add("follow-" + name(direction));
    return this->follows;
  }
  void on_drag(int distance) override { this->moved = distance; }
  void on_drag_end(float end_speed) override {
    this->speed = end_speed;
    this->add("end");
  }
};

/// After `ms`, the finger is `px` to the right of where it landed. It moves evenly between two points.
struct Point {
  int ms;
  int px;
};

int main() {
  int failures = 0;
  auto check = [&](const char *name, bool drags, const std::vector<Point> &path, const char *expected, int turn_at = -1) {
    Listener listener;
    listener.drags = drags;
    GestureRecognizer gestures(&listener);
    int now = 0;
    gestures.touch(100, 180, now);
    Point from{0, 0};
    for (const Point &to : path) {
      for (; now < to.ms; now++) {
        if (now % 10 == 0 && to.px != from.px)  // a finger that stays sends nothing
          gestures.touch(100 + from.px + (to.px - from.px) * (now - from.ms) / (to.ms - from.ms), 180, now);
        gestures.loop(now);
        if (now == turn_at)
          gestures.knob_turned();
      }
      gestures.touch(100 + to.px, 180, now);
      from = to;
    }
    gestures.release(now + 10);
    if (listener.seen == expected)
      return;
    printf("FAIL %s: \"%s\" instead of \"%s\"\n", name, listener.seen.c_str(), expected);
    failures++;
  };

  check("tap", true, {{100, 3}}, "tap");
  check("hold", true, {{700, 5}}, "hold release");
  check("quick swipe", true, {{120, 100}}, "swipe-right");
  check("quick swipe back", true, {{120, -100}}, "swipe-left");
  check("short swipe", true, {{90, 35}}, "swipe-right");
  check("swipe after a moment", true, {{50, 0}, {200, 120}}, "swipe-right");
  check("long swipe", true, {{300, 180}}, "swipe-right");
  check("slow drag", true, {{250, 35}}, "drag-right");
  check("a drag goes on", true, {{600, 115}}, "drag-right drag-right drag-right");
  check("drag and back", true, {{300, 40}, {700, -40}}, "drag-right drag-left");
  check("quick, then the finger stays", true, {{150, 80}, {350, 80}}, "drag-right");
  check("a short wait, then quick", true, {{200, 0}, {260, 36}}, "drag-right");
  check("hold, then drag", true, {{600, 0}, {700, 45}}, "hold release drag-right");
  check("hold, a little drag shows the panel", true, {{600, 0}, {700, 25}}, "hold release");
  check("very slow drag is no hold", true, {{1200, 40}}, "drag-right");
  check("hold, turn, then move", true, {{600, 0}, {700, 0}, {900, 60}}, "hold release", 650);
  check("turned while dragging", true, {{300, 40}, {500, 40}}, "drag-right hold release", 400);
  check("nothing to drag: at once", false, {{400, 60}}, "swipe-right");
  check("nothing to drag: hold", false, {{700, 5}}, "hold release");

  // The numbers of a date: the finger chooses another one, and the hold goes on
  {
    Listener listener;
    listener.holds_on = true;
    GestureRecognizer gestures(&listener);
    gestures.touch(100, 180, 0);
    gestures.loop(600);
    gestures.touch(145, 180, 700);
    gestures.knob_turned();
    gestures.touch(100, 180, 900);
    gestures.release(1000);
    if (listener.seen != "hold drag-right drag-left release") {
      printf("FAIL drag in a hold: \"%s\"\n", listener.seen.c_str());
      failures++;
    }
  }

  // The screen follows the finger: how far, and how fast it was at the end
  auto follow = [&](const char *name, const std::vector<Point> &path, uint32_t release_at, int moved, float speed) {
    Listener listener;
    listener.drags = false;
    listener.follows = true;
    GestureRecognizer gestures(&listener);
    for (const Point &point : path)
      gestures.touch(200 + point.px, 180, point.ms);
    gestures.loop(release_at);
    gestures.release(release_at);
    if (listener.moved == moved && std::abs(listener.speed - speed) < 0.01f && listener.seen.ends_with(" end"))
      return;
    printf("FAIL %s: \"%s\", %d px, %.2f px/ms\n", name, listener.seen.c_str(), listener.moved, listener.speed);
    failures++;
  };
  follow("starts without a jump", {{0, 0}, {20, -20}}, 25, -2, -1.0f);
  follow("follows and goes back", {{0, 0}, {50, 50}, {300, 100}, {350, 60}}, 360, 42, -0.8f);
  follow("rested before it left", {{0, 0}, {50, 50}, {100, 150}}, 600, 132, 0);
  follow("quick, with few points, noticed late", {{0, 0}, {50, 40}, {100, 100}}, 165, 82, 1.0f);
  follow("quick at the end", {{0, 0}, {300, 40}, {340, 40}, {360, 60}, {380, 90}}, 390, 72, 0.625f);

  if (failures == 0)
    printf("All passed\n");
  return failures;
}
