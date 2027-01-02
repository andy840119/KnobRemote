#include "remote.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <utility>

#include "sounds.h"
#include "states.h"
#include "storage.h"
#include "style.h"
#include "texts.h"

#include "esphome/components/knob_ui/drag.h"
#include "esphome/components/network/util.h"
#include "esphome/core/application.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esphome/core/time.h"

namespace esphome::knob_remote {

using knob_ui::OverlayPart;
using knob_ui::PanelLayout;
using knob_ui::ShadePart;

static const char *const TAG = "knob_remote.remote";

static const char *const EMPTY_CONFIG = "{\"version\":1,\"pages\":[]}";
/// A fast turn sends at most this often; the last value is always sent
static constexpr uint32_t SEND_INTERVAL_MS = 150;
/// Home Assistant reports the values on the way to the last one. Ignore them, or the number jumps back.
static constexpr uint32_t SETTLE_MS = 1500;
/// A turn after this long without one is a new turn: a Button runs again
static constexpr uint32_t TURN_GAP_MS = 500;
/// When the screen can turn off. The web page has the same choices. 0: never
static constexpr uint32_t TIMEOUTS_S[] = {15, 30, 60, 300, 0};
static constexpr uint32_t WAKE_IGNORE_MS = 400;
static constexpr uint32_t BATTERY_LOW_MS = 4000;   ///< how long the warnings are shown
static constexpr uint32_t BATTERY_EMPTY_MS = 6000;
static constexpr uint32_t ADDED_MS = 1000;  ///< how long the time that was added to a timer is shown
static constexpr uint32_t ALERT_PAUSE_MS = 800;  ///< before the sound is repeated, with the time that the speaker needs
static constexpr uint32_t TRY_VOLUME_MS = 300;  ///< without a turn, until the new volume can be heard
static constexpr uint32_t READ_ONLY_MS = 10000;  ///< how often the time since an event is counted
static constexpr uint32_t FORECAST_MS = 30 * 60000;
/// A colour that is almost white would not show another hue
static constexpr float LOWEST_SATURATION = 20;
/// The screen brightness looks like the brightness of a light, but nothing is sent for it
static const SliderProperty SCREEN_BRIGHTNESS{"brightness", "", nullptr, "", "", 1};

/// How a setting or a tool looks in the shade
struct ShadeLook {
  const char *icon;
  int hue;
};
static ShadeLook look_of(ShadeItem::Kind kind) {
  switch (kind) {
    case ShadeItem::Kind::BRIGHTNESS:
      return {"brightness-6", style::HUE_LIGHT};
    case ShadeItem::Kind::SCREEN_OFF:
      return {"sleep", 250};
    case ShadeItem::Kind::VIBRATION:
      return {"vibrate", 320};
    case ShadeItem::Kind::SOUND:
      return {"volume-high", 175};
    case ShadeItem::Kind::ADDRESS:
      return {"web", 130};
    case ShadeItem::Kind::TIMER:
      return {"timer-outline", style::HUE_SYSTEM};
    default:
      return {"cog", HUE_NONE};
  }
}
static int hue_of(const ShadeItem &item) { return item.hue == HUE_INHERIT ? look_of(item.kind).hue : item.hue; }

static std::string timeout_text(uint32_t seconds) {
  if (seconds == 0)
    return tr(Text::SETTINGS_NEVER);
  const bool minutes = seconds % 60 == 0;
  return tr(minutes ? Text::COMMON_MINUTES : Text::COMMON_SECONDS, minutes ? seconds / 60 : seconds);
}

// ---------------- Setup and loop ----------------

void Remote::setup(lv_obj_t *screen) {
  this->screens_.setup(screen);
  this->ha_.set_on_state([this](const std::string &entity, const std::string &attribute) {
    this->on_state_(entity, attribute);
  });

  this->brightness_control_.hue = style::HUE_LIGHT;
  this->brightness_control_.property = &SCREEN_BRIGHTNESS;
  this->brightness_control_.show_state = true;
  this->brightness_control_.min = 5;
  this->volume_control_.hue = look_of(Kind::SOUND).hue;
  // The pointer turns by the same angle as the knob, so that it stays under the finger
  const float travel = knob_ui::look_of(knob_ui::Lines::THIN).arc_sweep - style::POINTER_DEG;
  for (Control *control : {&this->brightness_control_, &this->volume_control_}) {
    control->type = ControlType::SLIDER;
    control->step = (control->max - control->min) / std::max(1.0f, std::round(travel * this->steps_per_turn_ / 360.0f));
    control->whole = true;
    control->unit = "%";
  }
  for (Control *control : {&this->timeout_control_, &this->menu_control_}) {
    control->type = ControlType::TEXT_SELECT;
    control->hue = HUE_NONE;
    control->step = 1;
  }
  this->menu_control_.menu = true;
  this->menu_control_.immediate = false;  // its button is Back

#if defined(USE_TIME) && defined(USE_TIME_TIMEZONE)
  this->home_zone_ = time::get_global_tz();
  if (this->time_ != nullptr) {
    this->time_->add_on_time_sync_callback([this]() {
      this->home_zone_ = time::get_global_tz();
      this->use_time_zone_();
      this->each_control_([this](Control &control) {
        if (control.is_date())
          this->read_state_(control);  // some of them have the time in UTC
      });
    });
  }
#endif
  this->json_ = load_config();
  std::vector<ConfigError> errors;
  std::unique_ptr<Config> config;
  if (!this->json_.empty()) {
    config = parse_config(this->json_, errors);
    if (config == nullptr)
      ESP_LOGE(TAG, "The saved settings cannot be used: %s", errors.front().code);
  }
  if (config == nullptr) {
    this->json_ = EMPTY_CONFIG;
    config = std::make_unique<Config>();
  }
  this->on_config_(this->json_);
  this->last_input_ = millis();
  this->use_config_(std::move(config));
}

void Remote::dump_config() {
  ESP_LOGCONFIG(TAG, "  Pages: %u", static_cast<unsigned>(this->config_->pages.size()));
}

void Remote::loop(uint32_t now) {
  this->ha_.loop();
  this->gestures_.loop(now);
  this->flush_values_();
  this->loop_timers_(now);
  this->loop_read_only_(now);
  if (this->try_volume_ && now - this->volume_changed_at_ >= TRY_VOLUME_MS) {
    this->try_volume_ = false;
    this->play_sound_();
  }
  if (this->ha_.is_connected() != this->connected_) {
    this->connected_ = !this->connected_;
    this->forecasts_.clear();
    this->read_only_at_ = 0;
    if (!this->connected_ && this->overlay_control_ != nullptr && !this->is_own_(this->overlay_control_))
      this->close_overlay_();
    this->show_base_();
  }
  if (this->shade_open_ && now - this->shade_shown_at_ >= 1000) {
    this->shade_shown_at_ = now;
    this->screens_.refresh_shade(this->shade_state_());  // the time
  }
  if ((this->overlay_ == Overlay::TURN || this->overlay_ == Overlay::FLASH) &&
      static_cast<int32_t>(now - this->close_at_) >= 0)
    this->close_overlay_();
  this->loop_battery_(now);
  if (this->paused_)
    this->last_input_ = now;  // the screen stays on
  this->loop_night_(now);
  const uint32_t timeout = this->timeout_s_() * 1000;
  if (this->screen_on_ && timeout > 0 && this->overlay_ != Overlay::HOLD && now - this->last_input_ > timeout)
    this->turn_screen_off_();
}

void Remote::turn_screen_off_() {
  this->screen_on_ = false;
  if (this->on_screen_)
    this->on_screen_(false);
  this->backlight_.fade(0);
}

/// Warns once when the battery gets low, and again before the device turns off. It never turns the screen on for that,
/// because it could be night. A low battery is then shown when somebody uses the device.
void Remote::loop_battery_(uint32_t now) {
  using Level = BatteryGuard::Level;
  if (this->battery_ == nullptr)
    return;
  this->battery_guard_.update(*this->battery_, now);
  const bool must_turn_off = this->must_turn_off_();
  const Level level = must_turn_off ? Level::EMPTY : std::min(this->battery_guard_.level(), Level::LOW);
  if (!this->screen_on_) {
    this->warned_ = std::min({this->warned_, level, Level::LOW});  // an empty one is shown each time it turns on
    return;
  }
  if (level < this->warned_) {  // USB was plugged in
    if (this->overlay_ == Overlay::BATTERY)
      this->close_overlay_();
    this->warned_ = level;
  }
  if (level > this->warned_) {
    if (this->paused_) {  // a test has the screen
      if (must_turn_off)
        this->turn_screen_off_();
      return;
    }
    // A low battery can wait until nothing else is open. Turning off cannot.
    if (!must_turn_off && (this->shade_open_ || this->overlay_ != Overlay::NONE))
      return;
    this->close_overlay_();
    this->close_shade_();
    this->gestures_.ignore_until_release();
    this->overlay_ = Overlay::BATTERY;
    this->warned_ = level;
    this->warned_at_ = this->last_input_ = now;
    this->vibrate_(true);
    this->screens_.show_battery_warning(must_turn_off);
    return;
  }
  if (must_turn_off && now - this->warned_at_ >= BATTERY_EMPTY_MS) {  // whatever is on the screen now
    this->close_overlay_();
    this->turn_screen_off_();
  } else if (this->overlay_ == Overlay::BATTERY && !must_turn_off && now - this->warned_at_ >= BATTERY_LOW_MS) {
    this->close_overlay_();
  }
}

bool Remote::dismiss_battery_() {
  if (this->overlay_ != Overlay::BATTERY)
    return false;
  if (!this->must_turn_off_())
    this->close_overlay_();
  return true;
}

void Remote::pause() {
  this->paused_ = true;
  this->close_overlay_();
  this->close_shade_();
  this->gestures_.ignore_until_release();
  this->wake_();
  this->screens_.set_covered(true);
}

void Remote::resume() {
  this->paused_ = false;
  this->last_input_ = this->last_turn_ = millis();
  this->gestures_.ignore_until_release();
  this->screens_.set_covered(false);
}

// ---------------- Settings ----------------

std::vector<ConfigError> Remote::apply_config(const std::string &json) {
  std::vector<ConfigError> errors;
  auto config = parse_config(json, errors);
  if (config == nullptr)
    return errors;
  if (!save_config(json))
    return {{"", "save_failed"}};
  this->json_ = json;
  this->on_config_(json);
  this->use_config_(std::move(config));
  ESP_LOGI(TAG, "New settings applied");
  return {};
}

void Remote::use_config_(std::unique_ptr<Config> config) {
  // Everything below points into the old settings
  this->close_overlay_();
  this->gestures_.ignore_until_release();
  this->focus_ = nullptr;
  std::string page_id = this->config_ != nullptr && this->page_() != nullptr ? this->page_()->id : "";
  this->screens_.show_empty("", this->connected_, style::HUE_SYSTEM);
  this->config_ = std::move(config);
  language = this->config_->language;
  this->screens_.use_theme(this->config_->light);
  this->brightness_control_.name = tr(Text::SETTINGS_SCREEN_BRIGHTNESS);
  this->volume_control_.name = tr(Text::SETTINGS_VOLUME);
  if (this->battery_ != nullptr) {
    Battery::Range range = this->battery_->default_range();
    if (this->config_->battery_full_mv != 0)
      range = {.empty = this->config_->battery_empty_mv / 1000.0f, .full = this->config_->battery_full_mv / 1000.0f};
    this->battery_->set_range(range);
  }
  this->close_shade_();
  this->timer_ = nullptr;
  this->find_shade_items_();
  this->use_time_zone_();
  this->is_night_ = this->find_night_();

  this->panel_index_ = -1;
  this->page_index_ = 0;
  for (size_t i = 0; i < this->config_->pages.size(); i++) {
    if (this->config_->pages[i].id == page_id)
      this->page_index_ = i;
  }
  this->subscribe_all_();
  this->each_control_([this](Control &control) { this->read_state_(control); });
  this->show_base_();
  if (this->screen_on_)
    this->backlight_.fade(this->brightness_());
}

template<typename F> void Remote::each_control_(F &&f) {
  for (auto &page : this->config_->pages) {
    for (auto &panel : page.panels) {
      for (auto &control : panel.controls)
        f(*control);
    }
    if (page.info_own != nullptr)
      f(*page.info_own);
    for (auto &item : page.info_items) {
      if (item.reading != nullptr)
        f(*item.reading);
    }
  }
}

/// What is needed next to the state of something that can only be read
static const char *detail_attribute(ControlType type) {
  switch (type) {
    case ControlType::SENSOR:
      return "unit_of_measurement";
    case ControlType::BINARY_SENSOR:
      return "device_class";
    case ControlType::EVENT:
      return "event_type";
    case ControlType::WEATHER:
      return "temperature";
    default:
      return nullptr;
  }
}

void Remote::subscribe_all_() {
  this->each_control_([this](Control &control) {
    if (control.entity.empty())
      return;
    this->ha_.subscribe(control.entity, "");
    if (control.property != nullptr && control.property->attribute != nullptr)
      this->ha_.subscribe(control.entity, control.property->attribute);
    if (control.source != nullptr) {
      if (control.source->attribute != nullptr)
        this->ha_.subscribe(control.entity, control.source->attribute);
      this->ha_.subscribe(control.entity, control.source->options);
    }
    if (!control.attribute.empty()) {
      this->ha_.subscribe(control.entity, control.attribute);
    } else if (const char *attribute = detail_attribute(control.type))
      this->ha_.subscribe(control.entity, attribute);
    if (control.name.empty())
      this->ha_.subscribe(control.entity, "friendly_name");
  });
}

void Remote::on_state_(const std::string &entity, const std::string &attribute) {
  this->each_control_([&](Control &control) {
    if (control.entity == entity)
      this->read_state_(control);
  });
  this->screens_.refresh();
  this->screens_.refresh_overlay();
}

void Remote::read_state_(Control &control) {
  if (control.entity.empty()) {
    control.ha_name = control.type == ControlType::BUTTON ? control.action.entity : control.up.name;
    return;
  }
  const std::string *name = this->ha_.get(control.entity, "friendly_name");
  control.ha_name = name == nullptr ? control.entity : *name;

  const std::string *state = this->ha_.get(control.entity, "");
  if (control.type == ControlType::SWITCH) {
    // While the finger is down, the screen shows what will be sent
    if (this->overlay_ != Overlay::HOLD || this->overlay_control_ != &control)
      control.is_on = state != nullptr && *state != "off" && *state != "unavailable" && *state != "unknown";
    return;
  }
  if (control.has_value()) {
    this->read_value_(control, state);
  } else if (control.is_date()) {
    this->read_moment_(control, state);
  } else if (control.is_read_only()) {
    this->read_only_(control, state);
  }
}

/// Home Assistant sends "None" for an attribute that is gone
static std::string text_of(const std::string *value) { return value == nullptr || *value == "None" ? "" : *value; }

/// Hue and saturation: "(30.0, 80.0)"
static bool parse_pair(const std::string &text, float &first, float &second) {
  return sscanf(text.c_str(), "(%f, %f)", &first, &second) == 2 || sscanf(text.c_str(), "[%f, %f]", &first, &second) == 2;
}

void Remote::read_value_(Control &control, const std::string *state) {
  if (control.source != nullptr) {
    std::vector<std::string> options = parse_list(text_of(this->ha_.get(control.entity, control.source->options)));
    if (options != control.options) {
      if (this->overlay_control_ == &control)
        this->close_overlay_();  // it was made for the old ones
      control.options = std::move(options);
      control.max = static_cast<float>(control.options.size()) - 1;
      control.draft = NAN;
      control.unsent = control.settling = false;
    }
  }
  if (control.settling && static_cast<int32_t>(millis() - control.settle_until) < 0)
    return;
  control.settling = false;
  const char *attribute = control.property != nullptr ? control.property->attribute
                          : control.source != nullptr ? control.source->attribute
                                                      : nullptr;
  const std::string *text = attribute == nullptr ? state : this->ha_.get(control.entity, attribute);
  if (control.is_select()) {
    const auto it = std::find(control.options.begin(), control.options.end(), text_of(text));
    control.value = it == control.options.end() ? NAN : it - control.options.begin();
    return;
  }
  const bool hue = control.type == ControlType::COLOR;
  if (hue || strcmp(control.property->key, "saturation") == 0) {
    float pair[2];
    const bool known = text != nullptr && parse_pair(*text, pair[0], pair[1]);
    control.value = known ? std::round(pair[hue ? 0 : 1]) : NAN;
    control.companion = known ? pair[hue ? 1 : 0] : NAN;
    return;
  }
  const optional<float> number = text == nullptr ? nullopt : parse_number<float>(*text);
  if (number.has_value()) {
    control.value = *number * control.property->scale;
    if (control.property->scale != 1.0f)
      control.value = std::round(control.value);  // 65 % comes back as 166 / 255 = 65.1 %
  } else {
    // A light that is off has no brightness: that is 0 %
    const bool off = state != nullptr && *state == "off" && control.property->scale != 1.0f;
    control.value = off ? 0 : NAN;
  }
}

void Remote::read_moment_(Control &control, const std::string *state) {
  if (control.settling && static_cast<int32_t>(millis() - control.settle_until) < 0)
    return;
  control.settling = false;
  ParsedMoment parsed;
  control.moment_known = parsed.parse(text_of(state)) && (parsed.has_date || control.type == ControlType::TIME) &&
                         (parsed.has_time || control.type == ControlType::DATE);
  if (!control.moment_known)
    return;
  control.moment = parsed.moment;
  if (parsed.has_zone) {
    // Home Assistant has the time in UTC, and the user the one of the clock
    const ESPTime local = ESPTime::from_epoch_local(parsed.epoch);
    control.moment = {{local.year, local.month, local.day_of_month, local.hour, local.minute}};
  }
}

void Remote::read_only_(Control &control, const std::string *state) {
  if (!control.attribute.empty()) {
    control.state = text_of(this->ha_.get(control.entity, control.attribute));
    if (control.attribute == "brightness" && entity_domain(control.entity) == "light") {
      // From 0 to 255, and nothing while the light is off
      const optional<float> level = parse_number<float>(control.state);
      control.state = std::to_string(std::lround(level.value_or(0) * 100 / 255));
      control.ha_unit = "%";
    }
    return;
  }
  control.state = text_of(state);
  const char *attribute = detail_attribute(control.type);
  const std::string detail = attribute == nullptr ? "" : text_of(this->ha_.get(control.entity, attribute));
  if (control.type == ControlType::SENSOR) {
    control.ha_unit = detail;
  } else if (control.type == ControlType::BINARY_SENSOR) {
    control.device_class = detail;
  } else if (control.type == ControlType::EVENT) {
    // The state of an event is when it happened
    ParsedMoment parsed;
    control.happened_at = parsed.parse(control.state) && parsed.has_zone ? parsed.epoch : 0;
    control.seconds_ago = std::max<int64_t>(this->now_() - control.happened_at, 0);
    control.state = detail;
  } else if (control.type == ControlType::WEATHER) {
    const auto it = this->forecasts_.find(control.entity);
    control.days = it == this->forecasts_.end() ? std::vector<WeatherDay>{} : it->second.days;
    if (control.days.empty() || control.days.front().offset != 0)
      control.days.insert(control.days.begin(), WeatherDay{});
    // Today shows what it is like now
    WeatherDay &today = control.days.front();
    today.condition = control.state == "unavailable" || control.state == "unknown" ? "" : control.state;
    const optional<float> now = parse_number<float>(detail);
    today.high = now.has_value() ? std::to_string(std::lround(*now)) : "";
    control.day = std::min(control.day, control.days.size() - 1);
  }
}

void Remote::loop_read_only_(uint32_t now) {
  if (!this->connected_ || (this->read_only_at_ != 0 && now - this->read_only_at_ < READ_ONLY_MS))
    return;
  this->read_only_at_ = std::max<uint32_t>(now, 1);
  bool changed = false;
  this->each_control_([&](Control &control) {
    if (control.type == ControlType::EVENT) {
      this->read_state_(control);
      changed = true;
    }
    if (control.type != ControlType::WEATHER)
      return;
    Forecast &forecast = this->forecasts_[control.entity];
    if (forecast.asked_at != 0 && now - forecast.asked_at < FORECAST_MS)
      return;
    forecast.asked_at = std::max<uint32_t>(now, 1);
    this->ha_.request_forecast(control.entity, [this, entity = control.entity](std::vector<WeatherDay> days) {
      if (days.empty())
        return;  // what was known before is better than nothing
      this->forecasts_[entity].days = std::move(days);
      this->on_state_(entity, "");
    });
  });
  if (changed) {
    this->screens_.refresh();
    this->screens_.refresh_overlay();
  }
}

int64_t Remote::now_() const {
#ifdef USE_TIME
  if (this->time_ != nullptr && this->time_->now().is_valid())
    return this->time_->timestamp_now();
#endif
  return 0;
}

// ---------------- Screens ----------------

Page *Remote::page_() const {
  return this->config_->pages.empty() ? nullptr : &this->config_->pages[this->page_index_];
}

/// The one at this px of the screen, or nullptr
Control *Remote::control_at_(int x, int y) const {
  const int index = this->screens_.control_at(x, y);
  return index < 0 || !this->connected_ ? nullptr : this->panel_()->controls[index].get();
}

Panel *Remote::panel_() const {
  return this->on_home_() || this->page_() == nullptr ? nullptr : &this->page_()->panels[this->panel_index_];
}

void Remote::show_base_(int direction) {
  if (this->page_() == nullptr) {
    const int hue = this->config_->home_hue;
    this->screens_.show_empty(this->address_(), this->connected_, hue == HUE_NONE ? style::HUE_SYSTEM : hue);
  } else if (this->on_home_()) {
    this->screens_.show_home(*this->config_, this->page_index_, !this->connected_, direction);
  } else {
    this->screens_.show_panel(*this->config_, *this->page_(), this->panel_index_,
                         this->config_->knob_ux ? this->focus_ : nullptr, !this->connected_, direction);
  }
}

void Remote::open_overlay_(Control *control, Overlay mode) {
  if (this->overlay_control_ != nullptr && this->overlay_control_ != control)
    this->discard_draft_(this->overlay_control_);
  this->overlay_control_ = control;
  this->overlay_ = mode;
  this->turned_ = false;
  this->button_ran_ = false;
  this->limit_ = 0;
  this->pending_on_ = control->is_on;
  control->day = 0;
  control->field = control->type == ControlType::TIME ? Moment::HOUR : Moment::MONTH;
  const int hue = this->page_() == nullptr ? control->hue : this->config_->resolve_hue(*this->page_(), control->hue);
  this->screens_.show_overlay(*control, hue, mode == Overlay::HOLD);
}

void Remote::close_overlay_() {
  if (this->overlay_ == Overlay::NONE)
    return;
  Control *control = this->overlay_control_;
  if (this->overlay_ == Overlay::TIME_IS_UP && this->on_sound_)
    this->on_sound_(NO_SOUND, 0);
  this->overlay_ = Overlay::NONE;
  this->overlay_control_ = nullptr;
  this->from_menu_ = false;
  this->time_field_ = TimeField::NONE;
  if (this->timer_ != nullptr) {
    this->countdown_().settle();
    if (!this->countdown_().is_active())
      this->countdown_().reset();  // a time that was not started is forgotten
  }
  this->screens_.hide_overlay();
  if (control == nullptr || control == &this->menu_control_)
    return;
  if (control == &this->brightness_control_) {
    this->save_brightness_();
    return;
  }
  if (control == &this->volume_control_) {
    this->save_volume_();
    return;
  }
  if (control == &this->timeout_control_) {
    this->save_timeout_();
    return;
  }
  this->discard_draft_(control);
  this->read_state_(*control);
  this->screens_.refresh();
}

void Remote::leave_overlay_() {
  const bool to_menu = this->from_menu_ && this->overlay_control_ != &this->menu_control_;
  this->close_overlay_();
  if (to_menu) {
    this->show_menu_();
  } else if (this->shade_open_) {
    this->screens_.refresh_shade(this->shade_state_());
  }
}

/// Forget a value that was not sent
void Remote::discard_draft_(Control *control) {
  if (!control->needs_apply())
    return;
  control->draft = NAN;
  control->moment_changed = false;
}

// ---------------- Actions ----------------

void Remote::adjust_(Control *control, int steps) {
  this->turned_ = true;
  switch (control->type) {
    case ControlType::SLIDER:
    case ControlType::SELECT:
    case ControlType::TEXT_SELECT:
    case ControlType::COLOR:
      this->adjust_value_(control, steps);
      break;
    case ControlType::DATE:
    case ControlType::TIME:
    case ControlType::DATETIME:
      this->adjust_moment_(control, steps);
      break;
    case ControlType::WEATHER:
      this->change_day_(control, steps);
      break;
    case ControlType::SENSOR:
    case ControlType::BINARY_SENSOR:
    case ControlType::EVENT:
    case ControlType::DEVICE_TRACKER:
      break;
    case ControlType::PLUS_MINUS:
      for (int i = 0; i < std::min(std::abs(steps), 5); i++)
        this->run_step_(control, steps > 0);
      break;
    case ControlType::SWITCH:
      this->pending_on_ = steps > 0;
      if (this->overlay_ == Overlay::HOLD) {
        control->is_on = this->pending_on_;  // only shown; sent when the finger leaves the screen
        this->screens_.refresh_overlay();
      } else if (control->is_on != this->pending_on_) {
        this->switch_(control, this->pending_on_);
      }
      break;
    case ControlType::BUTTON:
      if (!this->button_ran_) {
        this->button_ran_ = true;
        this->run_button_(control);
      }
      break;
  }
}

void Remote::adjust_value_(Control *control, int steps) {
  if (control->max < control->min)
    return;  // a Select without options
  const float current = control->shown();
  // Unknown value: the first step goes to the minimum
  float value = std::isnan(current) ? control->min : current;
  if (!std::isnan(current)) {
    // Move along the steps, also when the value is between two of them. A value close to a step counts as that step,
    // because it can have been rounded.
    static constexpr float NEAR = 0.15f;
    const float position = (value - control->min) / control->step;
    value = control->min + (steps > 0 ? std::floor(position + NEAR) : std::ceil(position - NEAR)) * control->step +
            steps * control->step;
  }
  value = std::clamp(value, control->min, control->max);
  if (value == current) {
    if (this->at_limit_(steps))
      this->screens_.flash_limit();
    return;
  }
  this->limit_ = 0;
  if (control == &this->brightness_control_) {
    control->value = value;
    this->change_brightness_();
  } else if (control == &this->volume_control_) {
    control->value = value;
    this->change_volume_();
  } else if (control == &this->timeout_control_) {
    control->value = value;
  } else {
    control->draft = value;
    if (control->immediate)
      control->unsent = true;
  }
  this->screens_.refresh_overlay();
}

void Remote::adjust_moment_(Control *control, int steps) {
  if (!control->moment_changed) {
    control->moment_draft = control->moment;
    if (!control->moment_known) {
      // Start from now
      const ESPTime now = ESPTime::from_epoch_local(this->now_());
      if (this->now_() != 0)
        control->moment_draft = {{now.year, now.month, now.day_of_month, now.hour, now.minute}};
      control->moment_known = true;
    }
  }
  const bool moved = control->moment_draft.step(control->field, steps);
  control->moment_changed = control->moment_draft != control->moment;
  this->screens_.refresh_overlay();
  this->screens_.turned_field(steps > 0);
  if (moved) {
    this->limit_ = 0;
  } else if (this->at_limit_(steps)) {
    this->screens_.flash_limit();
  }
}

/// Another number of the date, in the order on the screen. It stops at the last one.
void Remote::change_field_(Control *control, int steps) {
  const int field = std::clamp(control->field + steps, control->first_field(), control->last_field());
  this->vibrate_(field == control->field);
  if (field == control->field)
    return;
  control->field = field;
  this->limit_ = 0;
  this->screens_.refresh_overlay();
}

bool Remote::select_field_(int x, int y) {
  Control *control = this->overlay_control_;
  if (control == nullptr || !control->is_date())
    return false;
  const int field = this->screens_.field_at(x, y);
  if (field < 0)
    return false;
  if (field != control->field) {
    control->field = field;
    this->limit_ = 0;
    this->vibrate_(false);
    this->screens_.refresh_overlay();
  }
  return true;
}

/// Returns true when it is another one
bool Remote::change_day_(Control *control, int steps) {
  if (control->type != ControlType::WEATHER)
    return false;
  const int last = static_cast<int>(control->days.size()) - 1;
  const int target = std::clamp(static_cast<int>(control->day) + steps, 0, last);
  if (target == static_cast<int>(control->day)) {
    if (this->at_limit_(steps))
      this->screens_.flash_limit();
    return false;
  }
  this->limit_ = 0;
  control->day = target;
  this->screens_.change_day(steps > 0 ? 1 : -1);
  return true;
}

void Remote::run_button_(Control *control) {
  // Send first, then play the animation. It only says that the action was sent.
  this->ha_.call(control->action);
  this->screens_.play_trigger();
  this->vibrate_(false);
}

void Remote::run_step_(Control *control, bool up) {
  this->ha_.call(up ? control->up : control->down);
  this->screens_.flash_side(up);
}

void Remote::switch_(Control *control, bool on) {
  control->is_on = on;  // until Home Assistant reports the real state
  knob_remote::Action action;
  action.name = on ? "homeassistant.turn_on" : "homeassistant.turn_off";
  action.entity = control->entity;
  this->ha_.call(action);
  this->screens_.refresh();
  this->screens_.refresh_overlay();
}

void Remote::send_(Control *control) {
  if (control->is_date()) {
    this->send_moment_(control);
  } else {
    this->send_value_(control);
  }
}

/// "turn_on" of a light is "light.turn_on"
static std::string full_action(const Control &control, const std::string &name) {
  return name.find('.') == std::string::npos ? entity_domain(control.entity) + "." + name : name;
}

void Remote::send_moment_(Control *control) {
  const Moment &moment = control->moment_draft;
  const std::string domain = entity_domain(control->entity);
  const bool helper = domain == "input_datetime";
  const std::string text = control->type == ControlType::DATE   ? moment.date()
                           : control->type == ControlType::TIME ? moment.time()
                                                                : moment.date() + " " + moment.time();
  knob_remote::Action action;
  action.name = full_action(*control, helper ? "set_datetime" : "set_value");
  action.entity = control->entity;
  action.plain = true;
  action.data.emplace_back(control->type == ControlType::DATE   ? "date"
                           : control->type == ControlType::TIME ? "time"
                                                                : "datetime",
                           text);
  this->ha_.call(action);
  control->moment = moment;
  control->moment_changed = false;
  control->settling = true;
  control->settle_until = millis() + SETTLE_MS;
}

void Remote::send_value_(Control *control) {
  char value[48];
  snprintf(value, sizeof(value), "%g", control->draft);
  knob_remote::Action action;
  action.entity = control->entity;
  if (control->is_select()) {
    const SelectSource *source = control->source;
    action.name = full_action(*control, source == nullptr ? "set_value" : source->action);
    action.plain = true;
    action.data.emplace_back(source == nullptr ? "value" : source->data_key, control->options[std::lround(control->draft)]);
  } else {
    action.name = full_action(*control, control->property->action);
    const bool hue = control->type == ControlType::COLOR;
    if (hue || strcmp(control->property->key, "saturation") == 0) {
      const float other = std::isnan(control->companion)                      ? (hue ? 100 : 0)
                          : hue && control->companion < LOWEST_SATURATION ? 100
                                                                          : control->companion;
      snprintf(value, sizeof(value), "[%g, %g]", hue ? std::fmod(control->draft, 360.0f) : other,
               hue ? other : control->draft);
    }
    action.data.emplace_back(control->property->data_key, value);
  }
  this->ha_.call(action);
  control->value = control->draft;
  control->draft = NAN;
  control->unsent = false;
  control->sent_at = millis();
  control->settle_until = control->sent_at + SETTLE_MS;
  control->settling = true;
}

void Remote::flush_values_() {
  const uint32_t now = millis();
  this->each_control_([&](Control &control) {
    if (control.unsent && now - control.sent_at >= SEND_INTERVAL_MS) {
      this->send_value_(&control);
      this->screens_.refresh();
    } else if (control.settling && static_cast<int32_t>(now - control.settle_until) >= 0) {
      // Take what Home Assistant reported in the meantime, in case the device chose another value
      this->read_state_(control);
      this->screens_.refresh();
      this->screens_.refresh_overlay();
    }
  });
}

/// A tap on a control in Normal UX, or anywhere in Knob UX
void Remote::activate_(Control *control) {
  if (control->type == ControlType::BUTTON) {
    this->open_overlay_(control, Overlay::FLASH);
    this->run_button_(control);
    this->keep_open_(style::FLASH_MS);
  } else if (control->type == ControlType::SWITCH) {
    const bool on = !control->is_on;
    this->open_overlay_(control, Overlay::FLASH);
    this->switch_(control, on);
    this->vibrate_(false);
    this->keep_open_(style::FLASH_MS);
  } else {
    this->open_overlay_(control, Overlay::OPEN);
  }
}

void Remote::vibrate_(bool strong) {
  if (this->on_vibrate_ && this->config_->vibration)
    this->on_vibrate_(strong);
}

/// True once for each time the knob is turned past an end, not for every step
bool Remote::at_limit_(int steps) {
  const int end = steps > 0 ? 1 : -1;
  if (this->limit_ == end)
    return false;
  this->limit_ = end;
  return true;
}

// ---------------- Moving around ----------------

/// Returns true when it is another one
bool Remote::change_page_(int steps) {
  const int count = this->config_->pages.size();
  const int target = std::clamp(static_cast<int>(this->page_index_) + steps, 0, count - 1);
  if (target == static_cast<int>(this->page_index_)) {
    this->vibrate_(true);  // the end of the list; it does not start again
    if (this->at_limit_(steps))
      this->screens_.flash_limit();
    return false;
  }
  this->limit_ = 0;
  this->page_index_ = target;
  this->show_base_(steps > 0 ? 1 : -1);
  return true;
}

/// Returns true when it is another one
bool Remote::change_panel_(int steps) {
  const int target = this->panel_index_ + steps;
  if (target < 0 || target >= static_cast<int>(this->page_()->panels.size()))
    return false;
  const bool enter = this->on_home_();
  this->panel_index_ = target;
  const auto &controls = this->panel_()->controls;
  this->focus_ = this->panel_()->main_control();
  if (this->focus_ == nullptr && this->config_->knob_ux && !controls.empty())
    this->focus_ = controls.front().get();  // it can still be looked at
  this->show_base_(enter ? 0 : steps > 0 ? 1 : -1);
  return true;
}

void Remote::change_focus_(int steps) {
  const auto &controls = this->panel_()->controls;
  const auto it = std::find_if(controls.begin(), controls.end(),
                               [this](const std::unique_ptr<Control> &c) { return c.get() == this->focus_; });
  if (it == controls.end())
    return;
  const int before = it - controls.begin();
  const int target = std::clamp(before + steps, 0, static_cast<int>(controls.size()) - 1);
  if (target == before) {
    this->vibrate_(true);  // the end of the list; it does not start again
    return;
  }
  this->focus_ = controls[target].get();
  this->vibrate_(false);
  this->show_base_();
}

void Remote::go_home_() {
  this->panel_index_ = -1;
  this->focus_ = nullptr;
  this->show_base_();
}

// ---------------- Settings and tools ----------------

Shade Remote::shade_state_() const {
  Shade shade;
  shade.current = this->shade_row_;
  for (const ShadeItem *item : this->shade_items_) {
    const ShadeLook look = look_of(item->kind);
    std::string text = this->setting_text_(item->kind), icon = this->screens_.glyph(item->icon.c_str());
    if (item->kind == Kind::TIMER) {
      // The name tells more than the time, until the time runs
      const Countdown &countdown = this->timers_.at(item->id).countdown;
      const bool named = countdown.state() == Countdown::State::SET && !item->name.empty();
      text = named ? item->name : format_time(countdown.left_ms(millis()));
    } else if (item->kind == Kind::SETTINGS) {
      text = tr(Text::SETTINGS_TITLE);
    } else if (item->kind == Kind::ADDRESS) {
      text = tr(Text::SETTINGS_WEB_PAGE);
    }
    shade.items.push_back({.text = std::move(text),
                           .hue = hue_of(*item),
                           .icon = icon.empty() ? this->screens_.glyph(look.icon) : std::move(icon)});
  }
#ifdef USE_TIME
  if (this->time_ != nullptr) {
    const ESPTime now = this->time_->now();
    if (now.is_valid()) {
      char text[8];
      snprintf(text, sizeof(text), "%02d:%02d", now.hour, now.minute);
      shade.time = text;
    }
  }
#endif
  // With USB plugged in, nothing is known about the battery
  if (this->battery_ != nullptr && this->battery_->state() == Battery::State::BATTERY)
    shade.battery = this->battery_->percent();
  return shade;
}

void Remote::open_shade_() {
  this->shade_open_ = true;
  this->shade_shown_at_ = millis();
  // A timer that runs is what the user wants to see
  const auto timer = std::find(this->shade_items_.begin(), this->shade_items_.end(), this->first_timer_());
  this->shade_row_ = timer == this->shade_items_.end() ? 0 : timer - this->shade_items_.begin();
  this->limit_ = 0;
  this->screens_.open_shade(this->shade_state_());
}

/// Not while a finger holds a control or a number, and not over the alert
bool Remote::can_leave_for_shade_() const {
  return this->overlay_ == Overlay::OPEN || this->overlay_ == Overlay::TURN || this->overlay_ == Overlay::ADDRESS ||
         (this->overlay_ == Overlay::COUNTDOWN && this->time_field_ == TimeField::NONE);
}

void Remote::close_shade_() {
  this->shade_open_ = false;
  this->screens_.shade().close();
}

void Remote::show_shade(const std::string &item_id) {
  if (this->overlay_ == Overlay::TIME_IS_UP || (this->overlay_ == Overlay::BATTERY && this->must_turn_off_()))
    return;  // the user has to see it
  this->wake_();
  this->gestures_.ignore_until_release();
  this->close_overlay_();
  if (!this->shade_open_)
    this->open_shade_();
  // One that was not applied yet is not known here
  const auto item = std::find_if(this->shade_items_.begin(), this->shade_items_.end(),
                                 [&](const ShadeItem *item) { return item->id == item_id; });
  if (item == this->shade_items_.end())
    return;
  this->limit_ = 0;
  this->shade_row_ = item - this->shade_items_.begin();
  this->screens_.refresh_shade(this->shade_state_());
}

void Remote::hide_shade() {
  if (!this->shade_open_)
    return;
  this->gestures_.ignore_until_release();
  this->close_shade_();
}

/// Returns true when it is another one
bool Remote::change_shade_item_(int steps) {
  const int target = std::clamp(this->shade_row_ + steps, 0, static_cast<int>(this->shade_items_.size()) - 1);
  if (target == this->shade_row_) {
    this->vibrate_(true);  // the end; it does not start again
    if (this->at_limit_(steps))
      this->screens_.flash_limit();
    return false;
  }
  this->limit_ = 0;
  this->shade_row_ = target;
  this->screens_.refresh_shade(this->shade_state_());
  return true;
}

void Remote::enter_shade_item_() {
  const ShadeItem &item = *this->shade_items_[this->shade_row_];
  if (item.kind == Kind::TIMER) {
    this->enter_timer_(item);
  } else {
    this->enter_setting_(item.kind);
  }
}

void Remote::enter_setting_(Kind kind) {
  this->limit_ = 0;
  switch (kind) {
    case Kind::SETTINGS:
      this->menu_row_ = 0;
      this->show_menu_();
      break;
    case Kind::BRIGHTNESS:
      this->brightness_control_.value = this->brightness_();
      this->open_overlay_(&this->brightness_control_, Overlay::OPEN);
      break;
    case Kind::SCREEN_OFF: {
      Control &control = this->timeout_control_;
      control.options.clear();
      size_t current = std::size(TIMEOUTS_S) - 1;
      for (size_t i = std::size(TIMEOUTS_S); i-- > 0;) {
        control.options.insert(control.options.begin(), timeout_text(TIMEOUTS_S[i]));
        // The web page has the same ones. Another one can only come from an edited backup.
        if (TIMEOUTS_S[i] != 0 && this->timeout_s_() != 0 && TIMEOUTS_S[i] >= this->timeout_s_())
          current = i;
      }
      control.max = control.options.size() - 1;
      control.value = current;
      this->open_overlay_(&control, Overlay::OPEN);
      break;
    }
    case Kind::VIBRATION:
      this->toggle_vibration_();
      break;
    case Kind::SOUND:
      this->volume_control_.value = this->config_->volume;
      this->open_overlay_(&this->volume_control_, Overlay::OPEN);
      break;
    case Kind::ADDRESS:
      this->show_address_();
      break;
    case Kind::TIMER:
      break;
  }
}

// ---- Settings

void Remote::find_shade_items_() {
  static const ShadeItem SETTINGS{};  // the way to all of them, when nothing else is left
  this->shade_items_.clear();
  std::map<std::string, Timer> timers;
  for (const ShadeItem &item : this->config_->shade) {
    if (!this->has_setting_(item.kind))
      continue;
    this->shade_items_.push_back(&item);
    if (item.kind == Kind::TIMER) {
      Timer &timer = timers[item.id] = this->timers_[item.id];  // one that runs goes on
      timer.countdown.set_fixed(item.seconds);
    }
  }
  this->timers_ = std::move(timers);
  if (this->shade_items_.empty())
    this->shade_items_.push_back(&SETTINGS);
  this->shade_row_ = 0;
  this->menu_.clear();
  this->menu_control_.hues.clear();
  for (const Kind kind : {Kind::BRIGHTNESS, Kind::SCREEN_OFF, Kind::VIBRATION, Kind::SOUND, Kind::ADDRESS}) {
    if (!this->has_setting_(kind))
      continue;
    this->menu_.push_back(kind);
    this->menu_control_.hues.push_back(look_of(kind).hue);
  }
  this->menu_control_.max = this->menu_.size() - 1;
}

bool Remote::has_setting_(Kind kind) const {
  return kind == Kind::SOUND ? this->on_sound_ != nullptr : kind != Kind::VIBRATION || this->on_vibrate_ != nullptr;
}

std::string Remote::setting_text_(Kind kind) const {
  switch (kind) {
    case Kind::BRIGHTNESS:
      return std::to_string(this->brightness_()) + "%";
    case Kind::SCREEN_OFF:
      return timeout_text(this->timeout_s_());
    case Kind::VIBRATION:
      return tr(this->config_->vibration ? Text::COMMON_ON : Text::COMMON_OFF);
    case Kind::SOUND:
      return this->config_->volume == 0 ? tr(Text::SETTINGS_MUTED) : std::to_string(this->config_->volume) + "%";
    default:
      return "";
  }
}

std::vector<std::string> Remote::menu_texts_() const {
  std::vector<std::string> options;
  for (const Kind kind : this->menu_) {
    const Text text = kind == Kind::BRIGHTNESS   ? Text::SETTINGS_MENU_BRIGHTNESS
                      : kind == Kind::SCREEN_OFF ? Text::SETTINGS_MENU_SCREEN_OFF
                      : kind == Kind::VIBRATION  ? Text::SETTINGS_MENU_VIBRATION
                      : kind == Kind::SOUND      ? Text::SETTINGS_MENU_VOLUME
                                                 : Text::SETTINGS_WEB_PAGE;
    options.push_back(tr(text, this->setting_text_(kind)));
  }
  return options;
}

void Remote::show_menu_() {
  this->menu_control_.options = this->menu_texts_();
  this->menu_control_.value = this->menu_row_;
  this->menu_control_.draft = NAN;
  this->from_menu_ = true;
  this->open_overlay_(&this->menu_control_, Overlay::OPEN);
}

void Remote::toggle_vibration_() {
  bool &on = this->config_->vibration;
  on = !on;
  this->vibrate_(false);
  this->screens_.refresh_shade(this->shade_state_());
  if (this->overlay_control_ == &this->menu_control_) {
    this->menu_control_.options = this->menu_texts_();
    this->screens_.refresh_overlay();
  }
  this->save_(with_system(this->json_, "vibration", on));
}

bool Remote::on_battery_() const {
  return this->battery_ != nullptr && this->battery_->state() == Battery::State::BATTERY;
}

/// Saved when its screen closes, not for every step
void Remote::save_timeout_() {
  if (!this->turned_)
    return;  // the setting can also be between two of the choices
  const int seconds = TIMEOUTS_S[std::lround(this->timeout_control_.value)];
  if (this->uses_battery_timeout_()) {
    this->config_->battery_timeout_s = seconds;
    this->save_(with_system(this->json_, "battery_timeout", seconds));
  } else {
    this->config_->screen_timeout_s = seconds;
    this->save_(with_system(this->json_, "screen_timeout", seconds));
  }
  this->screens_.refresh_shade(this->shade_state_());
}

/// The name of the web page
std::string Remote::address_() const {
  const std::string &name = this->config_->host_name;
  return (name.empty() ? std::string(App.get_name().c_str()) : name) + ".local";
}

void Remote::show_address_() {
  std::string ip;
#ifdef USE_ESP32
  for (const auto &candidate : network::get_ip_addresses()) {
    if (!candidate.is_set() || !candidate.is_ip4())
      continue;
    char text[network::IP_ADDRESS_BUFFER_SIZE];
    ip = candidate.str_to(text);
    break;
  }
#else
  ip = "127.0.0.1";  // the simulator is only on this computer
#endif
  this->overlay_ = Overlay::ADDRESS;
  this->overlay_control_ = nullptr;
  this->screens_.show_address(this->address_(), ip, look_of(Kind::ADDRESS).hue);
}

void Remote::change_brightness_() {
  this->brightness_() = std::lround(this->brightness_control_.value);
  this->backlight_.fade(this->brightness_());
}

void Remote::change_volume_() {
  this->config_->volume = std::lround(this->volume_control_.value);
  this->volume_changed_at_ = millis();
  this->try_volume_ = true;
}

void Remote::save_volume_() {
  this->screens_.refresh_shade(this->shade_state_());
  this->save_(with_system(this->json_, "volume", this->config_->volume));
}

uint8_t &Remote::brightness_() const { return this->is_night_ ? this->config_->night_brightness : this->config_->brightness; }

bool Remote::find_night_() const {
#ifdef USE_TIME
  if (!this->config_->night || this->time_ == nullptr)
    return false;
  const ESPTime now = this->time_->now();
  if (!now.is_valid())
    return this->is_night_;
  const int minute = now.hour * 60 + now.minute, from = this->config_->night_from, to = this->config_->night_to;
  return from <= to ? minute >= from && minute < to : minute >= from || minute < to;
#else
  return false;
#endif
}

/// Not while the brightness is being changed
void Remote::loop_night_(uint32_t now) {
  if (now - this->night_checked_at_ < 1000 || this->overlay_control_ == &this->brightness_control_)
    return;
  this->night_checked_at_ = now;
  if (this->find_night_() == this->is_night_)
    return;
  this->is_night_ = !this->is_night_;
  if (this->screen_on_ && !this->paused_)
    this->backlight_.fade(this->brightness_());
}

/// Home Assistant sends its own time zone each time it sends the time, so this one is set again after that
void Remote::use_time_zone_() {
#if defined(USE_TIME) && defined(USE_TIME_TIMEZONE)
  const TimeZone &zone = this->config_->time_zone;
  if (!zone.known) {
    if (this->home_zone_.has_value())
      time::set_global_tz(*this->home_zone_);
    return;
  }
  auto change = [](const TimeZone::Change &from) {
    time::DSTRule rule{};
    rule.time_seconds = from.seconds;
    rule.type = time::DSTRuleType::MONTH_WEEK_DAY;
    rule.month = from.month;
    rule.week = from.week;
    rule.day_of_week = from.weekday;
    return rule;
  };
  time::ParsedTimezone parsed{};
  parsed.std_offset_seconds = zone.standard;
  parsed.dst_offset_seconds = zone.summer;
  if (zone.has_summer) {
    parsed.dst_start = change(zone.start);
    parsed.dst_end = change(zone.end);
  }
  time::set_global_tz(parsed);
#endif
}

/// The same setting as on the web page. Saved when its screen closes, not for every step.
void Remote::save_brightness_() {
  this->screens_.refresh_shade(this->shade_state_());
  this->save_(with_system(this->json_, this->is_night_ ? "night_brightness" : "brightness", this->brightness_()));
}

/// A setting that was changed on the device
void Remote::save_(const std::string &json) {
  if (json == this->json_)
    return;
  if (!save_config(json))
    ESP_LOGW(TAG, "The settings could not be saved");
  this->json_ = json;
  this->on_config_(json);
}

// ---- Timers

/// A fixed time starts at once
void Remote::enter_timer_(const ShadeItem &item) {
  this->overlay_ = Overlay::COUNTDOWN;
  this->overlay_control_ = nullptr;
  this->timer_ = &item;
  this->limit_ = 0;
  Countdown &countdown = this->countdown_();
  if (countdown.is_fixed() && countdown.state() == Countdown::State::SET) {
    countdown.toggle(millis());
    this->vibrate_(false);
  }
  this->show_timer_(true);
}

void Remote::show_timer_(bool enter) {
  this->added_ = 0;
  this->countdown_().settle();
  this->screens_.show_countdown(this->countdown_(), this->config_->timer_steps, this->timer_->name,
                                hue_of(*this->timer_), this->time_field_, millis(), enter);
}

void Remote::refresh_timer_(uint32_t now) {
  this->screens_.refresh_countdown(this->countdown_(), this->config_->timer_steps, this->time_field_,
                                   this->added_, now);
}

void Remote::leave_timer_() {
  const bool active = this->countdown_().is_active();
  this->leave_overlay_();
  if (!active)
    return;
  this->close_shade_();
  this->go_home_();
}

const ShadeItem *Remote::first_timer_() const {
  const uint32_t now = millis();
  const ShadeItem *first = nullptr;
  // A paused one counts as later than all that run
  uint64_t earliest = UINT64_MAX;
  for (const ShadeItem *item : this->shade_items_) {
    if (item->kind != Kind::TIMER)
      continue;
    const Countdown &countdown = this->timers_.at(item->id).countdown;
    if (!countdown.is_active())
      continue;
    const uint64_t end = countdown.left_ms(now) + (countdown.state() == Countdown::State::PAUSED ? 1ULL << 32 : 0);
    if (end < earliest) {
      earliest = end;
      first = item;
    }
  }
  return first;
}

void Remote::show_timer_left_(uint32_t now) {
  const ShadeItem *item = this->on_home_() && this->page_() != nullptr ? this->first_timer_() : nullptr;
  if (item == nullptr) {
    this->screens_.show_timer_left("", HUE_NONE);
    return;
  }
  const Countdown &countdown = this->timers_.at(item->id).countdown;
  const bool runs = countdown.state() == Countdown::State::RUNNING;
  this->screens_.show_timer_left(format_time(countdown.left_ms(now)), runs ? hue_of(*item) : style::HUE_LIGHT);
}

void Remote::toggle_timer_() {
  this->countdown_().toggle(millis());
  this->vibrate_(false);
  this->show_timer_(false);
}

void Remote::play_sound_() {
  if (this->on_sound_)
    this->on_sound_(this->config_->volume == 0 ? NO_SOUND : this->config_->timer_sound, this->config_->volume);
}

void Remote::loop_timers_(uint32_t now) {
  if (this->overlay_ == Overlay::TIME_IS_UP) {
    this->last_input_ = now;  // the screen stays on
    if (now - this->alerted_at_ >= 2 * style::ALERT_FLASH_MS) {
      this->alerted_at_ = now;
      this->vibrate_(true);
    }
    if (now - this->sounded_at_ >= duration_ms(this->config_->timer_sound) + ALERT_PAUSE_MS) {
      this->sounded_at_ = now;
      this->play_sound_();
    }
    return;  // another one waits until this one is stopped
  }
  bool changed = false;
  for (const ShadeItem *item : this->shade_items_) {
    if (item->kind != Kind::TIMER)
      continue;
    Timer &timer = this->timers_[item->id];
    if (timer.countdown.state() != Countdown::State::RUNNING)
      continue;
    if (timer.countdown.is_over(now)) {
      if (this->paused_)
        continue;  // after the test
      this->close_overlay_();
      timer.countdown.cancel();
      this->gestures_.ignore_until_release();
      this->wake_();
      this->overlay_ = Overlay::TIME_IS_UP;
      this->timer_ = item;
      this->alerted_at_ = this->sounded_at_ = now;
      this->vibrate_(true);
      this->play_sound_();
      this->screens_.show_time_is_up(item->name);
      return;
    }
    const uint32_t seconds = (timer.countdown.left_ms(now) + 999) / 1000;
    if (seconds == timer.shown)
      continue;
    timer.shown = seconds;
    changed = true;
    if (this->overlay_ == Overlay::COUNTDOWN && this->timer_ == item)
      this->refresh_timer_(now);
  }
  if (this->overlay_ == Overlay::COUNTDOWN && this->countdown_().is_changing() && now - this->added_at_ >= ADDED_MS) {
    this->added_ = 0;
    this->countdown_().settle();
    this->refresh_timer_(now);
  }
  this->show_timer_left_(now);
  if (changed && this->shade_open_)
    this->screens_.refresh_shade(this->shade_state_());
}

/// To choose the time again, with the one that has just ended
void Remote::stop_alert_() {
  if (this->on_sound_)
    this->on_sound_(NO_SOUND, 0);
  this->overlay_ = Overlay::COUNTDOWN;
  this->limit_ = 0;
  this->show_timer_(true);
}

// ---------------- Input ----------------

/// Returns true when the screen was off: that input only turns it on
bool Remote::wake_() {
  this->last_input_ = millis();
  if (this->screen_on_)
    return false;
  this->screen_on_ = true;
  if (this->on_screen_)
    this->on_screen_(true);
  this->backlight_.fade(this->brightness_());
  return true;
}

bool Remote::wants_deep_sleep(uint32_t now) const {
  const uint32_t after = this->config_->deep_sleep_after_s * 1000;
  return after != 0 && !this->screen_on_ && !this->paused_ && this->on_battery_() && now - this->last_input_ > after &&
         now - this->last_use_ > after &&
         std::none_of(this->timers_.begin(), this->timers_.end(),
                      [](const auto &timer) { return timer.second.countdown.is_active(); });
}

void Remote::wake_up() {
  if (this->wake_())
    this->ignore_turns_until_ = this->ignore_touches_until_ = millis() + WAKE_IGNORE_MS;
}

void Remote::turned(int steps) {
  const uint32_t now = millis();
  if (this->wake_())
    this->ignore_turns_until_ = now + WAKE_IGNORE_MS;
  if (static_cast<int32_t>(now - this->ignore_turns_until_) < 0)
    return;
  this->gestures_.knob_turned();  // may open the overlay of a held control
  const bool new_turn = now - this->last_turn_ > TURN_GAP_MS;
  this->last_turn_ = now;
  if (new_turn)
    this->limit_ = 0;

  if (this->overlay_ == Overlay::TIME_IS_UP || this->dismiss_battery_())
    return;
  if (this->overlay_ == Overlay::COUNTDOWN) {
    Countdown &countdown = this->countdown_();
    static constexpr int UNITS[] = {0, 3600, 60, 1};  // as TimeField
    const int unit = UNITS[static_cast<int>(this->time_field_)];
    const uint32_t before = countdown.left_ms(now);
    const uint32_t total = countdown.total_ms();
    const bool changed =
        unit != 0 ? countdown.add(steps * unit, now) : countdown.change(steps, this->config_->timer_steps, now);
    if (changed) {
      this->limit_ = 0;
      this->added_at_ = now;
      if (unit == 0 && countdown.is_active())
        this->added_ = (static_cast<int>(countdown.left_ms(now)) - static_cast<int>(before)) / 1000;
      this->refresh_timer_(now);
      if (countdown.is_active() && countdown.total_ms() > total)
        this->screens_.push_over();
      this->screens_.turned_field(steps > 0);
    } else if (this->at_limit_(steps)) {
      this->screens_.flash_limit();
    }
    return;
  }
  if (this->overlay_ == Overlay::OPEN || this->overlay_ == Overlay::HOLD || this->overlay_ == Overlay::TURN) {
    if (this->overlay_ == Overlay::TURN) {
      if (new_turn)
        this->button_ran_ = false;
      const bool stays = this->overlay_control_->needs_apply();
      if (stays) {
        this->overlay_ = Overlay::OPEN;
      } else if (this->overlay_control_->type != ControlType::BUTTON || !this->button_ran_) {
        this->keep_open_(this->overlay_control_->type == ControlType::BUTTON ? style::FLASH_MS
                                                                             : style::ROTATE_CLOSE_MS);
      }
    }
    this->adjust_(this->overlay_control_, steps);
    return;
  }
  if (this->shade_open_) {
    this->change_shade_item_(steps);
    return;
  }
  if (this->page_() == nullptr)
    return;
  if (this->on_home_()) {
    this->close_overlay_();
    this->change_page_(steps);
    return;
  }

  Control *control = this->focus_;  // in Normal UX this is always the main control
  if (control == nullptr || !this->connected_)
    return;
  if (this->config_->knob_ux) {
    this->close_overlay_();  // a flash
    this->change_focus_(steps);
    return;
  }
  const bool is_button = control->type == ControlType::BUTTON;
  if (is_button && !new_turn)
    return;  // still the same turn, and it already ran
  this->open_overlay_(control, Overlay::TURN);
  this->adjust_(control, steps);
  if (control->needs_apply()) {
    this->overlay_ = Overlay::OPEN;  // waits for Apply or Back
  } else {
    this->keep_open_(is_button ? style::FLASH_MS : style::ROTATE_CLOSE_MS);
  }
}

void Remote::touched(int x, int y, uint32_t now) {
  const bool woke = this->wake_();
  this->gestures_.touch(x, y, now);
  if (woke || static_cast<int32_t>(now - this->ignore_touches_until_) < 0)
    this->gestures_.ignore_until_release();
  if (this->overlay_ == Overlay::COUNTDOWN && this->time_field_ != TimeField::NONE) {
    this->hold_time_(this->screens_.time_field_at(x, y));  // the finger slides to another number
    return;
  }
  // The held finger slides onto the number to change. On a panel in Knob UX it press-swipes instead.
  if (this->overlay_ == Overlay::HOLD && (!this->config_->knob_ux || this->on_home_()))
    this->select_field_(x, y);
}

void Remote::on_tap(int x, int y) {
  if (this->overlay_ == Overlay::TIME_IS_UP) {
    this->stop_alert_();
    return;
  }
  if (this->dismiss_battery_())
    return;
  if (this->overlay_ == Overlay::COUNTDOWN) {
    // Also in Knob UX: there is no other way to cancel, and nobody does that without looking
    if (this->screens_.overlay_part_at(x, y) != OverlayPart::BUTTON) {
      this->toggle_timer_();
    } else if (this->countdown_().state() == Countdown::State::PAUSED) {
      // Back to choosing the time, where the next tap on the button leaves
      this->countdown_().cancel();
      this->vibrate_(false);
      this->show_timer_(false);
    } else {
      this->leave_timer_();
    }
    return;
  }
  if (this->overlay_ == Overlay::ADDRESS) {
    this->leave_overlay_();
    return;
  }
  Control *control = this->overlay_control_;
  if (control == &this->menu_control_) {
    const OverlayPart part = this->config_->knob_ux ? OverlayPart::MIDDLE : this->screens_.overlay_part_at(x, y);
    if (part == OverlayPart::MIDDLE) {
      this->menu_row_ = std::lround(control->shown());
      this->enter_setting_(this->menu_[this->menu_row_]);
    } else if (part == OverlayPart::BUTTON) {
      this->leave_overlay_();
    }
    return;
  }
  if (this->overlay_ == Overlay::OPEN || this->overlay_ == Overlay::TURN) {
    if (control->is_read_only() && !this->config_->knob_ux && this->screens_.is_on_card(x, y))
      return;
    if (control->needs_apply()) {
      const OverlayPart part = this->config_->knob_ux ? OverlayPart::MIDDLE : this->screens_.overlay_part_at(x, y);
      if (part == OverlayPart::OUTSIDE)
        return;
      if (!this->config_->knob_ux && part == OverlayPart::MIDDLE && this->select_field_(x, y))
        return;
      if (part == OverlayPart::MIDDLE && control->is_changed())
        this->send_(control);
    }
    this->leave_overlay_();
    return;
  }
  if (this->shade_open_) {
    const ShadePart part = this->config_->knob_ux ? ShadePart::CURRENT : this->screens_.shade().part_at(x, y);
    if (part == ShadePart::OUTSIDE) {
      this->close_shade_();
    } else if (part == ShadePart::CURRENT) {
      this->enter_shade_item_();
    } else {
      this->change_shade_item_(part == ShadePart::NEXT ? 1 : -1);
    }
    return;
  }
  if (this->page_() == nullptr)
    return;
  // A flash does not block the screen below
  if (this->on_home_() && this->screens_.is_on_timer_left(x, y)) {
    this->close_overlay_();
    this->enter_timer_(*this->first_timer_());
    return;
  }
  if (this->on_home_()) {
    this->close_overlay_();
    this->change_panel_(1);
    return;
  }
  if (this->config_->knob_ux) {
    control = this->focus_;
  } else {
    if (this->screens_.control_at(x, y) == PanelLayout::BUTTON) {
      this->close_overlay_();
      this->go_home_();
      return;
    }
    control = this->control_at_(x, y);
  }
  if (control != nullptr && this->connected_)
    this->activate_(control);
}

void Remote::on_hold(int x, int y) {
  if (this->overlay_ == Overlay::TIME_IS_UP) {
    this->stop_alert_();
    return;
  }
  if (this->dismiss_battery_())
    return;
  if (this->overlay_ == Overlay::COUNTDOWN) {
    this->hold_time_(this->screens_.time_field_at(x, y));
    return;
  }
  if (this->shade_open_ || this->page_() == nullptr || !this->connected_ || this->overlay_ == Overlay::OPEN ||
      this->overlay_ == Overlay::TURN)
    return;
  Control *control;
  if (this->on_home_()) {
    control = this->page_()->info_control;
  } else {
    control = this->config_->knob_ux ? this->focus_ : this->control_at_(x, y);
  }
  if (control != nullptr)
    this->open_overlay_(control, Overlay::HOLD);
}

/// The knob changes this number while the finger stays there
void Remote::hold_time_(TimeField field) {
  if (field == this->time_field_)
    return;
  this->time_field_ = field;
  this->limit_ = 0;
  if (field != TimeField::NONE)
    this->vibrate_(false);
  this->show_timer_(false);  // with another ring
}

void Remote::on_hold_release() {
  if (this->overlay_ == Overlay::COUNTDOWN) {
    this->hold_time_(TimeField::NONE);
    return;
  }
  if (this->overlay_ != Overlay::HOLD)
    return;
  Control *control = this->overlay_control_;
  if (this->turned_ && control->needs_apply()) {
    this->overlay_ = Overlay::OPEN;  // waits for Apply or Back
    return;
  }
  const bool send = this->turned_ && control->type == ControlType::SWITCH;
  const bool on = this->pending_on_;
  this->close_overlay_();
  if (send && control->is_on != on)
    this->switch_(control, on);
}

void Remote::on_swipe(Direction direction) {
  if (this->overlay_ == Overlay::TIME_IS_UP) {
    this->stop_alert_();
    return;
  }
  if (this->dismiss_battery_())
    return;
  if (this->overlay_ != Overlay::NONE && this->overlay_ != Overlay::FLASH) {
    if (direction == Direction::UP && this->overlay_ == Overlay::COUNTDOWN) {
      this->leave_timer_();
    } else if (direction == Direction::UP)
      this->leave_overlay_();  // Back: a value that was not applied is dropped
    if (direction == Direction::DOWN && this->can_leave_for_shade_()) {
      this->close_overlay_();
      if (!this->shade_open_)  // else it was opened from there
        this->open_shade_();
    }
    return;
  }
  if (this->shade_open_) {
    if (direction == Direction::UP)
      this->close_shade_();
    return;
  }
  this->close_overlay_();
  if (direction == Direction::DOWN) {
    this->open_shade_();
    return;
  }
  if (this->page_() == nullptr)
    return;
  if (direction == Direction::LEFT || direction == Direction::RIGHT) {
    const int steps = direction == Direction::LEFT ? 1 : -1;
    if (this->on_home_()) {
      this->limit_ = 0;
      this->change_page_(steps);
    } else {
      this->change_panel_(steps);
    }
  } else if (direction == Direction::UP && !this->on_home_()) {
    this->go_home_();
  }
}

// ---- The screen follows the finger

bool Remote::on_drag_start(Direction direction) {
  const bool horizontal = direction == Direction::LEFT || direction == Direction::RIGHT;
  if (this->overlay_ == Overlay::OPEN || this->overlay_ == Overlay::TURN) {
    const Control &control = *this->overlay_control_;
    if (horizontal && control.type == ControlType::WEATHER) {
      this->drag_ = Drag::DAYS;
    } else if (!horizontal && control.is_select() && !this->config_->knob_ux) {
      this->drag_ = Drag::OPTIONS;  // in Knob UX, up is Back
    }
    if (this->drag_ != Drag::NONE) {
      this->overlay_ = Overlay::OPEN;
      this->drag_moved_ = 0;
      this->drag_glide_.start(0);
      this->screens_.grab_overlay();
      return true;
    }
  }
  const bool leaves = direction == Direction::DOWN && !this->shade_open_ && this->can_leave_for_shade_();
  if (this->overlay_ != Overlay::NONE && this->overlay_ != Overlay::FLASH && !leaves)
    return false;
  this->drag_opens_ = false;
  if (this->shade_open_) {
    if (direction == Direction::DOWN)
      return false;
    this->drag_ = horizontal ? Drag::SHADE_ITEMS : Drag::SHADE;
  } else if (direction == Direction::DOWN) {
    this->close_overlay_();  // also a flash
    this->open_shade_();
    this->drag_ = Drag::SHADE;
    this->drag_opens_ = true;
  } else if (horizontal && this->page_() != nullptr) {
    this->close_overlay_();
    this->drag_ = this->on_home_() ? Drag::PAGES : Drag::PANELS;
  } else {
    return false;
  }
  this->drag_moved_ = 0;
  this->drag_glide_.start(0);
  if (this->drag_ == Drag::SHADE) {
    this->screens_.shade().grab();
  } else if (this->drag_ == Drag::SHADE_ITEMS) {
    this->screens_.shade().grab_items();
  } else {
    this->screens_.grab();
  }
  return true;
}

void Remote::on_drag(int moved) {
  this->drag_moved_ = this->screens_.to_design(moved);
  this->drag_glide_.to(this->drag_moved_);
}

/// For every picture on the way, see Glide
void Remote::show_drag_(float moved) {
  switch (this->drag_) {
    case Drag::NONE:
      break;
    case Drag::PAGES:
      this->screens_.drag_home(*this->config_, this->page_index_, !this->connected_, moved);
      break;
    case Drag::PANELS:
      this->screens_.drag_panel(*this->config_, *this->page_(), this->panel_index_, !this->connected_, moved);
      break;
    case Drag::SHADE:
      if (this->shade_open_)
        this->screens_.shade().drag(moved);
      break;
    case Drag::SHADE_ITEMS:
      if (this->shade_open_)
        this->screens_.shade().drag_items(moved);
      break;
    case Drag::OPTIONS:
    case Drag::DAYS:
      this->screens_.drag_overlay(moved);
      break;
  }
}

void Remote::on_drag_end(float speed) {
  // The next one goes on from where the screen is. Only when it is still on the other side, the finger was too quick.
  if (this->drag_glide_.at() * this->drag_moved_ <= 0) {
    this->drag_glide_.jump(this->drag_moved_);
  } else {
    this->drag_glide_.stop();
  }
  const Drag drag = std::exchange(this->drag_, Drag::NONE);
  const int size = drag == Drag::SHADE         ? style::SHADE_H
                   : drag == Drag::SHADE_ITEMS ? style::OPTION_STEP_H
                   : drag == Drag::OPTIONS     ? style::OPTION_STEP_V
                   : drag == Drag::PAGES || drag == Drag::DAYS ? style::SLIDE_STEP
                                               : style::CANVAS;
  const bool goes = knob_ui::drag_goes(this->drag_moved_, size, speed);
  const int steps = this->drag_moved_ < 0 ? 1 : -1;  // to the left is the next one
  this->limit_ = 0;
  if (drag == Drag::OPTIONS || drag == Drag::DAYS) {
    Control *control = this->overlay_control_;
    if (control == nullptr)
      return;  // something else closed it
    if (!goes || drag == Drag::OPTIONS || !this->change_day_(control, steps))
      this->screens_.release_overlay();
    if (goes && drag == Drag::OPTIONS)
      this->adjust_(control, steps);
    return;
  }
  if (drag == Drag::SHADE || drag == Drag::SHADE_ITEMS) {
    if (!this->shade_open_)
      return;  // something else closed it
    if (drag == Drag::SHADE_ITEMS) {
      if (!goes || !this->change_shade_item_(steps))
        this->screens_.shade().release_items();
    } else if (goes != this->drag_opens_) {
      this->close_shade_();
    } else {
      this->screens_.shade().release();
    }
    return;
  }
  const bool changed = goes && (drag == Drag::PAGES ? this->change_page_(steps) : this->change_panel_(steps));
  if (!changed)
    this->screens_.release();
}

/// Knob UX changes the current control this way, and the number of a date
bool Remote::can_press_swipe() {
  if (!this->config_->knob_ux || this->shade_open_ || !this->connected_)
    return false;
  if (this->overlay_ == Overlay::OPEN)
    return this->overlay_control_->is_date();
  return this->panel_() != nullptr && (this->overlay_ == Overlay::NONE || this->overlay_ == Overlay::FLASH);
}

bool Remote::moves_in_hold() { return this->overlay_ == Overlay::HOLD && this->overlay_control_->is_date(); }

void Remote::on_press_swipe(Direction direction) {
  if (!this->config_->knob_ux || !this->connected_)
    return;
  const int steps = direction == Direction::RIGHT || direction == Direction::DOWN ? 1 : -1;
  if (this->overlay_control_ != nullptr && this->overlay_control_->is_date()) {
    this->change_field_(this->overlay_control_, steps);
    return;
  }
  if (this->panel_() == nullptr || (this->overlay_ != Overlay::NONE && this->overlay_ != Overlay::FLASH))
    return;
  this->close_overlay_();  // a flash
  this->change_focus_(steps);
}

}  // namespace esphome::knob_remote
