#pragma once

#include <cstddef>
#include <cstdint>

namespace esphome::knob_remote {

/// What the test of the screen shows, and where the moving part is. Ui draws it. Plain C++.
class DisplayTest {
 public:
  enum class Pattern : uint8_t {
    INDICATOR,  ///< the ring of the knob, with a number in the middle
    BAR_X,      ///< a vertical bar that moves sideways: tearing breaks it into pieces
    BAR_Y,      ///< a horizontal bar that moves down: tearing changes its height
    CHECKER,
    LINES,  ///< lines of 1 px in both directions
    GRADIENT,
    RED,
    GREEN,
    BLUE,
    WHITE,
    BLACK,
  };
  static constexpr const char *PATTERN_KEYS[] = {"indicator", "bar_x", "bar_y", "checker", "lines", "gradient",
                                                 "red",       "green", "blue",  "white",   "black"};
  static constexpr size_t PATTERNS = 11;

  enum class Speed : uint8_t { KNOB, SLOW, NORMAL, FAST };
  static constexpr const char *SPEED_KEYS[] = {"knob", "slow", "normal", "fast"};
  static constexpr size_t SPEEDS = 4;

  void start() { *this = DisplayTest(); }
  void set_pattern(Pattern pattern) { this->pattern_ = pattern; }
  void set_speed(Speed speed) { this->speed_ = speed; }

  bool is_moving() const { return this->pattern_ <= Pattern::BAR_Y; }
  /// Pictures per second, or 0 for as many as possible
  void set_limit(int limit) { this->limit_ = limit; }
  /// Returns true when the moving part has to be drawn at another place
  bool loop(uint32_t now) {
    const uint32_t passed = now - this->looped_at_;
    this->looped_at_ = now;
    if (this->is_moving() && this->speed_ != Speed::KNOB) {
      static constexpr uint32_t ROUND_MS[SPEEDS] = {0, 8000, 3000, 1000};
      // After a pause it goes on from the same place
      this->move_(static_cast<float>(passed < 100 ? passed : 0) / ROUND_MS[static_cast<uint8_t>(this->speed_)]);
    }
    const uint32_t step = this->limit_ > 0 ? 1000 / this->limit_ : MIN_STEP_MS;
    if (!this->moved_ || now - this->drawn_at_ < step)
      return false;
    // Adds the step instead of using the time now, or being late once would make every picture later
    this->drawn_at_ = now - this->drawn_at_ < 2 * step ? this->drawn_at_ + step : now;
    this->moved_ = false;
    return true;
  }
  /// The knob moved by a part of a turn
  void turned(float part) {
    if (this->is_moving() && this->speed_ == Speed::KNOB)
      this->move_(part);
  }

  int limit() const { return this->limit_; }
  Pattern pattern() const { return this->pattern_; }
  Speed speed() const { return this->speed_; }
  /// Of the moving part, from 0 to 1
  float place() const { return this->place_; }

 protected:
  static constexpr uint32_t MIN_STEP_MS = 16;  // LVGL does not draw more often

  void move_(float part) {
    this->moved_ = true;
    this->place_ += part;
    while (this->place_ >= 1.0f)
      this->place_ -= 1.0f;
    while (this->place_ < 0.0f)
      this->place_ += 1.0f;
  }

  Pattern pattern_{Pattern::INDICATOR};
  Speed speed_{Speed::NORMAL};
  float place_{0};
  int limit_{0};
  bool moved_{false};
  uint32_t looped_at_{0}, drawn_at_{0};
};

}  // namespace esphome::knob_remote
