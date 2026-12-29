#include "remote.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "storage.h"
#include "style.h"

#include "esphome/components/knob_ui/drag.h"
#include "esphome/core/application.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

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
static constexpr uint32_t WAKE_IGNORE_MS = 400;
/// The screen brightness looks like the brightness of a light, but nothing is sent for it
static const SliderProperty SCREEN_BRIGHTNESS{"brightness", "", nullptr, "", "", 1};

// ---------------- Setup and loop ----------------

void Remote::setup(lv_obj_t *screen) {
  this->screens_.setup(screen);
  this->ha_.set_on_state([this](const std::string &entity, const std::string &attribute) {
    this->on_state_(entity, attribute);
  });

  this->brightness_control_.type = ControlType::SLIDER;
  this->brightness_control_.name = style::TEXT_BRIGHTNESS;
  this->brightness_control_.hue = style::HUE_LIGHT;
  this->brightness_control_.property = &SCREEN_BRIGHTNESS;
  this->brightness_control_.min = 5;
  // The pointer turns by the same angle as the knob, so that it stays under the finger
  const float travel = knob_ui::look_of(knob_ui::Lines::THIN).arc_sweep - style::POINTER_DEG;
  this->brightness_control_.step = (this->brightness_control_.max - this->brightness_control_.min) /
                                   std::max(1.0f, std::round(travel * this->steps_per_turn_ / 360.0f));
  this->brightness_control_.whole = true;
  this->brightness_control_.unit = "%";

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
  this->flush_sliders_();
  this->loop_countdown_(now);

  if (this->ha_.is_connected() != this->connected_) {
    this->connected_ = !this->connected_;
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
  const uint32_t timeout = this->config_->screen_timeout_s * 1000;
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
  this->screens_.show_empty("", this->connected_);
  this->config_ = std::move(config);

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
    this->backlight_.fade(this->config_->brightness);
}

template<typename F> void Remote::each_control_(F &&f) {
  for (auto &page : this->config_->pages) {
    for (auto &panel : page.panels) {
      for (auto &control : panel.controls)
        f(*control);
    }
  }
}

void Remote::subscribe_all_() {
  this->each_control_([this](Control &control) {
    if (control.entity.empty())
      return;
    this->ha_.subscribe(control.entity, "");
    if (control.property != nullptr && control.property->attribute != nullptr)
      this->ha_.subscribe(control.entity, control.property->attribute);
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
  if (control.type != ControlType::SLIDER)
    return;
  if (control.settling && static_cast<int32_t>(millis() - control.settle_until) < 0)
    return;
  control.settling = false;
  const char *attribute = control.property->attribute;
  const std::string *text = this->ha_.get(control.entity, attribute == nullptr ? "" : attribute);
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
    this->screens_.show_empty(App.get_name() + ".local", this->connected_);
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
  const int hue = this->page_() == nullptr ? control->hue : this->config_->resolve_hue(*this->page_(), *control);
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
  if (control->type == ControlType::SLIDER && !control->immediate)
    control->draft = NAN;
}

// ---------------- Actions ----------------

void Remote::adjust_(Control *control, int steps) {
  this->turned_ = true;
  switch (control->type) {
    case ControlType::SLIDER: {
      const float current = control->shown();
      // Unknown value: the first step goes to the minimum
      float value = std::isnan(current) ? control->min : current;
      if (!std::isnan(current)) {
        // Move along the steps, also when the value is between two of them. A value close to a step counts as
        // that step, because it can have been rounded.
        static constexpr float NEAR = 0.15f;
        const float position = (value - control->min) / control->step;
        value = control->min + (steps > 0 ? std::floor(position + NEAR) : std::ceil(position - NEAR)) * control->step +
                steps * control->step;
      }
      value = std::clamp(value, control->min, control->max);
      if (value == current) {
        if (this->at_limit_(steps))
          this->screens_.flash_limit();
        break;
      }
      this->limit_ = 0;
      if (control == &this->brightness_control_) {
        control->value = value;
        this->change_brightness_();
        this->screens_.refresh_overlay();
        break;
      }
      control->draft = value;
      if (control->immediate)
        control->unsent = true;
      this->screens_.refresh_overlay();
      break;
    }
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

void Remote::send_slider_(Control *control) {
  char value[24];
  snprintf(value, sizeof(value), "%g", control->draft);
  knob_remote::Action action;
  action.name = control->property->action;
  if (action.name.find('.') == std::string::npos)
    action.name = entity_domain(control->entity) + "." + action.name;
  action.entity = control->entity;
  action.data.emplace_back(control->property->data_key, value);
  this->ha_.call(action);
  control->value = control->draft;
  control->draft = NAN;
  control->unsent = false;
  control->sent_at = millis();
  control->settle_until = control->sent_at + SETTLE_MS;
  control->settling = true;
}

void Remote::flush_sliders_() {
  const uint32_t now = millis();
  this->each_control_([&](Control &control) {
    if (control.unsent && now - control.sent_at >= SEND_INTERVAL_MS) {
      this->send_slider_(&control);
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
  // The main control: the first one in the list
  const auto &controls = this->panel_()->controls;
  this->focus_ = controls.empty() ? nullptr : controls.front().get();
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
      {.text = std::to_string(this->config_->brightness) + "%",
       .hue = style::HUE_LIGHT,
       .icon = this->screens_.glyph("brightness-6")},
      {.text = format_time(this->countdown_.left_ms(millis())),
       .hue = style::HUE_SYSTEM,
       .icon = this->screens_.glyph("timer-outline")},
  };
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
  const int target = std::clamp(this->shade_row_ + steps, static_cast<int>(ROW_BRIGHTNESS), static_cast<int>(ROW_COUNTDOWN));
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
    this->brightness_control_.value = this->config_->brightness;
    this->open_overlay_(&this->brightness_control_, Overlay::OPEN);
    return;
  }
  this->overlay_ = Overlay::COUNTDOWN;
  this->overlay_control_ = nullptr;
  this->limit_ = 0;
  this->screens_.show_countdown(this->countdown_, millis(), true);
}

void Remote::change_brightness_() {
  this->config_->brightness = std::lround(this->brightness_control_.value);
  this->backlight_.fade(this->config_->brightness);
}

/// The same setting as on the web page. Saved when its screen closes, not for every step.
void Remote::save_brightness_() {
  this->screens_.refresh_shade(this->shade_state_());
  const std::string json = with_brightness(this->json_, this->config_->brightness);
  if (json == this->json_)
    return;
  if (!save_config(json))
    ESP_LOGW(TAG, "The brightness could not be saved");
  this->json_ = json;
  this->on_config_(json);
}

void Remote::toggle_countdown_() {
  this->countdown_.toggle(millis());
  this->vibrate_(false);
  this->screens_.show_countdown(this->countdown_, millis(), false);
}

void Remote::loop_countdown_(uint32_t now) {
  if (this->overlay_ == Overlay::TIME_IS_UP) {
    this->last_input_ = now;  // the screen stays on
    if (now - this->alerted_at_ >= 2 * style::ALERT_FLASH_MS) {
      this->alerted_at_ = now;
      this->vibrate_(true);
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
  this->backlight_.fade(this->config_->brightness);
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
      const bool stays = this->overlay_control_->type == ControlType::SLIDER && !this->overlay_control_->immediate;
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
  if (control->type == ControlType::SLIDER && !control->immediate) {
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
    const bool needs_apply = control->type == ControlType::SLIDER && !control->immediate;
    if (needs_apply) {
      const OverlayPart part = this->config_->knob_ux ? OverlayPart::MIDDLE : this->screens_.overlay_part_at(x, y);
      if (part == OverlayPart::OUTSIDE)
        return;
      if (part == OverlayPart::MIDDLE && !std::isnan(control->draft))
        this->send_slider_(control);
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
  if (this->turned_ && control->type == ControlType::SLIDER && !control->immediate) {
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
  if (this->overlay_ != Overlay::NONE && this->overlay_ != Overlay::FLASH)
    return false;
  const bool horizontal = direction == Direction::LEFT || direction == Direction::RIGHT;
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
                   : drag == Drag::PAGES       ? style::SLIDE_STEP
                                               : style::CANVAS;
  const bool goes = knob_ui::drag_goes(this->drag_moved_, size, speed);
  const int steps = this->drag_moved_ < 0 ? 1 : -1;  // to the left is the next one
  this->limit_ = 0;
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

/// Only Knob UX changes the control this way, and only on a panel without an overlay
bool Remote::can_press_swipe() {
  return this->config_->knob_ux && !this->shade_open_ && this->panel_() != nullptr && this->connected_ &&
         (this->overlay_ == Overlay::NONE || this->overlay_ == Overlay::FLASH);
}

void Remote::on_press_swipe(Direction direction) {
  if (!this->config_->knob_ux || this->panel_() == nullptr || !this->connected_)
    return;
  if (this->overlay_ != Overlay::NONE && this->overlay_ != Overlay::FLASH)
    return;
  this->close_overlay_();  // a flash
  this->change_focus_(direction == Direction::RIGHT || direction == Direction::DOWN ? 1 : -1);
}

}  // namespace esphome::knob_remote
