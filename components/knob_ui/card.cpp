#include "card.h"

#include <cmath>

namespace esphome::knob_ui {

using style::C;

// ---------------- Info card ----------------

const Font &ContainerInfoCard::font_(const Item &item) const {
  if (item.kind == Item::Kind::ICON)
    return this->canvas_.icon_font(item.size);
  const bool number = item.kind == Item::Kind::NUMBER;
  const Font &small = number ? this->canvas_.number_l : this->canvas_.text_s;
  const Font &large = number ? this->canvas_.number_xl : this->canvas_.text_m;
  const int size = this->canvas_.px(item.size);
  return std::abs(small.size - size) <= std::abs(large.size - size) ? small : large;
}

ContainerInfoCard::ContainerInfoCard(Canvas &canvas, lv_obj_t *parent, const std::vector<Item> &items)
    : canvas_(canvas) {
  for (const Item &item : items) {
    Labels labels{canvas.label(parent, this->font_(item), "", item.color, item.x, item.y, item.width), nullptr};
    if (item.kind == Item::Kind::NUMBER)
      labels.unit = canvas.label(parent, canvas.text_m, "", style::muted(), item.x, item.y);
    this->items_.push_back(labels);
    this->set(this->items_.size() - 1, item);
  }
}

void ContainerInfoCard::set(size_t index, const Item &item) {
  const Labels &labels = this->items_[index];
  lv_obj_set_style_text_color(labels.text, item.color, 0);
  if (item.kind == Item::Kind::NUMBER) {
    this->canvas_.set_number(labels.text, labels.unit, item.text, item.unit, item.x, item.y,
                             &this->font_(item) == &this->canvas_.number_xl, item.width > 0 ? item.width : 300);
    return;
  }
  lv_label_set_text(labels.text, item.text.c_str());
  this->canvas_.move_label(labels.text, this->font_(item), item.x, item.y);
}

// ---------------- Card ----------------

ContainerCard::ContainerCard(Canvas &canvas, lv_obj_t *parent) {
  lv_obj_t *dim = canvas.circle(parent, C, C, C, style::bg());
  lv_obj_set_style_bg_opa(dim, std::lround((1 - style::CARD_DIM) * 255), 0);
  canvas.circle(parent, C, C, style::CARD_R + style::SEAM_W, style::bg());
  lv_obj_t *card = canvas.circle(parent, C, C, style::CARD_R, style::surface());
  lv_obj_set_style_clip_corner(card, true, 0);  // cards that slide are cut at the round edge
  lv_obj_set_scrollable(card, false);
  this->content_ = canvas.layer(card);
}

bool ContainerCard::is_inside(const Canvas &canvas, int x, int y) {
  float dx, dy;
  canvas.to_design(x, y, dx, dy);
  return std::hypot(dx - C, dy - C) <= style::CARD_R;
}

// ---------------- Slide ----------------

CarouselSlide::CarouselSlide(Canvas &canvas, lv_obj_t *parent)
    : canvas_(canvas), background_(canvas.layer(parent)), cards_(canvas.layer(parent)) {
  lv_obj_add_event_cb(this->background_, draw, LV_EVENT_DRAW_MAIN, this);
}

void CarouselSlide::show(const Build &build, lv_color_t color, int direction) {
  lv_anim_delete(this, step);
  this->remove_old_();
  if (this->card_ == nullptr)
    direction = 0;
  if (direction == 0) {
    lv_obj_clean(this->cards_);
  } else {
    this->old_card_ = this->card_;
    this->x_from_ = this->x_ + direction * style::CANVAS;
    // Back while it still moves: the line turns around where it is
    this->changed_from_ = direction == -this->direction_ ? 1 - this->changed_ : 0;
  }
  this->color_left_ = direction > 0 ? this->color_ : color;
  this->color_right_ = direction < 0 ? this->color_ : color;
  this->color_ = color;
  this->direction_ = direction;
  this->card_ = this->canvas_.layer(this->cards_);
  build(this->card_);
  if (direction != 0) {
    step(this, 0);
    animate(this, step, 0, style::SLIDE_MS, style::SLIDE_MS);
    return;
  }
  this->x_ = 0;
  this->changed_ = 1;
  this->place_();
}

void CarouselSlide::remove_old_() {
  if (this->old_card_ != nullptr)
    lv_obj_delete(this->old_card_);
  this->old_card_ = nullptr;
}

void CarouselSlide::step(void *carousel, int32_t ms) {
  auto *self = static_cast<CarouselSlide *>(carousel);
  self->changed_ = self->changed_from_ +
                   (1 - self->changed_from_) * ease_out(static_cast<float>(ms) / style::SLIDE_BACKGROUND_MS);
  self->x_ = self->x_from_ * (1 - ease_out(static_cast<float>(ms) / style::SLIDE_MS));
  if (ms >= static_cast<int32_t>(style::SLIDE_MS)) {
    self->remove_old_();
    self->direction_ = 0;
    self->color_left_ = self->color_right_ = self->color_;
  }
  self->place_();
}

void CarouselSlide::place_() {
  lv_obj_invalidate(this->background_);
  lv_obj_align(this->card_, LV_ALIGN_CENTER, this->canvas_.px(this->x_), 0);
  if (this->old_card_ != nullptr)
    lv_obj_align(this->old_card_, LV_ALIGN_CENTER, this->canvas_.px(this->x_ - this->direction_ * style::CANVAS), 0);
}

void CarouselSlide::draw(lv_event_t *event) {
  auto *self = static_cast<CarouselSlide *>(lv_event_get_user_data(event));
  lv_layer_t *layer = lv_event_get_layer(event);
  lv_area_t area;
  lv_obj_get_coords(self->background_, &area);
  lv_draw_rect_dsc_t rect;
  lv_draw_rect_dsc_init(&rect);
  rect.bg_color = self->color_left_;
  lv_draw_rect(layer, &rect, &area);
  if (self->direction_ == 0)
    return;
  // The line leaves the screen on one side and comes from the other
  const float distance = style::CANVAS + 2 * style::SLANT, moved = distance * self->changed_;
  const float line = -style::SLANT + (self->direction_ < 0 ? moved : distance - moved);
  self->canvas_.draw_right_of(layer, area, line, static_cast<float>(style::SLANT) / C, (area.y1 + area.y2 + 1) / 2,
                              self->color_right_);
}

}  // namespace esphome::knob_ui
