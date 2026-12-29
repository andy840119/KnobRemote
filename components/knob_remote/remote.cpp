#include "remote.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <utility>

#include "states.h"
#include "storage.h"
#include "style.h"
#include "texts.h"

#include "esphome/components/knob_ui/drag.h"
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
static constexpr int HUE_SOUND = 175;
static constexpr uint32_t WAKE_IGNORE_MS = 400;
static constexpr uint32_t READ_ONLY_MS = 10000;  ///< how often the time since an event is counted
static constexpr uint32_t FORECAST_MS = 30 * 60000;
/// A colour that is almost white would not show another hue
static constexpr float LOWEST_SATURATION = 20;
/// The screen brightness looks like the brightness of a light, but nothing is sent for it
static const SliderProperty SCREEN_BRIGHTNESS{"brightness", "", nullptr, "", "", 1};

// ---------------- Setup and loop ----------------

void Remote::setup(lv_obj_t *screen) {
  this->screens_.setup(screen);
  this->ha_.set_on_state([this](const std::string &entity, const std::string &attribute) {
    this->on_state_(entity, attribute);
  });

  this->brightness_control_.type = ControlType::SLIDER;
  this->brightness_control_.hue = style::HUE_LIGHT;
  this->brightness_control_.property = &SCREEN_BRIGHTNESS;
  this->brightness_control_.show_state = true;
  this->brightness_control_.min = 5;
  // The pointer turns by the same angle as the knob, so that it stays under the finger
  const float travel = knob_ui::look_of(knob_ui::Lines::THIN).arc_sweep - style::POINTER_DEG;
  this->brightness_control_.step = (this->brightness_control_.max - this->brightness_control_.min) /
                                   std::max(1.0f, std::round(travel * this->steps_per_turn_ / 360.0f));
  this->brightness_control_.whole = true;
  this->brightness_control_.unit = "%";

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
  this->loop_countdown_(now);
  this->loop_read_only_(now);

  if (this->ha_.is_connected() != this->connected_) {
    this->connected_ = !this->connected_;
    this->forecasts_.clear();
    this->read_only_at_ = 0;
    if (!this->connected_ && this->overlay_control_ != nullptr && this->overlay_control_ != &this->brightness_control_)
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
  if (this->paused_)
    this->last_input_ = now;  // the screen stays on
  this->loop_night_(now);
  const bool on_battery = this->battery_ != nullptr && this->battery_->state() == Battery::State::BATTERY;
  const uint32_t timeout = (on_battery && this->config_->battery_timeout_s >= 0 ? this->config_->battery_timeout_s
                                                                               : this->config_->screen_timeout_s) *
                           1000;
  if (this->screen_on_ && timeout > 0 && this->overlay_ != Overlay::HOLD && now - this->last_input_ > timeout) {
    this->screen_on_ = false;
    this->backlight_.fade(0);
  }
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
  this->brightness_control_.name = tr(texts::BRIGHTNESS);
  this->close_shade_();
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
    const std::string &name = this->config_->host_name;
    const int hue = this->config_->home_hue;
    this->screens_.show_empty((name.empty() ? std::string(App.get_name().c_str()) : name) + ".local", this->connected_,
                              hue == HUE_NONE ? style::HUE_SYSTEM : hue);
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
  this->overlay_ = Overlay::NONE;
  this->overlay_control_ = nullptr;
  this->screens_.hide_overlay();
  if (control == nullptr)
    return;  // a tool
  if (control == &this->brightness_control_) {
    this->save_brightness_();
    return;
  }
  this->discard_draft_(control);
  this->read_state_(*control);
  this->screens_.refresh();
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
  shade.items = {
      {.text = std::to_string(this->brightness_()) + "%",
       .hue = style::HUE_LIGHT,
       .icon = this->screens_.glyph("brightness-6")},
      {.text = format_time(this->countdown_.left_ms(millis())),
       .hue = style::HUE_SYSTEM,
       .icon = this->screens_.glyph("timer-outline")},
  };
  if (this->on_sound_) {
    shade.items.push_back({.text = tr(this->config_->sound ? texts::ON : texts::OFF),
                           .hue = HUE_SOUND,
                           .icon = this->screens_.glyph("volume-high")});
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
  this->shade_row_ = ROW_BRIGHTNESS;
  this->limit_ = 0;
  this->screens_.open_shade(this->shade_state_());
}

void Remote::close_shade_() {
  this->shade_open_ = false;
  this->screens_.shade().close();
}

/// Returns true when it is another one
bool Remote::change_shade_item_(int steps) {
  const int target = std::clamp(this->shade_row_ + steps, static_cast<int>(ROW_BRIGHTNESS), static_cast<int>(this->on_sound_ ? ROW_SOUND : ROW_COUNTDOWN));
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
  if (this->shade_row_ == ROW_BRIGHTNESS) {
    this->brightness_control_.value = this->brightness_();
    this->open_overlay_(&this->brightness_control_, Overlay::OPEN);
    return;
  }
  if (this->shade_row_ == ROW_SOUND) {
    this->config_->sound = !this->config_->sound;
    this->vibrate_(false);
    this->screens_.refresh_shade(this->shade_state_());
    if (this->config_->sound)
      this->on_sound_();
    this->save_(with_system(this->json_, "sound", this->config_->sound));
    return;
  }
  this->overlay_ = Overlay::COUNTDOWN;
  this->overlay_control_ = nullptr;
  this->limit_ = 0;
  this->screens_.show_countdown(this->countdown_, millis(), true);
}

void Remote::change_brightness_() {
  this->brightness_() = std::lround(this->brightness_control_.value);
  this->backlight_.fade(this->brightness_());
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

void Remote::toggle_countdown_() {
  this->countdown_.toggle(millis());
  this->vibrate_(false);
  this->screens_.show_countdown(this->countdown_, millis(), false);
}

void Remote::play_sound_() {
  if (this->on_sound_ && this->config_->sound)
    this->on_sound_();
}

void Remote::loop_countdown_(uint32_t now) {
  if (this->overlay_ == Overlay::TIME_IS_UP) {
    this->last_input_ = now;  // the screen stays on
    if (now - this->alerted_at_ >= 2 * style::ALERT_FLASH_MS) {
      this->alerted_at_ = now;
      this->vibrate_(true);
      this->play_sound_();
    }
    return;
  }
  if (this->countdown_.state() != Countdown::State::RUNNING)
    return;
  if (this->countdown_.is_over(now)) {
    if (this->paused_)
      return;  // after the test
    this->countdown_.reset();
    this->close_overlay_();
    this->gestures_.ignore_until_release();
    this->wake_();
    this->overlay_ = Overlay::TIME_IS_UP;
    this->alerted_at_ = now;
    this->vibrate_(true);
    this->play_sound_();
    this->screens_.show_time_is_up();
    return;
  }
  const uint32_t seconds = (this->countdown_.left_ms(now) + 999) / 1000;
  if (seconds == this->countdown_shown_)
    return;
  this->countdown_shown_ = seconds;
  if (this->overlay_ == Overlay::COUNTDOWN)
    this->screens_.refresh_countdown(this->countdown_, now);
  if (this->shade_open_)
    this->screens_.refresh_shade(this->shade_state_());
}

void Remote::stop_alert_() {
  this->close_overlay_();
  if (this->shade_open_)
    this->screens_.refresh_shade(this->shade_state_());
}

// ---------------- Input ----------------

/// Returns true when the screen was off: that input only turns it on
bool Remote::wake_() {
  this->last_input_ = millis();
  if (this->screen_on_)
    return false;
  this->screen_on_ = true;
  this->backlight_.fade(this->brightness_());
  return true;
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

  if (this->overlay_ == Overlay::TIME_IS_UP)
    return;
  if (this->overlay_ == Overlay::COUNTDOWN) {
    if (this->countdown_.state() != Countdown::State::SET)
      return;
    const int before = this->countdown_.minutes();
    this->countdown_.change(steps);
    if (this->countdown_.minutes() != before) {
      this->limit_ = 0;
      this->screens_.refresh_countdown(this->countdown_, now);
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
  if (woke)
    this->gestures_.ignore_until_release();
  // The held finger slides onto the number to change. On a panel in Knob UX it press-swipes instead.
  if (this->overlay_ == Overlay::HOLD && (!this->config_->knob_ux || this->on_home_()))
    this->select_field_(x, y);
}

void Remote::on_tap(int x, int y) {
  if (this->overlay_ == Overlay::TIME_IS_UP) {
    this->stop_alert_();
    return;
  }
  if (this->overlay_ == Overlay::COUNTDOWN) {
    this->toggle_countdown_();
    return;
  }
  Control *control = this->overlay_control_;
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
    this->close_overlay_();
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
  if (this->overlay_ == Overlay::COUNTDOWN) {
    if (this->countdown_.state() != Countdown::State::SET) {
      this->countdown_.reset();  // cancel it, and choose the time again
      this->vibrate_(false);
      this->screens_.show_countdown(this->countdown_, millis(), false);
    }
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

void Remote::on_hold_release() {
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
  if (this->overlay_ != Overlay::NONE && this->overlay_ != Overlay::FLASH) {
    if (direction == Direction::UP)
      this->close_overlay_();  // Back: a value that was not applied is dropped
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
    } else {
      return false;
    }
    this->overlay_ = Overlay::OPEN;
    this->drag_moved_ = 0;
    this->drag_glide_.start(0);
    this->screens_.grab_overlay();
    return true;
  }
  if (this->overlay_ != Overlay::NONE && this->overlay_ != Overlay::FLASH)
    return false;
  this->drag_opens_ = false;
  if (this->shade_open_) {
    if (direction == Direction::DOWN)
      return false;
    this->drag_ = horizontal ? Drag::SHADE_ITEMS : Drag::SHADE;
  } else if (direction == Direction::DOWN) {
    this->close_overlay_();  // a flash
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
