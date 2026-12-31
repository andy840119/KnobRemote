#include "remote.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <utility>

#include "sounds.h"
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
using knob_ui::ShadePart;

static const char *const TAG = "knob_remote.remote";

static const char *const EMPTY_CONFIG = "{\"version\":1,\"pages\":[]}";
/// A turn after this long without one is a new turn: the end of a list is signalled again
static constexpr uint32_t TURN_GAP_MS = 500;
/// When the screen can turn off. The web page has the same choices. 0: never
static constexpr uint32_t TIMEOUTS_S[] = {15, 30, 60, 300, 0};
static constexpr uint32_t WAKE_IGNORE_MS = 400;
static constexpr uint32_t ADDED_MS = 1000;  ///< how long the time that was added to a timer is shown
static constexpr uint32_t ALERT_PAUSE_MS = 800;  ///< before the sound is repeated, with the time that the speaker needs
static constexpr uint32_t TRY_VOLUME_MS = 300;  ///< without a turn, until the new volume can be heard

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

  this->brightness_control_.hue = style::HUE_LIGHT;
  this->brightness_control_.min = 5;
  this->volume_control_.hue = look_of(Kind::SOUND).hue;
  // The pointer turns by the same angle as the knob, so that it stays under the finger
  const float travel = knob_ui::look_of(knob_ui::Lines::THIN).arc_sweep - style::POINTER_DEG;
  for (Control *control : {&this->brightness_control_, &this->volume_control_}) {
    control->type = ControlType::SLIDER;
    control->step = (control->max - control->min) / std::max(1.0f, std::round(travel * this->steps_per_turn_ / 360.0f));
    control->unit = "%";
  }
  for (Control *control : {&this->timeout_control_, &this->menu_control_}) {
    control->type = ControlType::TEXT_SELECT;
    control->hue = HUE_NONE;
    control->step = 1;
  }
  this->menu_control_.menu = true;

#if defined(USE_TIME) && defined(USE_TIME_TIMEZONE)
  this->home_zone_ = time::get_global_tz();
  if (this->time_ != nullptr) {
    this->time_->add_on_time_sync_callback([this]() {
      this->home_zone_ = time::get_global_tz();
      this->use_time_zone_();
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

void Remote::loop(uint32_t now) {
  this->gestures_.loop(now);
  this->loop_timers_(now);
  if (this->try_volume_ && now - this->volume_changed_at_ >= TRY_VOLUME_MS) {
    this->try_volume_ = false;
    this->play_sound_();
  }
  if (this->shade_open_ && now - this->shade_shown_at_ >= 1000) {
    this->shade_shown_at_ = now;
    this->screens_.refresh_shade(this->shade_state_());  // the time
  }
  if (this->paused_)
    this->last_input_ = now;  // the screen stays on
  this->loop_night_(now);
  const uint32_t timeout = this->timeout_s_() * 1000;
  if (this->screen_on_ && timeout > 0 && now - this->last_input_ > timeout) {
    this->screen_on_ = false;
    if (this->on_screen_)
      this->on_screen_(false);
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

  if (this->screen_on_)
    this->backlight_.fade(this->brightness_());
}

// ---------------- Full-screen UI of a setting ----------------

void Remote::open_overlay_(Control *control) {
  this->overlay_control_ = control;
  this->overlay_ = Overlay::OPEN;
  this->turned_ = false;
  this->limit_ = 0;
  this->screens_.show_overlay(*control);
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
  if (control == &this->brightness_control_)
    this->save_brightness_();
  if (control == &this->volume_control_)
    this->save_volume_();
  if (control == &this->timeout_control_)
    this->save_timeout_();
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

void Remote::vibrate_(bool strong) {
  if (this->on_vibrate_ && this->config_->vibration)
    this->on_vibrate_(strong);
}

void Remote::adjust_(Control *control, int steps) {
  this->turned_ = true;
  // Move along the steps, also when the value is between two of them. A value close to a step counts as that step,
  // because it can have been rounded.
  static constexpr float NEAR = 0.15f;
  const float position = (control->value - control->min) / control->step;
  const float from = steps > 0 ? std::floor(position + NEAR) : std::ceil(position - NEAR);
  const float value = std::clamp(control->min + (from + steps) * control->step, control->min, control->max);
  if (value == control->value) {
    if (this->at_limit_(steps))
      this->screens_.flash_limit();
    return;
  }
  this->limit_ = 0;
  control->value = value;
  if (control == &this->brightness_control_)
    this->change_brightness_();
  if (control == &this->volume_control_)
    this->change_volume_();
  this->screens_.refresh_overlay();
}

/// True once for each time the knob is turned past an end, not for every step
bool Remote::at_limit_(int steps) {
  const int end = steps > 0 ? 1 : -1;
  if (this->limit_ == end)
    return false;
  this->limit_ = end;
  return true;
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

/// Not while a finger holds a number, and not over the alert
bool Remote::can_leave_for_shade_() const {
  return this->overlay_ == Overlay::OPEN || this->overlay_ == Overlay::ADDRESS ||
         (this->overlay_ == Overlay::COUNTDOWN && this->time_field_ == TimeField::NONE);
}

void Remote::close_shade_() {
  this->shade_open_ = false;
  this->screens_.shade().close();
}

void Remote::show_shade(const std::string &item_id) {
  if (this->overlay_ == Overlay::TIME_IS_UP)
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
      this->open_overlay_(&this->brightness_control_);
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
      this->open_overlay_(&control);
      break;
    }
    case Kind::VIBRATION:
      this->toggle_vibration_();
      break;
    case Kind::SOUND:
      this->volume_control_.value = this->config_->volume;
      this->open_overlay_(&this->volume_control_);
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
  this->from_menu_ = true;
  this->open_overlay_(&this->menu_control_);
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
  const ShadeItem *item = this->first_timer_();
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

void Remote::turned(int steps) {
  const uint32_t now = millis();
  if (this->wake_())
    this->ignore_turns_until_ = now + WAKE_IGNORE_MS;
  if (static_cast<int32_t>(now - this->ignore_turns_until_) < 0)
    return;
  this->gestures_.knob_turned();
  const bool new_turn = now - this->last_turn_ > TURN_GAP_MS;
  this->last_turn_ = now;
  if (new_turn)
    this->limit_ = 0;

  if (this->overlay_ == Overlay::TIME_IS_UP)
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
  if (this->overlay_ == Overlay::OPEN) {
    this->adjust_(this->overlay_control_, steps);
  } else if (this->overlay_ == Overlay::NONE && this->shade_open_) {
    this->change_shade_item_(steps);
  }
}

void Remote::touched(int x, int y, uint32_t now) {
  const bool woke = this->wake_();
  this->gestures_.touch(x, y, now);
  if (woke)
    this->gestures_.ignore_until_release();
  if (this->overlay_ == Overlay::COUNTDOWN && this->time_field_ != TimeField::NONE)
    this->hold_time_(this->screens_.time_field_at(x, y));  // the finger slides to another number
}

void Remote::on_tap(int x, int y) {
  if (this->overlay_ == Overlay::TIME_IS_UP) {
    this->stop_alert_();
    return;
  }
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
      this->menu_row_ = std::lround(control->value);
      this->enter_setting_(this->menu_[this->menu_row_]);
    } else if (part == OverlayPart::BUTTON) {
      this->leave_overlay_();
    }
    return;
  }
  if (this->overlay_ == Overlay::OPEN) {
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
  if (this->screens_.is_on_timer_left(x, y))
    this->enter_timer_(*this->first_timer_());
}

void Remote::on_hold(int x, int y) {
  if (this->overlay_ == Overlay::TIME_IS_UP) {
    this->stop_alert_();
    return;
  }
  if (this->overlay_ == Overlay::COUNTDOWN)
    this->hold_time_(this->screens_.time_field_at(x, y));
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
  if (this->overlay_ == Overlay::COUNTDOWN)
    this->hold_time_(TimeField::NONE);
}

void Remote::on_swipe(Direction direction) {
  if (this->overlay_ == Overlay::TIME_IS_UP) {
    this->stop_alert_();
    return;
  }
  if (this->overlay_ != Overlay::NONE) {
    if (direction == Direction::UP && this->overlay_ == Overlay::COUNTDOWN) {
      this->leave_timer_();
    } else if (direction == Direction::UP) {
      this->leave_overlay_();
    } else if (direction == Direction::DOWN && this->can_leave_for_shade_()) {
      this->close_overlay_();
      if (!this->shade_open_)  // else it was opened from there
        this->open_shade_();
    }
  } else if (this->shade_open_) {
    if (direction == Direction::UP)
      this->close_shade_();
  } else if (direction == Direction::DOWN) {
    this->open_shade_();
  }
}

// ---- The screen follows the finger

bool Remote::on_drag_start(Direction direction) {
  const bool horizontal = direction == Direction::LEFT || direction == Direction::RIGHT;
  // In Knob UX, up is Back
  if (this->overlay_ == Overlay::OPEN && !horizontal && this->overlay_control_->type == ControlType::TEXT_SELECT &&
      !this->config_->knob_ux) {
    this->drag_ = Drag::OPTIONS;
    this->drag_moved_ = 0;
    this->drag_glide_.start(0);
    this->screens_.grab_overlay();
    return true;
  }
  const bool leaves = direction == Direction::DOWN && !this->shade_open_ && this->can_leave_for_shade_();
  if (this->overlay_ != Overlay::NONE && !leaves)
    return false;
  this->drag_opens_ = false;
  if (this->shade_open_) {
    if (direction == Direction::DOWN)
      return false;
    this->drag_ = horizontal ? Drag::SHADE_ITEMS : Drag::SHADE;
  } else if (direction == Direction::DOWN) {
    this->close_overlay_();
    this->open_shade_();
    this->drag_ = Drag::SHADE;
    this->drag_opens_ = true;
  } else {
    return false;
  }
  this->drag_moved_ = 0;
  this->drag_glide_.start(0);
  if (this->drag_ == Drag::SHADE) {
    this->screens_.shade().grab();
  } else {
    this->screens_.shade().grab_items();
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
    case Drag::SHADE:
      if (this->shade_open_)
        this->screens_.shade().drag(moved);
      break;
    case Drag::SHADE_ITEMS:
      if (this->shade_open_)
        this->screens_.shade().drag_items(moved);
      break;
    case Drag::OPTIONS:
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
                                               : style::OPTION_STEP_V;
  const bool goes = knob_ui::drag_goes(this->drag_moved_, size, speed);
  const int steps = this->drag_moved_ < 0 ? 1 : -1;  // to the left is the next one
  this->limit_ = 0;
  if (drag == Drag::OPTIONS) {
    if (this->overlay_control_ == nullptr)
      return;  // something else closed it
    this->screens_.release_overlay();
    if (goes)
      this->adjust_(this->overlay_control_, steps);
    return;
  }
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
}

}  // namespace esphome::knob_remote
