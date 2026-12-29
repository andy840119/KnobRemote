#pragma once

#include <algorithm>
#include <cstdint>

namespace esphome::knob_remote {

/// The countdown timer of spec/device/settings.md. It keeps running while its screen is closed.
/// Plain C++: the time comes from the caller.
class Countdown {
 public:
  enum class State : uint8_t { SET, RUNNING, PAUSED };
  static constexpr int MAX_MINUTES = 60;

  State state() const { return this->state_; }
  int minutes() const { return this->minutes_; }

  void change(int steps) {
    if (this->state_ == State::SET)
      this->minutes_ = std::clamp(this->minutes_ + steps, 1, MAX_MINUTES);
  }
  /// Start, pause or continue
  void toggle(uint32_t now) {
    if (this->state_ == State::RUNNING) {
      this->left_ms_ = this->left_ms(now);
      this->state_ = State::PAUSED;
      return;
    }
    if (this->state_ == State::SET)
      this->left_ms_ = this->minutes_ * 60000;
    this->started_ = now;
    this->state_ = State::RUNNING;
  }
  void reset() { this->state_ = State::SET; }

  uint32_t left_ms(uint32_t now) const {
    if (this->state_ == State::SET)
      return this->minutes_ * 60000;
    if (this->state_ == State::PAUSED)
      return this->left_ms_;
    const uint32_t passed = now - this->started_;
    return passed >= this->left_ms_ ? 0 : this->left_ms_ - passed;
  }
  bool is_over(uint32_t now) const { return this->state_ == State::RUNNING && this->left_ms(now) == 0; }
  /// How much of the ring is filled: of an hour while setting, otherwise of the chosen time
  float level(uint32_t now) const {
    const float total = this->state_ == State::SET ? MAX_MINUTES * 60000.0f : this->minutes_ * 60000.0f;
    return this->left_ms(now) / total;
  }

 protected:
  State state_{State::SET};
  int minutes_{5};
  uint32_t started_{0};
  uint32_t left_ms_{0};
};

}  // namespace esphome::knob_remote
