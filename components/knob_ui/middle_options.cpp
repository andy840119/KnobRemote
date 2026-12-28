#include "middle_options.h"

#include "drag.h"

#include <algorithm>
#include <utility>

namespace esphome::knob_ui {

using style::C;

static constexpr int OPTION_WIDTH = 250, OPTION_SIDE_WIDTH = 170;  ///< of the names
static constexpr int OPTION_ICON = 76, OPTION_ICON_Y = 148, OPTION_VALUE_Y = 220, OPTION_SIDE_ICON = 44;

MiddleOptions::MiddleOptions(ContainerOverlay &container, std::vector<Option> options)
    : MiddleOptions(container.canvas(), container.middle(), Direction::VERTICAL, std::move(options)) {
  // The middle is round: a black ring over the edge of the colours, which is much faster than cutting them
  const int inner = container.look().middle_r;
  lv_obj_t *edge = this->canvas_.circle_line(container.middle(), C + 2, C + 2 - inner, style::bg());
  lv_obj_move_to_index(edge, lv_obj_get_index(this->row_) + 1);
}

MiddleOptions::MiddleOptions(Canvas &canvas, lv_obj_t *parent, Direction direction, std::vector<Option> options)
    : canvas_(canvas), direction_(direction), options_(std::move(options)) {
  const bool vertical = direction == Direction::VERTICAL;
  this->row_ = canvas.layer(parent);
  if (!vertical) {
    const int top = canvas.px(style::SHADE_ROW), height = canvas.px(style::SHADE_ROW_END) - top;
    lv_obj_set_height(this->row_, height);
    lv_obj_align(this->row_, LV_ALIGN_TOP_MID, 0, top);
  }
  lv_obj_add_event_cb(this->row_, draw, LV_EVENT_DRAW_MAIN, this);
  for (Slot &slot : this->slots_) {
    slot.icon = canvas.icon(parent, OPTION_ICON, "", style::text(), C, OPTION_ICON_Y);
    slot.text = canvas.label(parent, canvas.text_m, "", style::text(), C, C, vertical ? OPTION_WIDTH : 0);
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
  animate(this, step, 0, style::SLIDE_BACKGROUND_MS, style::SLIDE_BACKGROUND_MS);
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
  self->back_ = towards(self->back_from_, style::SLIDE_BACKGROUND_MS);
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
      lv_obj_set_style_text_color(slot.icon, Palette(option.hue).active, 0);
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
  auto *self = static_cast<MiddleOptions *>(lv_event_get_user_data(event));
  lv_area_t area;
  lv_obj_get_coords(self->row_, &area);
  self->draw_(lv_event_get_layer(event), area);
}

/// Each colour covers everything from its line on, up to the background after the last one
void MiddleOptions::draw_(lv_layer_t *layer, const lv_area_t &area) const {
  const bool vertical = this->direction_ == Direction::VERTICAL;
  const float(&lines)[4] = vertical ? style::OPTION_LINES_V : style::OPTION_LINES_H;
  const int before = std::floor(this->back_), count = this->options_.size();
  lv_area_t screen;
  lv_obj_get_coords(lv_obj_get_parent(this->row_), &screen);
  auto rest = [&](int index, int current) { return lines[std::clamp(index - current + 1, 0, 3)]; };
  for (int i = std::max(before - 1, 0); i <= std::min(before + 2, count); i++) {
    const float at = rest(i, before) + (rest(i, before + 1) - rest(i, before)) * (this->back_ - before);
    lv_color_t color = style::bg();
    if (i < count) {
      const float near = std::max(0.0f, 1 - std::fabs(i - this->back_));
      const int hue = this->options_[i].hue;
      color = style::tint(hue < 0 ? style::muted() : Palette(hue).active,
                          style::OPTION_LOW + (style::OPTION_CURRENT - style::OPTION_LOW) * near);
    }
    if (vertical) {
      this->canvas_.draw_below(layer, area, at, style::OPTION_LEAN_V, color);
    } else {
      this->canvas_.draw_right_of(layer, area, at, style::OPTION_LEAN_H, (screen.y1 + screen.y2 + 1) / 2, color);
    }
  }
}

}  // namespace esphome::knob_ui
