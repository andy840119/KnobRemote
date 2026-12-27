#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>

namespace esphome::knob_remote {

enum class Direction : uint8_t { LEFT, RIGHT, UP, DOWN };

/// Receives the gestures of spec/device/interaction.md
class GestureListener {
 public:
  virtual void on_tap(int x, int y) = 0;
  virtual void on_hold(int x, int y) = 0;          ///< still pressed after HOLD_MS, or the knob turned while pressed
  virtual void on_hold_release() = 0;              ///< always follows on_hold
  virtual void on_swipe(Direction direction) = 0;  ///< moved instead of holding
  virtual void on_press_swipe(Direction direction) = 0;  ///< moved after on_hold; can repeat
  /// Asked when the finger lands. If true, only a finger that leaves within HOLD_MS swipes. One that stays is
  /// a hold, also when it moves from the start, so that it can press-swipe without waiting first.
  virtual bool can_press_swipe() = 0;
};

/// Turns raw touch points into gestures. Plain C++, so it does not know about the screen.
class GestureRecognizer {
 public:
  static constexpr uint32_t HOLD_MS = 500;
  static constexpr int SWIPE_PX = 45;
  static constexpr int PRESS_SWIPE_PX = 50;
  static constexpr int STILL_PX = 18;  ///< a finger that moves less than this is not moving

  explicit GestureRecognizer(GestureListener *listener) : listener_(listener) {}

  void touch(int x, int y, uint32_t now) {
    if (this->state_ == State::IDLE) {
      this->state_ = State::PRESSED;
      this->start_x_ = this->x_ = x;
      this->start_y_ = this->y_ = y;
      this->since_ = now;
      this->can_press_swipe_ = this->listener_->can_press_swipe();
      return;
    }
    this->x_ = x;
    this->y_ = y;
    if (this->state_ == State::PRESSED && !this->can_press_swipe_ && this->distance_() >= SWIPE_PX) {
      this->state_ = State::DONE;
      this->listener_->on_swipe(this->direction_());
    } else if (this->state_ == State::HOLDING) {
      this->check_press_swipe_();
    }
  }

  void release() {
    const State state = this->state_;
    this->state_ = State::IDLE;
    if (state == State::PRESSED) {
      if (this->distance_() <= STILL_PX) {
        this->listener_->on_tap(this->start_x_, this->start_y_);
      } else if (this->can_press_swipe_ && this->distance_() >= SWIPE_PX) {
        this->listener_->on_swipe(this->direction_());
      }
    } else if (state == State::HOLDING) {
      this->listener_->on_hold_release();
    }
  }

  void loop(uint32_t now) {
    if (this->state_ != State::PRESSED || now - this->since_ < HOLD_MS)
      return;
    if (this->can_press_swipe_) {
      this->state_ = State::HOLDING;
      this->listener_->on_hold(this->x_, this->y_);
      this->check_press_swipe_();  // the way the finger already moved counts too
    } else if (this->distance_() <= STILL_PX) {
      this->start_hold_();
    }
  }

  /// Turning the knob with a finger on the screen counts as a hold, even before HOLD_MS.
  void knob_turned() {
    if (this->state_ == State::PRESSED)
      this->start_hold_();
  }

  /// Drop everything until the finger leaves the screen
  void ignore_until_release() {
    if (this->state_ != State::IDLE)
      this->state_ = State::DONE;
  }

 protected:
  enum class State : uint8_t { IDLE, PRESSED, HOLDING, DONE };

  /// How far the finger moved, along the longer axis
  int distance_() const {
    return std::max(std::abs(this->x_ - this->start_x_), std::abs(this->y_ - this->start_y_));
  }
  Direction direction_() const {
    const int dx = this->x_ - this->start_x_, dy = this->y_ - this->start_y_;
    if (std::abs(dx) > std::abs(dy))
      return dx > 0 ? Direction::RIGHT : Direction::LEFT;
    return dy > 0 ? Direction::DOWN : Direction::UP;
  }
  void check_press_swipe_() {
    if (this->state_ != State::HOLDING || this->distance_() < PRESS_SWIPE_PX)
      return;
    const Direction direction = this->direction_();
    this->start_x_ = this->x_;
    this->start_y_ = this->y_;
    this->listener_->on_press_swipe(direction);
  }
  void start_hold_() {
    this->state_ = State::HOLDING;
    this->start_x_ = this->x_;
    this->start_y_ = this->y_;
    this->listener_->on_hold(this->x_, this->y_);
  }

  GestureListener *listener_;
  State state_{State::IDLE};
  int start_x_{0}, start_y_{0}, x_{0}, y_{0};
  uint32_t since_{0};
  bool can_press_swipe_{false};
};

}  // namespace esphome::knob_remote
