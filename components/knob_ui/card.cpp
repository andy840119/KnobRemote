#include "card.h"

#include <algorithm>
#include <cmath>

#include "drag.h"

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
  const Font &font = this->font_(item);
  int lines = 1;
  if (item.kind == Item::Kind::TEXT && item.width > 0 && item.height > 0) {
    // Only as high as it needs to be, so that it stays in the middle
    const int line = font.font.line_height;
    lv_point_t needed;
    lv_text_get_size(&needed, item.text.c_str(), &font.font, 0, 0, this->canvas_.px(item.width), LV_TEXT_FLAG_NONE);
    lines = std::max(1, std::min<int>(needed.y, this->canvas_.px(item.height)) / line);
    lv_obj_set_height(labels.text, lines * line);
  }
  lv_label_set_text(labels.text, item.text.c_str());
  this->canvas_.move_label(labels.text, font, item.x, item.y);
  if (lines > 1)
    lv_obj_set_y(labels.text, lv_obj_get_y_aligned(labels.text) - (lines - 1) * font.font.line_height / 2);
}

// ---------------- Card ----------------

ContainerCard::ContainerCard(Canvas &canvas, lv_obj_t *parent, lv_color_t color) {
  lv_obj_t *dim = canvas.circle(parent, C, C, C, style::bg());
  lv_obj_set_style_radius(dim, 0, 0);
  lv_obj_set_style_bg_opa(dim, std::lround((1 - style::CARD_DIM) * 255), 0);
  canvas.circle(parent, C, C, style::CARD_R + style::SEAM_W, style::bg());
  canvas.circle(parent, C, C, style::CARD_R, color);
  this->backdrop_ = std::make_unique<Backdrop>(canvas, parent);
  lv_obj_t *card = canvas.layer(parent);
  lv_obj_set_size(card, canvas.px(2 * style::CARD_R), canvas.px(2 * style::CARD_R));
  this->content_ = canvas.layer(card);
}

bool ContainerCard::is_inside(const Canvas &canvas, int x, int y) {
  float dx, dy;
  canvas.to_design(x, y, dx, dy);
  return std::hypot(dx - C, dy - C) <= style::CARD_R;
}

// ---------------- Slide ----------------

CarouselSlide::CarouselSlide(Canvas &canvas, lv_obj_t *parent, Kind kind)
    : canvas_(canvas),
      kind_(kind),
      step_(kind == Kind::PANEL ? style::CANVAS : style::SLIDE_STEP),
      background_(canvas.layer(parent)),
      cards_(canvas.layer(parent)) {
  draw_instead(this->background_, draw, this, kind != Kind::CARD);
}

lv_obj_t *CarouselSlide::make_card_(const Build &build) {
  lv_obj_t *card = this->canvas_.layer(this->cards_);
  build(card);
  if (this->kind_ != Kind::CARD)
    return card;
  // The card is round, but LVGL only cuts to rectangles without much work. So each part gets one that is as wide as the
  // card is at its height.
  lv_obj_update_layout(card);
  lv_area_t screen, part;
  lv_obj_get_coords(card, &screen);
  const float middle = (screen.y1 + screen.y2) / 2.0f;
  const int radius = this->canvas_.px(style::CARD_R);
  for (uint32_t left = lv_obj_get_child_count(card); left > 0; left--) {
    lv_obj_t *child = lv_obj_get_child(card, 0);
    lv_obj_get_coords(child, &part);
    const float away = std::fmin(std::fmax(middle - part.y1, part.y2 - middle), radius);
    lv_obj_t *cut = this->canvas_.layer(card);
    lv_obj_set_width(cut, 2 * std::lround(std::sqrt(radius * radius - away * away)));
    lv_obj_set_parent(child, cut);
  }
  return card;
}

lv_obj_t *CarouselSlide::part_(lv_obj_t *card, uint32_t index) const {
  lv_obj_t *part = lv_obj_get_child(card, index);
  return this->kind_ == Kind::CARD ? lv_obj_get_child(part, 0) : part;
}

/// Where a line is before it comes in, or after it has left
static constexpr float LINE_LEFT = -style::SLANT, LINE_RIGHT = style::CANVAS + style::SLANT;

void CarouselSlide::show(const Build &build, lv_color_t color, int direction) {
  lv_anim_delete(this, step);
  this->remove_old_();
  if (this->card_ == nullptr || direction == 0) {
    lv_anim_delete(this, background_step);
    lv_obj_clean(this->cards_);
    this->colors_ = {color};
    this->lines_.clear();
    this->current_ = 0;
    this->dragged_ = -1;
    this->direction_ = 0;
    this->x_ = 0;
    this->card_ = this->make_card_(build);
    lv_obj_invalidate(this->background_);
    return;
  }
  this->old_card_ = this->card_;
  this->x_ += direction * this->step_;
  this->direction_ = direction;
  this->current_ = this->color_beside_(direction, color);
  this->card_ = this->make_card_(build);
  this->start_();
}

/// The colour of the next (1) or previous (-1) card, which can still be on the screen. Returns its index.
size_t CarouselSlide::color_beside_(int side, lv_color_t color) {
  if (side > 0) {
    if (this->current_ + 1 == this->colors_.size()) {
      this->colors_.push_back(color);
      this->lines_.push_back({LINE_RIGHT, LINE_RIGHT, LINE_RIGHT});
    }
    return this->current_ + 1;
  }
  if (this->current_ == 0) {
    this->colors_.insert(this->colors_.begin(), color);
    this->lines_.insert(this->lines_.begin(), {LINE_LEFT, LINE_LEFT, LINE_LEFT});
    this->current_ = 1;
    if (this->dragged_ >= 0)
      this->dragged_++;
  }
  return this->current_ - 1;
}

/// From what is on the screen to the current card
void CarouselSlide::start_() {
  for (Line &line : this->lines_)
    line.x = line.from = line.drawn;
  this->dragged_ = -1;
  this->x_from_ = this->x_;
  this->place_();
  animate(this, step, 0, style::SLIDE_MS, style::SLIDE_MS);
  animate(this, background_step, 0, style::SLIDE_BACKGROUND_MS, style::SLIDE_BACKGROUND_MS);
}

void CarouselSlide::grab() {
  lv_anim_delete(this, step);
  this->grab_ = this->x_;
}

void CarouselSlide::drag(float moved, const std::function<std::optional<Card>(int step)> &neighbour) {
  float x = this->grab_ + moved;
  const int side = x < 0 ? 1 : -1;
  if (this->old_card_ == nullptr || this->direction_ != -side) {
    // The same as sliding back from the neighbour, so that release() only has to go on
    this->remove_old_();
    const std::optional<Card> next = neighbour(side);
    this->direction_ = next.has_value() ? -side : 0;
    if (next.has_value()) {
      this->old_card_ = this->make_card_(next->build);
      const size_t beside = this->color_beside_(side, next->color);
      this->dragged_ = std::min(beside, this->current_);
    } else {
      this->dragged_ = -1;
    }
  }
  if (this->old_card_ == nullptr)
    x *= style::DRAG_LIMIT;
  this->x_ = std::clamp<float>(x, -this->step_, this->step_);
  const float progress = std::fabs(this->x_) / this->step_;
  this->dragged_x_ = side > 0 ? LINE_RIGHT + (LINE_LEFT - LINE_RIGHT) * progress
                              : LINE_LEFT + (LINE_RIGHT - LINE_LEFT) * progress;
  this->place_();
  this->place_lines_();
}

void CarouselSlide::release() { this->start_(); }

void CarouselSlide::remove_old_() {
  if (this->old_card_ != nullptr)
    lv_obj_delete(this->old_card_);
  this->old_card_ = nullptr;
}

void CarouselSlide::step(void *carousel, int32_t ms) {
  auto *self = static_cast<CarouselSlide *>(carousel);
  self->x_ = self->x_from_ * (1 - ease_out(static_cast<float>(ms) / style::SLIDE_MS));
  if (ms >= static_cast<int32_t>(style::SLIDE_MS)) {
    self->remove_old_();
    self->direction_ = 0;
  }
  self->place_();
}

void CarouselSlide::background_step(void *carousel, int32_t ms) {
  auto *self = static_cast<CarouselSlide *>(carousel);
  const float t = ease_out(static_cast<float>(ms) / style::SLIDE_BACKGROUND_MS);
  for (size_t i = 0; i < self->lines_.size(); i++) {
    Line &line = self->lines_[i];
    line.x = line.from + ((i < self->current_ ? LINE_LEFT : LINE_RIGHT) - line.from) * t;
  }
  self->place_lines_();
  if (ms < static_cast<int32_t>(style::SLIDE_BACKGROUND_MS) || self->dragged_ >= 0)
    return;
  self->colors_ = {self->colors_[self->current_]};
  self->lines_.clear();
  self->current_ = 0;
}

void CarouselSlide::place_() {
  // The parts and not the card, because a card that moves is drawn again as a whole
  auto move = [this](lv_obj_t *card, float x) {
    const lv_opa_t opacity = std::lround(255 * std::fmax(0, 1 - std::fabs(x) / this->step_));
    for (uint32_t i = 0; i < lv_obj_get_child_count(card); i++) {
      lv_obj_t *part = this->part_(card, i);
      lv_obj_set_style_translate_x(part, this->canvas_.px(x), 0);
      if (this->kind_ != Kind::PANEL)
        lv_obj_set_style_opa(part, opacity, 0);
    }
  };
  move(this->card_, this->x_);
  if (this->old_card_ != nullptr)
    move(this->old_card_, this->x_ - this->direction_ * this->step_);
}

/// Only what a line has passed is drawn again
void CarouselSlide::place_lines_() {
  lv_area_t screen;
  lv_obj_get_coords(this->background_, &screen);
  for (size_t i = 0; i < this->lines_.size(); i++) {
    Line &line = this->lines_[i];
    float x = line.x;
    // One that is still on its way out can be further in than the finger
    if (static_cast<int>(i) == this->dragged_)
      x = i < this->current_ ? std::fmax(x, this->dragged_x_) : std::fmin(x, this->dragged_x_);
    if (x == line.drawn)
      continue;
    lv_area_t area = screen;
    area.x1 = screen.x1 + this->canvas_.px(std::fmin(x, line.drawn) - style::SLANT) - 1;
    area.x2 = screen.x1 + this->canvas_.px(std::fmax(x, line.drawn) + style::SLANT) + 1;
    line.drawn = x;
    if (!lv_color_eq(this->colors_[i], this->colors_[i + 1]))
      lv_obj_invalidate_area(this->background_, &area);
  }
}

void CarouselSlide::draw(lv_event_t *event) {
  auto *self = static_cast<CarouselSlide *>(lv_event_get_user_data(event));
  if (self->colors_.empty())
    return;
  Bands bands{.colors = self->colors_,
              .lean = static_cast<float>(style::SLANT) / C,
              .radius = self->kind_ == Kind::CARD ? static_cast<float>(style::CARD_R) : 0};
  for (const Line &line : self->lines_)
    bands.lines.push_back(line.drawn);
  lv_area_t screen;
  lv_obj_get_coords(self->background_, &screen);
  draw_bands(lv_event_get_layer(event), screen, bands);
}

}  // namespace esphome::knob_ui
