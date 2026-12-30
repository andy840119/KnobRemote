#pragma once

#include <algorithm>
#include <vector>

namespace esphome::knob_remote {

/// How far one step of the knob goes while the time of a timer is chosen. Short times need small steps, and long ones
/// large steps, so the range is cut into parts. Plain C++, all numbers are seconds.
struct TimeSteps {
  struct Part {
    int until;  ///< it starts where the one before it ends, the first one at 0
    int step;
  };
  static constexpr int MAX_PARTS = 12;
  static constexpr int MAX_SECONDS = 24 * 3600;

  /// Up to 10 minutes nearly every time, then only the usual ones: 15, 20, 30, 45 min, 1 h, 1.5 h, 2 h ... 12 h
  std::vector<Part> parts{{180, 15},   {300, 30},   {600, 60},    {1200, 300},  {1800, 600},
                          {3600, 900}, {7200, 1800}, {14400, 3600}, {43200, 7200}};

  bool is_valid() const {
    if (this->parts.empty() || this->parts.size() > MAX_PARTS || this->parts.back().until > MAX_SECONDS)
      return false;
    int from = 0;
    for (const Part &part : this->parts) {
      if (part.step < 1 || part.until - from < part.step)
        return false;
      from = part.until;
    }
    return true;
  }

  int max() const { return this->parts.back().until; }
  /// The next time above this one, also when it lies between two steps
  int next(int seconds) const {
    int from = 0;
    for (const Part &part : this->parts) {
      if (seconds < part.until)
        return std::min(from + ((seconds - from) / part.step + 1) * part.step, part.until);
      from = part.until;
    }
    return seconds;
  }
  int previous(int seconds) const {
    if (seconds > this->max())
      return this->max();
    if (seconds <= this->parts.front().step)
      return seconds;
    int from = 0;
    for (const Part &part : this->parts) {
      if (seconds <= part.until)
        return from + (seconds - from - 1) / part.step * part.step;
      from = part.until;
    }
    return seconds;
  }
  /// How many times can be chosen
  int count() const { return this->up_to_(this->max()); }
  /// Which of them this is, from 0. Between two of them, it is the lower one.
  int index(int seconds) const { return std::max(this->up_to_(seconds) - 1, 0); }

 protected:
  int up_to_(int seconds) const {
    int from = 0, count = 0;
    for (const Part &part : this->parts) {
      if (seconds < part.until)
        return count + (seconds - from) / part.step;
      count += (part.until - from + part.step - 1) / part.step;
      from = part.until;
    }
    return count;
  }
};

}  // namespace esphome::knob_remote
