#pragma once

#include <cmath>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>

#include "battery.h"
#include "device_test.h"
#include "display_test.h"
#include "frame.h"
#include "gesture.h"
#include "lights.h"
#include "microphones.h"
#include "motor.h"
#include "sound.h"
#include "tab.h"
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

/// Connects the parts of the device to tests, which start with the device. The web page has a section for each test,
/// and the device shows the same one. Pages and controls are not part of this yet.
class KnobRemote final : public Component, public touchscreen::TouchListener, public GestureListener {
 public:
  void set_lvgl(lvgl::LvglComponent *lvgl) { this->lvgl_ = lvgl; }
#ifdef USE_SENSOR
  void set_knob(sensor::Sensor *knob) { this->knob_ = knob; }
  /// The supply voltage. A sensor that measures now and then is asked more often while its test is shown.
  template<typename T> void set_battery_voltage(T *sensor) {
    this->battery_voltage_ = sensor;
    if constexpr (std::is_base_of_v<PollingComponent, T>)
      this->measure_battery_ = [sensor]() { sensor->update(); };
    this->has_battery_ = true;
  }
#endif
  void set_touchscreen(touchscreen::Touchscreen *touchscreen) { touchscreen->register_listener(this); }
  /// Send complete pictures. `te_pin` is the refresh signal of the screen, or nullptr.
  void set_complete_pictures(InternalGPIOPin *te_pin, bool from_bottom) {
    this->complete_pictures_ = true;
    this->frame_.set_te_pin(te_pin);
    this->from_bottom_ = from_bottom;
    this->frame_.set_from_bottom(from_bottom);
  }
  void set_pulses_per_step(int pulses) { this->pulses_per_step_ = pulses; }
  void set_steps_per_turn(int steps) { this->test_.set_steps_per_turn(steps); }
  void set_test_pin(size_t line, int pin) { this->test_.set_pin(line, pin); }
  /// The vibration chip. Without one, vibrating runs the `on_vibrate` automation.
  void set_motor(MotorBus *bus) { this->motor_ = std::make_unique<Motor>(bus); }
  void set_has_vibration(bool has_vibration) { this->has_vibration_ = has_vibration; }
#ifdef USE_SPEAKER
  /// `amplifier` can be nullptr. Without `use`, the amplifier only stays off.
  void set_speaker(speaker::Speaker *speaker, GPIOPin *amplifier, bool use) {
    this->sound_ = std::make_unique<Sound>(speaker);
    this->sound_->set_amplifier(amplifier);
    this->has_sound_ = use;
  }
#endif
#ifdef USE_MICROPHONE
  void set_microphone(microphone::Microphone *microphone) {
    this->microphones_.set_microphone(microphone);
    this->has_microphone_ = true;
  }
#endif
#ifdef USE_LIGHT
  void set_backlight(light::LightState *light) { this->backlight_ = light; }
  void set_light_ring(light::LightState *light, size_t top) {
    this->lights_.set_light(light);
    this->lights_.set_top(top);
    this->has_lights_ = true;
  }
#endif
  void set_text_s_font(font::Font *font, int size, font::Font *second = nullptr) {
    this->ui_.text_s.set(font, size, second);
  }
  void set_number_xl_font(font::Font *font, int size, font::Font *second = nullptr) {
    this->ui_.number_xl.set(font, size, second);
  }
  void set_web_page(const uint8_t *data, size_t size) { this->web_.set_page(data, size); }
  /// Called with true for the long vibration
  esphome::Trigger<bool> *get_vibrate_trigger() { return &this->vibrate_trigger_; }

  void setup() override;
  void loop() override;
  void dump_config() override;
  // After LVGL
  float get_setup_priority() const override { return setup_priority::LATE; }

  /// Turn the knob from code, for a board without a knob sensor or for testing. Right is positive.
  void turn(int steps);

  // touchscreen::TouchListener
  void update(const touchscreen::TouchPoints_t &points) override;
  void release() override;

  // GestureListener
  void on_tap(int x, int y) override;
  void on_hold(int x, int y) override;
  void on_hold_release() override;
  void on_swipe(Direction direction) override;
  void on_press_swipe(Direction direction) override;
  bool can_press_swipe() override { return false; }

 protected:
  void run_vibration_(bool strong);
  void load_motor_();
  void save_motor_();

  // Test
  bool has_tab_(Tab tab) const;
  void show_tab_(Tab tab);
  void on_test_command_(const std::string &command);
  void loop_test_(uint32_t now);
  bool on_show_command_(const std::string &command);
  bool on_display_command_(const std::string &command);
  void reset_display_options_();
  void set_brightness_(int percent);
  void loop_display_test_(uint32_t now);
  bool on_lights_command_(const std::string &command);
  bool on_motor_command_(const std::string &command);
  void on_gesture_(const char *kind, const char *detail, const char *text);
  std::string test_json_() const;

  lvgl::LvglComponent *lvgl_{nullptr};
#ifdef USE_SENSOR
  sensor::Sensor *knob_{nullptr};
  sensor::Sensor *battery_voltage_{nullptr};
#endif
  int pulses_per_step_{1};
  bool has_vibration_{false};
  std::unique_ptr<Motor> motor_;
  ESPPreferenceObject motor_preference_;
  esphome::Trigger<bool> vibrate_trigger_;
#ifdef USE_SPEAKER
  std::unique_ptr<Sound> sound_;
#endif
#ifdef USE_HOST
  // The simulator shows every screen
  bool has_sound_{true}, has_microphone_{true}, has_lights_{true}, has_battery_{true};
#else
  bool has_sound_{false}, has_microphone_{false}, has_lights_{false}, has_battery_{false};
#endif
  Microphones microphones_;
  Lights lights_;
  Battery battery_;
  std::function<void()> measure_battery_;
  uint32_t battery_measured_at_{0};
  Tab tab_{Tab::KNOB};

  Web web_;
  Ui ui_;
  Frame frame_;
  bool complete_pictures_{false};
  bool from_bottom_{false};
  DisplayTest display_test_;
  bool draw_whole_{false};
#ifdef USE_LIGHT
  light::LightState *backlight_{nullptr};
#endif
  int brightness_{100}, old_brightness_{100};  // percent
  bool show_fps_{true};
  int fps_{0};
  uint32_t fps_at_{0}, fps_sent_{0};
  HighFrequencyLoopRequester display_loop_;  // while the test of the screen is shown
  GestureRecognizer gestures_{this};
  DeviceTest test_;
  uint32_t test_shown_at_{0};
  HighFrequencyLoopRequester fast_loop_;  // while a finger is on the screen
  bool test_changed_{false};

  float knob_position_{NAN};
};

template<typename... Ts> class TurnAction final : public esphome::Action<Ts...>, public Parented<KnobRemote> {
 public:
  TEMPLATABLE_VALUE(int, steps)
  void play(const Ts &...x) override { this->parent_->turn(this->steps_.value(x...)); }
};

}  // namespace esphome::knob_remote
