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

// ---------------- Test ----------------

void Ui::show_test(const DeviceTest &test, const std::string &url) {
  auto &view = this->test_view_;
  this->circle_line_(this->base_, style::ARC_R, style::ARC_W, style::track());
  view.pointer = this->arc_(this->base_, 0, 1, style::ARC_R, style::POINTER_W, style::text());
  this->label_(this->base_, this->text_s, style::TEXT_TEST, style::muted(), C, 82);
  view.position = this->label_(this->base_, this->number_xl, "", style::text(), C, 162);
  view.left = this->label_(this->base_, this->text_s, "", style::text(), C - 60, 236);
  view.right = this->label_(this->base_, this->text_s, "", style::text(), C + 60, 236);
  this->label_(this->base_, this->text_s, url.c_str(), style::muted(), C, 272, 212);
  view.finger = this->circle_(this->base_, C, C, 20, style::finger());
  this->refresh_test(test);
  this->refresh_test_finger(test);
}

void Ui::refresh_test(const DeviceTest &test) {
  auto &view = this->test_view_;
  const int steps = test.steps_per_turn();
  const float angle = 360.0f * ((test.position() % steps + steps) % steps) / steps;
  this->set_angles_(view.pointer, angle - style::POINTER_DEG / 2.0f, angle + style::POINTER_DEG / 2.0f);
  lv_label_set_text_fmt(view.position, "%d", test.position());
  lv_label_set_text_fmt(view.left, "左 %d", test.steps_left());
  lv_label_set_text_fmt(view.right, "右 %d", test.steps_right());
  this->move_label_(view.position, this->number_xl, C, 162);
  this->move_label_(view.left, this->text_s, C - 60, 236);
  this->move_label_(view.right, this->text_s, C + 60, 236);
}

/// On its own, so that only the place of the finger is drawn again and it can follow without delay
void Ui::refresh_test_finger(const DeviceTest &test) {
  auto &view = this->test_view_;
  lv_obj_set_hidden(view.finger, !test.touch().down);
  float x, y;
  this->to_design_(test.touch().x, test.touch().y, x, y);
  lv_obj_align(view.finger, LV_ALIGN_CENTER, this->px_(x - C), this->px_(y - C));
}

}  // namespace esphome::knob_remote
