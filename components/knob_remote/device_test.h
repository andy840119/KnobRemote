#pragma once

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <functional>
#include <string>

#include "esphome/components/json/json_util.h"

namespace esphome::knob_remote {

/// What the knob and the touch screen report, for the test screen and the web page.
///
/// It also records every change of the two knob lines, before any filter or calculation. That way a wrong step
/// can be traced to the hardware or to the software.
class DeviceTest {
 public:
  static constexpr size_t LINES = 2;
  static constexpr size_t MAX_EVENTS = 150;    ///< kept for the page, which reads them a few times a second
  static constexpr uint32_t TIMEOUT_MS = 10000;  ///< without a request for this long, no page is open

  struct Touch {
    bool down{false};
    int x{0}, y{0};
  };

  void set_pin(size_t line, int pin) { this->lines_[line].pin = pin; }

  void set_steps_per_turn(int steps) { this->steps_per_turn_ = steps; }
  int steps_per_turn() const { return this->steps_per_turn_; }

  void start(uint32_t now);
  void stop();
  bool is_active() const { return this->active_; }
  /// Start counting from zero
  void reset();
  /// Returns true when something changed since the last call
  bool loop(uint32_t now);

  void turned(int steps);
  void touched(int x, int y);
  void released();
  /// `kind` and `detail` are keys that the page translates
  void event(const char *kind, const char *detail = "", int value = 0);

  bool is_timed_out(uint32_t now) const { return now - this->asked_at_ > TIMEOUT_MS; }
  /// The page asked for news. Called from the task of the web server.
  void keep_alive() { this->asked_ = true; }
  /// `add` puts more into the answer
  std::string to_json(const std::function<void(JsonObject)> &add) const;

  int position() const { return this->position_; }
  int steps_right() const { return this->steps_right_; }
  int steps_left() const { return this->steps_left_; }
  const Touch &touch() const { return this->touch_; }

 protected:
  struct Edge {
    uint32_t us;
    uint8_t line;
    bool level;
  };
  struct Line {
    int pin{-1};
    DeviceTest *test{nullptr};
    uint8_t index{0};
  };
  struct Event {
    uint32_t id;
    uint32_t us;
    const char *kind;
    const char *detail;
    int value;
  };

  void watch_(Line &line);
  void unwatch_(Line &line);
  static void edge_isr(void *arg);

  bool active_{false};
  bool changed_{false};
  std::atomic<bool> asked_{false};
  uint32_t asked_at_{0};
  uint32_t next_id_{1};
  int steps_per_turn_{30};
  int position_{0}, steps_right_{0}, steps_left_{0};
  Touch touch_;
  Line lines_[LINES];
  std::deque<Event> events_;

  // Written by the interrupt, read by loop()
  static constexpr uint32_t EDGES = 256;
  Edge edges_[EDGES];
  volatile uint32_t edge_head_{0}, edge_tail_{0};
  volatile bool edges_lost_{false};
};

}  // namespace esphome::knob_remote
