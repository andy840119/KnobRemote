#pragma once

#include <lvgl.h>

#include <string>
#include <vector>

#include "battery.h"
#include "device_test.h"
#include "display_test.h"
#include "lights.h"
#include "microphones.h"
#include "style.h"
#include "tab.h"

#include "esphome/components/knob_ui/canvas.h"

namespace esphome::knob_remote {

/// Draws the screens of the tests and nothing else. Tests decides what to show.
class Ui {
 public:
  explicit Ui(knob_ui::Canvas &canvas) : canvas_(canvas) {}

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
  void refresh_battery(const Battery &battery);
  /// The text in the middle, for touch, vibration and speaker
  void set_message(Tab tab, const char *text);

 protected:
  knob_ui::Canvas &canvas_;
  lv_obj_t *base_{nullptr};

  static void draw_pattern(lv_event_t *event);
  void set_number_(int number);
  void set_sides_(int left, int right);

  Tab tab_{Tab::KNOB};
  /// The parts of the screen that is shown. The ones that it does not have are nullptr.
  struct View {
    lv_obj_t *message{nullptr}, *number{nullptr}, *left{nullptr}, *right{nullptr};
    lv_obj_t *pointer{nullptr}, *finger{nullptr}, *bar{nullptr}, *fps{nullptr};
    lv_obj_t *meters[2]{};
    std::vector<lv_obj_t *> lights;
  } view_;
};

}  // namespace esphome::knob_remote
