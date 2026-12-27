#pragma once

#include <cstdint>

namespace esphome::knob_remote {

/// Where the screen is with reading its picture, from its refresh signal (TE). Plain C++, times in µs.
///
/// Rows are counted in the order in which the screen reads them. New rows must not be written where the screen
/// is reading, or the top and the bottom of the picture are from different moments (tearing). Writing is about
/// twice as fast as reading, so there are two safe moments: before the screen reaches the first row, because
/// writing then stays ahead, and after it passed the last one.
class Beam {
 public:
  static constexpr uint32_t MIN_PERIOD = 8000, MAX_PERIOD = 40000;
  /// The screen pauses between two pictures, so it is a little behind the calculated row
  static constexpr int MARGIN = 24;
  /// The first rows need this long to arrive, counted in rows that the screen reads meanwhile
  static constexpr int LEAD = 12;

  explicit Beam(int rows) : rows_(rows) {}

  /// `at` is the time of the last signal, `period` the time between the last two
  void set(uint32_t at, uint32_t period) {
    this->at_ = at;
    this->period_ = period;
  }
  /// False without a signal: then do not wait
  bool is_running(uint32_t now) const {
    return this->period_ >= MIN_PERIOD && this->period_ <= MAX_PERIOD && now - this->at_ < 3 * this->period_;
  }
  /// How long to wait before writing the rows from `first` up to, but not including, `end`
  uint32_t wait(int first, int end, uint32_t now) const {
    const uint32_t passed = (now - this->at_) % this->period_;
    const int row = static_cast<uint64_t>(passed) * this->rows_ / this->period_;
    if (row <= (first > LEAD ? first - LEAD : 0) || row >= end + MARGIN)
      return 0;
    const int free = end + MARGIN < this->rows_ ? end + MARGIN : this->rows_;
    return static_cast<uint64_t>(free) * this->period_ / this->rows_ + 1 - passed;
  }

  /// The number of the first picture that shows a row written at `time`, counted from the last signal. Rows with
  /// different numbers are on the screen together with older ones.
  int first_picture(int row, uint32_t time) const {
    const int64_t read = static_cast<int64_t>(row) * this->period_ / this->rows_;
    const int64_t late = static_cast<int32_t>(time - this->at_) - read;
    return late <= 0 ? -static_cast<int>(-late / this->period_) : static_cast<int>((late - 1) / this->period_) + 1;
  }

 protected:
  int rows_;
  uint32_t at_{0}, period_{0};
};

}  // namespace esphome::knob_remote
