#pragma once

#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "moment.h"
#include "texts.h"
#include "time_steps.h"

// The objects the user edits on the web page. See spec/model/.
// Plain C++: nothing in this file depends on LVGL or on Home Assistant.

namespace esphome::knob_remote {

/// Hue 0-360, or one of these.
static constexpr int HUE_INHERIT = -2;  ///< not set: use the colour of the parent (JSON null)
static constexpr int HUE_NONE = -1;     ///< white and grey

/// The back button is a locked part of the outer ring, centred at the bottom.
static constexpr float BACK_ANGLE = 180.0f;
static constexpr float BACK_WIDTH = 60.0f;

enum class ControlType : uint8_t {
  BUTTON,
  SWITCH,
  SLIDER,
  PLUS_MINUS,
  SELECT,
  TEXT_SELECT,
  COLOR,
  DATE,
  TIME,
  DATETIME,
  // Can only be read
  SENSOR,
  BINARY_SENSOR,
  EVENT,
  DEVICE_TRACKER,
  WEATHER,
};
enum class LayoutType : uint8_t { BORDER, CENTER };

/// A Home Assistant action, for example light.turn_on
struct Action {
  std::string name;
  std::string entity;
  std::vector<std::pair<std::string, std::string>> data;
  bool plain{false};  ///< the data are texts as they are, and not templates
};

/// How a slider reads and writes one property of an entity
struct SliderProperty {
  const char *key;        ///< name in the JSON
  const char *domains;    ///< space separated
  const char *attribute;  ///< nullptr: the state itself
  const char *action;     ///< without a dot: prefixed with the entity's domain
  const char *data_key;
  float scale;  ///< from the attribute to the shown value
};

/// How a Select reads and writes one of a few options
struct SelectSource {
  const char *key;        ///< name in the JSON
  const char *domains;    ///< space separated
  const char *attribute;  ///< nullptr: the state itself
  const char *options;    ///< the attribute with all options
  const char *action;     ///< without a dot: prefixed with the entity's domain
  const char *data_key;
  bool translated;  ///< Home Assistant has the same few words for every device
};

/// One day of the forecast
struct WeatherDay {
  int offset;   ///< 0: today
  int weekday;  ///< 0: Sunday
  std::string condition;
  std::string high, low;  ///< empty when they are not known
};

struct Control {
  // --- Saved settings ---
  std::string id;
  std::string name;
  std::string icon;
  ControlType type{ControlType::BUTTON};
  int hue{HUE_INHERIT};
  bool show_state{false};  // on a panel: the state instead of the name
  LayoutType layout{LayoutType::BORDER};
  float angle{0};
  float width{60};
  std::string entity;                       // all but Button and Plus / Minus Slider
  const SliderProperty *property{nullptr};  // Slider, Color
  const SelectSource *source{nullptr};      // Select
  float min{0}, max{100}, step{5};          // Slider. For Select and Color they are set to what fits.
  std::string unit;                         // Slider, and what can only be read: empty for the one of Home Assistant
  std::string attribute;                    // Sensor: shown instead of the state, for example current_temperature
  int decimals{-1};                         // what can only be read: -1 for all that Home Assistant sends
  bool immediate{true};                     // Slider, Select, Text-select, Color
  bool whole{false};                        // Slider: shown without decimals, whatever the step is
  bool menu{false};                         // Text-select of the device itself: a tap opens the option
  std::vector<int> hues;                    // Text-select of the device itself: of the options
  Action action;                            // Button
  Action up, down;                          // Plus / Minus Slider

  // --- Runtime state ---
  std::string ha_name;      // used when name is empty
  bool is_on{false};        // Switch
  std::vector<std::string> options;  // Select: from Home Assistant. Text-select: from the settings
  // Slider, Color, and Select as the index of the option
  float value{NAN};         // last value from Home Assistant, or sent to it
  float draft{NAN};         // value being edited
  bool unsent{false};       // draft still has to be sent
  uint32_t sent_at{0};      // ms
  uint32_t settle_until{0};  // ms: ignore what Home Assistant reports until then
  bool settling{false};
  float companion{NAN};     // Color: the saturation. A Slider for the saturation: the hue. They are sent together.
  Moment moment, moment_draft;  // Date, Time, Datetime
  bool moment_known{false}, moment_changed{false};
  int field{Moment::MONTH};  // of the date: the number that the knob changes
  std::string state;         // what can only be read: as Home Assistant sends it
  std::string device_class, ha_unit;
  int64_t happened_at{0};  // Event: seconds since 1970, 0 when it never happened
  int64_t seconds_ago{0};
  std::vector<WeatherDay> days;  // Weather
  size_t day{0};                 // the one on the screen

  bool is_date() const {
    return this->type == ControlType::DATE || this->type == ControlType::TIME || this->type == ControlType::DATETIME;
  }
  bool is_select() const { return this->type == ControlType::SELECT || this->type == ControlType::TEXT_SELECT; }
  bool is_read_only() const { return this->type >= ControlType::SENSOR; }
  /// The knob moves a value between min and max
  bool has_value() const {
    return this->type == ControlType::SLIDER || this->type == ControlType::COLOR || this->is_select();
  }
  /// Nothing is sent until the user applies it
  bool needs_apply() const { return this->is_date() || (this->has_value() && !this->immediate); }
  /// There is something to apply
  bool is_changed() const { return this->is_date() ? this->moment_changed : !std::isnan(this->draft); }
  /// Fields of the date that this control has: from the first to before the last
  int first_field() const { return this->type == ControlType::TIME ? Moment::HOUR : Moment::YEAR; }
  int last_field() const { return this->type == ControlType::DATE ? Moment::DAY : Moment::MINUTE; }
  const Moment &shown_moment() const { return this->moment_changed ? this->moment_draft : this->moment; }

  const std::string &title() const { return this->name.empty() ? this->ha_name : this->name; }
  float shown() const { return std::isnan(this->draft) ? this->value : this->draft; }
};

struct Panel {
  std::string name;
  std::vector<std::unique_ptr<Control>> controls;
  /// The one that the knob adjusts: the first that can be operated, or nullptr
  Control *main_control() const;
};

/// Something on an info card, where the user put it
struct InfoItem {
  enum class Kind : uint8_t { ICON, TEXT, VALUE } kind{Kind::TEXT};
  std::string id;
  float x{0}, y{0};           ///< the middle, on the design canvas
  int width{0}, height{0};    ///< px on the design canvas. Text breaks into lines while there is room.
  int size{24};               ///< of the text or the icon
  int hue{HUE_INHERIT};
  std::string text;                  ///< TEXT, or the name of the icon
  std::unique_ptr<Control> reading;  ///< VALUE: a Sensor, or another type that can only be read
};

struct Page {
  std::string id;
  std::string name;
  int hue{HUE_INHERIT};
  Control *info_control{nullptr};
  std::unique_ptr<Control> info_own;  ///< a control that is only on the info card
  bool info_free{false};              ///< the info card shows info_items, and not the automatic layout
  std::vector<InfoItem> info_items;
  std::vector<Panel> panels;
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
  uint32_t deep_sleep_after_s{0};             // without any use, only while running on the battery. 0: never
  int battery_empty_mv{0}, battery_full_mv{0};  // 0 % and 100 %. Both 0: as in the configuration of the board
  std::string host_name;                      // also finds the web page: <host_name>.local
  Language language{Language::TRADITIONAL_CHINESE};
  TimeZone time_zone;
  bool light{false};       // Global theme
  int home_hue{HUE_NONE};  // Home theme
  int hue{210};            // Global page theme
  std::vector<Page> pages;
  std::vector<ShadeItem> shade;  // in this order
  TimeSteps timer_steps;         // of all timers

  /// `own`: the hue of a control or of an item on the info card
  int resolve_hue(const Page &page, int own) const {
    if (own != HUE_INHERIT)
      return own;
    return page.hue != HUE_INHERIT ? page.hue : this->hue;
  }
};

/// One problem that stops the settings from being applied. The web page turns the code into text.
struct ConfigError {
  std::string where;  ///< id of the control or page
  const char *code;
};

/// Reads the JSON made by the web page. Returns nullptr when there is any error.
std::unique_ptr<Config> parse_config(const std::string &json, std::vector<ConfigError> &errors);

/// The same settings with another number or switch in "system", which was changed on the device
std::string with_system(const std::string &json, const char *key, int value);
std::string with_system(const std::string &json, const char *key, bool value);
/// Letters, digits and hyphens, as in an address
bool valid_host_name(const std::string &name);

std::string entity_domain(const std::string &entity_id);
bool valid_entity_id(const std::string &entity_id);

}  // namespace esphome::knob_remote
