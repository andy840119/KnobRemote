#include "ui.h"

#include <algorithm>
#include <cmath>

namespace esphome::knob_remote {

using style::C;

// ---------------- Building blocks ----------------

int Ui::px_(float design) const { return std::lround(design * this->size_ / style::CANVAS); }

void Ui::setup(lv_obj_t *screen, int width, int height) {
  this->size_ = std::min(width, height);
  this->offset_x_ = (width - this->size_) / 2;
  this->offset_y_ = (height - this->size_) / 2;
  // KnobRemote reads the touchscreen itself, so LVGL's widgets must not react to it
  for (lv_indev_t *indev = lv_indev_get_next(nullptr); indev != nullptr; indev = lv_indev_get_next(indev))
    lv_indev_enable(indev, false);
  lv_obj_set_style_bg_color(screen, style::bg(), 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
  this->base_ = this->layer_(screen);
#ifdef USE_HOST
  // The window of the simulator is square, the real screen is round
  lv_obj_t *corners = this->circle_line_(this->layer_(screen), C * 1.45f, C * 0.45f, lv_color_hex(0x000000));
  lv_obj_set_scrollable(corners, false);
#endif
}

lv_obj_t *Ui::layer_(lv_obj_t *parent) {
  lv_obj_t *obj = lv_obj_create(parent);
  lv_obj_remove_style_all(obj);
  lv_obj_set_size(obj, this->size_, this->size_);
  lv_obj_center(obj);
  lv_obj_set_scrollable(obj, false);
  return obj;
}

void Ui::move_label_(lv_obj_t *label, const Font &font, float x, float y) {
  // The design gives the visual middle of the text, so work from the baseline, not from the line height
  const float baseline = this->px_(y) + 0.355f * font.size;
  const int top = std::lround(baseline) - (font.font.line_height - font.font.base_line);
  lv_obj_align(label, LV_ALIGN_TOP_MID, this->px_(x - C), top);
}

lv_obj_t *Ui::label_(lv_obj_t *parent, const Font &font, const char *text, lv_color_t color, float x, float y,
                     int max_width) {
  lv_obj_t *label = lv_label_create(parent);
  lv_obj_set_style_text_font(label, &font.font, 0);
  lv_obj_set_style_text_color(label, color, 0);
  lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
  if (max_width > 0) {
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_size(label, this->px_(max_width), font.font.line_height);
  }
  lv_label_set_text(label, text);
  this->move_label_(label, font, x, y);
  return label;
}

lv_obj_t *Ui::circle_(lv_obj_t *parent, float x, float y, float radius, lv_color_t color) {
  lv_obj_t *obj = lv_obj_create(parent);
  lv_obj_remove_style_all(obj);
  const int diameter = this->px_(radius * 2);
  lv_obj_set_size(obj, diameter, diameter);
  lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(obj, color, 0);
  lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
  lv_obj_align(obj, LV_ALIGN_CENTER, this->px_(x - C), this->px_(y - C));
  return obj;
}

lv_obj_t *Ui::circle_line_(lv_obj_t *parent, float radius, float width, lv_color_t color) {
  lv_obj_t *obj = this->circle_(parent, C, C, radius, color);
  lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(obj, this->px_(width), 0);
  lv_obj_set_style_border_color(obj, color, 0);
  lv_obj_set_style_border_opa(obj, LV_OPA_COVER, 0);
  return obj;
}

lv_obj_t *Ui::arc_(lv_obj_t *parent, float start, float end, int outer, int width, lv_color_t color) {
  lv_obj_t *arc = lv_arc_create(parent);
  lv_obj_remove_style_all(arc);
  lv_obj_set_size(arc, this->px_(outer * 2), this->px_(outer * 2));
  lv_obj_center(arc);
  this->set_angles_(arc, start, end);
  for (const lv_part_t part : {LV_PART_MAIN, LV_PART_INDICATOR}) {
    lv_obj_set_style_arc_width(arc, this->px_(width), part);
    lv_obj_set_style_arc_rounded(arc, false, part);
  }
  lv_obj_set_style_arc_color(arc, color, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(arc, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(arc, LV_OPA_TRANSP, LV_PART_INDICATOR);
  return arc;
}

void Ui::set_angles_(lv_obj_t *arc, float start, float end) {
  // LVGL works in whole degrees, and its 0 degrees is on the right
  auto convert = [](float angle) { return (std::lround(angle) + 630) % 360; };
  lv_arc_set_bg_angles(arc, convert(start), convert(end));
}

void Ui::to_design_(int x, int y, float &design_x, float &design_y) const {
  design_x = static_cast<float>(x - this->offset_x_) * style::CANVAS / this->size_;
  design_y = static_cast<float>(y - this->offset_y_) * style::CANVAS / this->size_;
}

// ---------------- Tests ----------------

void Ui::show_tab(Tab tab, const std::string &url) {
  lv_obj_clean(this->base_);
  this->tab_ = tab;
  this->view_ = {};
  View &view = this->view_;

  if (tab == Tab::KNOB) {
    this->circle_line_(this->base_, style::ARC_R, style::ARC_W, style::track());
    view.pointer = this->arc_(this->base_, 0, 1, style::ARC_R, style::POINTER_W, style::text());
  } else if (tab == Tab::MICROPHONE) {
    // One meter on each side. Both fill from the bottom.
    for (const int middle : {270, 90})
      this->arc_(this->base_, middle - style::METER_DEG / 2.0f, middle + style::METER_DEG / 2.0f, style::ARC_R,
                 style::ARC_W, style::track());
    for (lv_obj_t *&meter : view.meters) {
      meter = this->arc_(this->base_, 0, 1, style::ARC_R, style::ARC_W, style::finger());
      lv_obj_set_hidden(meter, true);
    }
  }

  this->label_(this->base_, this->text_s, style::TEXT_TABS[static_cast<uint8_t>(tab)], style::muted(), C, 82);
  this->label_(this->base_, this->text_s, url.c_str(), style::muted(), C, 272, 212);

  if (tab == Tab::KNOB || tab == Tab::MICROPHONE) {
    view.left = this->label_(this->base_, this->text_s, "", style::text(), C - 60, 236);
    view.right = this->label_(this->base_, this->text_s, "", style::text(), C + 60, 236);
  }
  if (tab == Tab::KNOB || tab == Tab::MICROPHONE || tab == Tab::LIGHTS)
    view.number = this->label_(this->base_, this->number_xl, "", style::text(), C, 162);
  if (tab != Tab::KNOB) {
    const char *text = tab == Tab::TOUCH ? style::TEXT_TOUCH : tab == Tab::LIGHTS ? "" : style::TEXT_ON_PAGE;
    view.message = this->label_(this->base_, this->text_s, text, style::text(), C, C);
  }
  if (tab == Tab::TOUCH) {
    view.finger = this->circle_(this->base_, C, C, 20, style::finger());
    lv_obj_set_hidden(view.finger, true);
  }
}

void Ui::set_message(Tab tab, const char *text) {
  if (tab != this->tab_ || this->view_.message == nullptr)
    return;
  lv_label_set_text(this->view_.message, text);
  this->move_label_(this->view_.message, this->text_s, C, C);
}

void Ui::set_number_(int number) {
  lv_label_set_text_fmt(this->view_.number, "%d", number);
  this->move_label_(this->view_.number, this->number_xl, C, 162);
}

void Ui::set_sides_(int left, int right) {
  lv_label_set_text_fmt(this->view_.left, "%s %d", style::TEXT_LEFT, left);
  lv_label_set_text_fmt(this->view_.right, "%s %d", style::TEXT_RIGHT, right);
  this->move_label_(this->view_.left, this->text_s, C - 60, 236);
  this->move_label_(this->view_.right, this->text_s, C + 60, 236);
}

/// The pointer goes around with the knob
void Ui::refresh_knob(const DeviceTest &test) {
  if (this->tab_ != Tab::KNOB)
    return;
  const int steps = test.steps_per_turn();
  const float angle = 360.0f * ((test.position() % steps + steps) % steps) / steps;
  this->set_angles_(this->view_.pointer, angle - style::POINTER_DEG / 2.0f, angle + style::POINTER_DEG / 2.0f);
  this->set_number_(test.position());
  this->set_sides_(test.steps_left(), test.steps_right());
}

/// A dot follows the finger. Only its place is drawn again, so it can follow without delay.
void Ui::refresh_finger(const DeviceTest &test) {
  if (this->tab_ != Tab::TOUCH)
    return;
  lv_obj_t *finger = this->view_.finger;
  lv_obj_set_hidden(finger, !test.touch().down);
  float x, y;
  this->to_design_(test.touch().x, test.touch().y, x, y);
  lv_obj_align(finger, LV_ALIGN_CENTER, this->px_(x - C), this->px_(y - C));
}

/// The number is the louder of the two, in dB
void Ui::refresh_microphones(const Microphones &microphones) {
  if (this->tab_ != Tab::MICROPHONE)
    return;
  const bool running = microphones.state() == Microphones::State::RUNNING;
  lv_obj_set_hidden(this->view_.number, !running);
  lv_obj_set_hidden(this->view_.left, !running);
  lv_obj_set_hidden(this->view_.right, !running);
  this->set_message(Tab::MICROPHONE, running ? ""
                                     : microphones.state() == Microphones::State::FAILED ? style::TEXT_MIC_FAILED
                                                                                         : style::TEXT_MIC_STARTING);
  const float left = microphones.level(0), right = microphones.level(1);
  if (running) {
    this->set_number_(std::lround(std::max(left, right)));
    this->set_sides_(std::lround(left), std::lround(right));
  }
  for (int i = 0; i < 2; i++) {
    const float part = 1.0f - microphones.level(i) / Microphones::SILENCE_DB;
    const float length = running ? part * style::METER_DEG : 0;
    lv_obj_set_hidden(this->view_.meters[i], length < 1);
    const float half = style::METER_DEG / 2.0f;
    if (i == 0) {
      this->set_angles_(this->view_.meters[i], 270 - half, 270 - half + length);
    } else {
      this->set_angles_(this->view_.meters[i], 90 + half - length, 90 + half);
    }
  }
}

/// Shows the first LED at the top and the others clockwise, to compare with the real ring
void Ui::refresh_lights(const Lights &lights) {
  if (this->tab_ != Tab::LIGHTS)
    return;
  const auto &colors = lights.colors();
  std::vector<lv_obj_t *> &circles = this->view_.lights;
  while (circles.size() < colors.size()) {
    const float angle = 6.2831853f * circles.size() / colors.size();
    circles.push_back(this->circle_(this->base_, C + style::LIGHT_R * std::sin(angle),
                                    C - style::LIGHT_R * std::cos(angle), style::LIGHT_SIZE_R, style::track()));
  }
  for (size_t i = 0; i < colors.size(); i++) {
    const Color &color = colors[i];
    const bool on = color.r != 0 || color.g != 0 || color.b != 0;
    lv_obj_set_style_bg_color(circles[i], on ? lv_color_make(color.r, color.g, color.b) : style::track(), 0);
  }
  const bool one = lights.mode() == Lights::Mode::ONE_BY_ONE;
  lv_obj_set_hidden(this->view_.number, !one);
  if (one)
    this->set_number_(lights.current() + 1);
  this->set_message(Tab::LIGHTS, style::TEXT_LIGHTS[static_cast<uint8_t>(lights.mode())]);
}

}  // namespace esphome::knob_remote
