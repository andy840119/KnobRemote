#pragma once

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
  static constexpr const char *STATE_KEYS[] = {"unknown", "battery", "usb", "implausible"};

  void set_voltage(float voltage) { this->voltage_ = voltage; }
  float voltage() const { return this->voltage_; }
  /// The voltages of 0 % and 100 %
  void set_range(float empty, float full) {
    this->empty_ = empty;
    this->full_ = full;
  }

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
    const float voltage = bottom + (this->voltage_ - this->empty_) / (this->full_ - this->empty_) * (top - bottom);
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
  float empty_{3.30f}, full_{4.18f};
};

}  // namespace esphome::knob_remote
