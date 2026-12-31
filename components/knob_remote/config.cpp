#include "config.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iterator>

#include "countdown.h"
#include "sounds.h"

#include "esphome/components/json/json_util.h"

namespace esphome::knob_remote {

static constexpr size_t MAX_PAGES = 20;
static constexpr size_t MAX_SHADE_ITEMS = 10;
/// Of the voltage of a battery: what Battery takes for one, and the least from empty to full
static constexpr int MIN_BATTERY_MV = 2500, MAX_BATTERY_MV = 4400, MIN_BATTERY_RANGE_MV = 100;

static const SliderProperty SLIDER_PROPERTIES[] = {
    {"value", "number input_number", nullptr, "set_value", "value", 1.0f},
    {"brightness", "light", "brightness", "light.turn_on", "brightness_pct", 100.0f / 255.0f},
    {"saturation", "light", "hs_color", "light.turn_on", "hs_color", 1.0f},
    {"color_temp", "light", "color_temp_kelvin", "light.turn_on", "color_temp_kelvin", 1.0f},
    {"temperature", "climate", "temperature", "climate.set_temperature", "temperature", 1.0f},
    {"percentage", "fan", "percentage", "fan.set_percentage", "percentage", 1.0f},
    {"position", "cover", "current_position", "cover.set_cover_position", "position", 1.0f},
};
static const SliderProperty HUE{"hue", "light", "hs_color", "light.turn_on", "hs_color", 1.0f};
static const SelectSource SELECT_SOURCES[] = {
    {"option", "select input_select", nullptr, "options", "select_option", "option", false},
    {"hvac_mode", "climate", nullptr, "hvac_modes", "set_hvac_mode", "hvac_mode", true},
    {"fan_mode", "climate", "fan_mode", "fan_modes", "set_fan_mode", "fan_mode", true},
    {"swing_mode", "climate", "swing_mode", "swing_modes", "set_swing_mode", "swing_mode", true},
    {"preset_mode", "climate fan", "preset_mode", "preset_modes", "set_preset_mode", "preset_mode", true},
    {"mode", "humidifier", "mode", "available_modes", "set_mode", "mode", true},
    {"effect", "light", "effect", "effect_list", "turn_on", "effect", false},
    {"source", "media_player", "source", "source_list", "select_source", "source", false},
};
struct TypeInfo {
  const char *key;
  ControlType type;
  const char *domains;  ///< nullptr: something else tells them
};
static const TypeInfo TYPES[] = {
    {"button", ControlType::BUTTON, nullptr},
    {"switch", ControlType::SWITCH, "switch light fan input_boolean humidifier"},
    {"slider", ControlType::SLIDER, nullptr},
    {"plus_minus", ControlType::PLUS_MINUS, nullptr},
    {"select", ControlType::SELECT, nullptr},
    {"text_select", ControlType::TEXT_SELECT, "text input_text"},
    {"color", ControlType::COLOR, "light"},
    {"date", ControlType::DATE, "date input_datetime"},
    {"time", ControlType::TIME, "time input_datetime"},
    {"datetime", ControlType::DATETIME, "datetime input_datetime"},
    {"sensor", ControlType::SENSOR, "sensor number input_number input_text text counter"},
    {"binary_sensor", ControlType::BINARY_SENSOR, "binary_sensor"},
    {"event", ControlType::EVENT, "event"},
    {"device_tracker", ControlType::DEVICE_TRACKER, "device_tracker person"},
    {"weather", ControlType::WEATHER, "weather"},
};
static constexpr size_t MAX_OPTIONS = 50;
static constexpr float HUE_STEP = 10;

std::string entity_domain(const std::string &entity_id) { return entity_id.substr(0, entity_id.find('.')); }

static bool valid_id_part(const std::string &s, size_t from, size_t to) {
  if (from >= to)
    return false;
  for (size_t i = from; i < to; i++) {
    const char c = s[i];
    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'))
      return false;
  }
  return true;
}

// Entity IDs and action names have the same form: domain.name
bool valid_entity_id(const std::string &id) {
  const size_t dot = id.find('.');
  return dot != std::string::npos && valid_id_part(id, 0, dot) && valid_id_part(id, dot + 1, id.size());
}

static bool domain_in(const std::string &domain, const char *list) {
  const char *pos = list;
  while ((pos = strstr(pos, domain.c_str())) != nullptr) {
    const char end = pos[domain.size()];
    if ((pos == list || pos[-1] == ' ') && (end == ' ' || end == '\0'))
      return true;
    pos++;
  }
  return false;
}

static std::string read_string(JsonVariantConst v) { return v.is<const char *>() ? v.as<std::string>() : ""; }

static int read_hue(JsonVariantConst v, int fallback) {
  if (!v.is<int>())
    return fallback;
  return std::clamp(v.as<int>(), HUE_NONE, 360);
}

/// The action that runs an entity which has only one sensible action
static const char *default_action(const std::string &domain) {
  if (domain == "button")
    return "button.press";
  if (domain == "input_button")
    return "input_button.press";
  if (domain == "script")
    return "script.turn_on";
  if (domain == "scene")
    return "scene.turn_on";
  if (domain == "automation")
    return "automation.trigger";
  return nullptr;
}

static void read_action(JsonVariantConst src, Action &out, const std::string &where, std::vector<ConfigError> &errors) {
  out.name = read_string(src["name"]);
  out.entity = read_string(src["entity"]);
  for (JsonPairConst kv : src["data"].as<JsonObjectConst>())
    out.data.emplace_back(kv.key().c_str(), kv.value().as<std::string>());
  if (!out.entity.empty() && !valid_entity_id(out.entity)) {
    errors.push_back({where, "entity_invalid"});
    return;
  }
  if (out.name.empty()) {
    const char *name = out.entity.empty() ? nullptr : default_action(entity_domain(out.entity));
    if (name == nullptr) {
      errors.push_back({where, "action_missing"});
      return;
    }
    out.name = name;
  } else if (!valid_entity_id(out.name)) {
    errors.push_back({where, "action_invalid"});
  }
}

static bool read_entity(JsonVariantConst src, Control &c, std::vector<ConfigError> &errors) {
  c.entity = read_string(src["entity"]);
  if (c.entity.empty()) {
    errors.push_back({c.id, "entity_missing"});
    return false;
  }
  if (!valid_entity_id(c.entity)) {
    errors.push_back({c.id, "entity_invalid"});
    return false;
  }
  return true;
}

static void read_control(JsonVariantConst src, Control &c, std::vector<ConfigError> &errors) {
  c.id = read_string(src["id"]);
  c.name = read_string(src["name"]);
  c.icon = read_string(src["icon"]);
  c.hue = read_hue(src["hue"], HUE_INHERIT);

  JsonVariantConst layout = src["layout"];
  c.layout = read_string(layout["type"]) == "center" ? LayoutType::CENTER : LayoutType::BORDER;
  c.angle = std::fmod(std::fmod(layout["angle"] | 0.0f, 360.0f) + 360.0f, 360.0f);
  c.width = std::clamp(layout["width"] | 60.0f, 10.0f, 300.0f);

  const std::string type = read_string(src["type"]);
  const TypeInfo *info = std::find_if(std::begin(TYPES), std::end(TYPES), [&](const TypeInfo &i) { return type == i.key; });
  if (info == std::end(TYPES)) {
    errors.push_back({c.id, "type_unknown"});
    return;
  }
  c.type = info->type;
  c.immediate = src["immediate"] | true;
  c.unit = read_string(src["unit"]);
  c.decimals = std::clamp(src["decimals"] | -1, -1, 3);
  const char *domains = info->domains;
  switch (c.type) {
    case ControlType::BUTTON:
      read_action(src["action"], c.action, c.id, errors);
      return;
    case ControlType::PLUS_MINUS:
      read_action(src["up"], c.up, c.id, errors);
      read_action(src["down"], c.down, c.id, errors);
      return;
    case ControlType::SLIDER: {
      c.min = src["min"] | 0.0f;
      c.max = src["max"] | 100.0f;
      c.step = src["step"] | 1.0f;
      if (!(c.max > c.min) || !(c.step > 0))
        errors.push_back({c.id, "range_invalid"});
      const std::string key = read_string(src["property"]);
      for (const auto &property : SLIDER_PROPERTIES) {
        if (key == property.key)
          c.property = &property;
      }
      if (c.property == nullptr) {
        errors.push_back({c.id, "property_missing"});
        return;
      }
      domains = c.property->domains;
      break;
    }
    case ControlType::SELECT: {
      const std::string key = src["source"].is<const char *>() ? read_string(src["source"]) : SELECT_SOURCES[0].key;
      for (const auto &source : SELECT_SOURCES) {
        if (key == source.key)
          c.source = &source;
      }
      if (c.source == nullptr) {
        errors.push_back({c.id, "property_missing"});
        return;
      }
      domains = c.source->domains;
      break;
    }
    case ControlType::TEXT_SELECT:
      for (JsonVariantConst option : src["options"].as<JsonArrayConst>()) {
        const std::string text = read_string(option);
        if (!text.empty() && c.options.size() < MAX_OPTIONS)
          c.options.push_back(text);
      }
      if (c.options.empty())
        errors.push_back({c.id, "options_missing"});
      break;
    case ControlType::SENSOR:
      c.attribute = read_string(src["attribute"]);
      break;
    case ControlType::COLOR:
      c.property = &HUE;
      c.max = 360;
      c.step = HUE_STEP;
      break;
    default:
      break;
  }
  if (read_entity(src, c, errors) && c.attribute.empty() && !domain_in(entity_domain(c.entity), domains))
    errors.push_back({c.id, "entity_type"});
  // A Switch already shows its state with its colour
  const std::string show = read_string(src["show"]);
  c.show_state = show.empty() ? c.type != ControlType::SWITCH : show == "state";
  if (c.is_select()) {
    c.step = 1;
    c.max = static_cast<float>(c.options.size()) - 1;
  }
  c.field = c.first_field() == Moment::HOUR ? Moment::HOUR : Moment::MONTH;
}

/// The type that shows the state of an entity best
static ControlType reading_type(const std::string &domain) {
  if (domain == "binary_sensor")
    return ControlType::BINARY_SENSOR;
  if (domain == "event")
    return ControlType::EVENT;
  if (domain == "weather")
    return ControlType::WEATHER;
  return ControlType::SENSOR;
}

static void read_info_item(JsonVariantConst src, InfoItem &item, std::vector<ConfigError> &errors) {
  const std::string type = read_string(src["type"]);
  item.kind = type == "icon" ? InfoItem::Kind::ICON : type == "value" ? InfoItem::Kind::VALUE : InfoItem::Kind::TEXT;
  item.id = read_string(src["id"]);
  item.x = std::clamp(src["x"] | 180.0f, 0.0f, 360.0f);
  item.y = std::clamp(src["y"] | 180.0f, 0.0f, 360.0f);
  item.width = std::clamp(src["width"] | 0, 0, 360);
  item.height = std::clamp(src["height"] | 0, 0, 360);
  item.size = std::clamp(src["size"] | 24, 8, 200);
  item.hue = read_hue(src["hue"], HUE_INHERIT);
  item.text = read_string(src[item.kind == InfoItem::Kind::ICON ? "icon" : "text"]);
  if (item.kind != InfoItem::Kind::VALUE)
    return;
  item.reading = std::make_unique<Control>();
  Control &reading = *item.reading;
  reading.id = item.id;
  reading.name = item.id;  // so that nothing asks for the one of Home Assistant
  reading.unit = read_string(src["unit"]);
  reading.decimals = std::clamp(src["decimals"] | -1, -1, 3);
  reading.attribute = read_string(src["attribute"]);
  read_entity(src, reading, errors);
  reading.type = reading.attribute.empty() ? reading_type(entity_domain(reading.entity)) : ControlType::SENSOR;
}

bool valid_host_name(const std::string &name) {
  return !name.empty() && name.size() <= 31 && name.front() != '-' && name.back() != '-' &&
         std::all_of(name.begin(), name.end(),
                     [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'; });
}

/// Minutes after midnight, from "22:00"
static int read_time(JsonVariantConst src, int fallback) {
  int hour, minute;
  if (sscanf(read_string(src).c_str(), "%d:%d", &hour, &minute) != 2)
    return fallback;
  return std::clamp(hour, 0, 23) * 60 + std::clamp(minute, 0, 59);
}

static TimeZone::Change read_change(JsonVariantConst src) {
  return {std::clamp(src[0] | 1, 1, 12), std::clamp(src[1] | 1, 1, 5), std::clamp(src[2] | 0, 0, 6), src[3] | 0};
}

static void read_system(JsonVariantConst system, Config &config, std::vector<ConfigError> &errors) {
  config.knob_ux = read_string(system["ux"]) == "knob";
  config.brightness = std::clamp(system["brightness"] | 80, 5, 100);
  config.screen_timeout_s = std::clamp(system["screen_timeout"] | 60, 0, 3600);
  config.vibration = system["vibration"] | true;
  // Older settings only have a switch
  config.volume = std::clamp(system["volume"] | (system["sound"] | true ? config.volume : 0), 0, 100);
  config.timer_sound = std::max(find_sound(read_string(system["timer_sound"]).c_str()), 0);
  config.night = system["night"] | false;
  config.night_from = read_time(system["night_from"], config.night_from);
  config.night_to = read_time(system["night_to"], config.night_to);
  config.night_brightness = std::clamp(system["night_brightness"] | 20, 5, 100);
  config.battery_timeout_s = std::clamp(system["battery_timeout"] | -1, -1, 3600);
  config.deep_sleep_after_s = std::clamp(system["deep_sleep"] | 0, 0, 24 * 60 * 60);
  config.battery_empty_mv = system["battery_empty"] | 0;
  config.battery_full_mv = system["battery_full"] | 0;
  const bool own_battery_range = config.battery_empty_mv != 0 || config.battery_full_mv != 0;
  if (own_battery_range && (config.battery_empty_mv < MIN_BATTERY_MV || config.battery_full_mv > MAX_BATTERY_MV ||
      config.battery_full_mv < config.battery_empty_mv + MIN_BATTERY_RANGE_MV))
    errors.push_back({"", "battery_invalid"});
  config.host_name = read_string(system["name"]);
  if (!config.host_name.empty() && !valid_host_name(config.host_name))
    errors.push_back({"", "name_invalid"});
  const std::string language = read_string(system["language"]);
  config.language = language == "en"      ? Language::ENGLISH
                    : language == "zh-CN" ? Language::SIMPLIFIED_CHINESE
                                          : Language::TRADITIONAL_CHINESE;
  JsonVariantConst zone = system["time_zone"];
  config.time_zone.known = zone["standard"].is<int>();
  config.time_zone.standard = zone["standard"] | 0;
  config.time_zone.has_summer = zone["start"].is<JsonArrayConst>() && zone["end"].is<JsonArrayConst>();
  config.time_zone.summer = zone["summer"] | config.time_zone.standard;
  config.time_zone.start = read_change(zone["start"]);
  config.time_zone.end = read_change(zone["end"]);
}

/// Without them, the usual ones stay
static void read_timer_steps(JsonVariantConst src, Config &config, std::vector<ConfigError> &errors) {
  if (!src.is<JsonArrayConst>())
    return;
  config.timer_steps.parts.clear();
  if (src.size() <= TimeSteps::MAX_PARTS) {
    for (JsonVariantConst part : src.as<JsonArrayConst>())
      config.timer_steps.parts.push_back({part["until"] | 0, part["step"] | 0});
  }
  if (!config.timer_steps.is_valid())
    errors.push_back({"", "timer_steps_invalid"});
}

static void read_shade(JsonVariantConst src, Config &config, std::vector<ConfigError> &errors) {
  using Kind = ShadeItem::Kind;
  static constexpr std::pair<const char *, Kind> KINDS[] = {
      {"settings", Kind::SETTINGS},   {"brightness", Kind::BRIGHTNESS}, {"screen_off", Kind::SCREEN_OFF},
      {"vibration", Kind::VIBRATION}, {"sound", Kind::SOUND},           {"address", Kind::ADDRESS},
      {"timer", Kind::TIMER},
  };
  if (!src.is<JsonArrayConst>()) {
    // Settings that were saved before the shade could be changed
    for (const Kind kind : {Kind::BRIGHTNESS, Kind::TIMER, Kind::SETTINGS})
      config.shade.emplace_back().kind = kind;
    return;
  }
  if (src.size() > MAX_SHADE_ITEMS) {
    errors.push_back({"", "too_many_shade_items"});
    return;
  }
  for (JsonVariantConst item_src : src.as<JsonArrayConst>()) {
    ShadeItem &item = config.shade.emplace_back();
    item.id = read_string(item_src["id"]);
    const std::string type = read_string(item_src["type"]);
    const auto *known = std::find_if(std::begin(KINDS), std::end(KINDS), [&](const auto &kind) { return type == kind.first; });
    if (known == std::end(KINDS)) {
      errors.push_back({item.id, "type_unknown"});
      continue;
    }
    item.kind = known->second;
    item.name = read_string(item_src["name"]);
    item.icon = read_string(item_src["icon"]);
    item.hue = read_hue(item_src["hue"], HUE_INHERIT);
    if (item_src["seconds"].is<int>())
      item.seconds = std::clamp(item_src["seconds"].as<int>(), 1, Countdown::MAX_SECONDS);
  }
}

static bool read_config(JsonObject root, Config &config, std::vector<ConfigError> &errors) {
  read_system(root["system"], config, errors);
  config.light = root["theme"]["light"] | false;
  config.home_hue = read_hue(root["theme"]["home_hue"], HUE_NONE);
  config.hue = read_hue(root["theme"]["hue"], 210);
  read_shade(root["shade"], config, errors);
  read_timer_steps(root["timer"]["steps"], config, errors);

  JsonArrayConst pages = root["pages"].as<JsonArrayConst>();
  if (pages.size() > MAX_PAGES) {
    errors.push_back({"", "too_many_pages"});
    return false;
  }
  for (JsonVariantConst page_src : pages) {
    Page &page = config.pages.emplace_back();
    page.id = read_string(page_src["id"]);
    page.name = read_string(page_src["name"]);
    page.hue = read_hue(page_src["hue"], HUE_INHERIT);
    const std::string info_id = read_string(page_src["info_control"]);
    for (JsonVariantConst panel_src : page_src["panels"].as<JsonArrayConst>()) {
      Panel &panel = page.panels.emplace_back();
      panel.name = read_string(panel_src["name"]);
      for (JsonVariantConst control_src : panel_src["controls"].as<JsonArrayConst>()) {
        auto control = std::make_unique<Control>();
        read_control(control_src, *control, errors);
        if (!info_id.empty() && control->id == info_id && !control->is_read_only())
          page.info_control = control.get();
        panel.controls.push_back(std::move(control));
      }
    }
    if (page_src["info_own"].is<JsonObjectConst>()) {
      page.info_own = std::make_unique<Control>();
      read_control(page_src["info_own"], *page.info_own, errors);
      if (!info_id.empty() && page.info_own->id == info_id && !page.info_own->is_read_only())
        page.info_control = page.info_own.get();
    }
    page.info_free = page_src["info_items"].is<JsonArrayConst>();
    for (JsonVariantConst item_src : page_src["info_items"].as<JsonArrayConst>())
      read_info_item(item_src, page.info_items.emplace_back(), errors);
    if (page.panels.empty()) {
      errors.push_back({page.id, "no_panel"});
    } else if (page.info_control == nullptr) {
      page.info_control = page.panels.front().main_control();
    }
  }
  return true;
}

std::unique_ptr<Config> parse_config(const std::string &json, std::vector<ConfigError> &errors) {
  auto config = std::make_unique<Config>();
  if (!json::parse_json(json, [&](JsonObject root) { return read_config(root, *config, errors); }) && errors.empty())
    errors.push_back({"", "json_invalid"});
  if (!errors.empty())
    return nullptr;
  return config;
}

Control *Panel::main_control() const {
  for (const auto &control : this->controls) {
    if (!control->is_read_only())
      return control.get();
  }
  return nullptr;
}

template<typename T> static std::string with_value(const std::string &json, const char *key, T value) {
  std::string changed = json;
  json::parse_json(json, [&](JsonObject root) {
    root["system"][key] = value;
    changed.clear();
    serializeJson(root, changed);
    return true;
  });
  return changed;
}
std::string with_system(const std::string &json, const char *key, int value) { return with_value(json, key, value); }
std::string with_system(const std::string &json, const char *key, bool value) { return with_value(json, key, value); }

}  // namespace esphome::knob_remote
