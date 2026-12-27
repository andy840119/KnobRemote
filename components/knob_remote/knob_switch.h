#pragma once

#include <cstdint>

namespace esphome::knob_remote {

/// Finds the steps of a knob that has one switch for each direction, and no quadrature signal.
///
/// One step closes the switch of its direction for as long as the knob is between two detents. When the lever
/// springs back, it bounces, and also touches the other switch for a fraction of a millisecond. So a step only
/// counts when the line stays low, and then nothing counts until both lines are quiet again.
///
/// Plain C++: call sample() once every millisecond.
class KnobSwitch {
 public:
  static constexpr uint8_t PRESSED_SAMPLES = 2;
  static constexpr uint8_t RELEASED_SAMPLES = 3;

  /// Returns 1 for a step to the right, -1 for one to the left, otherwise 0
  int sample(bool right_low, bool left_low) {
    if (this->waiting_) {
      this->quiet_ = right_low || left_low ? 0 : this->quiet_ + 1;
      if (this->quiet_ >= RELEASED_SAMPLES)
        this->waiting_ = false;
      return 0;
    }
    this->right_ = right_low ? this->right_ + 1 : 0;
    this->left_ = left_low ? this->left_ + 1 : 0;
    const int step = this->right_ >= PRESSED_SAMPLES ? 1 : this->left_ >= PRESSED_SAMPLES ? -1 : 0;
    if (step != 0) {
      this->waiting_ = true;
      this->right_ = this->left_ = this->quiet_ = 0;
    }
    return step;
  }

 protected:
  bool waiting_{true};  // a line that is already low at the start is not a step
  uint8_t right_{0}, left_{0}, quiet_{0};
};

}  // namespace esphome::knob_remote
