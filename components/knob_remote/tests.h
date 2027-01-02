#pragma once

#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

#include "backlight.h"
#include "battery.h"
#include "battery_calibration.h"
#include "device_test.h"
#include "display_test.h"
#include "frame.h"
#include "gesture.h"
#include "lights.h"
#include "microphones.h"
#include "motor.h"
#include "sd_card.h"
#include "sound.h"
#include "tab.h"
#include "ui.h"

#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/core/helpers.h"

#ifdef USE_LIGHT
#include "esphome/components/light/light_state.h"
#endif
#ifdef USE_SENSOR
#include "esphome/components/sensor/sensor.h"
#endif

namespace esphome::knob_remote {

/// One test for each part of the device. It shows the chosen one on the screen, runs the commands of the web page, and
/// makes the answer for it. The parts that only a test uses belong to this class, the others to KnobRemote.
class Tests final : public GestureListener {
 public:
  Tests(Ui &ui, Frame &frame, Backlight &backlight) : ui_(ui), frame_(frame), backlight_(backlight) {}

  /// The parts to test. The ones that are not set have no test.
  void set_complete_pictures(bool from_bottom) {
    this->complete_pictures_ = true;
    this->from_bottom_ = from_bottom;
  }
  /// Called when the test of the screen changes how pictures are drawn or sent. Measuring is not a part of the tests.
  void set_on_sending_changed(std::function<void()> callback) { this->on_sending_changed_ = std::move(callback); }
  void set_steps_per_turn(int steps) { this->device_.set_steps_per_turn(steps); }
  void set_pin(size_t line, int pin) { this->device_.set_pin(line, pin); }
  void set_has_vibration(bool has_vibration) { this->has_vibration_ = has_vibration; }
  /// `motor` can be nullptr. `save` keeps its settings.
  void set_vibration(Motor *motor, std::function<void(bool strong)> vibrate, std::function<void()> save) {
    this->motor_ = motor;
    this->vibrate_ = std::move(vibrate);
    this->save_motor_ = std::move(save);
  }
  /// Called when the calibration of the battery starts or ends, and when there is another curve
  void set_on_calibration(std::function<void()> callback) { this->on_calibration_ = std::move(callback); }
#ifdef USE_SENSOR
  /// A sensor that measures now and then is asked more often while its test is shown
  template<typename T> void set_battery_voltage(T *sensor, float empty, float full) {
    this->battery_voltage_ = sensor;
    this->battery_.set_default_range({.empty = empty, .full = full});
    if constexpr (std::is_base_of_v<PollingComponent, T>)
      this->measure_battery_ = [sensor]() { sensor->update(); };
    this->has_battery_ = true;
  }
#endif
#ifdef USE_SPEAKER
  /// `amplifier` can be nullptr. Without `use`, the amplifier only stays off.
  bool has_sound() const { return this->has_sound_; }
  /// One of SOUNDS, or NO_SOUND to stop. Also without a test.
  void play_sound(int sound, int volume) {
    if (sound == NO_SOUND) {
      this->sound_->stop(millis());
    } else {
      this->sound_->play(sound, volume, millis());
    }
  }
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
  void set_sd_card(const SdCard::Pins &pins) {
    this->sd_card_.set_pins(pins);
    this->has_sd_card_ = true;
  }
#ifdef USE_LIGHT
  void set_light_ring(light::LightState *light, size_t top) {
    this->lights_.set_light(light);
    this->lights_.set_top(top);
    this->has_lights_ = true;
  }
#endif

  /// Connects the parts, without starting a test
  void setup();
  /// Shows the first test. Until stop(), all input has to come here.
  void start(uint32_t now);
  /// Leaves the screen to the caller
  void stop();
  bool is_active() const { return this->device_.is_active(); }
  /// The page no longer asks for news, or the battery is empty. The calibration takes hours and needs no page.
  bool is_timed_out(uint32_t now) const {
    return !this->is_calibrating() && (this->is_battery_empty_ || this->device_.is_timed_out(now));
  }
  Battery &battery() { return this->battery_; }
  BatteryCalibration &calibration() { return this->calibration_; }
  /// Until it ends, the device shows nothing else
  bool is_calibrating() const { return this->calibration_.is_running(); }
  /// Returns true when there is a new answer for the web page, only while a page is open
  bool loop(uint32_t now);
  /// The answer for the web page
  std::string to_json() const;
  /// The page asked for news. Called from the task of the web server.
  void keep_alive() { this->device_.keep_alive(); }
  /// Runs a command of the web page, see web.h
  void on_command(const std::string &command);

  void turned(int steps);
  void touched(int x, int y);
  void released();

  // GestureListener
  void on_tap(int x, int y) override;
  void on_hold(int x, int y) override;
  void on_hold_release() override;
  void on_swipe(Direction direction) override;
  void on_press_swipe(Direction direction) override;
  bool can_press_swipe() override { return true; }  ///< so that every gesture can be tried

 protected:
  bool has_tab_(Tab tab) const;
  void show_tab_(Tab tab);
  void leave_tab_();
  bool on_show_command_(const std::string &command);
  bool on_display_command_(const std::string &command);
  bool on_lights_command_(const std::string &command);
  bool on_motor_command_(const std::string &command);
  bool on_battery_command_(const std::string &command);
  void loop_calibration_();
  void end_calibration_();
  void on_gesture_(const char *kind, const char *detail, const char *text);
  void reset_display_options_();
  void loop_display_(uint32_t now);
  void show_fps_now_();

  Ui &ui_;
  Frame &frame_;
  Backlight &backlight_;
  Tab tab_{Tab::KNOB};
  DeviceTest device_;
  bool changed_{false};  // since the last answer for the page
  uint32_t answered_at_{0};

  // Screen
  DisplayTest display_;
  bool complete_pictures_{false};
  bool from_bottom_{false};
  bool draw_whole_{false};
  int old_brightness_{100};  // percent, from before the test
  bool show_fps_{true};
  int shown_fps_{-1};
  std::function<void()> on_sending_changed_;
  uint32_t display_answer_at_{0};
  HighFrequencyLoopRequester display_loop_;  // while the test of the screen is shown

  // Vibration
  bool has_vibration_{false};
  Motor *motor_{nullptr};
  std::function<void(bool strong)> vibrate_;
  std::function<void()> save_motor_;

  // Others
#ifdef USE_HOST
  // The simulator shows every screen
  bool has_sound_{true}, has_microphone_{true}, has_lights_{true}, has_battery_{true}, has_sd_card_{true};
#else
  bool has_sound_{false}, has_microphone_{false}, has_lights_{false}, has_battery_{false},
      has_sd_card_{false};
#endif
#ifdef USE_SPEAKER
  std::unique_ptr<Sound> sound_;
#endif
  Microphones microphones_;
  Lights lights_;
  Battery battery_;
  BatteryCalibration calibration_;
  std::function<void()> on_calibration_;
  bool is_battery_empty_{false};  // at the end of the calibration
  SdCard sd_card_;
#ifdef USE_SENSOR
  sensor::Sensor *battery_voltage_{nullptr};
#endif
  std::function<void()> measure_battery_;
  uint32_t battery_measured_at_{0};
};

}  // namespace esphome::knob_remote
