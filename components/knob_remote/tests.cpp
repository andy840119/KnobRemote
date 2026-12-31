#include "tests.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>

#include "texts.h"

#include "esphome/components/json/json_util.h"
#include "esphome/core/application.h"
#include "esphome/core/log.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.tests";
static constexpr const char *BRAKE_KEYS[] = {"off", "normal", "strong", "manual"};  // as Waveform::Brake
static constexpr uint32_t DISPLAY_ANSWER_MS = 100;
#ifdef USE_SPEAKER
static constexpr int TEST_VOLUME = 70;  ///< %, whatever the settings are
#endif

// ---------------- Setup and loop ----------------

void Tests::setup() {
#ifdef USE_SENSOR
  if (this->battery_voltage_ != nullptr) {
    this->battery_voltage_->add_on_state_callback([this](float voltage) {
      this->battery_.set_voltage(voltage);
      this->ui_.refresh_battery(this->battery_);
      this->changed_ = true;
    });
  }
#endif
#ifdef USE_SPEAKER
  if (this->sound_ != nullptr)
    this->sound_->setup();
#endif
  this->microphones_.setup();
}

void Tests::start(uint32_t now) {
  if (!this->is_active()) {
    this->tab_ = Tab::KNOB;
    this->device_.start(now);
    this->show_tab_(Tab::KNOB);
  }
  this->changed_ = true;
}

void Tests::stop() {
  if (!this->is_active())
    return;
  this->leave_tab_();
  this->tab_ = Tab::KNOB;
  this->device_.stop();
}

bool Tests::loop(uint32_t now) {
#ifdef USE_SPEAKER
  if (this->sound_ != nullptr && this->sound_->loop(now)) {
    if (this->sound_->state() == Sound::State::IDLE)
      this->ui_.set_message(Tab::SPEAKER, tr(Text::HARDWARE_TEST_SPEAKER_PLAYED));
    if (this->sound_->state() == Sound::State::FAILED)
      this->ui_.set_message(Tab::SPEAKER, tr(Text::HARDWARE_TEST_SPEAKER_FAILED));
    this->changed_ = true;
  }
#endif
  if (this->motor_recorder_.is_running()) {
    this->changed_ |= this->motor_recorder_.loop(now);
  } else if (this->microphones_.loop(now)) {
    this->ui_.refresh_microphones(this->microphones_);
    this->changed_ = true;
  }
  if (this->sd_card_.loop()) {
    this->ui_.refresh_sd_card(this->sd_card_);
    this->changed_ = true;
  }
  if (this->tab_ == Tab::SCREEN)
    this->loop_display_(now);
  if (this->tab_ == Tab::BATTERY && this->measure_battery_ && now - this->battery_measured_at_ >= 1000) {
    this->battery_measured_at_ = now;
    this->measure_battery_();
  }
  if (this->tab_ == Tab::LIGHTS && this->lights_.loop(now)) {
    this->ui_.refresh_lights(this->lights_);
    this->changed_ = true;
  }
  if (this->motor_ != nullptr && this->motor_->loop(now)) {
    ESP_LOGI(TAG, "Motor check: result %d, %d and %d Hz", static_cast<int>(this->motor_->result()),
             this->motor_->measured(0), this->motor_->measured(1));
    this->save_motor_();
    this->ui_.set_message(Tab::VIBRATION, tr(Text::HARDWARE_TEST_VIBRATION_CHECKED));
    this->changed_ = true;
  }

  if (!this->is_active())
    return false;
  this->changed_ |= this->device_.loop(now);
  if (!this->changed_ || this->device_.is_timed_out(now) || now - this->answered_at_ < 200)
    return false;
  this->changed_ = false;
  this->answered_at_ = now;
  return true;
}

// ---------------- The shown test ----------------

bool Tests::has_tab_(Tab tab) const {
  switch (tab) {
    case Tab::VIBRATION:
      return this->has_vibration_;
    case Tab::SPEAKER:
      return this->has_sound_;
    case Tab::MICROPHONE:
      return this->has_microphone_;
    case Tab::LIGHTS:
      return this->has_lights_;
    case Tab::BATTERY:
      return this->has_battery_;
    case Tab::SD_CARD:
      return this->has_sd_card_;
    default:
      return true;
  }
}

/// The microphones and the LEDs only run while their test is shown
void Tests::leave_tab_() {
  this->motor_recorder_.stop();
  if (this->tab_ == Tab::MICROPHONE)
    this->microphones_.stop();
  if (this->tab_ == Tab::LIGHTS)
    this->lights_.stop();
  if (this->tab_ == Tab::SCREEN) {
    this->reset_display_options_();
    this->backlight_.set(this->old_brightness_);
    this->display_loop_.stop();
  }
}

void Tests::show_tab_(Tab tab) {
  this->leave_tab_();
  this->tab_ = tab;
  this->ui_.show_tab(tab, App.get_name() + ".local");
  if (tab == Tab::KNOB)
    this->ui_.refresh_knob(this->device_);
  if (tab == Tab::TOUCH)
    this->ui_.refresh_finger(this->device_);
  if (tab == Tab::SCREEN) {
    this->display_.start();
    this->reset_display_options_();
    this->display_loop_.start();
    this->shown_fps_ = -1;
    this->old_brightness_ = this->backlight_.get();
    this->ui_.show_pattern(this->display_);
  }
  if (tab == Tab::BATTERY) {
#ifdef USE_HOST
    this->battery_.set_voltage(3.87f);  // the simulator has no battery
#endif
    this->ui_.refresh_battery(this->battery_);
  }
  if (tab == Tab::SD_CARD)
    this->ui_.refresh_sd_card(this->sd_card_);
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
bool Tests::on_show_command_(const std::string &command) {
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

// ---------------- Screen ----------------

void Tests::loop_display_(uint32_t now) {
  if (this->display_.loop(now)) {
    this->ui_.refresh_pattern(this->display_, this->draw_whole_);
    // Not for every picture, because the answer for the web page takes time
    if (now - this->display_answer_at_ >= DISPLAY_ANSWER_MS) {
      this->display_answer_at_ = now;
      this->changed_ = true;
    }
  }
  if (this->frame_.fps() != this->shown_fps_)
    this->show_fps_now_();
}

/// The same number that the debug menu gets
void Tests::show_fps_now_() {
  this->shown_fps_ = this->frame_.fps();
  this->ui_.set_fps(this->show_fps_ && this->complete_pictures_ ? this->shown_fps_ : -1);
}

void Tests::reset_display_options_() {
  this->draw_whole_ = false;
  this->show_fps_ = true;
  this->frame_.set_in_step(true);
  this->frame_.set_from_bottom(this->from_bottom_);
  this->on_sending_changed_();
}

/// "display " and a pattern ("pattern lines"), a speed ("speed fast"), the most pictures per second ("limit 30", 0 for
/// no limit), the brightness in percent ("brightness 40"), or an option: "show_fps 0", or for how pictures are sent
/// "in_step 0", "from_bottom 0", "whole 1". Only while the test of the screen is shown.
bool Tests::on_display_command_(const std::string &command) {
  static const std::string START = "display ";
  if (this->tab_ != Tab::SCREEN || command.compare(0, START.size(), START) != 0)
    return false;
  const size_t space = command.find(' ', START.size());
  if (space == std::string::npos)
    return false;
  const std::string word = command.substr(START.size(), space - START.size()), value = command.substr(space + 1);
  bool known = false;
  if (word == "pattern") {
    for (size_t i = 0; i < DisplayTest::PATTERNS; i++) {
      if (value != DisplayTest::PATTERN_KEYS[i])
        continue;
      known = true;
      this->display_.set_pattern(static_cast<DisplayTest::Pattern>(i));
      this->ui_.show_pattern(this->display_);
    }
  } else if (word == "speed") {
    for (size_t i = 0; i < DisplayTest::SPEEDS; i++) {
      if (value != DisplayTest::SPEED_KEYS[i])
        continue;
      known = true;
      this->display_.set_speed(static_cast<DisplayTest::Speed>(i));
    }
  } else if (word == "limit" || word == "brightness") {
    const int number = std::atoi(value.c_str());
    known = word == "limit" ? number >= 0 && number <= 60 : number >= 1 && number <= 100;
    if (known && word == "limit")
      this->display_.set_limit(number);
    if (known && word == "brightness")
      this->backlight_.set(number);
  } else if (value == "0" || value == "1") {
    known = word == "show_fps" || word == "in_step" || word == "from_bottom" || word == "whole";
    if (word == "in_step")
      this->frame_.set_in_step(value == "1");
    if (word == "from_bottom")
      this->frame_.set_from_bottom(value == "1");
    if (word == "whole")
      this->draw_whole_ = value == "1";
    if (word == "show_fps") {
      this->show_fps_ = value == "1";
      this->show_fps_now_();
    }
  }
  if (known && word != "brightness" && word != "show_fps")
    this->on_sending_changed_();
  return known;
}

// ---------------- Commands of the web page ----------------

void Tests::on_command(const std::string &command) {
  if (!this->is_active())
    return;
  if (command == "reset") {
    this->device_.reset();
    this->ui_.refresh_knob(this->device_);
  } else if (command == "vibrate_short" || command == "vibrate_long") {
    const bool strong = command == "vibrate_long";
    this->vibrate_(strong);
    this->device_.event("vibrate", strong ? "long" : "short");
    this->ui_.set_message(Tab::VIBRATION,
                          tr(strong ? Text::HARDWARE_TEST_VIBRATION_LONG : Text::HARDWARE_TEST_VIBRATION_SHORT));
#ifdef USE_SPEAKER
  } else if (command == "sound" && this->has_sound_ && this->tab_ == Tab::SPEAKER) {
    // Not in the test of the microphones, because they use the same bus
    this->sound_->play(0, TEST_VOLUME, millis());
    this->device_.event("sound");
    this->ui_.set_message(Tab::SPEAKER, tr(Text::HARDWARE_TEST_SPEAKER_PLAYING));
#endif
  } else if (command == "sd_card" && this->tab_ == Tab::SD_CARD) {
    this->sd_card_.start();
    this->ui_.refresh_sd_card(this->sd_card_);
  } else if (!this->on_show_command_(command) && !this->on_display_command_(command) &&
             !this->on_lights_command_(command) && !this->on_motor_command_(command)) {
    return;
  }
  this->changed_ = true;
}

/// "lights red", see Lights::MODE_KEYS. Only while the test of the LEDs is shown.
bool Tests::on_lights_command_(const std::string &command) {
  for (size_t i = 0; i < Lights::MODES; i++) {
    if (this->tab_ != Tab::LIGHTS || command != std::string("lights ") + Lights::MODE_KEYS[i])
      continue;
    this->lights_.set_mode(static_cast<Lights::Mode>(i), millis());
    this->ui_.refresh_lights(this->lights_);
    return true;
  }
  return false;
}

/// {"name": "點一下", "brake": "normal", "steps": [[100, 10], [0, 60]]}: for each step the strength in % and the time in ms
static bool read_waveform(JsonObject item, Waveform &waveform) {
  const std::string name = item["name"] | "", brake = item["brake"] | "";
  size_t kind = 0;
  while (kind < std::size(BRAKE_KEYS) && brake != BRAKE_KEYS[kind])
    kind++;
  JsonArray steps = item["steps"];
  if (kind == std::size(BRAKE_KEYS) || name.size() >= sizeof(waveform.name) || steps.size() > Waveform::MAX_STEPS)
    return false;
  std::copy(name.begin(), name.end(), waveform.name);
  waveform.brake = static_cast<Waveform::Brake>(kind);
  waveform.count = 0;
  for (JsonArray step : steps) {
    const int strength = step[0] | -101, ms = step[1] | 0;
    if (strength < -100 || strength > 100 || ms < 1 || ms > Waveform::MAX_MS)
      return false;
    waveform.steps[waveform.count++] = {static_cast<int8_t>(strength), static_cast<uint16_t>(ms)};
  }
  return waveform.is_valid();
}

/// {"short": 24, "long": 128, "customs": [...]}. Changes nothing when a part of it is wrong.
static bool read_vibrations(JsonObject root, Motor &motor) {
  Motor read(nullptr);
  JsonArray customs = root["customs"];
  if (customs.size() > Waveforms::MAX)
    return false;
  for (JsonObject item : customs) {
    if (!read_waveform(item, read.waveforms.list[read.waveforms.count++]))
      return false;
  }
  const int short_effect = root["short"] | 0, long_effect = root["long"] | 0;
  if (!read.can_play(short_effect) || !read.can_play(long_effect))
    return false;
  motor.waveforms = read.waveforms;
  motor.settings.short_effect = short_effect;
  motor.settings.long_effect = long_effect;
  return true;
}

/// "motor_check", or a word and a value: "motor_type linear", "motor_play 24", "motor_record 24" (plays it and listens),
/// "motor_set " and read_vibrations()
bool Tests::on_motor_command_(const std::string &command) {
  if (this->motor_ == nullptr || this->motor_->is_checking())
    return false;
  if (command == "motor_check") {
    this->motor_->check(millis());
    this->ui_.set_message(Tab::VIBRATION, tr(Text::HARDWARE_TEST_VIBRATION_CHECKING));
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
  if (word == "motor_set") {
    if (!json::parse_json(value, [this](JsonObject root) { return read_vibrations(root, *this->motor_); }))
      return false;
    this->save_motor_();
    return true;
  }
  const int effect = std::atoi(value.c_str());
  if (!this->motor_->can_play(effect))
    return false;
  if (word == "motor_record" && this->has_microphone_ && this->tab_ == Tab::VIBRATION &&
      !this->motor_recorder_.is_running()) {
    this->motor_recorder_.start(this->motor_, effect, millis());
    return true;
  }
  if (word != "motor_play")
    return false;
  this->motor_->play(effect);
  this->ui_.set_message(Tab::VIBRATION, tr(Text::HARDWARE_TEST_VIBRATION_PLAYING));
  return true;
}

// ---------------- Answer for the web page ----------------

std::string Tests::to_json() const {
  if (!this->is_active())
    return "{\"active\":false}";
  return this->device_.to_json([this](JsonObject root) {
    root["active"] = true;
    root["tab"] = TAB_KEYS[static_cast<uint8_t>(this->tab_)];
    JsonArray tabs = root["tabs"].to<JsonArray>();
    for (size_t i = 0; i < TABS; i++) {
      if (this->has_tab_(static_cast<Tab>(i)))
        tabs.add(TAB_KEYS[i]);
    }
    if (this->tab_ == Tab::SCREEN) {
      JsonObject item = root["display"].to<JsonObject>();
      item["pattern"] = DisplayTest::PATTERN_KEYS[static_cast<uint8_t>(this->display_.pattern())];
      item["speed"] = DisplayTest::SPEED_KEYS[static_cast<uint8_t>(this->display_.speed())];
      item["place"] = std::lround(this->display_.place() * 1000);
      item["whole"] = this->draw_whole_;
      item["limit"] = this->display_.limit();
      item["brightness"] = this->backlight_.get();
      item["show_fps"] = this->show_fps_;
      if (this->complete_pictures_) {
        item["in_step"] = this->frame_.is_in_step();
        item["from_bottom"] = this->frame_.is_from_bottom();
      }
    }
    if (this->tab_ == Tab::MICROPHONE) {
      static const char *const STATES[] = {"off", "starting", "running", "failed"};
      JsonObject item = root["microphone"].to<JsonObject>();
      item["state"] = STATES[static_cast<uint8_t>(this->microphones_.state())];
      item["left"] = std::lround(this->microphones_.level(0));
      item["right"] = std::lround(this->microphones_.level(1));
    }
    if (this->tab_ == Tab::BATTERY) {
      const Battery::State state = this->battery_.state();
      JsonObject item = root["battery"].to<JsonObject>();
      item["state"] = Battery::STATE_KEYS[static_cast<uint8_t>(state)];
      if (state != Battery::State::UNKNOWN)
        item["mv"] = std::lround(this->battery_.voltage() * 1000);
      if (state == Battery::State::BATTERY)
        item["percent"] = this->battery_.percent();
    }
    if (this->tab_ == Tab::SD_CARD) {
      const SdCard::State state = this->sd_card_.state();
      JsonObject item = root["sd_card"].to<JsonObject>();
      item["state"] = SdCard::STATE_KEYS[static_cast<uint8_t>(state)];
      if (state == SdCard::State::FAILED)
        item["error"] = SdCard::ERROR_KEYS[static_cast<uint8_t>(this->sd_card_.error())];
      if (this->sd_card_.megabytes() > 0)
        item["mb"] = this->sd_card_.megabytes();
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
    JsonArray customs = item["customs"].to<JsonArray>();
    for (int i = 0; i < motor.waveforms.count; i++) {
      const Waveform &waveform = motor.waveforms.list[i];
      JsonObject custom = customs.add<JsonObject>();
      custom["name"] = std::string(waveform.name);
      custom["brake"] = BRAKE_KEYS[static_cast<uint8_t>(waveform.brake)];
      JsonArray steps = custom["steps"].to<JsonArray>();
      for (int j = 0; j < waveform.count; j++) {
        JsonArray step = steps.add<JsonArray>();
        step.add(waveform.steps[j].strength);
        step.add(waveform.steps[j].ms);
      }
    }
    item["can_push_back"] = motor.can_push_back();
    if (this->has_microphone_ && this->tab_ == Tab::VIBRATION) {
      static const char *const STATES[] = {"idle", "recording", "recording", "done", "failed"};
      JsonObject recording = item["recording"].to<JsonObject>();
      recording["state"] = STATES[static_cast<uint8_t>(this->motor_recorder_.state())];
      if (this->motor_recorder_.state() == MotorRecorder::State::DONE) {
        recording["rate"] = Microphones::CAPTURE_HZ;
        recording["loudness"] = this->motor_recorder_.loudness();
        JsonArray samples = recording["samples"].to<JsonArray>();
        for (int i = 0; i < Microphones::CAPTURE_SAMPLES; i++)
          samples.add(this->motor_recorder_.sample(i));
      }
    }
    JsonArray measured = item["hz"].to<JsonArray>();
    for (int i = 0; i < Motor::GUESSES; i++)
      measured.add(motor.measured(i));
  });
}

// ---------------- Input ----------------

void Tests::turned(int steps) {
  this->device_.turned(steps);
  this->ui_.refresh_knob(this->device_);
  this->display_.turned(static_cast<float>(steps) / this->device_.steps_per_turn());
}

void Tests::touched(int x, int y) {
  this->device_.touched(x, y);
  this->ui_.refresh_finger(this->device_);
}

void Tests::released() {
  this->device_.released();
  this->ui_.refresh_finger(this->device_);
}

static const char *direction_key(Direction direction) {
  static const char *const KEYS[] = {"left", "right", "up", "down"};
  return KEYS[static_cast<uint8_t>(direction)];
}

static constexpr Text SWIPES[] = {Text::HARDWARE_TEST_TOUCH_SWIPE_LEFT, Text::HARDWARE_TEST_TOUCH_SWIPE_RIGHT,
                                  Text::HARDWARE_TEST_TOUCH_SWIPE_UP,
                                  Text::HARDWARE_TEST_TOUCH_SWIPE_DOWN};  // as Direction

void Tests::on_gesture_(const char *kind, const char *detail, const char *text) {
  this->device_.event(kind, detail);
  this->ui_.set_message(Tab::TOUCH, text);
}

void Tests::on_tap(int x, int y) { this->on_gesture_("tap", "", tr(Text::HARDWARE_TEST_TOUCH_TAP)); }

void Tests::on_hold(int x, int y) { this->on_gesture_("hold", "", tr(Text::HARDWARE_TEST_TOUCH_HOLD)); }

void Tests::on_hold_release() { this->on_gesture_("hold_release", "", tr(Text::HARDWARE_TEST_TOUCH_RELEASE)); }

void Tests::on_swipe(Direction direction) {
  this->on_gesture_("swipe", direction_key(direction), tr(SWIPES[static_cast<uint8_t>(direction)]));
}

void Tests::on_press_swipe(Direction direction) {
  this->on_gesture_("press_swipe", direction_key(direction), tr(SWIPES[static_cast<uint8_t>(direction)]));
}

}  // namespace esphome::knob_remote
