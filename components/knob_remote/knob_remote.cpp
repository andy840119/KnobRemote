#include "knob_remote.h"

#include "esphome/components/json/json_util.h"
#include "esphome/core/application.h"
#include "esphome/core/log.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote";

// ---------------- Setup and loop ----------------

void KnobRemote::setup() {
  this->ui_.setup(this->lvgl_->get_screen_active(), this->lvgl_->get_width(), this->lvgl_->get_height());
  if (this->complete_pictures_)
    this->frame_.setup(this->lvgl_);
#ifdef USE_SENSOR
  if (this->knob_ != nullptr) {
    this->knob_->add_on_state_callback([this](float position) {
      if (std::isnan(this->knob_position_)) {
        this->knob_position_ = 0;  // the sensor counts from zero after a start
      }
      const int steps = static_cast<int>((position - this->knob_position_) / this->pulses_per_step_);
      this->knob_position_ += steps * this->pulses_per_step_;
      if (steps != 0)
        this->turn(steps);
    });
  }
#endif
  this->load_motor_();
#ifdef USE_SPEAKER
  if (this->sound_ != nullptr)
    this->sound_->setup();
#endif
  this->microphones_.setup();

  this->test_.start();
  this->show_tab_(Tab::KNOB);
  this->web_.set_test(this->test_json_());
  this->web_.set_on_test([this](const std::string &command) { this->on_test_command_(command); });
  this->web_.set_on_test_read([this]() { this->test_.keep_alive(); });
  this->web_.setup();
}

void KnobRemote::dump_config() {
  ESP_LOGCONFIG(TAG, "KnobRemote:");
  ESP_LOGCONFIG(TAG, "  Knob pulses per step: %d", this->pulses_per_step_);
  if (this->complete_pictures_)
    this->frame_.dump_config();
}

void KnobRemote::loop() {
  const uint32_t now = millis();
  this->web_.loop();
  this->gestures_.loop(now);
  this->loop_test_(now);
  this->frame_.loop(now);
#ifdef USE_SPEAKER
  if (this->sound_ != nullptr && this->sound_->loop(now)) {
    if (this->sound_->state() == Sound::State::IDLE)
      this->ui_.set_message(Tab::SPEAKER, style::TEXT_PLAYED);
    if (this->sound_->state() == Sound::State::FAILED)
      this->ui_.set_message(Tab::SPEAKER, style::TEXT_PLAY_FAILED);
    this->test_changed_ = true;
  }
#endif
  if (this->microphones_.loop(now)) {
    this->ui_.refresh_microphones(this->microphones_);
    this->test_changed_ = true;
  }
  if (this->tab_ == Tab::LIGHTS && this->lights_.loop(now)) {
    this->ui_.refresh_lights(this->lights_);
    this->test_changed_ = true;
  }
  if (this->motor_ != nullptr && this->motor_->loop(now)) {
    ESP_LOGI(TAG, "Motor check: result %d, %d and %d Hz", static_cast<int>(this->motor_->result()),
             this->motor_->measured(0), this->motor_->measured(1));
    this->save_motor_();
    this->ui_.set_message(Tab::VIBRATION, style::TEXT_MOTOR_CHECKED);
    this->test_changed_ = true;
  }
}

// ---------------- Vibration ----------------

void KnobRemote::run_vibration_(bool strong) {
  if (this->motor_ == nullptr) {
    this->vibrate_trigger_.trigger(strong);
    return;
  }
  const MotorSettings &settings = this->motor_->settings;
  this->motor_->play(strong ? settings.long_effect : settings.short_effect);
}

void KnobRemote::load_motor_() {
  if (this->motor_ == nullptr)
    return;
  this->motor_preference_ = global_preferences->make_preference<MotorSettings>(fnv1_hash("knob_remote_motor"));
  MotorSettings saved;
  if (this->motor_preference_.load(&saved))
    this->motor_->settings = saved;
  this->motor_->apply();
}

void KnobRemote::save_motor_() {
  if (!this->motor_preference_.save(&this->motor_->settings))
    ESP_LOGW(TAG, "The motor settings could not be saved");
}

// ---------------- Test ----------------

static const char *direction_key(Direction direction) {
  static const char *const KEYS[] = {"left", "right", "up", "down"};
  return KEYS[static_cast<uint8_t>(direction)];
}

bool KnobRemote::has_tab_(Tab tab) const {
  switch (tab) {
    case Tab::VIBRATION:
      return this->has_vibration_;
    case Tab::SPEAKER:
      return this->has_sound_;
    case Tab::MICROPHONE:
      return this->has_microphone_;
    case Tab::LIGHTS:
      return this->has_lights_;
    default:
      return true;
  }
}

/// The microphones and the LEDs only run while their test is shown
void KnobRemote::show_tab_(Tab tab) {
  if (this->tab_ == Tab::MICROPHONE)
    this->microphones_.stop();
  if (this->tab_ == Tab::LIGHTS)
    this->lights_.stop();
  this->tab_ = tab;
  this->ui_.show_tab(tab, App.get_name() + ".local");
  if (tab == Tab::KNOB)
    this->ui_.refresh_knob(this->test_);
  if (tab == Tab::TOUCH)
    this->ui_.refresh_finger(this->test_);
  if (tab == Tab::MICROPHONE) {
    this->microphones_.start(millis());
    this->ui_.refresh_microphones(this->microphones_);
  }
  if (tab == Tab::LIGHTS) {
    this->lights_.start();
    this->ui_.refresh_lights(this->lights_);
  }
}

/// "show touch", see TAB_KEYS
bool KnobRemote::on_show_command_(const std::string &command) {
  for (size_t i = 0; i < TABS; i++) {
    const Tab tab = static_cast<Tab>(i);
    if (command != std::string("show ") + TAB_KEYS[i] || !this->has_tab_(tab))
      continue;
    if (tab != this->tab_)
      this->show_tab_(tab);
    return true;
  }
  return false;
}

/// "lights red", see Lights::MODE_KEYS. Only while the test of the LEDs is shown.
bool KnobRemote::on_lights_command_(const std::string &command) {
  for (size_t i = 0; i < Lights::MODES; i++) {
    if (this->tab_ != Tab::LIGHTS || command != std::string("lights ") + Lights::MODE_KEYS[i])
      continue;
    this->lights_.set_mode(static_cast<Lights::Mode>(i), millis());
    this->ui_.refresh_lights(this->lights_);
    return true;
  }
  return false;
}

void KnobRemote::on_test_command_(const std::string &command) {
  if (command == "reset") {
    this->test_.reset();
    this->ui_.refresh_knob(this->test_);
  } else if (command == "vibrate_short" || command == "vibrate_long") {
    const bool strong = command == "vibrate_long";
    this->run_vibration_(strong);
    this->test_.event("vibrate", strong ? "long" : "short");
    this->ui_.set_message(Tab::VIBRATION, style::TEXT_VIBRATION[strong]);
#ifdef USE_SPEAKER
  } else if (command == "sound" && this->has_sound_ && this->tab_ == Tab::SPEAKER) {
    // Not in the test of the microphones, because they use the same bus
    this->sound_->play(millis());
    this->test_.event("sound");
    this->ui_.set_message(Tab::SPEAKER, style::TEXT_PLAYING);
#endif
  } else if (!this->on_show_command_(command) && !this->on_lights_command_(command) &&
             !this->on_motor_command_(command)) {
    return;
  }
  this->test_changed_ = true;
}

/// "motor_check", or a word and a value: "motor_type linear", "motor_play 24", "motor_short 24", "motor_long 14"
bool KnobRemote::on_motor_command_(const std::string &command) {
  if (this->motor_ == nullptr || this->motor_->is_checking())
    return false;
  if (command == "motor_check") {
    this->motor_->check(millis());
    this->ui_.set_message(Tab::VIBRATION, style::TEXT_MOTOR_CHECK);
    return true;
  }
  const size_t space = command.find(' ');
  if (space == std::string::npos)
    return false;
  const std::string word = command.substr(0, space), value = command.substr(space + 1);
  if (word == "motor_type" && (value == "linear" || value == "rotating")) {
    this->motor_->set_linear(value == "linear");
    this->save_motor_();
    return true;
  }
  const int effect = std::atoi(value.c_str());
  if (effect < 1 || effect > Motor::MAX_EFFECT)
    return false;
  if (word == "motor_short") {
    this->motor_->settings.short_effect = effect;
  } else if (word == "motor_long") {
    this->motor_->settings.long_effect = effect;
  } else if (word != "motor_play") {
    return false;
  }
  if (word != "motor_play")
    this->save_motor_();
  this->motor_->play(effect);
  return true;
}

std::string KnobRemote::test_json_() const {
  return this->test_.to_json([this](JsonObject root) {
    root["tab"] = TAB_KEYS[static_cast<uint8_t>(this->tab_)];
    JsonArray tabs = root["tabs"].to<JsonArray>();
    for (size_t i = 0; i < TABS; i++) {
      if (this->has_tab_(static_cast<Tab>(i)))
        tabs.add(TAB_KEYS[i]);
    }
    if (this->tab_ == Tab::MICROPHONE) {
      static const char *const STATES[] = {"off", "starting", "running", "failed"};
      JsonObject item = root["microphone"].to<JsonObject>();
      item["state"] = STATES[static_cast<uint8_t>(this->microphones_.state())];
      item["left"] = std::lround(this->microphones_.level(0));
      item["right"] = std::lround(this->microphones_.level(1));
    }
    if (this->tab_ == Tab::LIGHTS) {
      JsonObject item = root["lights"].to<JsonObject>();
      item["mode"] = Lights::MODE_KEYS[static_cast<uint8_t>(this->lights_.mode())];
      item["count"] = this->lights_.colors().size();
      item["current"] = this->lights_.current() + 1;
    }
#ifdef USE_SPEAKER
    if (this->has_sound_) {
      static const char *const SOUNDS[] = {"idle", "playing", "playing", "playing", "failed"};
      root["sound"] = SOUNDS[static_cast<uint8_t>(this->sound_->state())];
    }
#endif
    if (this->motor_ == nullptr)
      return;
    static const char *const RESULTS[] = {"", "linear", "rotating", "unknown", "no_answer"};
    const Motor &motor = *this->motor_;
    JsonObject item = root["motor"].to<JsonObject>();
    item["ready"] = motor.is_ready();
    item["checking"] = motor.is_checking();
    item["result"] = RESULTS[static_cast<uint8_t>(motor.result())];
    item["type"] = motor.settings.linear ? "linear" : "rotating";
    item["calibrated"] = motor.settings.calibrated;
    item["short"] = motor.settings.short_effect;
    item["long"] = motor.settings.long_effect;
    JsonArray measured = item["hz"].to<JsonArray>();
    for (int i = 0; i < Motor::GUESSES; i++)
      measured.add(motor.measured(i));
  });
}

/// Prepares the answer for the web page, only while a page is open
void KnobRemote::loop_test_(uint32_t now) {
  this->test_changed_ |= this->test_.loop(now);
  if (!this->test_changed_ || this->test_.is_timed_out(now) || now - this->test_shown_at_ < 200)
    return;
  this->test_changed_ = false;
  this->test_shown_at_ = now;
  this->web_.set_test(this->test_json_());
}

// ---------------- Input ----------------

void KnobRemote::turn(int steps) {
  this->test_.turned(steps);
  this->ui_.refresh_knob(this->test_);
  this->gestures_.knob_turned();
}

void KnobRemote::update(const touchscreen::TouchPoints_t &points) {
  if (points.empty())
    return;
  const auto &point = points.front();
  if (point.state == touchscreen::STATE_RELEASING)
    return;
  this->test_.touched(point.x, point.y);
  this->ui_.refresh_finger(this->test_);
  this->fast_loop_.start();
  this->gestures_.touch(point.x, point.y, millis());
}

void KnobRemote::release() {
  this->fast_loop_.stop();
  this->gestures_.release();
  this->test_.released();
  this->ui_.refresh_finger(this->test_);
}

void KnobRemote::on_gesture_(const char *kind, const char *detail, const char *text) {
  this->test_.event(kind, detail);
  this->ui_.set_message(Tab::TOUCH, text);
}

void KnobRemote::on_tap(int x, int y) { this->on_gesture_("tap", "", style::TEXT_TAP); }

void KnobRemote::on_hold(int x, int y) { this->on_gesture_("hold", "", style::TEXT_HOLD); }

void KnobRemote::on_hold_release() { this->on_gesture_("hold_release", "", style::TEXT_HOLD_RELEASE); }

void KnobRemote::on_swipe(Direction direction) {
  this->on_gesture_("swipe", direction_key(direction), style::TEXT_SWIPE[static_cast<uint8_t>(direction)]);
}

void KnobRemote::on_press_swipe(Direction direction) {
  this->on_gesture_("press_swipe", direction_key(direction), style::TEXT_SWIPE[static_cast<uint8_t>(direction)]);
}

}  // namespace esphome::knob_remote
