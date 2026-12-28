#include "shade.h"

#include <cmath>

namespace esphome::knob_ui {

using style::C;

void ContainerShade::setup(lv_obj_t *screen) {
  this->root_ = this->canvas_.layer(screen);
  lv_obj_set_hidden(this->root_, true);
}

void ContainerShade::clear_() {
  lv_anim_delete(this, slide_step);
  this->open_ = false;
  this->offset_ = -style::SHADE_H;
  this->options_ = nullptr;
  this->pages_ = nullptr;
  this->battery_ = nullptr;
  if (this->root_ == nullptr)
    return;
  lv_obj_clean(this->root_);
  lv_obj_set_hidden(this->root_, true);
}

lv_obj_t *ContainerShade::block_(int top, int end, lv_color_t color) {
  lv_obj_t *obj = this->canvas_.circle(this->body_, C, (top + end) / 2.0f, C, color);
  lv_obj_set_style_radius(obj, 0, 0);
  lv_obj_set_height(obj, this->canvas_.px(end) - this->canvas_.px(top));
  return obj;
}

void ContainerShade::open(const std::vector<MiddleOptions::Option> &options, int current) {
  const float offset = this->offset_;  // it can still be on its way out
  this->clear_();
  this->open_ = true;
  this->dim_ = this->canvas_.circle(this->root_, C, C, C, style::bg());
  lv_obj_set_style_radius(this->dim_, 0, 0);  // the screen is round itself
  lv_obj_set_style_bg_opa(this->dim_, std::lround((1 - style::SHADE_DIM) * 255), 0);
  this->body_ = this->canvas_.layer(this->root_);
  this->block_(0, style::SHADE_H, style::bg());
  this->top_ = this->block_(0, style::SHADE_TOP, Palette(options[current].hue).inactive);
  this->time_ = this->canvas_.label(this->body_, this->canvas_.text_m, "", style::text(), C, style::SHADE_TIME_Y);
  this->battery_ = std::make_unique<IndicatorBattery>(this->canvas_, this->body_);
  this->options_ = std::make_unique<MiddleOptions>(this->canvas_, this->body_, MiddleOptions::Direction::HORIZONTAL, options);
  this->options_->set(current);
  this->pages_ = std::make_unique<RingPage>(this->canvas_, this->body_, RingPage::Size::MEDIUM, RingPage::Side::TOP);
  this->pages_->set(options.size(), current);
  this->set_battery(nullptr);
  lv_obj_set_hidden(this->root_, false);
  this->set_offset_(offset);
  this->release();
}

void ContainerShade::release() {
  animate(this, slide_step, std::lround(this->offset_ * 10), 0, style::SHADE_OPEN_MS, ease_out_path);
}

void ContainerShade::grab() {
  lv_anim_delete(this, slide_step);
  this->grab_ = this->offset_;
}

void ContainerShade::drag(float moved) {
  this->set_offset_(std::fmin(std::fmax(this->grab_ + moved, -style::SHADE_H), 0));
}

void ContainerShade::set_time(const std::string &time) {
  lv_label_set_text(this->time_, time.c_str());
  this->place_top_();
}

void ContainerShade::set_battery(const IndicatorBattery::Value *battery) {
  this->has_battery_ = battery != nullptr;
  this->battery_->set_shown(this->has_battery_);
  if (this->has_battery_)
    this->battery_->set(*battery);
  this->place_top_();
}

/// The time and the battery are centred together
void ContainerShade::place_top_() {
  const float time = this->canvas_.text_width(lv_label_get_text(this->time_), this->canvas_.text_m);
  const float gap = this->has_battery_ && time > 0 ? style::INDICATOR_GAP : 0;
  const float left = C - (time + gap + (this->has_battery_ ? this->battery_->width() : 0)) / 2;
  this->canvas_.move_label(this->time_, this->canvas_.text_m, left + time / 2, style::SHADE_TIME_Y);
  this->battery_->place(left + time + gap, style::SHADE_TIME_Y);
}

void ContainerShade::move_to(int current) {
  this->options_->move_to(current);
  this->pages_->set(this->options_->options().size(), current);
  lv_obj_set_style_bg_color(this->top_, Palette(this->options_->options()[current].hue).inactive, 0);
}

void ContainerShade::set_offset_(float offset) {
  this->offset_ = offset;
  lv_obj_align(this->body_, LV_ALIGN_CENTER, 0, this->canvas_.px(offset));
}

void ContainerShade::slide_step(void *shade, int32_t tenths) {
  static_cast<ContainerShade *>(shade)->set_offset_(tenths / 10.0f);
}

void ContainerShade::close() {
  if (!this->open_)
    return;
  this->open_ = false;
  lv_obj_set_hidden(this->dim_, true);  // the screen below is bright again at once
  animate(this, slide_step, std::lround(this->offset_ * 10), -style::SHADE_H * 10, style::SHADE_CLOSE_MS, ease_out_path,
          [](lv_anim_t *anim) { static_cast<ContainerShade *>(anim->var)->clear_(); });
}

ShadePart ContainerShade::part_at(int x, int y) const {
  float dx, dy;
  this->canvas_.to_design(x, y, dx, dy);
  if (dy >= style::SHADE_H)
    return ShadePart::OUTSIDE;
  const float at = dx - (C - dy) * style::OPTION_LEAN_H;
  if (dy < style::SHADE_ROW || (at >= style::OPTION_LINES_H[1] && at <= style::OPTION_LINES_H[2]))
    return ShadePart::CURRENT;
  return at < style::OPTION_LINES_H[1] ? ShadePart::PREVIOUS : ShadePart::NEXT;
}

}  // namespace esphome::knob_ui
