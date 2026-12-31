#include "states.h"

#include <cstdio>
#include <cstdlib>

#include "texts.h"

namespace esphome::knob_remote {

namespace {

// The words that Home Assistant sends, and the text on the screen for each of them. The texts are in locales/. Several
// words can share a text: "press", "single" and "click" all are Text::EVENT_PRESS.
struct Word {
  const char *word;
  Text text;
};

constexpr Word STATES[] = {
    {"on", Text::COMMON_ON},
    {"off", Text::COMMON_OFF},
    {"unavailable", Text::STATE_UNAVAILABLE},
    {"unknown", Text::STATE_UNKNOWN},
};

// Where a person or a phone is. The name of any other zone stays as it is.
constexpr Word PLACES[] = {
    {"home", Text::STATE_HOME},
    {"not_home", Text::STATE_NOT_HOME},
};

// What a button, a doorbell or a remote control reports
constexpr Word EVENTS[] = {
    {"press", Text::EVENT_PRESS},
    {"pressed", Text::EVENT_PRESS},
    {"single", Text::EVENT_PRESS},
    {"single_press", Text::EVENT_PRESS},
    {"short_press", Text::EVENT_PRESS},
    {"click", Text::EVENT_PRESS},
    {"double", Text::EVENT_DOUBLE_PRESS},
    {"double_press", Text::EVENT_DOUBLE_PRESS},
    {"double_click", Text::EVENT_DOUBLE_PRESS},
    {"triple", Text::EVENT_TRIPLE_PRESS},
    {"triple_press", Text::EVENT_TRIPLE_PRESS},
    {"hold", Text::EVENT_LONG_PRESS},
    {"long", Text::EVENT_LONG_PRESS},
    {"long_press", Text::EVENT_LONG_PRESS},
    {"release", Text::EVENT_RELEASE},
    {"long_release", Text::EVENT_RELEASE},
    {"ring", Text::EVENT_DOORBELL},
    {"motion", Text::STATE_MOTION},
};

// Modes and speeds of an air conditioner or a fan
constexpr Word OPTIONS[] = {
    {"off", Text::COMMON_OFF},
    {"on", Text::COMMON_ON},
    {"auto", Text::OPTION_AUTO},
    {"heat", Text::OPTION_HEAT},
    {"cool", Text::OPTION_COOL},
    {"heat_cool", Text::OPTION_HEAT_COOL},
    {"dry", Text::OPTION_DRY},
    {"fan_only", Text::OPTION_FAN_ONLY},
    {"low", Text::OPTION_LOW},
    {"medium", Text::OPTION_MEDIUM},
    {"middle", Text::OPTION_MEDIUM},
    {"high", Text::OPTION_HIGH},
    {"focus", Text::OPTION_FOCUS},
    {"diffuse", Text::OPTION_DIFFUSE},
    {"quiet", Text::OPTION_QUIET},
    {"silent", Text::OPTION_QUIET},
    {"none", Text::OPTION_NONE},
    {"eco", Text::OPTION_ECO},
    {"boost", Text::OPTION_BOOST},
    {"away", Text::OPTION_AWAY},
    {"home", Text::STATE_HOME},
    {"sleep", Text::OPTION_SLEEP},
    {"comfort", Text::OPTION_COMFORT},
    {"activity", Text::OPTION_ACTIVITY},
    {"vertical", Text::OPTION_VERTICAL},
    {"horizontal", Text::OPTION_HORIZONTAL},
    {"both", Text::OPTION_BOTH},
};

// The states of a weather entity. The icons and colours are the same as in design/device/source/build.py
struct WeatherWord {
  const char *word;
  Text text;
  Weather look;
};
constexpr WeatherWord WEATHER[] = {
    {"sunny", Text::WEATHER_SUNNY, {"weather-sunny", 45}},
    {"partlycloudy", Text::WEATHER_PARTLY_CLOUDY, {"weather-partly-cloudy", 200}},
    {"cloudy", Text::WEATHER_CLOUDY, {"weather-cloudy", -1}},
    {"fog", Text::WEATHER_FOG, {"weather-fog", -1}},
    {"rainy", Text::WEATHER_RAIN, {"weather-rainy", 222}},
    {"pouring", Text::WEATHER_HEAVY_RAIN, {"weather-pouring", 222}},
    {"lightning", Text::WEATHER_LIGHTNING, {"weather-lightning", 280}},
    {"lightning-rainy", Text::WEATHER_THUNDERSTORM, {"weather-lightning-rainy", 280}},
    {"snowy", Text::WEATHER_SNOW, {"weather-snowy", 178}},
    {"snowy-rainy", Text::WEATHER_SLEET, {"weather-snowy-rainy", 178}},
    {"hail", Text::WEATHER_HAIL, {"weather-hail", 178}},
    {"windy", Text::WEATHER_WINDY, {"weather-windy", 145}},
    {"windy-variant", Text::WEATHER_WINDY_CLOUDY, {"weather-windy-variant", 145}},
    {"clear-night", Text::WEATHER_CLEAR_NIGHT, {"weather-night", 250}},
    {"exceptional", Text::WEATHER_EXTREME, {"weather-cloudy-alert", 0}},
};

// A binary sensor only sends "on" or "off". What that means depends on its device class: "on" is Open for a window, and
// Wet for a leak sensor.
struct BinarySensor {
  const char *device_class;
  Text on, off;
  const char *icon_on, *icon_off;  ///< nullptr: the one of the control
};
constexpr BinarySensor BINARY_SENSORS[] = {
    {"window", Text::STATE_OPEN, Text::STATE_CLOSED, "window-open-variant", "window-closed-variant"},
    {"door", Text::STATE_OPEN, Text::STATE_CLOSED, "door-open", "door-closed"},
    {"opening", Text::STATE_OPEN, Text::STATE_CLOSED, "door-open", "door-closed"},
    {"garage_door", Text::STATE_OPEN, Text::STATE_CLOSED, "garage-open-variant", "garage-variant"},
    {"lock", Text::STATE_UNLOCKED, Text::STATE_LOCKED, "lock-open-variant", "lock"},
    {"motion", Text::STATE_MOTION, Text::STATE_NO_MOTION, "motion-sensor", "motion-sensor-off"},
    {"moving", Text::STATE_MOTION, Text::STATE_NO_MOTION, "motion-sensor", "motion-sensor-off"},
    {"vibration", Text::STATE_MOTION, Text::STATE_NO_MOTION, "motion-sensor", "motion-sensor-off"},
    {"occupancy", Text::STATE_OCCUPIED, Text::STATE_NOT_OCCUPIED, "motion-sensor", "motion-sensor-off"},
    {"presence", Text::STATE_HOME, Text::STATE_NOT_HOME, "home-account", "map-marker"},
    {"moisture", Text::STATE_WET, Text::STATE_DRY, "water", "water-off"},
    {"smoke", Text::STATE_DETECTED, Text::STATE_NOT_DETECTED, "fire", "smoke-detector"},
    {"gas", Text::STATE_DETECTED, Text::STATE_NOT_DETECTED, "fire", "smoke-detector"},
    {"carbon_monoxide", Text::STATE_DETECTED, Text::STATE_NOT_DETECTED, "fire", "smoke-detector"},
    {"problem", Text::STATE_PROBLEM, Text::STATE_OK, "alert-circle", "check-circle"},
    {"safety", Text::STATE_PROBLEM, Text::STATE_OK, "alert-circle", "check-circle"},
    {"tamper", Text::STATE_PROBLEM, Text::STATE_OK, "alert-circle", "check-circle"},
    {"heat", Text::STATE_PROBLEM, Text::STATE_OK, "alert-circle", "check-circle"},
    {"cold", Text::STATE_PROBLEM, Text::STATE_OK, "alert-circle", "check-circle"},
    {"connectivity", Text::STATE_CONNECTED, Text::STATE_DISCONNECTED, nullptr, "wifi-off"},
    {"battery", Text::STATE_BATTERY_LOW, Text::STATE_OK, nullptr, nullptr},
    {"battery_charging", Text::STATE_CHARGING, Text::STATE_NOT_CHARGING, nullptr, nullptr},
    {"plug", Text::STATE_PLUGGED_IN, Text::STATE_UNPLUGGED, "power-plug", "power-plug-off"},
    {"power", Text::STATE_RUNNING, Text::STATE_STOPPED, nullptr, nullptr},
    {"running", Text::STATE_RUNNING, Text::STATE_STOPPED, nullptr, nullptr},
    {"light", Text::STATE_LIGHT, Text::STATE_NO_LIGHT, nullptr, nullptr},
    {"sound", Text::STATE_SOUND, Text::STATE_NO_SOUND, "volume-high", "volume-off"},
    {"update", Text::STATE_UPDATE_AVAILABLE, Text::STATE_UP_TO_DATE, nullptr, nullptr},
};

template<size_t N> const char *find_text(const Word (&words)[N], const std::string &word) {
  for (const Word &entry : words) {
    if (word == entry.word)
      return tr(entry.text);
  }
  return nullptr;
}

const WeatherWord *find_weather(const std::string &condition) {
  for (const WeatherWord &entry : WEATHER) {
    if (condition == entry.word)
      return &entry;
  }
  return nullptr;
}

const BinarySensor *find_binary_sensor(const std::string &device_class) {
  for (const BinarySensor &entry : BINARY_SENSORS) {
    if (device_class == entry.device_class)
      return &entry;
  }
  return nullptr;
}

}  // namespace

std::string translate_state(const std::string &domain, const std::string &device_class, const std::string &state) {
  const char *text = nullptr;
  if (domain == "binary_sensor" && (state == "on" || state == "off")) {
    if (const BinarySensor *known = find_binary_sensor(device_class))
      text = tr(state == "on" ? known->on : known->off);
  } else if (domain == "device_tracker" || domain == "person") {
    text = find_text(PLACES, state);
  } else if (domain == "event") {
    text = find_text(EVENTS, state);
  } else if (domain == "weather") {
    if (const WeatherWord *known = find_weather(state))
      text = tr(known->text);
  }
  if (text == nullptr)
    text = find_text(STATES, state);
  return text == nullptr ? state : text;
}

const char *state_icon(const std::string &domain, const std::string &device_class, const std::string &state) {
  if (domain == "binary_sensor") {
    const BinarySensor *known = find_binary_sensor(device_class);
    return known == nullptr ? nullptr : state == "on" ? known->icon_on : known->icon_off;
  }
  if (domain == "device_tracker" || domain == "person")
    return state == "home" ? "home-account" : "map-marker";
  if (domain == "weather")
    return weather_of(state).icon;
  return nullptr;
}

Weather weather_of(const std::string &condition) {
  const WeatherWord *known = find_weather(condition);
  return known == nullptr ? Weather{"weather-cloudy", -1} : known->look;
}

bool is_off_option(const std::string &option) {
  for (const char *off : {"off", "Off", "OFF", "關閉", "关闭", "關", "关"}) {
    if (option == off)
      return true;
  }
  return false;
}

std::string translate_option(const std::string &option) {
  const char *text = find_text(OPTIONS, option);
  return text == nullptr ? option : text;
}

std::string time_ago(int64_t seconds, bool short_text) {
  if (seconds < 60)
    return tr(Text::AGO_JUST_NOW);
  if (seconds < 3600)
    return tr(short_text ? Text::AGO_MINUTES_SHORT : Text::AGO_MINUTES, seconds / 60);
  if (seconds < 86400)
    return tr(short_text ? Text::AGO_HOURS_SHORT : Text::AGO_HOURS, seconds / 3600);
  return tr(short_text ? Text::AGO_DAYS_SHORT : Text::AGO_DAYS, seconds / 86400);
}

// ---------------- Lists ----------------

static void append_utf8(std::string &out, unsigned code) {
  if (code < 0x80) {
    out += static_cast<char>(code);
  } else if (code < 0x800) {
    out += static_cast<char>(0xC0 | code >> 6);
    out += static_cast<char>(0x80 | (code & 0x3F));
  } else if (code < 0x10000) {
    out += static_cast<char>(0xE0 | code >> 12);
    out += static_cast<char>(0x80 | (code >> 6 & 0x3F));
    out += static_cast<char>(0x80 | (code & 0x3F));
  } else {
    out += static_cast<char>(0xF0 | code >> 18);
    out += static_cast<char>(0x80 | (code >> 12 & 0x3F));
    out += static_cast<char>(0x80 | (code >> 6 & 0x3F));
    out += static_cast<char>(0x80 | (code & 0x3F));
  }
}

std::vector<std::string> parse_list(const std::string &text) {
  std::vector<std::string> items;
  if (text.empty() || (text[0] != '[' && text[0] != '('))
    return items;
  for (size_t i = 1; i < text.size(); i++) {
    const char quote = text[i];
    if (quote != '\'' && quote != '"')
      continue;
    std::string item;
    for (i++; i < text.size() && text[i] != quote; i++) {
      if (text[i] != '\\' || i + 1 >= text.size()) {
        item += text[i];
        continue;
      }
      const char kind = text[++i];
      const int digits = kind == 'x' ? 2 : kind == 'u' ? 4 : kind == 'U' ? 8 : 0;
      if (digits > 0) {
        append_utf8(item, std::strtoul(text.substr(i + 1, digits).c_str(), nullptr, 16));
        i += digits;
      } else {
        item += kind == 'n' || kind == 't' || kind == 'r' ? ' ' : kind;
      }
    }
    items.push_back(std::move(item));
  }
  return items;
}

std::string round_text(const std::string &number, int decimals) {
  char *end;
  const double value = std::strtod(number.c_str(), &end);
  if (decimals < 0 || end == number.c_str() || *end != '\0')
    return number;
  char text[32];
  snprintf(text, sizeof(text), "%.*f", decimals, value);
  return text;
}

}  // namespace esphome::knob_remote
