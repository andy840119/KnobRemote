#pragma once

#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// The objects the user edits on the web page. See spec/model/.
// Plain C++: nothing in this file depends on LVGL or on Home Assistant.

namespace esphome::knob_remote {

/// Hue 0-360, or one of these.
static constexpr int HUE_INHERIT = -2;  ///< not set: use the colour of the parent (JSON null)
static constexpr int HUE_NONE = -1;     ///< white and grey

/// The back button is a locked part of the outer ring, centred at the bottom.
static constexpr float BACK_ANGLE = 180.0f;
static constexpr float BACK_WIDTH = 60.0f;

enum class ControlType : uint8_t { BUTTON, SWITCH, SLIDER, PLUS_MINUS };
enum class LayoutType : uint8_t { BORDER, CENTER };

/// A Home Assistant action, for example light.turn_on
struct Action {
  std::string name;
  std::string entity;
  std::vector<std::pair<std::string, std::string>> data;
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
  std::string entity;                       // Switch, Slider
  const SliderProperty *property{nullptr};  // Slider
  float min{0}, max{100}, step{5};          // Slider
  std::string unit;                         // Slider
  bool immediate{true};                     // Slider
  bool whole{false};                        // Slider: shown without decimals, whatever the step is
  Action action;                            // Button
  Action up, down;                          // Plus / Minus Slider

  // --- Runtime state ---
  std::string ha_name;      // used when name is empty
  bool is_on{false};        // Switch
  float value{NAN};         // Slider: last value from Home Assistant, or sent to it
  float draft{NAN};         // Slider: value being edited
  bool unsent{false};       // Slider: draft still has to be sent
  uint32_t sent_at{0};      // ms
  uint32_t settle_until{0};  // ms: ignore what Home Assistant reports until then
  bool settling{false};

  const std::string &title() const { return this->name.empty() ? this->ha_name : this->name; }
  float shown() const { return std::isnan(this->draft) ? this->value : this->draft; }
};

struct Panel {
  std::string name;
  std::vector<std::unique_ptr<Control>> controls;
};

struct Page {
  std::string id;
  std::string name;
  int hue{HUE_INHERIT};
  Control *info_control{nullptr};
  std::vector<Panel> panels;
};

struct Config {
  bool knob_ux{false};
  uint8_t brightness{80};         // %
  uint32_t screen_timeout_s{60};  // 0: never
  bool vibration{true};
  int hue{210};  // Global page theme
  std::vector<Page> pages;

  int resolve_hue(const Page &page, const Control &control) const {
    if (control.hue != HUE_INHERIT)
      return control.hue;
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

/// The same settings with another screen brightness
std::string with_brightness(const std::string &json, int brightness);

std::string entity_domain(const std::string &entity_id);
bool valid_entity_id(const std::string &entity_id);

}  // namespace esphome::knob_remote
