#pragma once

#include <lvgl.h>

#include <string>

#include "battery.h"
#include "battery_calibration.h"
#include "device_test.h"
#include "display_test.h"
#include "lights.h"
#include "microphones.h"
#include "sd_card.h"
#include "style.h"
#include "tab.h"

#include "esphome/components/knob_ui/container.h"
#include "esphome/components/knob_ui/middle.h"
#include "esphome/components/knob_ui/ring.h"

namespace esphome::knob_remote {

/// Draws the screens of the tests and nothing else, with the parts of the UI library. Tests decides what to show.
class Ui {
 public:
  explicit Ui(knob_ui::Canvas &canvas) : canvas_(canvas), overlay_(canvas) {}

  void setup(lv_obj_t *screen);
  /// Something else covers the tests, so they need no drawing
  void set_covered(bool covered) { lv_obj_set_hidden(this->base_, covered); }

  /// Replaces the screen with the one of a test. `url` is the address of the web page.
  void show_tab(Tab tab, const std::string &url);

  // These change the screen of their own test, and do nothing while another one is shown
  void refresh_knob(const DeviceTest &test);
  void refresh_finger(const DeviceTest &test);
  /// Another pattern, and then its moving part. `whole` draws the complete screen again and not only what changed.
  void show_pattern(const DisplayTest &test);
  void refresh_pattern(const DisplayTest &test, bool whole);
  /// Pictures per second, at the bottom of a moving pattern. Hidden when negative.
  void set_fps(int fps);
  void refresh_microphones(const Microphones &microphones);
  void refresh_lights(const Lights &lights);
  void refresh_battery(const Battery &battery, const BatteryCalibration &calibration);
  void refresh_sd_card(const SdCard &sd_card);
  /// The text in the middle, for touch, vibration and speaker
  void set_message(Tab tab, const char *text);

 protected:
  knob_ui::Canvas &canvas_;
  knob_ui::ContainerOverlay overlay_;
  lv_obj_t *base_{nullptr};

  static void draw_pattern(lv_event_t *event);
  /// Starts an empty screen
  void clear_();
  void show_reading_();

  Tab tab_{Tab::KNOB};
  knob_ui::MiddleReading::Value reading_;  ///< what the text in the middle shows
  /// The parts of the screen that is shown. They belong to the overlay; the ones that it does not have are nullptr.
  struct View {
    knob_ui::MiddleReading *reading{nullptr};
    knob_ui::RingRotation *rotation{nullptr};
    knob_ui::RingProgress *progress{nullptr};
    knob_ui::RingMeters *meters{nullptr};
    knob_ui::RingLights *lights{nullptr};
    lv_obj_t *finger{nullptr}, *bar{nullptr}, *fps{nullptr};
  } view_;
};

}  // namespace esphome::knob_remote
