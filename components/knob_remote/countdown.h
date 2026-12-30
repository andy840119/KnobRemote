#pragma once

#include <algorithm>
#include <cstdint>

#include "time_steps.h"

namespace esphome::knob_remote {

/// A countdown timer of the pull-down shade, see spec/device/settings.md. It keeps running while its screen is closed.
/// Plain C++: the time comes from the caller.
class Countdown {
 public:
  enum class State : uint8_t { SET, RUNNING, PAUSED };
  static constexpr int MAX_SECONDS = TimeSteps::MAX_SECONDS;
  static constexpr int FIRST_SECONDS = 5 * 60;  ///< where the user starts to choose

  /// A fixed time, or 0 when the user chooses it on the device. One that already runs is not changed.
  void set_fixed(int seconds) {
    this->fixed_s_ = seconds;
    this->chosen_s_ = this->first_s_();
  }
  bool is_fixed() const { return this->fixed_s_ != 0; }

  State state() const { return this->state_; }
  /// It was started and has not ended
  bool is_active() const { return this->state_ != State::SET; }

  /// The knob: to the next time while it is chosen, and by a little once it was started. False at the end.
  bool change(int steps, const TimeSteps &table, uint32_t now) {
    bool changed = false;
    for (; steps != 0; steps += steps > 0 ? -1 : 1) {
      if (this->state_ == State::SET) {
        const int next = steps > 0 ? table.next(this->chosen_s_) : table.previous(this->chosen_s_);
        changed |= next != this->chosen_s_;
        this->chosen_s_ = next;
      } else {
        const int step = this->left_ms(now) < FINE_BELOW_MS + (steps > 0 ? 0 : 1) ? FINE_S : COARSE_S;
        changed |= this->add_(steps > 0 ? step : -step, now);
      }
    }
    return changed;
  }
  /// Exactly this much, for a finger on one of the numbers. It stops at the end.
  bool add(int seconds, uint32_t now) {
    if (this->state_ != State::SET)
      return this->add_(seconds, now);
    const int next = this->chosen_s_ + seconds;
    if (next < 1 || next > MAX_SECONDS)
      return false;
    this->chosen_s_ = next;
    return true;
  }

  /// Start, pause or continue
  void toggle(uint32_t now) {
    if (this->state_ == State::RUNNING) {
      this->left_ms_ = this->left_ms(now);
      this->state_ = State::PAUSED;
      return;
    }
    if (this->state_ == State::SET)
      this->left_ms_ = this->total_ms_ = this->set_ms_ = this->chosen_ms_();
    this->changing_ = false;
    this->started_ = now;
    this->state_ = State::RUNNING;
  }
  /// Back to choosing the time, with the one that it was started with
  void cancel() { this->state_ = State::SET; }
  /// The same, with the time that it has at first
  void reset() {
    this->state_ = State::SET;
    this->chosen_s_ = this->first_s_();
  }

  uint32_t left_ms(uint32_t now) const {
    if (this->state_ == State::SET)
      return this->chosen_ms_();
    if (this->state_ == State::PAUSED)
      return this->left_ms_;
    const uint32_t passed = now - this->started_;
    return passed >= this->left_ms_ ? 0 : this->left_ms_ - passed;
  }
  bool is_over(uint32_t now) const { return this->state_ == State::RUNNING && this->left_ms(now) == 0; }
  /// How much of the whole time is left
  float level(uint32_t now) const {
    return this->state_ == State::SET ? 1 : std::min(static_cast<float>(this->left_ms(now)) / this->total_ms_, 1.0f);
  }
  /// While the user changes one that was started: where on the ring the time is that was set before. 1 is the end of
  /// the ring, where nothing has to be shown, as at any other time.
  float before_level() const {
    return this->changing_ ? std::min(static_cast<float>(this->set_ms_) / this->total_ms_, 1.0f) : 1;
  }
  /// The whole ring. Grows when more is added than there is room for.
  uint32_t total_ms() const { return this->total_ms_; }
  /// The user is done with changing it: what it has now is the time that was set
  void settle() {
    if (this->changing_)
      this->set_ms_ = this->changed_ms_;
    this->changing_ = false;
  }
  bool is_changing() const { return this->changing_; }

 protected:
  /// Below 5 minutes, a few seconds matter
  static constexpr uint32_t FINE_BELOW_MS = 5 * 60 * 1000;
  static constexpr int FINE_S = 15, COARSE_S = 60;

  int first_s_() const { return this->is_fixed() ? this->fixed_s_ : FIRST_SECONDS; }
  uint32_t chosen_ms_() const { return this->chosen_s_ * 1000; }
  /// Never ends the timer: something has to be left
  bool add_(int seconds, uint32_t now) {
    const int64_t left = static_cast<int64_t>(this->left_ms(now)) + seconds * 1000;
    if (left < 1000 || left > static_cast<int64_t>(MAX_SECONDS) * 1000)
      return false;
    this->left_ms_ = this->changed_ms_ = left;
    this->changing_ = true;
    this->started_ = now;
    this->total_ms_ = std::max(this->total_ms_, this->left_ms_);
    return true;
  }

  State state_{State::SET};
  int chosen_s_{FIRST_SECONDS};
  int fixed_s_{0};
  uint32_t started_{0};
  uint32_t set_ms_{0};      ///< the time that the user has set last
  uint32_t changed_ms_{0};  ///< and the one that is being set
  bool changing_{false};
  uint32_t total_ms_{0}, left_ms_{0};
};

}  // namespace esphome::knob_remote
