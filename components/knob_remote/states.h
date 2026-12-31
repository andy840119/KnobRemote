#pragma once

#include <cstdint>
#include <string>
#include <vector>

// What the states of Home Assistant mean for the user. Home Assistant sends "on", "not_home" and so on, not a text in
// the language of the user. Plain C++.

namespace esphome::knob_remote {

/// The text for a common state. A text that somebody chose, such as the one of a sensor, comes back as it is.
std::string translate_state(const std::string &domain, const std::string &device_class, const std::string &state);
/// The name of an icon that fits to the state, or nullptr
const char *state_icon(const std::string &domain, const std::string &device_class, const std::string &state);

/// Is this the option that turns something off?
bool is_off_option(const std::string &option);
/// The text for an option of a climate or fan entity, such as "cool"
std::string translate_option(const std::string &option);

struct Weather {
  const char *icon;
  int hue;
};
Weather weather_of(const std::string &condition);

/// "3 分鐘前", or short "3 分"
std::string time_ago(int64_t seconds, bool short_text);

/// Home Assistant sends a list as Python prints it: ['a', "it's", <HVACMode.OFF: 'off'>]
std::vector<std::string> parse_list(const std::string &text);

/// "26.50" with one decimal is "26.5". A negative number of decimals leaves it as it is.
std::string round_text(const std::string &number, int decimals);

}  // namespace esphome::knob_remote
