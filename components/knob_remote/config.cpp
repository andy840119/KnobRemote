#include "config.h"

#include <algorithm>
#include <cstdio>
#include <iterator>

#include "countdown.h"
#include "sounds.h"

#include "esphome/components/json/json_util.h"

namespace esphome::knob_remote {

static constexpr size_t MAX_SHADE_ITEMS = 10;
/// Of the voltage of a battery: what Battery takes for one, and the least from empty to full
static constexpr int MIN_BATTERY_MV = 2500, MAX_BATTERY_MV = 4400, MIN_BATTERY_RANGE_MV = 100;

static std::string read_string(JsonVariantConst v) { return v.is<const char *>() ? v.as<std::string>() : ""; }

static int read_hue(JsonVariantConst v, int fallback) {
  if (!v.is<int>())
    return fallback;
  return std::clamp(v.as<int>(), HUE_NONE, 360);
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
  read_shade(root["shade"], config, errors);
  read_timer_steps(root["timer"]["steps"], config, errors);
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
