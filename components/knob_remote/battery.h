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
  /// The voltages of 0 % and 100 %
  struct Range {
    float empty{3.30f}, full{4.18f};
  };
  /// The voltages of 100 %, 95 % and so on down to 0 %, measured with this battery. They never rise.
  struct Curve {
    static constexpr size_t POINTS = 21;
    uint16_t mv[POINTS]{};
    uint32_t seconds{0};  ///< from full to empty
    bool is_measured() const { return this->mv[0] != 0; }
  };
  static constexpr const char *STATE_KEYS[] = {"unknown", "battery", "usb", "implausible"};

  void set_voltage(float voltage) { this->voltage_ = voltage; }
  float voltage() const { return this->voltage_; }
  /// The range that the configuration of the board gives
  const Range &default_range() const { return this->default_range_; }
  void set_default_range(const Range &range) { this->default_range_ = range; }
  /// What was measured with this battery counts instead of the range. Without a measured one, the range is used.
  const Curve &curve() const { return this->curve_; }
  void set_curve(const Curve &curve) { this->curve_ = curve; }

  State state() const {
    if (std::isnan(this->voltage_))
      return State::UNKNOWN;
    // The device does not run below this, and USB does not give more.
    if (this->voltage_ < 2.5f || this->voltage_ > 5.5f)
      return State::IMPLAUSIBLE;
    // A full battery has 4.2 V. USB arrives through a diode, with about 4.6 V.
    return this->voltage_ > 4.4f ? State::USB : State::BATTERY;
  }

  /// Roughly how full the battery is. The voltage drops while the device needs much power.
  int percent() const { return this->curve_.is_measured() ? this->measured_percent_() : this->usual_percent_(); }

 protected:
  int measured_percent_() const {
    static constexpr int STEP = 100 / (Curve::POINTS - 1);
    const auto &mv = this->curve_.mv;
    const float voltage = this->voltage_ * 1000;
    if (voltage >= mv[0])
      return 100;
    for (size_t i = 1; i < Curve::POINTS; i++) {
      if (voltage >= mv[i])  // and below the one before, so they differ
        return 100 - static_cast<int>(std::lround(STEP * (i - (voltage - mv[i]) / (mv[i - 1] - mv[i]))));
    }
    return 0;
  }

  /// That of a usual lithium battery, stretched to the range
  int usual_percent_() const {
    struct Point {
      float voltage;
      int percent;
    };
    static constexpr Point CURVE[] = {{3.30f, 0},  {3.68f, 10}, {3.74f, 20}, {3.77f, 30}, {3.79f, 40}, {3.82f, 50},
                                      {3.87f, 60}, {3.92f, 70}, {3.98f, 80}, {4.06f, 90}, {4.18f, 100}};
    static constexpr size_t POINTS = sizeof(CURVE) / sizeof(CURVE[0]);
    const Range &range = this->default_range_;
    const float bottom = CURVE[0].voltage, top = CURVE[POINTS - 1].voltage;
    const float voltage = bottom + (this->voltage_ - range.empty) / (range.full - range.empty) * (top - bottom);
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

  float voltage_{NAN};
  Range default_range_;
  Curve curve_;
};

}  // namespace esphome::knob_remote
