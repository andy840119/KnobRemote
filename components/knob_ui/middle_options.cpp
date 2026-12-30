#include "middle_options.h"

#include "drag.h"
#include "pixels.h"

#include <algorithm>
#include <utility>

namespace esphome::knob_ui {

using style::C;

static constexpr int OPTION_WIDTH = 250, OPTION_SIDE_WIDTH = 170;  ///< of the names
static constexpr int OPTION_ICON = 76, OPTION_ICON_Y = 148, OPTION_VALUE_Y = 220, OPTION_SIDE_ICON = 44;
static constexpr int OPTION_VALUE_WIDTH = 176;  ///< with HORIZONTAL, between the lines

MiddleOptions::MiddleOptions(ContainerOverlay &container, std::vector<Option> options)
    : MiddleOptions(container.canvas(), container.middle(), Direction::VERTICAL, std::move(options)) {
  this->radius_ = container.look().middle_r;
  const int size = this->canvas_.px(2 * this->radius_ + 2);
  lv_obj_set_size(this->row_, size, size);  // so that the ring is not drawn again with them
  container.hide_background();
}

MiddleOptions::MiddleOptions(Canvas &canvas, lv_obj_t *parent, Direction direction, std::vector<Option> options)
    : canvas_(canvas),
      direction_(direction),
      background_ms_(direction == Direction::VERTICAL ? style::SLIDE_BACKGROUND_MS : style::SHADE_BACKGROUND_MS),
      options_(std::move(options)) {
  const bool vertical = direction == Direction::VERTICAL;
  this->row_ = canvas.layer(parent);
  if (!vertical) {
    const int top = canvas.px(style::SHADE_ROW), height = canvas.px(style::SHADE_ROW_END) - top;
    lv_obj_set_height(this->row_, height);
    lv_obj_align(this->row_, LV_ALIGN_TOP_MID, 0, top);
  }
  draw_instead(this->row_, draw, this, !vertical);
  for (Slot &slot : this->slots_) {
    slot.icon = canvas.icon(parent, OPTION_ICON, "", style::text(), C, OPTION_ICON_Y);
    slot.text = canvas.label(parent, canvas.text_m, "", style::text(), C, C, vertical ? OPTION_WIDTH : OPTION_VALUE_WIDTH);
    slot.side = vertical ? canvas.label(parent, canvas.text_s, "", style::muted(), C, C, OPTION_SIDE_WIDTH)
                         : canvas.icon(parent, OPTION_SIDE_ICON, "", style::muted(), C, C);
  }
  this->set(0);
}

MiddleOptions::~MiddleOptions() { this->stop(); }

void MiddleOptions::stop() { lv_anim_delete(this, step); }

void MiddleOptions::set(int current) {
  this->stop();
  this->current_ = current;
  this->back_ = this->front_ = current;
  this->place_();
}

void MiddleOptions::move_to(int current) {
  this->current_ = current;
  this->back_from_ = this->back_;
  this->front_from_ = this->front_;
  const uint32_t duration = std::max(this->background_ms_, style::SLIDE_MS);
  animate(this, step, 0, duration, duration);
}

void MiddleOptions::grab() {
  this->stop();
  this->grab_ = this->front_;
  this->lag_ = this->back_ - this->front_;
}

void MiddleOptions::drag(float moved) {
  const int step = this->direction_ == Direction::VERTICAL ? style::OPTION_STEP_V : style::OPTION_STEP_H;
  const int count = this->options_.size();
  this->front_ = drag_position(this->grab_, -moved / step, this->current_, count);
  this->back_ = std::clamp<float>(this->front_ + this->lag_, -1, count);
  this->place_();
}

void MiddleOptions::set_text(int index, const std::string &text) {
  if (this->options_[index].text == text)
    return;
  this->options_[index].text = text;
  this->slots_[index % 3].index = -1;
  this->placed_ = NAN;
  this->place_();
}

void MiddleOptions::step(void *options, int32_t ms) {
  auto *self = static_cast<MiddleOptions *>(options);
  auto towards = [&](float from, uint32_t duration) {
    return from + (self->current_ - from) * ease_out(static_cast<float>(ms) / duration);
  };
  self->back_ = towards(self->back_from_, self->background_ms_);
  self->front_ = towards(self->front_from_, style::SLIDE_MS);
  self->place_();
}

void MiddleOptions::place_() {
  if (this->front_ != this->placed_)
    this->place_front_();
  this->placed_ = this->front_;
  // They cover a lot
  if (this->back_ != this->drawn_)
    lv_obj_invalidate(this->row_);
  this->drawn_ = this->back_;
}

void MiddleOptions::place_front_() {
  const bool vertical = this->direction_ == Direction::VERTICAL;
  for (Slot &slot : this->slots_) {
    for (lv_obj_t *obj : {slot.icon, slot.text, slot.side})
      lv_obj_set_hidden(obj, true);
  }
  const int count = this->options_.size();
  for (int i = std::max(0, static_cast<int>(std::floor(this->front_ - 1.5f)) + 1); i < count && i < this->front_ + 1.5f;
       i++) {
    Slot &slot = this->slots_[i % 3];
    const Option &option = this->options_[i];
    if (slot.index != i) {
      slot.index = i;
      lv_label_set_text(slot.text, option.text.c_str());
      lv_label_set_text(slot.side, vertical ? option.text.c_str() : option.icon.c_str());
      lv_label_set_text(slot.icon, option.icon.c_str());
      lv_obj_set_style_text_color(slot.icon, Palette(option.hue).line, 0);
    }
    const float away = i - this->front_;
    const bool here = std::fabs(away) < 0.5f;
    lv_obj_set_hidden(slot.icon, !here || vertical);
    lv_obj_set_hidden(slot.text, !here);
    lv_obj_set_hidden(slot.side, here);
    if (vertical) {
      const float y = C + away * style::OPTION_STEP_V;
      this->canvas_.move_label(slot.text, this->canvas_.text_m, C, y);
      this->canvas_.move_label(slot.side, this->canvas_.text_s, C, y);
    } else {
      const float x = C + away * style::OPTION_STEP_H;
      this->canvas_.move_label(slot.icon, this->canvas_.icon_font(OPTION_ICON), x, OPTION_ICON_Y);
      this->canvas_.move_label(slot.text, this->canvas_.text_m, x, OPTION_VALUE_Y);
      this->canvas_.move_label(slot.side, this->canvas_.icon_font(OPTION_SIDE_ICON), x, C);
    }
  }
}

void MiddleOptions::draw(lv_event_t *event) {
  static_cast<MiddleOptions *>(lv_event_get_user_data(event))->draw_(lv_event_get_layer(event));
}

/// Each colour goes from its line to the next one, up to the background after the last one
void MiddleOptions::draw_(lv_layer_t *layer) const {
  const bool vertical = this->direction_ == Direction::VERTICAL;
  const float(&lines)[4] = vertical ? style::OPTION_LINES_V : style::OPTION_LINES_H;
  const int before = std::floor(this->back_), count = this->options_.size();
  auto rest = [&](int index, int current) { return lines[std::clamp(index - current + 1, 0, 3)]; };
  // The lines of VERTICAL are nearly flat, but they are also crossed from left to right
  Bands bands{.colors = {style::bg()},
              .lean = vertical ? 1 / style::OPTION_LEAN_V : style::OPTION_LEAN_H,
              .radius = static_cast<float>(this->radius_)};
  for (int i = std::max(before - 1, 0); i <= std::min(before + 2, count); i++) {
    const float at = rest(i, before) + (rest(i, before + 1) - rest(i, before)) * (this->back_ - before);
    lv_color_t color = style::bg();
    if (i < count) {
      const float near = std::max(0.0f, 1 - std::fabs(i - this->back_));
      const int hue = this->options_[i].hue;
      color = Palette::option(hue, style::OPTION_LOW + (style::OPTION_CURRENT - style::OPTION_LOW) * near);
    }
    bands.lines.push_back(vertical ? C + (at - C) / style::OPTION_LEAN_V : at);
    bands.colors.push_back(color);
  }
  lv_area_t screen;
  lv_obj_get_coords(lv_obj_get_parent(this->row_), &screen);
  draw_bands(layer, screen, bands);
}

}  // namespace esphome::knob_ui
