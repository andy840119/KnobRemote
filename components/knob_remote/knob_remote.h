#pragma once

#include <atomic>
#include <cmath>
#include <memory>
#include <string>

#include "backlight.h"
#include "debug.h"
#include "deep_sleep.h"
#include "frame.h"
#include "gallery.h"
#include "gesture.h"
#include "knob_sensor.h"
#include "motor.h"
#include "remote.h"
#include "standby.h"
#include "tests.h"
#include "ui.h"
#include "web.h"

#include "esphome/components/lvgl/lvgl_esphome.h"
#include "esphome/components/touchscreen/touchscreen.h"
#include "esphome/core/automation.h"
#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/core/preferences.h"

#ifdef USE_SENSOR
#include "esphome/components/sensor/sensor.h"
#endif

namespace esphome::knob_remote {

/// Connects the parts of the device: the remote control (remote.h), and instead of it the tests (tests.h) or the preview
/// of the UI library (gallery.h) while the web page asks for them. One of them has the screen, the knob and the touches.
class KnobRemote final : public Component, public touchscreen::TouchListener {
 public:
  void set_lvgl(lvgl::LvglComponent *lvgl) { this->lvgl_ = lvgl; }
#ifdef USE_SENSOR
  void set_knob(sensor::Sensor *knob) { this->knob_ = knob; }
#ifdef KNOB_REMOTE_LIGHT_SLEEP
  /// The one of this component, which can rest while its pins only wake the device
  void set_knob(KnobSensor *knob) {
    this->knob_ = knob;
    this->resting_knob_ = knob;
  }
#endif
  /// Called by the component `adc_battery_calculator`, which calculates the level from the voltage
  template<typename T> void set_battery_voltage(T *sensor, float empty, float full) {
    this->tests_.set_battery_voltage(sensor, empty, full);
    this->remote_.set_battery(&this->tests_.battery());
    this->use_adc_battery_calculator_ = true;
  }
#endif
#ifdef USE_TIME
  void set_time(time::RealTimeClock *time) { this->remote_.set_time(time); }
#endif
  void set_touchscreen(touchscreen::Touchscreen *touchscreen) {
    touchscreen->register_listener(this);
    this->touchscreen_ = touchscreen;
  }
  /// Its interrupt pin, which goes low when it is touched. With it and the pins of the knob, the chip can sleep while
  /// the screen is off.
  void set_touch_pin(int pin) { this->touch_pin_ = pin; }
  /// Send complete pictures. `te_pin` is the refresh signal of the screen, or nullptr.
  void set_complete_pictures(InternalGPIOPin *te_pin, bool from_bottom) {
    this->complete_pictures_ = true;
    this->frame_.set_te_pin(te_pin);
    this->frame_.set_from_bottom(from_bottom);
    this->tests_.set_complete_pictures(from_bottom);
  }
  /// The chip of the screen, which sleeps while the screen is off
  template<typename T> void set_sleeping_screen(T *screen) { this->standby_.set_screen(screen); }
#if defined(USE_ESP32) && defined(USE_SENSOR)
  void set_deep_sleep(DeepSleep *deep_sleep) { this->deep_sleep_ = deep_sleep; }
#endif
  void set_pulses_per_step(int pulses) { this->pulses_per_step_ = pulses; }
  void set_steps_per_turn(int steps) {
    this->tests_.set_steps_per_turn(steps);
    this->gallery_.set_steps_per_turn(steps);
    this->remote_.set_steps_per_turn(steps);
  }
  void set_test_pin(size_t line, int pin) { this->tests_.set_pin(line, pin); }
  /// The vibration chip. Without one, vibrating runs the `on_vibrate` automation.
  void set_motor(MotorBus *bus) { this->motor_ = std::make_unique<Motor>(bus); }
  void set_has_vibration(bool has_vibration) {
    this->has_vibration_ = has_vibration;
    this->tests_.set_has_vibration(has_vibration);
  }
#ifdef USE_SPEAKER
  void set_speaker(speaker::Speaker *speaker, GPIOPin *amplifier, bool use) {
    this->tests_.set_speaker(speaker, amplifier, use);
  }
#endif
#ifdef USE_MICROPHONE
  void set_microphone(microphone::Microphone *microphone) { this->tests_.set_microphone(microphone); }
#endif
  void set_sd_card(const SdCard::Pins &pins) { this->tests_.set_sd_card(pins); }
#ifdef USE_LIGHT
  void set_backlight(light::LightState *light) { this->backlight_.set_light(light); }
  void set_light_ring(light::LightState *light, size_t top) { this->tests_.set_light_ring(light, top); }
#endif
  void set_text_s_font(font::Font *font, int size, font::Font *second = nullptr,
                        font::Font *third = nullptr) {
    this->canvas_.text_s.set(font, size, second, third);
  }
  void set_text_m_font(font::Font *font, int size, font::Font *second = nullptr,
                        font::Font *third = nullptr) {
    this->canvas_.text_m.set(font, size, second, third);
  }
  void set_number_l_font(font::Font *font, int size, font::Font *second = nullptr,
                        font::Font *third = nullptr) {
    this->canvas_.number_l.set(font, size, second, third);
  }
  void set_number_xl_font(font::Font *font, int size, font::Font *second = nullptr,
                        font::Font *third = nullptr) {
    this->canvas_.number_xl.set(font, size, second, third);
  }
  void add_number_font(font::Font *font, int size) { this->canvas_.numbers.emplace_back().set(font, size); }
  void add_icon_font(font::Font *font, int size) {
    auto &icons = this->canvas_.icon_fonts.emplace_back();
    icons.set(font, size);
    icons.icon = true;
  }
  void set_icons(const knob_ui::Icon *icons, size_t count) {
    this->canvas_.icons = icons;
    this->canvas_.icon_count = count;
  }
  void set_web_page(const uint8_t *data, size_t size) { this->web_.set_page(data, size); }
  /// Called with true for the long vibration
  esphome::Trigger<bool> *get_vibrate_trigger() { return &this->vibrate_trigger_; }

  void setup() override;
  void loop() override;
  void dump_config() override;
  // After LVGL, and after the API server that takes the subscriptions
  float get_setup_priority() const override { return setup_priority::LATE; }

  /// Turn the knob from code, for a board without a knob sensor or for testing. Right is positive.
  void turn(int steps);

  // touchscreen::TouchListener
  void update(const touchscreen::TouchPoints_t &points) override;
  void release() override;

 protected:
  void on_test_command_(const std::string &command);
  void stop_test_();
  void set_status_();
  /// Keeps the highest and lowest voltage of the battery when the power is off
  void save_battery_seen_();
  void on_status_command_(const std::string &command);
  void use_host_name_();
  void on_library_command_(const std::string &command);
  void answer_library_(uint32_t now);
  void set_library_answer_();
  void setup_light_sleep_();
  void set_loop_interval_(uint32_t ms);
  bool can_deep_sleep_() const;
  void loop_deep_sleep_(uint32_t now);
  void answer_debug_(uint32_t now);
  void set_debug_answer_();
  void run_vibration_(bool strong);
  void load_motor_();
  void save_motor_();

  lvgl::LvglComponent *lvgl_{nullptr};
#ifdef USE_SENSOR
  sensor::Sensor *knob_{nullptr};
#ifdef KNOB_REMOTE_LIGHT_SLEEP
  KnobSensor *resting_knob_{nullptr};
#endif
#endif
  touchscreen::Touchscreen *touchscreen_{nullptr};
  int touch_pin_{-1};
  int pulses_per_step_{1};
  float knob_position_{NAN};
  bool has_vibration_{false};
  bool use_adc_battery_calculator_{false};
  std::unique_ptr<Motor> motor_;
  ESPPreferenceObject motor_preference_;
  ESPPreferenceObject battery_preference_;
  Battery::Seen battery_saved_;
  esphome::Trigger<bool> vibrate_trigger_;

  Web web_;
  knob_ui::Canvas canvas_;
  Ui ui_{this->canvas_};
  Frame frame_;
  Debug debug_{this->frame_};
  bool complete_pictures_{false};
  Backlight backlight_;
  Standby standby_{this->frame_, this->backlight_};
  Remote remote_{this->canvas_, this->backlight_};
  Tests tests_{this->ui_, this->frame_, this->backlight_};
  GestureRecognizer gestures_{&this->tests_};
  Gallery gallery_{this->canvas_, this->backlight_, this->debug_};
  uint32_t library_pictures_{0}, library_at_{0};  // of the last answer for the page
  bool library_changed_{false};
  std::string host_name_;  // the second address, and where it leads
  std::string host_address_;
  std::atomic<bool> status_asked_{false};   // by the page, in the task of the web server
#if defined(USE_ESP32) && defined(USE_SENSOR)
  DeepSleep *deep_sleep_{nullptr};
#endif
  std::atomic<bool> library_asked_{false};  // by the page, in the task of the web server
  uint32_t library_asked_at_{0};
  bool has_finger_{false};
  uint32_t pictures_{0}, picture_at_{0};  // the last new picture on the screen
  uint32_t loop_interval_{0};             // of ESPHome, from before this one changes it
  uint32_t debug_at_{0};                  // of the last answer for the page
};

template<typename... Ts> class TurnAction final : public esphome::Action<Ts...>, public Parented<KnobRemote> {
 public:
  TEMPLATABLE_VALUE(int, steps)
  void play(const Ts &...x) override { this->parent_->turn(this->steps_.value(x...)); }
};

}  // namespace esphome::knob_remote
