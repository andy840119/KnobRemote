#include "config.h"

#include <algorithm>
#include <cstring>

#include "esphome/components/json/json_util.h"

namespace esphome::knob_remote {

static constexpr size_t MAX_PAGES = 20;

static const SliderProperty SLIDER_PROPERTIES[] = {
    {"value", "number input_number", nullptr, "set_value", "value", 1.0f},
    {"brightness", "light", "brightness", "light.turn_on", "brightness_pct", 100.0f / 255.0f},
    {"color_temp", "light", "color_temp_kelvin", "light.turn_on", "color_temp_kelvin", 1.0f},
    {"temperature", "climate", "temperature", "climate.set_temperature", "temperature", 1.0f},
    {"percentage", "fan", "percentage", "fan.set_percentage", "percentage", 1.0f},
    {"position", "cover", "current_position", "cover.set_cover_position", "position", 1.0f},
};
static const char *const SWITCH_DOMAINS = "switch light fan input_boolean humidifier";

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
  if (type == "button") {
    c.type = ControlType::BUTTON;
    read_action(src["action"], c.action, c.id, errors);
  } else if (type == "plus_minus") {
    c.type = ControlType::PLUS_MINUS;
    read_action(src["up"], c.up, c.id, errors);
    read_action(src["down"], c.down, c.id, errors);
  } else if (type == "switch") {
    c.type = ControlType::SWITCH;
    if (read_entity(src, c, errors) && !domain_in(entity_domain(c.entity), SWITCH_DOMAINS))
      errors.push_back({c.id, "entity_type"});
  } else if (type == "slider") {
    c.type = ControlType::SLIDER;
    c.show_state = true;
    c.min = src["min"] | 0.0f;
    c.max = src["max"] | 100.0f;
    c.step = src["step"] | 1.0f;
    c.unit = read_string(src["unit"]);
    c.immediate = src["immediate"] | true;
    if (!(c.max > c.min) || !(c.step > 0))
      errors.push_back({c.id, "range_invalid"});
    const std::string key = read_string(src["property"]);
    for (const auto &property : SLIDER_PROPERTIES) {
      if (key == property.key)
        c.property = &property;
    }
    if (c.property == nullptr) {
      errors.push_back({c.id, "property_missing"});
    } else if (read_entity(src, c, errors) && !domain_in(entity_domain(c.entity), c.property->domains)) {
      errors.push_back({c.id, "entity_type"});
    }
  } else {
    errors.push_back({c.id, "type_unknown"});
  }
  // Button and Plus / Minus Slider have no state to show
  if (c.type == ControlType::SWITCH || c.type == ControlType::SLIDER) {
    const std::string show = read_string(src["show"]);
    if (!show.empty())
      c.show_state = show == "state";
  }
}

static bool read_config(JsonObject root, Config &config, std::vector<ConfigError> &errors) {
  JsonVariantConst system = root["system"];
  config.knob_ux = read_string(system["ux"]) == "knob";
  config.brightness = std::clamp(system["brightness"] | 80, 5, 100);
  config.screen_timeout_s = std::clamp(system["screen_timeout"] | 60, 0, 3600);
  config.vibration = system["vibration"] | true;
  config.hue = read_hue(root["theme"]["hue"], 210);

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
        if (!info_id.empty() && control->id == info_id)
          page.info_control = control.get();
        panel.controls.push_back(std::move(control));
      }
    }
    if (page.panels.empty()) {
      errors.push_back({page.id, "no_panel"});
    } else if (page.info_control == nullptr && !page.panels.front().controls.empty()) {
      page.info_control = page.panels.front().controls.front().get();  // the main control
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

std::string with_brightness(const std::string &json, int brightness) {
  std::string changed = json;
  json::parse_json(json, [&](JsonObject root) {
    root["system"]["brightness"] = brightness;
    changed.clear();
    serializeJson(root, changed);
    return true;
  });
  return changed;
}

}  // namespace esphome::knob_remote
