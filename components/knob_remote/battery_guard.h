#pragma once

#include <cstdint>

#include "battery.h"

namespace esphome::knob_remote {

/// Decides when the battery is so low that the user is warned, and when the device has to turn off, because a lithium
/// battery is damaged when it gets much emptier. Plain C++.
///
/// It uses the range of the board, not one of the user, so that nobody can turn the protection off by mistake.
class BatteryGuard {
 public:
  enum class Level : uint8_t { OK, LOW, EMPTY };
  /// So long, because the voltage drops for a moment when the device needs much power
  static constexpr uint32_t CONFIRM_MS = 30000;
  /// Above the empty voltage
  static constexpr float LOW_ABOVE = 0.20f;
  /// The voltage rises a little when the screen turns off. That is not a charged battery.
  static constexpr float RECOVERED_ABOVE = 0.10f;

  Level level() const { return this->level_; }

  void update(const Battery &battery, uint32_t now) {
    if (battery.state() != Battery::State::BATTERY) {  // USB, or nothing is known
      this->level_ = Level::OK;
      this->is_low_ = this->is_empty_ = false;
      return;
    }
    const float empty = battery.default_range().empty, voltage = battery.voltage();
    const bool low = this->lasts_(voltage <= empty + LOW_ABOVE, this->is_low_, this->low_since_, now);
    const bool is_empty = this->lasts_(voltage <= empty, this->is_empty_, this->empty_since_, now);
    if (is_empty) {
      this->level_ = Level::EMPTY;
    } else if (this->level_ == Level::EMPTY && voltage > empty + RECOVERED_ABOVE) {
      this->level_ = Level::LOW;
    }
    if (low && this->level_ == Level::OK) {
      this->level_ = Level::LOW;
    } else if (this->level_ == Level::LOW && voltage > empty + LOW_ABOVE + RECOVERED_ABOVE) {
      this->level_ = Level::OK;
    }
  }

 protected:
  static bool lasts_(bool is, bool &was, uint32_t &since, uint32_t now) {
    if (is && !was)
      since = now;
    was = is;
    return is && now - since >= CONFIRM_MS;
  }

  Level level_{Level::OK};
  bool is_low_{false}, is_empty_{false};
  uint32_t low_since_{0}, empty_since_{0};
};

}  // namespace esphome::knob_remote
