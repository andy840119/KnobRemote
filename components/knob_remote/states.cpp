#include "states.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "texts.h"

namespace esphome::knob_remote {

// ---------------- Binary sensor ----------------

namespace {

struct BinaryClass {
  const char *classes;  ///< space separated
  Phrase on, off;
  const char *icon_on, *icon_off;  ///< nullptr: the one of the control
};
constexpr BinaryClass BINARY_CLASSES[] = {
    {"window", {"開啟", "开启", "Open"}, {"關閉", "关闭", "Closed"}, "window-open-variant", "window-closed-variant"},
    {"door opening", {"開啟", "开启", "Open"}, {"關閉", "关闭", "Closed"}, "door-open", "door-closed"},
    {"garage_door", {"開啟", "开启", "Open"}, {"關閉", "关闭", "Closed"}, "garage-open-variant", "garage-variant"},
    {"lock", {"未上鎖", "未上锁", "Unlocked"}, {"已上鎖", "已上锁", "Locked"}, "lock-open-variant", "lock"},
    {"motion moving vibration", {"有動靜", "有动静", "Motion"}, {"沒有動靜", "没有动静", "Clear"}, "motion-sensor",
     "motion-sensor-off"},
    {"occupancy", {"有人", "有人", "Occupied"}, {"沒有人", "没有人", "Clear"}, "motion-sensor", "motion-sensor-off"},
    {"presence", {"在家", "在家", "Home"}, {"不在家", "不在家", "Away"}, "home-account", "map-marker"},
    {"moisture", {"潮濕", "潮湿", "Wet"}, {"乾燥", "干燥", "Dry"}, "water", "water-off"},
    {"smoke gas carbon_monoxide", {"偵測到", "检测到", "Detected"}, {"正常", "正常", "Clear"}, "fire", "smoke-detector"},
    {"problem safety tamper heat cold", {"異常", "异常", "Problem"}, {"正常", "正常", "OK"}, "alert-circle",
     "check-circle"},
    {"connectivity", {"已連線", "已连接", "Connected"}, {"已斷線", "已断线", "Offline"}, nullptr, "wifi-off"},
    {"battery", {"電量低", "电量低", "Low"}, {"正常", "正常", "OK"}, nullptr, nullptr},
    {"battery_charging", {"充電中", "充电中", "Charging"}, {"沒有充電", "没有充电", "Not charging"}, nullptr, nullptr},
    {"plug", {"已插入", "已插入", "Plugged in"}, {"未插入", "未插入", "Unplugged"}, "power-plug", "power-plug-off"},
    {"power running", {"運轉中", "运行中", "Running"}, {"停止", "停止", "Stopped"}, nullptr, nullptr},
    {"light", {"有光", "有光", "Light"}, {"沒有光", "没有光", "Dark"}, nullptr, nullptr},
    {"sound", {"有聲音", "有声音", "Sound"}, {"安靜", "安静", "Quiet"}, "volume-high", "volume-off"},
    {"update", {"有更新", "有更新", "Update"}, {"已是最新", "已是最新", "Up to date"}, nullptr, nullptr},
};

bool in_list(const char *list, const std::string &word) {
  for (const char *at = list; !word.empty() && (at = std::strstr(at, word.c_str())) != nullptr; at++) {
    const char end = at[word.size()];
    if ((at == list || at[-1] == ' ') && (end == ' ' || end == '\0'))
      return true;
  }
  return false;
}

const BinaryClass *binary_class(const std::string &device_class) {
  for (const auto &entry : BINARY_CLASSES) {
    if (in_list(entry.classes, device_class))
      return &entry;
  }
  return nullptr;
}

// ---------------- Words ----------------

struct Word {
  const char *key;
  Phrase text;
};

const char *find_word(const Word *words, size_t count, const std::string &key) {
  for (size_t i = 0; i < count; i++) {
    if (key == words[i].key)
      return tr(words[i].text);
  }
  return nullptr;
}

constexpr Word COMMON[] = {
    {"on", texts::ON},
    {"off", texts::OFF},
    {"unavailable", {"無法使用", "不可用", "Unavailable"}},
    {"unknown", {"—", "—", "—"}},
};
constexpr Word TRACKER[] = {
    {"home", {"在家", "在家", "Home"}},
    {"not_home", {"不在家", "不在家", "Away"}},
};
constexpr Word EVENTS[] = {
    {"press", {"按一下", "按一下", "Pressed"}},
    {"pressed", {"按一下", "按一下", "Pressed"}},
    {"single", {"按一下", "按一下", "Single press"}},
    {"single_press", {"按一下", "按一下", "Single press"}},
    {"short_press", {"按一下", "按一下", "Short press"}},
    {"click", {"按一下", "按一下", "Click"}},
    {"double", {"按兩下", "按两下", "Double press"}},
    {"double_press", {"按兩下", "按两下", "Double press"}},
    {"double_click", {"按兩下", "按两下", "Double click"}},
    {"triple", {"按三下", "按三下", "Triple press"}},
    {"triple_press", {"按三下", "按三下", "Triple press"}},
    {"hold", {"長按", "长按", "Hold"}},
    {"long", {"長按", "长按", "Long press"}},
    {"long_press", {"長按", "长按", "Long press"}},
    {"release", {"放開", "松开", "Released"}},
    {"long_release", {"放開", "松开", "Released"}},
    {"ring", {"門鈴響了", "门铃响了", "Doorbell"}},
    {"motion", {"有動靜", "有动静", "Motion"}},
};
// Modes and speeds of an air conditioner or a fan
constexpr Word OPTIONS[] = {
    {"off", texts::OFF},
    {"on", texts::ON},
    {"auto", {"自動", "自动", "Auto"}},
    {"heat", {"暖氣", "制热", "Heat"}},
    {"cool", {"冷氣", "制冷", "Cool"}},
    {"heat_cool", {"冷暖", "冷暖", "Heat/Cool"}},
    {"dry", {"除濕", "除湿", "Dry"}},
    {"fan_only", {"送風", "送风", "Fan"}},
    {"low", {"弱", "低", "Low"}},
    {"medium", {"中", "中", "Medium"}},
    {"middle", {"中", "中", "Medium"}},
    {"high", {"強", "高", "High"}},
    {"focus", {"集中", "集中", "Focus"}},
    {"diffuse", {"分散", "分散", "Diffuse"}},
    {"quiet", {"安靜", "安静", "Quiet"}},
    {"silent", {"安靜", "安静", "Silent"}},
    {"none", {"無", "无", "None"}},
    {"eco", {"節能", "节能", "Eco"}},
    {"boost", {"強力", "强力", "Boost"}},
    {"away", {"外出", "离家", "Away"}},
    {"home", {"在家", "在家", "Home"}},
    {"sleep", {"睡眠", "睡眠", "Sleep"}},
    {"comfort", {"舒適", "舒适", "Comfort"}},
    {"activity", {"活動", "活动", "Activity"}},
    {"vertical", {"上下", "上下", "Vertical"}},
    {"horizontal", {"左右", "左右", "Horizontal"}},
    {"both", {"上下左右", "上下左右", "Both"}},
};

// The states of Home Assistant's weather entities, the same as in design/device/source/build.py
struct WeatherWord {
  const char *key;
  Phrase text;
  Weather look;
};
constexpr WeatherWord WEATHER[] = {
    {"sunny", {"晴", "晴", "Sunny"}, {"weather-sunny", 45}},
    {"partlycloudy", {"多雲", "多云", "Partly cloudy"}, {"weather-partly-cloudy", 200}},
    {"cloudy", {"陰", "阴", "Cloudy"}, {"weather-cloudy", -1}},
    {"fog", {"霧", "雾", "Fog"}, {"weather-fog", -1}},
    {"rainy", {"雨", "雨", "Rain"}, {"weather-rainy", 222}},
    {"pouring", {"大雨", "大雨", "Heavy rain"}, {"weather-pouring", 222}},
    {"lightning", {"閃電", "闪电", "Lightning"}, {"weather-lightning", 280}},
    {"lightning-rainy", {"雷雨", "雷雨", "Thunderstorm"}, {"weather-lightning-rainy", 280}},
    {"snowy", {"雪", "雪", "Snow"}, {"weather-snowy", 178}},
    {"snowy-rainy", {"雨夾雪", "雨夹雪", "Sleet"}, {"weather-snowy-rainy", 178}},
    {"hail", {"冰雹", "冰雹", "Hail"}, {"weather-hail", 178}},
    {"windy", {"強風", "大风", "Windy"}, {"weather-windy", 145}},
    {"windy-variant", {"強風多雲", "大风多云", "Windy, cloudy"}, {"weather-windy-variant", 145}},
    {"clear-night", {"晴朗的夜晚", "晴朗的夜晚", "Clear night"}, {"weather-night", 250}},
    {"exceptional", {"劇烈天氣", "恶劣天气", "Extreme"}, {"weather-cloudy-alert", 0}},
};

template<size_t N> const char *find_word(const Word (&words)[N], const std::string &key) {
  return find_word(words, N, key);
}

}  // namespace

std::string translate_state(const std::string &domain, const std::string &device_class, const std::string &state) {
  const char *text = nullptr;
  if (domain == "binary_sensor" && (state == "on" || state == "off")) {
    if (const BinaryClass *known = binary_class(device_class))
      return tr(state == "on" ? known->on : known->off);
  }
  if (domain == "device_tracker" || domain == "person")
    text = find_word(TRACKER, state);
  if (domain == "event")
    text = find_word(EVENTS, state);
  if (domain == "weather") {
    for (const auto &word : WEATHER) {
      if (state == word.key)
        return tr(word.text);
    }
  }
  if (text == nullptr)
    text = find_word(COMMON, state);
  return text == nullptr ? state : text;
}

const char *state_icon(const std::string &domain, const std::string &device_class, const std::string &state) {
  if (domain == "binary_sensor") {
    const BinaryClass *known = binary_class(device_class);
    return known == nullptr ? nullptr : state == "on" ? known->icon_on : known->icon_off;
  }
  if (domain == "device_tracker" || domain == "person")
    return state == "home" ? "home-account" : "map-marker";
  if (domain == "weather")
    return weather_of(state).icon;
  return nullptr;
}

Weather weather_of(const std::string &condition) {
  for (const auto &word : WEATHER) {
    if (condition == word.key)
      return word.look;
  }
  return {"weather-cloudy", -1};
}

bool is_off_option(const std::string &option) {
  for (const char *off : {"off", "Off", "OFF", "關閉", "关闭", "關", "关"}) {
    if (option == off)
      return true;
  }
  return false;
}

std::string translate_option(const std::string &option) {
  const char *text = find_word(OPTIONS, option);
  return text == nullptr ? option : text;
}

std::string time_ago(int64_t seconds, bool short_text) {
  if (seconds < 60)
    return tr(texts::JUST_NOW);
  const bool minutes = seconds < 3600, hours = seconds < 86400;
  const int number = static_cast<int>(seconds / (minutes ? 60 : hours ? 3600 : 86400));
  const Phrase &unit = short_text ? (minutes ? texts::MINUTES_SHORT : hours ? texts::HOURS_SHORT : texts::DAYS_SHORT)
                                  : (minutes ? texts::MINUTES : hours ? texts::HOURS : texts::DAYS);
  return std::to_string(number) + tr(unit);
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
