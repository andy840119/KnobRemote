#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>

namespace esphome::knob_remote {

/// A date and a time as separate numbers, and how the knob changes one of them. Plain C++.
struct Moment {
  enum Field : int { YEAR, MONTH, DAY, HOUR, MINUTE };
  static constexpr int FIELDS = 5;
  static constexpr int YEARS_SHOWN = 20;  ///< the ring starts again with the next ones

  int fields[FIELDS]{2026, 1, 1, 0, 0};

  bool operator==(const Moment &) const = default;

  /// First and last value of a field, and how many ticks are between two long ones
  struct Range {
    int first, last, major;
  };
  Range range(int field) const {
    const int years = this->fields[YEAR] - this->fields[YEAR] % YEARS_SHOWN;
    const Range ranges[] = {{years, years + YEARS_SHOWN - 1, 5},
                            {1, 12, 3},
                            {1, days_in_month(this->fields[YEAR], this->fields[MONTH]), 5},
                            {0, 23, 6},
                            {0, 59, 5}};
    return ranges[field];
  }

  /// Returns false when it was already at the end. The year has no end, and the time starts again.
  bool step(int field, int steps) {
    const Range range = this->range(field);
    int &value = this->fields[field];
    const int before = value;
    if (field == YEAR) {
      value = std::clamp(value + steps, 1970, 9999);
    } else if (field >= HOUR) {
      const int count = range.last + 1;
      value = ((value + steps) % count + count) % count;
    } else {
      value = std::clamp(value + steps, range.first, range.last);
    }
    // Another month can be shorter
    this->fields[DAY] = std::min(this->fields[DAY], this->range(DAY).last);
    return value != before || steps == 0;
  }

  static int days_in_month(int year, int month) {
    static constexpr int DAYS[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    return DAYS[month - 1] + (month == 2 && leap);
  }

  /// "2026-12-31"
  std::string date() const {
    char text[24];
    snprintf(text, sizeof(text), "%04d-%02d-%02d", this->fields[YEAR], this->fields[MONTH], this->fields[DAY]);
    return text;
  }
  /// "07:45:00"
  std::string time() const {
    char text[24];
    snprintf(text, sizeof(text), "%02d:%02d:00", this->fields[HOUR], this->fields[MINUTE]);
    return text;
  }

  /// Seconds since 1970, with the fields as UTC
  int64_t to_epoch() const {
    // Days from 1970, counted in years that start in March
    const int y = this->fields[YEAR] - (this->fields[MONTH] <= 2), m = this->fields[MONTH], d = this->fields[DAY];
    const int era = y / 400, yoe = y - era * 400;
    const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (static_cast<int64_t>(era) * 146097 + doe - 719468) * 86400 + this->fields[HOUR] * 3600 +
           this->fields[MINUTE] * 60;
  }
};

/// What Home Assistant sends for a date, a time or both: "2026-12-31", "07:45:00", "2026-12-31 07:45:00" or
/// "2026-12-30T23:45:00.123+00:00"
struct ParsedMoment {
  Moment moment;
  bool has_date{false}, has_time{false};
  bool has_zone{false};
  int64_t epoch{0};  ///< only with a time zone

  bool parse(const std::string &text) {
    const char *at = text.c_str();
    int *f = this->moment.fields;
    int length = 0;
    if (sscanf(at, "%4d-%2d-%2d%n", &f[0], &f[1], &f[2], &length) == 3) {
      if (f[1] < 1 || f[1] > 12 || f[2] < 1 || f[2] > 31)
        return false;
      this->has_date = true;
      at += length;
      if (*at == 'T' || *at == ' ')
        at++;
    }
    int second = 0;
    if (sscanf(at, "%2d:%2d%n", &f[3], &f[4], &length) != 2)
      return this->has_date && *at == '\0';
    if (f[3] < 0 || f[3] > 23 || f[4] < 0 || f[4] > 59)
      return false;
    this->has_time = true;
    at += length;
    if (sscanf(at, ":%2d%n", &second, &length) == 1)
      at += length;
    while (*at == '.' || (*at >= '0' && *at <= '9'))
      at++;
    int hours = 0, minutes = 0;
    if (*at == 'Z') {
      this->has_zone = true;
    } else if ((*at == '+' || *at == '-') && sscanf(at + 1, "%2d:%2d", &hours, &minutes) == 2) {
      this->has_zone = true;
      if (*at == '-') {
        hours = -hours;
        minutes = -minutes;
      }
    }
    if (this->has_zone)
      this->epoch = this->moment.to_epoch() + second - hours * 3600 - minutes * 60;
    return true;
  }
};

}  // namespace esphome::knob_remote
