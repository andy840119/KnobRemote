#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace esphome::knob_remote {

/// What the measured supply voltage means. Plain C++.
///
/// The voltage is that of whatever runs the device. While USB is plugged in that is USB, so nothing is known about
/// the battery then, and also not whether it is charging.
class Battery {
 public:
  enum class State : uint8_t { UNKNOWN, BATTERY, USB, IMPLAUSIBLE };
  /// The voltages that this battery has had so far, or 0. They help the user to choose the range.
  struct Seen {
    uint16_t lowest_mv{0}, highest_mv{0};
  };
  /// The voltages of 0 % and 100 %
  struct Range {
    float empty{3.30f}, full{4.18f};
  };
  static constexpr const char *STATE_KEYS[] = {"unknown", "battery", "usb", "implausible"};

  void set_voltage(float voltage) {
    this->voltage_ = voltage;
    const uint16_t mv = this->state() == State::BATTERY ? static_cast<uint16_t>(std::lround(voltage * 1000)) : 0;
    // Only what two readings have in common, because the voltage can be anything while USB is plugged in or out
    if (mv != 0 && this->last_mv_ != 0) {
      this->seen_.highest_mv = std::max(this->seen_.highest_mv, std::min(mv, this->last_mv_));
      const uint16_t low = std::max(mv, this->last_mv_);
      this->seen_.lowest_mv = this->seen_.lowest_mv == 0 ? low : std::min(this->seen_.lowest_mv, low);
    }
    this->last_mv_ = mv;
  }
  float voltage() const { return this->voltage_; }
  const Seen &seen() const { return this->seen_; }
  void set_seen(const Seen &seen) { this->seen_ = seen; }
  /// The range that the configuration of the board gives
  const Range &default_range() const { return this->default_range_; }
  void set_default_range(const Range &range) {
    this->default_range_ = range;
    this->range_ = range;
  }
  /// The range that is used: that of the board, or what the user has measured
  void set_range(const Range &range) { this->range_ = range; }

  State state() const {
    if (std::isnan(this->voltage_))
      return State::UNKNOWN;
    // The device does not run below this, and USB does not give more.
    if (this->voltage_ < 2.5f || this->voltage_ > 5.5f)
      return State::IMPLAUSIBLE;
    // A full battery has 4.2 V. USB arrives through a diode, with about 4.6 V.
    return this->voltage_ > 4.4f ? State::USB : State::BATTERY;
  }

  /// Roughly how full a lithium battery with this voltage is. The curve is stretched to the range.
  /// The voltage drops while the device needs much power.
  int percent() const {
    struct Point {
      float voltage;
      int percent;
    };
    static constexpr Point CURVE[] = {{3.30f, 0},  {3.68f, 10}, {3.74f, 20}, {3.77f, 30}, {3.79f, 40}, {3.82f, 50},
                                      {3.87f, 60}, {3.92f, 70}, {3.98f, 80}, {4.06f, 90}, {4.18f, 100}};
    static constexpr size_t POINTS = sizeof(CURVE) / sizeof(CURVE[0]);
    const float bottom = CURVE[0].voltage, top = CURVE[POINTS - 1].voltage;
    const float voltage = bottom + (this->voltage_ - this->range_.empty) / (this->range_.full - this->range_.empty) * (top - bottom);
    if (!(voltage > bottom))
      return 0;
    for (size_t i = 1; i < POINTS; i++) {
      const Point &low = CURVE[i - 1], &high = CURVE[i];
      if (voltage < high.voltage) {
        const float part = (voltage - low.voltage) / (high.voltage - low.voltage);
        return low.percent + static_cast<int>(std::lround(part * (high.percent - low.percent)));
      }
    }
    return 100;
  }

 protected:
  float voltage_{NAN};
  uint16_t last_mv_{0};  ///< 0: it was not the battery
  Seen seen_;
  Range default_range_, range_;
};

}  // namespace esphome::knob_remote
