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
  virtual void on_hold(int x, int y) = 0;          ///< rested for HOLD_MS, or the knob turned while pressed
  virtual void on_hold_release() = 0;              ///< always follows on_hold: the finger left, or moves on to press-swipe
  virtual void on_swipe(Direction direction) = 0;  ///< moved instead of holding
  virtual void on_press_swipe(Direction direction) = 0;  ///< dragged, repeats. During a hold only with moves_in_hold()
  /// Asked when the finger lands. If true, the speed decides: a quick finger swipes, and is only recognised when it
  /// leaves. A slow one press-swipes. If false, the screen may follow the finger, see on_drag_start().
  virtual bool can_press_swipe() = 0;
  /// Asked while a finger that can press-swipe holds. If true, moving it press-swipes and the hold goes on.
  virtual bool moves_in_hold() { return false; }
  /// The finger starts to move. If true, the screen follows it from now on. If false, it can become a swipe.
  virtual bool on_drag_start(Direction direction) { return false; }
  /// How far the finger moved since on_drag_start, along the same axis. Right and down are positive.
  virtual void on_drag(int moved) {}
  /// Always follows on_drag_start. The speed of the finger when it left, in px/ms
  virtual void on_drag_end(float speed) {}
};

/// Turns raw touch points into gestures. Plain C++, so it does not know about the screen.
class GestureRecognizer {
 public:
  static constexpr uint32_t HOLD_MS = 500;
  static constexpr int SWIPE_PX = 45;
  static constexpr int STILL_PX = 18;  ///< a finger that moves less than this is not moving
  static constexpr int REST_PX = 8;    ///< the same for a finger that can press-swipe: it must rest to be a hold
  static constexpr int MOVED_PX = 28;  ///< one that moves this far does it on purpose, about 3.5 mm
  static constexpr int STEP_PX = 40;   ///< the way between two press-swipes of the same drag
  /// A finger is dragging when it moved more slowly than this since it landed, which includes one that waited first.
  /// DRAG_MS leaves a swipe the time to get going.
  static constexpr float DRAG_PX_PER_MS = 0.3f;
  static constexpr uint32_t DRAG_MS = 150;
  static constexpr uint32_t SPEED_MS = 100;  ///< the last part of the way, which gives the speed at the end

  explicit GestureRecognizer(GestureListener *listener) : listener_(listener) {}

  void touch(int x, int y, uint32_t now) {
    if (this->state_ == State::IDLE) {
      this->state_ = State::PRESSED;
      this->start_x_ = this->x_ = x;
      this->start_y_ = this->y_ = y;
      this->since_ = this->rested_since_ = now;
      this->rest_x_ = x;
      this->rest_y_ = y;
      this->can_press_swipe_ = this->listener_->can_press_swipe();
      this->point_count_ = 0;
      this->remember_(now);
      return;
    }
    this->x_ = x;
    this->y_ = y;
    this->remember_(now);
    if (std::max(std::abs(x - this->rest_x_), std::abs(y - this->rest_y_)) > REST_PX) {
      this->rested_since_ = now;
      this->rest_x_ = x;
      this->rest_y_ = y;
    }
    if (this->state_ == State::PRESSED && !this->can_press_swipe_ && this->distance_() > STILL_PX)
      this->start_drag_();
    if (this->state_ == State::FOLLOWED) {
      this->listener_->on_drag(this->along_(x, y) - this->drag_from_);
      return;
    }
    if (this->state_ == State::PRESSED && !this->can_press_swipe_ && this->distance_() >= SWIPE_PX) {
      this->state_ = State::DONE;
      this->listener_->on_swipe(this->direction_());
    } else {
      this->check_drag_(now);
    }
  }

  void release(uint32_t now) {
    const State state = this->state_;
    this->state_ = State::IDLE;
    if (state == State::PRESSED) {
      if (this->distance_() <= STILL_PX) {
        this->listener_->on_tap(this->start_x_, this->start_y_);
      } else if (this->can_press_swipe_ && this->distance_() >= MOVED_PX) {
        this->listener_->on_swipe(this->direction_());
      }
    } else if (state == State::HOLDING) {
      this->listener_->on_hold_release();
    } else if (state == State::FOLLOWED) {
      this->listener_->on_drag_end(this->speed_(now));
    }
  }

  void loop(uint32_t now) {
    this->check_drag_(now);  // a finger that stopped sends no new points
    const bool rested = this->can_press_swipe_ ? now - this->rested_since_ >= HOLD_MS
                                               : now - this->since_ >= HOLD_MS && this->distance_() <= STILL_PX;
    if (this->state_ == State::PRESSED && rested)
      this->start_hold_();
  }

  /// Turning the knob with a finger on the screen counts as a hold, even before HOLD_MS.
  void knob_turned() {
    if (this->state_ == State::PRESSED || this->state_ == State::DRAGGING)
      this->start_hold_();
    else if (this->state_ == State::FOLLOWED)
      this->ignore_until_release();
    this->turned_ = true;
  }

  /// Drop everything until the finger leaves the screen
  void ignore_until_release() {
    const State state = this->state_;
    if (state != State::IDLE)
      this->state_ = State::DONE;
    if (state == State::FOLLOWED)
      this->listener_->on_drag_end(0);
  }

 protected:
  enum class State : uint8_t { IDLE, PRESSED, DRAGGING, HOLDING, FOLLOWED, DONE };
  struct Point {
    int x, y;
    uint32_t at;
  };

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
  void check_drag_(uint32_t now) {
    const int distance = this->distance_();
    if (this->state_ == State::PRESSED) {
      const uint32_t time = now - this->since_;
      const bool slow = time >= HOLD_MS || (time >= DRAG_MS && distance < time * DRAG_PX_PER_MS);
      if (!this->can_press_swipe_ || distance < MOVED_PX || !slow)
        return;
      this->state_ = State::DRAGGING;
    } else if (this->state_ == State::HOLDING && this->can_press_swipe_ && this->listener_->moves_in_hold()) {
      if (distance < STEP_PX)
        return;
    } else if (this->state_ == State::HOLDING) {
      // The hold ends before the first step, so that the user sees what the drag will change.
      // After a turn, the finger only stays there to turn on.
      if (this->can_press_swipe_ && !this->turned_ && distance > STILL_PX) {
        this->state_ = State::DRAGGING;
        this->listener_->on_hold_release();
      }
      return;
    } else if (this->state_ != State::DRAGGING || distance < STEP_PX) {
      return;
    }
    const Direction direction = this->direction_();
    this->start_x_ = this->x_;
    this->start_y_ = this->y_;
    this->listener_->on_press_swipe(direction);
  }
  int along_(int x, int y) const { return this->horizontal_ ? x : y; }
  void start_drag_() {
    const Direction direction = this->direction_();
    if (!this->listener_->on_drag_start(direction))
      return;
    this->state_ = State::FOLLOWED;
    this->horizontal_ = direction == Direction::LEFT || direction == Direction::RIGHT;
    // The first STILL_PX were needed to recognise it. Without them, the screen does not jump.
    const bool forward = direction == Direction::RIGHT || direction == Direction::DOWN;
    this->drag_from_ = this->along_(this->start_x_, this->start_y_) + (forward ? STILL_PX : -STILL_PX);
  }
  void remember_(uint32_t now) { this->points_[this->point_count_++ % POINTS] = {this->x_, this->y_, now}; }
  float speed_(uint32_t now) const {
    // A finger that rests sends no points, so its speed is 0
    const Point &to = this->points_[(this->point_count_ - 1) % POINTS];
    if (now - to.at > SPEED_MS)
      return 0;
    // From the oldest point of the last SPEED_MS of the way. Not counted from now: a touchscreen can tell late that the
    // finger left, and with few points only the last one would remain.
    for (unsigned i = this->point_count_ > POINTS ? this->point_count_ - POINTS : 0; i + 1 < this->point_count_; i++) {
      const Point &from = this->points_[i % POINTS];
      if (to.at - from.at <= SPEED_MS && to.at != from.at)
        return static_cast<float>(this->along_(to.x, to.y) - this->along_(from.x, from.y)) / (to.at - from.at);
    }
    return 0;
  }
  void start_hold_() {
    this->state_ = State::HOLDING;
    this->turned_ = false;
    this->start_x_ = this->x_;
    this->start_y_ = this->y_;
    this->listener_->on_hold(this->x_, this->y_);
  }

  GestureListener *listener_;
  State state_{State::IDLE};
  int start_x_{0}, start_y_{0}, x_{0}, y_{0};
  uint32_t since_{0};
  int rest_x_{0}, rest_y_{0};
  uint32_t rested_since_{0};
  bool turned_{false};  // the knob, during a hold
  bool can_press_swipe_{false};
  bool horizontal_{false};
  int drag_from_{0};
  static constexpr unsigned POINTS = 16;
  Point points_[POINTS]{};
  unsigned point_count_{0};
};

}  // namespace esphome::knob_remote
