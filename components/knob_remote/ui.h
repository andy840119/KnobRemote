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

#include "esphome/components/font/font.h"

namespace esphome::knob_remote {

/// A font with the size it was made for
struct Font {
  lv_font_t font{};
  int size{0};

  /// `second` is used for the characters that `first` does not have
  void set(const esphome::font::Font *first, int font_size, const esphome::font::Font *second = nullptr) {
    this->font = *first->get_lv_font();
    if (second != nullptr)
      this->font.fallback = second->get_lv_font();
    this->size = font_size;
  }
};

/// Draws the screens and nothing else. KnobRemote decides what to show.
class Ui {
 public:
  Font text_s;     // 24, with Chinese
  Font number_xl;  // 96, digits only

  void setup(lv_obj_t *screen, int width, int height);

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
  // Building blocks
  int px_(float design) const;  ///< from the design canvas to this screen
  void to_design_(int x, int y, float &design_x, float &design_y) const;
  lv_obj_t *layer_(lv_obj_t *parent);
  /// x and y are the middle of the text. With max_width, long text ends in "...".
  lv_obj_t *label_(lv_obj_t *parent, const Font &font, const char *text, lv_color_t color, float x, float y,
                   int max_width = 0);
  void move_label_(lv_obj_t *label, const Font &font, float x, float y);
  lv_obj_t *circle_(lv_obj_t *parent, float x, float y, float radius, lv_color_t color);
  lv_obj_t *circle_line_(lv_obj_t *parent, float radius, float width, lv_color_t color);
  lv_obj_t *arc_(lv_obj_t *parent, float start, float end, int outer, int width, lv_color_t color);
  void set_angles_(lv_obj_t *arc, float start, float end);

  int size_{360};
  int offset_x_{0}, offset_y_{0};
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
