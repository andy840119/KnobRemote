#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "battery.h"

namespace esphome::knob_remote {

/// Measures how the voltage of this battery falls from full to empty, while the device needs the same power all the time.
/// Then the part of the time that has passed is the part of the charge that is used. Plain C++.
///
/// With USB plugged in only the voltage of USB is known, so the charging cannot be followed. It waits until USB is
/// unplugged, and then finds out whether the battery was full.
class BatteryCalibration {
 public:
  /// The ones after DISCHARGING are results
  enum class State : uint8_t { IDLE, CHARGING, DISCHARGING, DONE, NOT_FULL, USB, RESTARTED };
  static constexpr const char *STATE_KEYS[] = {"idle", "charging", "discharging", "done", "not_full", "usb", "restarted"};

  static constexpr float FULL_TOLERANCE = 0.10f;  ///< V below the 100 % of the board that still count as full
  static constexpr uint32_t SETTLE_MS = 60000;    ///< the voltage of a full battery falls quickly at first
  static constexpr int SURE = 3;                  ///< readings in a row that say that USB was plugged in or out
  static constexpr int EMPTY_READINGS = 10;       ///< in a row, because a short need for power also lowers the voltage
  static constexpr size_t MAX_SAMPLES = 256;      ///< even. When they are used up, two become one.
  static constexpr uint32_t FIRST_INTERVAL_MS = 30000;

  /// `range` is that of the board. It ends at the voltage of 0 %, which protects the battery.
  void start(const Battery::Range &range, uint32_t now) {
    *this = {};
    this->range_ = range;
    this->state_ = State::CHARGING;
    this->started_at_ = this->now_ = now;
  }
  void cancel() { this->state_ = State::IDLE; }
  /// The device was turned off before the end
  void set_restarted() { this->state_ = State::RESTARTED; }

  State state() const { return this->state_; }
  bool is_running() const { return this->state_ == State::CHARGING || this->state_ == State::DISCHARGING; }
  /// Since USB was unplugged, or before that since the start
  uint32_t seconds() const { return (this->now_ - this->started_at_) / 1000; }
  /// The result, once it is DONE
  const Battery::Curve &curve() const { return this->curve_; }

  /// For every reading, about once a second
  void add(const Battery &battery, uint32_t now) {
    if (!this->is_running())
      return;
    this->now_ = now;
    const Battery::State supply = battery.state();
    if (supply != Battery::State::BATTERY && supply != Battery::State::USB)
      return;
    const bool is_other = supply == (this->state_ == State::CHARGING ? Battery::State::BATTERY : Battery::State::USB);
    this->other_ = is_other ? this->other_ + 1 : 0;
    if (this->state_ == State::CHARGING) {
      if (this->other_ >= SURE) {
        this->state_ = State::DISCHARGING;
        this->started_at_ = this->interval_at_ = now;
        this->other_ = 0;
      }
      return;
    }
    if (this->other_ >= SURE)
      this->state_ = State::USB;
    if (!is_other)
      this->add_voltage_(battery.voltage(), now);
  }

 protected:
  void add_voltage_(float voltage, uint32_t now) {
    this->sum_ += voltage;
    this->count_++;
    this->low_ = voltage <= this->range_.empty ? this->low_ + 1 : 0;
    if (!this->was_full_ && (now - this->started_at_ >= SETTLE_MS || this->low_ >= EMPTY_READINGS)) {
      this->was_full_ = this->sum_ / this->count_ >= this->range_.full - FULL_TOLERANCE;
      if (!this->was_full_) {
        this->state_ = State::NOT_FULL;
        return;
      }
    }
    if (now - this->interval_at_ >= this->interval_ms_)
      this->add_sample_(now);
    if (this->low_ >= EMPTY_READINGS) {
      if (this->size_ == 0)
        this->add_sample_(now);
      this->make_curve_(now - this->started_at_);
      this->state_ = State::DONE;
    }
  }

  void add_sample_(uint32_t now) {
    this->samples_[this->size_++] = static_cast<uint16_t>(std::lround(this->sum_ / this->count_ * 1000));
    this->sum_ = 0;
    this->count_ = 0;
    this->interval_at_ = now;
    if (this->size_ < MAX_SAMPLES)
      return;
    // Any length fits, without knowing it before
    for (size_t i = 0; i < MAX_SAMPLES / 2; i++)
      this->samples_[i] = (this->samples_[2 * i] + this->samples_[2 * i + 1]) / 2;
    this->size_ = MAX_SAMPLES / 2;
    this->interval_ms_ *= 2;
  }

  /// The middle one of three, because a moment with more power would otherwise make everything after it look lower
  int sample_(size_t i) const {
    const int before = this->samples_[i == 0 ? 0 : i - 1], after = this->samples_[std::min(i + 1, this->size_ - 1)];
    return std::clamp<int>(this->samples_[i], std::min(before, after), std::max(before, after));
  }

  void make_curve_(uint32_t duration) {
    const auto empty = static_cast<uint16_t>(std::lround(this->range_.empty * 1000));
    uint16_t lowest = UINT16_MAX;
    for (size_t i = 0; i < Battery::Curve::POINTS; i++) {
      // A sample belongs to the middle of its time
      const float time = static_cast<float>(duration) * i / (Battery::Curve::POINTS - 1);
      const float at = std::clamp(time / this->interval_ms_ - 0.5f, 0.0f, static_cast<float>(this->size_ - 1));
      const auto before = static_cast<size_t>(at);
      const size_t after = std::min(before + 1, this->size_ - 1);
      const int low = this->sample_(before), high = this->sample_(after);
      const float mv = low + (at - before) * (high - low);
      lowest = std::max(empty, std::min(lowest, static_cast<uint16_t>(std::lround(mv))));
      this->curve_.mv[i] = lowest;
    }
    this->curve_.mv[Battery::Curve::POINTS - 1] = empty;
    this->curve_.seconds = duration / 1000;
  }

  State state_{State::IDLE};
  Battery::Range range_;
  uint32_t started_at_{0}, now_{0};
  int other_{0};  ///< readings in a row that do not fit to the state
  int low_{0};    ///< readings in a row at the voltage of 0 %
  bool was_full_{false};
  float sum_{0};  ///< of the readings since interval_at_
  int count_{0};
  uint32_t interval_at_{0}, interval_ms_{FIRST_INTERVAL_MS};
  uint16_t samples_[MAX_SAMPLES]{};
  size_t size_{0};
  Battery::Curve curve_;
};

}  // namespace esphome::knob_remote
