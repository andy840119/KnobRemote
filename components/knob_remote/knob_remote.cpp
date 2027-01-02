#include "knob_remote.h"

#include <algorithm>

#include "esphome/components/json/json_util.h"
#include "esphome/core/application.h"
#include "esphome/core/log.h"
#include "esphome/core/version.h"

#if defined(USE_ESP32) && defined(USE_MDNS)
#include <mdns.h>

#include "esphome/components/network/util.h"
#endif

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote";
static constexpr uint32_t ANIMATION_END_MS = 100;  ///< without a new picture
/// Without a question of the page. A tab in the background of a browser asks only once a minute.
static constexpr uint32_t LIBRARY_TIMEOUT_MS = 90000;
static constexpr uint32_t LIBRARY_ANSWER_MS = 250;  ///< the page asks about as often
static constexpr uint32_t MEASURING_ANSWER_MS = 2000;  ///< for a movement without an end
static constexpr uint32_t DEBUG_ANSWER_MS = 1000;  ///< the page asks about as often

/// While the screen is off. The chip sleeps in between, and the network and the pins of the input wake it sooner.
static constexpr uint32_t RESTING_LOOP_MS = 100;

// ---------------- Setup and loop ----------------

void KnobRemote::setup() {
  // KnobRemote reads the touchscreen itself, so LVGL's widgets must not react to it
  for (lv_indev_t *indev = lv_indev_get_next(nullptr); indev != nullptr; indev = lv_indev_get_next(indev))
    lv_indev_enable(indev, false);
  lv_obj_t *screen = this->lvgl_->get_screen_active();
  this->canvas_.setup(this->lvgl_->get_width(), this->lvgl_->get_height());
  this->ui_.setup(screen);
  this->ui_.set_covered(true);
  this->web_.set_on_apply([this](const std::string &json) { return this->remote_.apply_config(json); });
  this->remote_.set_on_config([this](const std::string &json) { this->web_.set_answer(Web::CONFIG, json); });
  if (this->has_vibration_)
    this->remote_.set_on_vibrate([this](bool strong) { this->run_vibration_(strong); });
#ifdef USE_SPEAKER
  if (this->tests_.has_sound())
    this->remote_.set_on_sound([this](int sound, int volume) { this->tests_.play_sound(sound, volume); });
#elif defined(USE_HOST)
  // The simulator only tells what it would play
  this->remote_.set_on_sound([](int sound, int volume) {
    if (sound != NO_SOUND)
      ESP_LOGI(TAG, "Sound: %s %d%%", SOUNDS[sound].id, volume);
  });
#endif
  this->remote_.set_on_screen([this](bool on) { this->standby_.set_screen_on(on); });
  this->remote_.setup(screen);
  this->gallery_.setup(screen);
  // Before it changes the brightness, because a test can have another one
  this->gallery_.set_on_open([this]() {
    this->stop_test_();
    this->remote_.pause();
  });
#ifdef USE_HOST
  // The window of the simulator is square, the real screen is round
  this->canvas_.circle_line(this->canvas_.layer(screen), knob_ui::style::C * 1.45f, knob_ui::style::C * 0.45f,
                            lv_color_hex(0x000000));
#endif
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
  this->tests_.set_vibration(
      this->motor_.get(), [this](bool strong) { this->run_vibration_(strong); }, [this]() { this->save_motor_(); });
  this->tests_.set_on_sending_changed([this]() { this->debug_.forget(); });
  this->tests_.setup();

  this->web_.set_answer(Web::TEST, this->tests_.to_json());
  this->web_.set_on_command(Web::TEST, [this](const std::string &command) { this->on_test_command_(command); });
  this->web_.set_on_read(Web::TEST, [this]() { this->tests_.keep_alive(); });
  this->set_library_answer_();
  this->web_.set_on_read(Web::LIBRARY, [this]() { this->library_asked_ = true; });
  this->web_.set_on_command(Web::LIBRARY, [this](const std::string &command) { this->on_library_command_(command); });
  this->set_debug_answer_();
  this->web_.set_on_command(Web::DEBUG, [this](const std::string &command) {
    const bool was_recording = this->debug_.is_recording();
    if (this->debug_.on_command(command))
      lv_obj_invalidate(this->lvgl_->get_screen_active());  // draws the monitor, or what was below it
    if (!was_recording && this->debug_.is_recording() && this->gallery_.is_active())
      this->gallery_.record_shown();
    this->set_debug_answer_();
  });
  if (this->frame_.picture() != nullptr)
    this->web_.set_screen(this->frame_.picture(), this->frame_.picture_size());
  if (this->use_adc_battery_calculator_) {
    this->battery_preference_ = global_preferences->make_preference<Battery::Seen>(fnv1_hash("knob_remote_battery"));
    if (this->battery_preference_.load(&this->battery_saved_))
      this->remote_.battery()->set_seen(this->battery_saved_);
  }
  this->set_status_();
  this->web_.set_on_command(Web::STATUS, [this](const std::string &command) { this->on_status_command_(command); });
  this->web_.set_on_read(Web::STATUS, [this]() { this->status_asked_ = true; });
  this->set_interval("status", 1000, [this]() {
    this->set_status_();
    this->save_battery_seen_();
    this->use_host_name_();
  });
#ifdef KNOB_REMOTE_LIGHT_SLEEP
  this->setup_light_sleep_();
#endif
  this->standby_.setup(this->lvgl_);
  this->remote_.set_can_turn_off(this->can_deep_sleep_());
  this->loop_interval_ = App.get_loop_interval();
  this->web_.setup();
}

void KnobRemote::dump_config() {
  ESP_LOGCONFIG(TAG, "KnobRemote:");
  this->remote_.dump_config();
  ESP_LOGCONFIG(TAG, "  Knob pulses per step: %d", this->pulses_per_step_);
  if (this->complete_pictures_)
    this->frame_.dump_config();
  this->standby_.dump_config();
}

void KnobRemote::loop() {
  this->web_.loop();
  const uint32_t now = millis();  // after the commands, or a time that they set would be later than now
  this->remote_.loop(now);
  this->backlight_.loop();
  this->standby_.loop(now);
  this->loop_deep_sleep_(now);
  if (this->tests_.is_active())
    this->gestures_.loop(now);
  if (this->tests_.is_active() && this->tests_.is_timed_out(now))
    this->stop_test_();
  if (this->tests_.loop(now))  // also without a test, because a check of the motor goes on
    this->web_.set_answer(Web::TEST, this->tests_.to_json());
  this->answer_library_(now);
  this->answer_debug_(now);
  this->frame_.loop(now);
  this->web_.set_screen(this->frame_.picture(), this->frame_.picture_size());  // two of them take turns
  if (this->frame_.sent() != this->pictures_) {
    this->pictures_ = this->frame_.sent();
    this->picture_at_ = now;
    if (this->debug_.is_redrawing())  // there is always a next picture
      lv_obj_invalidate(this->lvgl_->get_screen_active());
  }
  // ESPHome rests for up to 16 ms between two loops, which would make some pictures of an animation late. 1 ms is short
  // enough, and unlike a loop without a rest it leaves time to other tasks, and the processor is not always busy.
  const bool fast = this->has_finger_ || now - this->picture_at_ <= ANIMATION_END_MS;
  this->set_loop_interval_(this->standby_.is_resting() ? RESTING_LOOP_MS : fast ? 1 : this->loop_interval_);
}

/// Only some pins of a chip can end its deep sleep
bool KnobRemote::can_deep_sleep_() const {
#if defined(USE_ESP32) && defined(USE_SENSOR)
  return this->deep_sleep_ != nullptr && this->deep_sleep_->is_possible();
#elif defined(USE_HOST)
  return true;  // the simulator only shows the screens and the setting
#else
  return false;
#endif
}

void KnobRemote::loop_deep_sleep_(uint32_t now) {
  if (this->status_asked_.exchange(false))
    this->remote_.keep_awake(now);
#if defined(USE_ESP32) && defined(USE_SENSOR)
  if (this->standby_.is_resting() && this->can_deep_sleep_() &&
      (this->remote_.wants_to_turn_off() || this->remote_.wants_deep_sleep(now)))
    this->deep_sleep_->start();
#endif
}

void KnobRemote::set_loop_interval_(uint32_t ms) {
  if (ms != App.get_loop_interval())
    App.set_loop_interval(ms);
}

#ifdef KNOB_REMOTE_LIGHT_SLEEP
/// ESPHome keeps the interrupt of a touchscreen to itself, but the pin has to be watched in another way meanwhile
struct TouchInterrupt : touchscreen::Touchscreen {
  static touchscreen::TouchscreenInterrupt *of(touchscreen::Touchscreen *touchscreen) {
    return &(touchscreen->*&TouchInterrupt::store_);
  }
};

void KnobRemote::setup_light_sleep_() {
  if (this->resting_knob_ == nullptr || this->touch_pin_ < 0)
    return;  // something could not wake the device, so the chip does not sleep
  this->standby_.add_wake_pin(this->resting_knob_->right_pin());
  this->standby_.add_wake_pin(this->resting_knob_->left_pin());
  this->standby_.add_wake_pin(this->touch_pin_);
  this->standby_.set_on_watch([this](bool watching) {
    if (watching) {
      this->resting_knob_->rest();
      return;
    }
    this->resting_knob_->resume();
    const auto pin = static_cast<gpio_num_t>(this->touch_pin_);
    auto *interrupt = TouchInterrupt::of(this->touchscreen_);
    gpio_set_intr_type(pin, GPIO_INTR_NEGEDGE);
    gpio_isr_handler_add(pin, reinterpret_cast<gpio_isr_t>(touchscreen::TouchscreenInterrupt::gpio_intr), interrupt);
    gpio_intr_enable(pin);
    interrupt->touched = true;  // look for the finger that woke the device
  });
  this->standby_.set_on_wake([this]() { this->remote_.wake_up(); });
}
#endif

// ---------------- Status and tests ----------------

void KnobRemote::set_status_() {
  JsonDocument doc;
  doc["connected"] = this->remote_.is_connected();
  doc["vibration"] = this->has_vibration_;
  const Config &config = this->remote_.config();
  // These can also be changed on the device
  doc["brightness"] = config.brightness;
  doc["night_brightness"] = config.night_brightness;
  doc["screen_timeout"] = config.screen_timeout_s;
  doc["battery_timeout"] = config.battery_timeout_s;
  doc["vibration_on"] = config.vibration;
  doc["volume"] = config.volume;
  doc["name"] = App.get_name().c_str();
#ifdef USE_SPEAKER
  doc["speaker"] = this->tests_.has_sound();
#elif defined(USE_HOST)
  doc["speaker"] = true;
#endif
  const Battery *battery = this->remote_.battery();
  doc["has_battery"] = battery != nullptr;  // its level is known
  if (battery != nullptr) {
    doc["battery_state"] = Battery::STATE_KEYS[static_cast<uint8_t>(battery->state())];
    if (battery->state() == Battery::State::BATTERY)
      doc["battery_percent"] = battery->percent();
  }
  doc["can_deep_sleep"] = this->can_deep_sleep_();
  doc["use_adc_battery_calculator"] = this->use_adc_battery_calculator_;  // from its voltage, not from a sensor for the level
  if (this->use_adc_battery_calculator_) {
    if (battery->state() == Battery::State::BATTERY)
      doc["battery_mv"] = std::lround(battery->voltage() * 1000);
    doc["battery_default_empty_mv"] = std::lround(battery->default_range().empty * 1000);
    doc["battery_default_full_mv"] = std::lround(battery->default_range().full * 1000);
    if (const Battery::Seen &seen = battery->seen(); seen.highest_mv != 0) {
      doc["battery_lowest_mv"] = seen.lowest_mv;
      doc["battery_highest_mv"] = seen.highest_mv;
    }
  }
#if defined(USE_ESP32) && defined(USE_WEBSERVER_OTA)
  doc["update"] = true;  // the page can send new firmware to /update
#endif
  char built[Application::BUILD_TIME_STR_SIZE];
  App.get_build_time_string(built);
  doc["built"] = built;
  doc["esphome"] = ESPHOME_VERSION;
  std::string text;
  serializeJson(doc, text);
  this->web_.set_answer(Web::STATUS, text);
}

/// In steps, because the flash wears out. At once, because the device turns off when the battery is empty.
void KnobRemote::save_battery_seen_() {
  static constexpr int STEP_MV = 10;
  if (!this->use_adc_battery_calculator_)
    return;
  const Battery::Seen &seen = this->remote_.battery()->seen();
  if (std::abs(seen.highest_mv - this->battery_saved_.highest_mv) < STEP_MV &&
      std::abs(seen.lowest_mv - this->battery_saved_.lowest_mv) < STEP_MV)
    return;
  this->battery_saved_ = seen;
  this->battery_preference_.save(&this->battery_saved_);
  global_preferences->sync();
}

void KnobRemote::on_status_command_(const std::string &command) {
  if (command == "restart")
    this->set_timeout("restart", 500, []() { App.safe_reboot(); });  // after the answer
  if (command == "battery reset" && this->use_adc_battery_calculator_) {
    this->remote_.battery()->set_seen({});  // for another battery
    this->save_battery_seen_();
    this->set_status_();
  }
  int volume;
  if (command == "shade close") {
    this->remote_.hide_shade();
  } else if (char id[16]; sscanf(command.c_str(), "sound %15s %d", id, &volume) == 2) {
    // Not in the test of the microphones, because they use the same bus
    if (const int sound = find_sound(id); sound != NO_SOUND && !this->tests_.is_active())
      this->remote_.try_sound(sound, std::clamp(volume, 0, 100));
  } else if (command.starts_with("shade ")) {
    this->remote_.show_shade(command.substr(6));
  }
}

/// ESPHome and Home Assistant know the device by the name in the YAML, so that one stays. The one of the settings is a
/// second address in the network.
void KnobRemote::use_host_name_() {
#if defined(USE_ESP32) && defined(USE_MDNS)
  std::string address;
  esp_ip_addr_t ip{};
  for (const auto &candidate : network::get_ip_addresses()) {
    if (!candidate.is_set() || !candidate.is_ip4())
      continue;
    char text[network::IP_ADDRESS_BUFFER_SIZE];
    address = candidate.str_to(text);
    ip = candidate;
    break;
  }
  std::string name = this->remote_.config().host_name;
  if (name == App.get_name().c_str())
    name.clear();
  if (address.empty() || (name == this->host_name_ && address == this->host_address_))
    return;
  if (!this->host_name_.empty())
    mdns_delegate_hostname_remove(this->host_name_.c_str());
  this->host_name_ = name;
  this->host_address_ = address;
  if (name.empty())
    return;
  mdns_ip_addr_t list{};
  list.addr = ip;
  if (mdns_delegate_hostname_add(name.c_str(), &list) != ESP_OK)
    ESP_LOGW(TAG, "The address %s.local could not be added", name.c_str());
#endif
}

/// "start", "stop", or a command for the test that is shown, see Tests::on_command(). While testing, input is only
/// shown, and nothing is sent to Home Assistant.
void KnobRemote::on_test_command_(const std::string &command) {
  if (command == "stop") {
    this->stop_test_();
  } else if (command != "start") {
    this->tests_.on_command(command);
  } else if (!this->tests_.is_active()) {
    if (this->gallery_.is_active())
      this->on_library_command_("{\"active\":false}");
    this->remote_.pause();
    this->gestures_.ignore_until_release();
    this->ui_.set_covered(false);
    this->tests_.start(millis());
    this->web_.set_answer(Web::TEST, this->tests_.to_json());
  }
}

void KnobRemote::stop_test_() {
  if (!this->tests_.is_active())
    return;
  this->tests_.stop();
  this->gestures_.ignore_until_release();
  this->ui_.set_covered(true);
  this->web_.set_answer(Web::TEST, this->tests_.to_json());
  this->remote_.resume();
}

// ---------------- UI library ----------------

/// Not for every picture, because the answer takes time that an animation needs. While the speed is measured, the page
/// waits for the end of the movement.
void KnobRemote::answer_library_(uint32_t now) {
  if (this->library_asked_.exchange(false) || !this->gallery_.is_active())
    this->library_asked_at_ = now;
  if (now - this->library_asked_at_ > LIBRARY_TIMEOUT_MS)
    this->on_library_command_("{\"active\":false}");  // the page is closed
  this->library_changed_ |= this->gallery_.loop(now);
  const uint32_t passed = now - this->library_at_;
  if (this->debug_.is_measuring() && now - this->picture_at_ <= ANIMATION_END_MS && passed < MEASURING_ANSWER_MS)
    return;
  const bool is_moved = this->gallery_.is_active() && this->frame_.sent() != this->library_pictures_;
  if (!this->library_changed_ && !(is_moved && passed >= LIBRARY_ANSWER_MS))
    return;
  this->library_changed_ = false;
  this->library_pictures_ = this->frame_.sent();
  this->library_at_ = now;
  this->set_library_answer_();
}

void KnobRemote::on_library_command_(const std::string &command) {
  const bool was_active = this->gallery_.is_active();
  this->gallery_.on_command(command);
  if (was_active && !this->gallery_.is_active())
    this->remote_.resume();
  this->set_library_answer_();
}

void KnobRemote::set_library_answer_() {
  this->web_.set_answer(Web::LIBRARY, this->gallery_.to_json(this->frame_));
}

// ---------------- Debug menu ----------------

/// Rarely, because the answer takes time that a movement needs
void KnobRemote::answer_debug_(uint32_t now) {
  if (this->debug_.loop(now) || (this->debug_.is_measuring() && now - this->debug_at_ >= DEBUG_ANSWER_MS))
    this->set_debug_answer_();
}

void KnobRemote::set_debug_answer_() {
  this->debug_at_ = millis();
  // First, because the answer says that it is there
  this->web_.set_recording(this->debug_.recorder().data(), this->debug_.recorder().size());
  this->web_.set_answer(Web::DEBUG, this->debug_.to_json());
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

// ---------------- Input ----------------

void KnobRemote::turn(int steps) {
  if (this->gallery_.is_active()) {
    this->gallery_.turned(steps);
    return;
  }
  this->debug_.event("turn", steps > 0 ? "right" : "left", std::abs(steps));
  if (!this->tests_.is_active()) {
    this->remote_.turned(steps);
    return;
  }
  this->tests_.turned(steps);
  this->gestures_.knob_turned();
}

void KnobRemote::update(const touchscreen::TouchPoints_t &points) {
  if (points.empty())
    return;
  const auto &point = points.front();
  // Once more the last point, now that the finger has left. Counted as a new one, it would look like a finger that rests.
  if (point.state & touchscreen::STATE_RELEASING)
    return;
  if (!this->has_finger_)
    this->debug_.event("finger", "down", 1);
  this->has_finger_ = true;
  this->debug_.touched(point.x, point.y, millis());
  if (this->gallery_.is_active()) {
    this->gallery_.touched(point.x, point.y, millis());
    return;
  }
  if (!this->tests_.is_active()) {
    this->remote_.touched(point.x, point.y, millis());
    return;
  }
  this->tests_.touched(point.x, point.y);
  this->gestures_.touch(point.x, point.y, millis());
}

void KnobRemote::release() {
  this->has_finger_ = false;
  this->debug_.event("finger", "up", 0);
  this->debug_.released();
  // All of them, because another one can have started while the finger was on the screen
  this->remote_.released(millis());
  this->gallery_.released(millis());
  this->gestures_.release(millis());
  if (this->tests_.is_active())
    this->tests_.released();
}

}  // namespace esphome::knob_remote
