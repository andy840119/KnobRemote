#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "texts.h"
#include "time_steps.h"

// The objects the user edits on the web page. See spec/model/.
// Plain C++: nothing in this file depends on LVGL.

namespace esphome::knob_remote {

/// Hue 0-360, or one of these.
static constexpr int HUE_INHERIT = -2;  ///< not set: use the usual one (JSON null)
static constexpr int HUE_NONE = -1;     ///< white and grey

/// A setting of the device on its full-screen UI
enum class ControlType : uint8_t { SLIDER, TEXT_SELECT };
struct Control {
  ControlType type{ControlType::SLIDER};
  std::string name;
  int hue{HUE_NONE};
  float min{0}, max{100}, step{1};
  float value{0};    ///< Text-select: the index of the option
  std::string unit;  ///< Slider
  // Text-select
  std::vector<std::string> options;
  std::vector<int> hues;  ///< of the options. Empty: by their order
  bool menu{false};       ///< a tap opens the option
};

/// Something in the pull-down shade: a setting of the device, all of them, or a tool
struct ShadeItem {
  enum class Kind : uint8_t { SETTINGS, BRIGHTNESS, SCREEN_OFF, VIBRATION, SOUND, ADDRESS, TIMER } kind{Kind::SETTINGS};
  std::string id;
  // Only TIMER
  std::string name;
  std::string icon;
  int hue{HUE_INHERIT};
  int seconds{0};  ///< 0: the user chooses the time on the device
};

/// Rules of a time zone, as the web page finds them. Seconds are positive to the west, like in POSIX.
struct TimeZone {
  struct Change {
    int month, week, weekday;  ///< week 5: the last one
    int seconds;               ///< after midnight
  };
  bool known{false};  ///< without it, the one of Home Assistant is used
  int standard{0};
  bool has_summer{false};
  int summer{0};
  Change start{}, end{};
};

struct Config {
  bool knob_ux{false};
  uint8_t brightness{80};         // %
  uint32_t screen_timeout_s{60};  // 0: never
  bool vibration{true};
  uint8_t volume{70};  // %. 0: no sound
  int timer_sound{0};  // of SOUNDS, when the time is up
  // At night, another brightness
  bool night{false};
  int night_from{22 * 60}, night_to{7 * 60};  // minutes after midnight
  uint8_t night_brightness{20};               // %
  int battery_timeout_s{-1};                  // instead of screen_timeout_s while running on the battery. -1: the same
  int battery_empty_mv{0}, battery_full_mv{0};  // 0 % and 100 %. Both 0: as in the configuration of the board
  std::string host_name;                      // also finds the web page: <host_name>.local
  Language language{Language::TRADITIONAL_CHINESE};
  TimeZone time_zone;
  bool light{false};
  std::vector<ShadeItem> shade;  // in this order
  TimeSteps timer_steps;         // of all timers
};

/// One problem that stops the settings from being applied. The web page turns the code into text.
struct ConfigError {
  std::string where;  ///< id of the item, or empty
  const char *code;
};

/// Reads the JSON made by the web page. Returns nullptr when there is any error.
std::unique_ptr<Config> parse_config(const std::string &json, std::vector<ConfigError> &errors);

/// The same settings with another number or switch in "system", which was changed on the device
std::string with_system(const std::string &json, const char *key, int value);
std::string with_system(const std::string &json, const char *key, bool value);
/// Letters, digits and hyphens, as in an address
bool valid_host_name(const std::string &name);

}  // namespace esphome::knob_remote
