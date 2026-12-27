#pragma once

#include <cstdint>

namespace esphome::knob_remote {

/// Finds the steps of a knob that has one switch for each direction, and no quadrature signal.
///
/// The switch of a direction closes as soon as the knob leaves its place, also when it then falls back. Only when
/// the knob reaches the next place, the lever springs back so fast that it also touches the other switch: about
/// 0.16 ms after the release, for 0.1 ms. So a step is a line that stays low, followed by a pulse on the other one.
/// See "Knob signal" in knobs/JC3636F318/README.md for the measurements.
///
/// Plain C++: call sample() once every millisecond.
class KnobSwitch {
 public:
  static constexpr uint8_t PRESSED_SAMPLES = 2;
  static constexpr uint8_t RELEASED_SAMPLES = 3;

  /// `low` is the level now. `pulsed` is true when the line went low since the last call, however short that was.
  /// Returns 1 for a step to the right, -1 for one to the left, otherwise 0.
  int sample(bool right_low, bool left_low, bool right_pulsed, bool left_pulsed) {
    const bool quiet = !right_low && !left_low;
    if (this->direction_ == 0 && !this->waiting_) {
      this->right_ = right_low ? this->right_ + 1 : 0;
      this->left_ = left_low ? this->left_ + 1 : 0;
      this->direction_ = this->right_ >= PRESSED_SAMPLES ? 1 : this->left_ >= PRESSED_SAMPLES ? -1 : 0;
      this->right_ = this->direction_ == 0 ? this->right_ : 0;
      this->left_ = this->direction_ == 0 ? this->left_ : 0;
      this->sprang_back_ = false;
      this->quiet_ = 0;
      return 0;
    }
    // Between the switch closing and both lines being quiet again
    this->sprang_back_ |= this->direction_ > 0 ? left_pulsed : right_pulsed;
    this->quiet_ = quiet ? this->quiet_ + 1 : 0;
    if (this->quiet_ < RELEASED_SAMPLES)
      return 0;
    const int step = this->sprang_back_ ? this->direction_ : 0;
    this->waiting_ = false;
    this->direction_ = 0;
    return step;
  }

 protected:
  bool waiting_{true};  // a line that is already low at the start is not a step
  int direction_{0};    // of the switch that closed
  bool sprang_back_{false};
  uint8_t right_{0}, left_{0}, quiet_{0};
};

}  // namespace esphome::knob_remote
